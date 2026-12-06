/**
 * @file batch.cpp
 * @brief Cadena de comandos aplicada a una carpeta (ver batch.h).
 */
#include "cvcore/batch.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <system_error>

#include "cvcore/error.h"
#include "cvcore/image_io.h"

namespace fs = std::filesystem;

namespace cvcore {

namespace {

std::string lower(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

bool stores16Bits(const std::string& extension) {
    const std::string ext = lower(extension);
    return ext == ".png" || ext == ".tif" || ext == ".tiff";
}

} // namespace

bool isImageExtension(const std::string& extension) {
    std::string ext = lower(extension);
    if (!ext.empty() && ext[0] != '.') ext.insert(ext.begin(), '.');
    static const char* const kExtensions[] = {".png", ".jpg", ".jpeg", ".jpe", ".bmp", ".dib", ".tif", ".tiff",
                                              ".webp", ".pbm", ".pgm", ".ppm", ".pnm"};
    for (const char* known : kExtensions) {
        if (ext == known) return true;
    }
    return false;
}

std::vector<std::string> listImages(const std::string& folder) {
    std::vector<fs::path> found;
    std::error_code ec;
    for (fs::directory_iterator it(fromUtf8(folder), ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code typeError;
        if (!it->is_regular_file(typeError)) continue;
        if (isImageExtension(toUtf8(it->path().extension()))) found.push_back(it->path());
    }
    std::sort(found.begin(), found.end());
    std::vector<std::string> result;
    result.reserve(found.size());
    for (const fs::path& p : found) result.push_back(toUtf8(p));
    return result;
}

std::tm today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return local;
}

std::string createBatchFolder(const std::string& folder, const std::tm& date) {
    char stamp[64];
    std::snprintf(stamp, sizeof(stamp), "lulumoy_%04d-%02d-%02d", date.tm_year + 1900, date.tm_mon + 1, date.tm_mday);
    const fs::path base = fromUtf8(folder);
    for (int id = 1; id < 100000; ++id) {
        const std::string name = id == 1 ? std::string(stamp) : std::string(stamp) + "_" + std::to_string(id);
        const fs::path candidate = base / fs::u8path(name);
        std::error_code ec;
        if (fs::exists(candidate, ec)) continue;
        // create_directory devuelve false si otra ejecución la creó en ese instante.
        if (fs::create_directory(candidate, ec)) return toUtf8(candidate);
        if (ec) throw Error("write_failed", "Cannot write the file", toUtf8(candidate));
    }
    throw Error("write_failed", "Cannot write the file", folder);
}

BatchResult applyChainToFolder(const Pipeline& chain, const std::string& folder, const BatchProgress& progress) {
    const std::vector<std::string> images = listImages(folder);
    if (images.empty()) throw Error("no_images", "The folder has no images", folder);

    BatchResult result;
    result.total = images.size();
    result.outputDir = createBatchFolder(folder, today());
    const fs::path outDir = fromUtf8(result.outputDir);

    for (const std::string& input : images) {
        const fs::path inPath = fromUtf8(input);
        const std::string name = toUtf8(inPath.filename());
        if (progress && !progress(result.done + result.failures.size(), result.total, name)) {
            result.cancelled = true;
            break;
        }
        try {
            const cv::Mat image = chain.run(loadImage(input));
            fs::path outName = inPath.filename();
            if (image.depth() == CV_16U && !stores16Bits(toUtf8(outName.extension()))) outName.replace_extension(".png");
            saveImageNew(toUtf8(outDir / outName), image);
            ++result.done;
        } catch (const Error& e) {
            result.failures.push_back({name, e.code(), e.what()});
        } catch (const std::exception& e) {
            result.failures.push_back({name, "", e.what()});
        }
    }
    if (progress && !result.cancelled) progress(result.total, result.total, "");
    return result;
}

} // namespace cvcore
