/**
 * @file test_core.cpp
 * @brief Pruebas del núcleo (cvcore) sin interfaz ni archivos: se ejecutan con ctest.
 *
 * Cada comprobación que falla se escribe en la salida de errores; el programa
 * termina con código 1 si alguna falló.
 */
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <opencv2/core.hpp>

#include "cvcore/batch.h"
#include "cvcore/channels.h"
#include "cvcore/histogram.h"
#include "cvcore/image_io.h"
#include "cvcore/params.h"
#include "cvcore/pipeline.h"
#include "cvcore/error.h"
#include "cvcore/registry.h"

using namespace cvcore;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) {
        std::cerr << "FAILED: " << what << "\n";
        ++failures;
    }
}

/// Imagen BGR de 8 bits con un degradado distinto en cada canal.
cv::Mat gradient8(int rows, int cols) {
    cv::Mat m(rows, cols, CV_8UC3);
    for (int y = 0; y < rows; ++y) {
        std::uint8_t* p = m.ptr<std::uint8_t>(y);
        for (int x = 0; x < cols; ++x) {
            p[3 * x + 0] = static_cast<std::uint8_t>((x * 7 + y) % 256);
            p[3 * x + 1] = static_cast<std::uint8_t>((y * 5 + x * 3) % 256);
            p[3 * x + 2] = static_cast<std::uint8_t>((x + y * 11) % 256);
        }
    }
    return m;
}

/// Imagen de un canal y 8 bits llena con un valor.
cv::Mat uniform8(int rows, int cols, std::uint8_t value) {
    cv::Mat m(rows, cols, CV_8UC1);
    for (int y = 0; y < rows; ++y) {
        std::uint8_t* p = m.ptr<std::uint8_t>(y);
        for (int x = 0; x < cols; ++x) p[x] = value;
    }
    return m;
}

bool sameBytes(const cv::Mat& a, const cv::Mat& b) {
    if (a.rows != b.rows || a.cols != b.cols || a.type() != b.type()) return false;
    const std::size_t rowBytes = static_cast<std::size_t>(a.cols) * a.elemSize();
    for (int y = 0; y < a.rows; ++y) {
        const std::uint8_t* pa = a.ptr<std::uint8_t>(y);
        const std::uint8_t* pb = b.ptr<std::uint8_t>(y);
        for (std::size_t i = 0; i < rowBytes; ++i) {
            if (pa[i] != pb[i]) return false;
        }
    }
    return true;
}

void testRegistry() {
    // Si el enlazador descartara los módulos, el registro quedaría incompleto.
    for (const char* id : {"edit.rotate", "edit.affine", "edit.perspective", "filter.gaussian", "filter.threshold",
                           "filter.adaptive_threshold", "filter.convolution", "channels.extract", "channels.invert",
                           "channels.levels", "channels.reorder"}) {
        check(Registry::instance().find(id) != nullptr, std::string("operation registered: ") + id);
    }
}

void testParams() {
    const Operation* conv = Registry::instance().find("filter.convolution");
    if (!conv) return;
    const ParamValues defaults = defaultValues(conv->params());
    int rows = 0, cols = 0;
    const std::vector<double> k = getMatrix(defaults, "kernel", rows, cols);
    check(rows == 3 && cols == 3 && k.size() == 9, "default kernel is 3x3");
    check(k.size() == 9 && k[4] == 1.0 && k[0] == 0.0, "default kernel is the identity");

    ParamValues big = defaults;
    big["kernel.rows"] = 1000;
    const ParamValues clean = sanitize(conv->params(), big);
    check(getInt(clean, "kernel.rows") <= 15, "kernel size is limited");
}

void testChannels() {
    const cv::Mat image = gradient8(17, 23);
    check(sameBytes(invertChannels(invertChannels(image, kChannelsAll), kChannelsAll), image), "double inversion");

    const cv::Mat invR = invertChannels(image, kChannelBitR);
    bool onlyRed = true;
    for (int y = 0; y < image.rows; ++y) {
        const std::uint8_t* a = image.ptr<std::uint8_t>(y);
        const std::uint8_t* b = invR.ptr<std::uint8_t>(y);
        for (int x = 0; x < image.cols; ++x) {
            onlyRed = onlyRed && b[3 * x] == a[3 * x] && b[3 * x + 1] == a[3 * x + 1] && b[3 * x + 2] == 255 - a[3 * x + 2];
        }
    }
    check(onlyRed, "invert red changes only red (BGR order)");

    check(sameBytes(channelLevels(image, {1.0, 1.0, 1.0}, {0.0, 0.0, 0.0}), image), "unit gain keeps the image");

    const cv::Mat red = extractChannel(image, ChannelR);
    bool redOk = red.channels() == 1;
    for (int y = 0; redOk && y < image.rows; ++y) {
        for (int x = 0; x < image.cols; ++x) redOk = redOk && red.ptr<std::uint8_t>(y)[x] == image.ptr<std::uint8_t>(y)[3 * x + 2];
    }
    check(redOk, "extract red");
}

void testHistogram() {
    // Dos grupos: 40 % de píxeles en 50 y 60 % en 200.
    cv::Mat m = uniform8(10, 10, 200);
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 10; ++x) m.ptr<std::uint8_t>(y)[x] = 50;
    }
    const Histogram h = computeHistogram(m);
    check(h.levels == 256 && h.channels == 1, "8-bit histogram has 256 levels");
    check(h.counts[0][50] == 40 && h.counts[0][200] == 60, "histogram counts");
    const ChannelStats s = channelStats(h, 0);
    check(s.min == 50 && s.max == 200 && s.median == 200, "min, max and median");
    check(std::fabs(s.mean - 140.0) < 1e-9, "mean");
    const int t = otsuLevel(h.counts[0]);
    check(t >= 50 && t < 200, "Otsu level separates the two groups");
}

void testFilters() {
    const cv::Mat image = gradient8(12, 9);

    const Operation* conv = Registry::instance().find("filter.convolution");
    if (conv) check(sameBytes(applyStep(*conv, image, defaultValues(conv->params())), image), "identity kernel");

    const Operation* adaptive = Registry::instance().find("filter.adaptive_threshold");
    if (adaptive) {
        // En una imagen uniforme cada píxel supera su media menos C (C > 0): todo blanco.
        const cv::Mat flat = uniform8(20, 20, 90);
        check(sameBytes(applyStep(*adaptive, flat, defaultValues(adaptive->params())), uniform8(20, 20, 255)),
              "adaptive threshold of a flat image");
    }
}

void testChain() {
    const Operation* invert = Registry::instance().find("channels.invert");
    if (!invert) return;
    Pipeline chain;
    chain.add({invert->id(), sanitizeStep(*invert, defaultValues(invert->params()))});
    const Pipeline again = Pipeline::fromText(chain.toText());
    check(again.size() == 1, "chain survives text round trip");
    const cv::Mat image = gradient8(8, 8);
    check(sameBytes(again.run(image), chain.run(image)), "reloaded chain gives the same result");
}

void testBatch() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() /
                         ("lulumoy_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    saveImageNew(toUtf8(dir / "a.png"), gradient8(6, 5));
    saveImageNew(toUtf8(dir / "b.PNG"), gradient8(4, 7));
    std::ofstream(dir / "notes.txt") << "not an image";

    const std::vector<std::string> images = listImages(toUtf8(dir));
    check(images.size() == 2, "listImages finds only the images");

    std::tm date{};
    date.tm_year = 2026 - 1900;
    date.tm_mon = 11;
    date.tm_mday = 6;
    const std::string first = createBatchFolder(toUtf8(dir), date);
    const std::string second = createBatchFolder(toUtf8(dir), date);
    check(fromUtf8(first).filename() == "lulumoy_2026-12-06", "first output folder name");
    check(fromUtf8(second).filename() == "lulumoy_2026-12-06_2", "second output folder gets an id");

    const Operation* invert = Registry::instance().find("channels.invert");
    if (invert) {
        Pipeline chain;
        chain.add({invert->id(), sanitizeStep(*invert, defaultValues(invert->params()))});
        std::size_t calls = 0;
        const BatchResult r = applyChainToFolder(chain, toUtf8(dir), [&calls](std::size_t, std::size_t, const std::string&) {
            ++calls;
            return true;
        });
        check(r.total == 2 && r.done == 2 && r.failures.empty() && !r.cancelled, "folder batch processes every image");
        check(calls >= 2, "folder batch reports progress");
        check(fs::exists(fromUtf8(r.outputDir) / "a.png") && fs::exists(fromUtf8(r.outputDir) / "b.PNG"),
              "results keep the file names");
        check(fromUtf8(r.outputDir).parent_path() == dir, "results go to a subfolder");
        check(listImages(toUtf8(dir)).size() == 2, "the original images are kept");

        const BatchResult stopped = applyChainToFolder(chain, toUtf8(dir), [](std::size_t, std::size_t, const std::string&) {
            return false;
        });
        check(stopped.cancelled && stopped.done == 0, "folder batch can be cancelled");
        check(stopped.outputDir != r.outputDir, "each run uses a new folder");
    }

    bool threw = false;
    try {
        applyChainToFolder(Pipeline(), toUtf8(fromUtf8(first)));
    } catch (const Error& e) {
        threw = e.code() == "no_images";
    }
    check(threw, "a folder without images is reported");

    std::error_code ec;
    fs::remove_all(dir, ec);
}

} // namespace

int main() {
    testRegistry();
    testParams();
    testChannels();
    testHistogram();
    testFilters();
    testChain();
    testBatch();
    if (failures == 0) std::cout << "All core tests passed\n";
    return failures == 0 ? 0 : 1;
}
