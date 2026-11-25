/**
 * @file filters_convolution.cpp
 * @brief Módulo: convolución con un núcleo definido por el usuario (cv::filter2D).
 *
 * El núcleo se edita como una matriz de hasta 15 × 15. Como en OpenCV, GIMP o
 * Photoshop, se calcula la correlación
 *     I'(x, y) = Σ K(i, j) · I(x + i − ax, y + j − ay) + δ
 * con el ancla (ax, ay) en el centro del núcleo; con la opción "girar el núcleo"
 * se obtiene la convolución en sentido estricto (núcleo girado 180°). Para
 * núcleos simétricos ambas coinciden.
 *
 * cv::filter2D cambia por sí sola a un cálculo con la transformada de Fourier
 * cuando el núcleo es grande, así que el coste se mantiene bajo.
 */
#include <algorithm>
#include <cmath>
#include <cstdint>

#include <opencv2/imgproc.hpp>

#include "cvcore/error.h"
#include "cvcore/image_io.h"
#include "cvcore/registry.h"

namespace {

using namespace cvcore;

const int kMaxKernel = 15;

/// Núcleos conocidos que ofrece el editor (se normalizan con la opción "normalizar").
std::vector<MatrixPreset> presets() {
    return {
        {"identity", "Identity", 3, 3, {0, 0, 0, 0, 1, 0, 0, 0, 0}},
        {"box3", "Box blur 3×3", 3, 3, {1, 1, 1, 1, 1, 1, 1, 1, 1}},
        {"box5", "Box blur 5×5", 5, 5, std::vector<double>(25, 1.0)},
        {"gauss3", "Gaussian blur 3×3", 3, 3, {1, 2, 1, 2, 4, 2, 1, 2, 1}},
        {"gauss5", "Gaussian blur 5×5", 5, 5, {1, 4, 6, 4, 1, 4, 16, 24, 16, 4, 6, 24, 36, 24, 6, 4, 16, 24, 16, 4, 1, 4, 6, 4, 1}},
        {"motion5", "Motion blur (diagonal) 5×5", 5, 5, {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1}},
        {"sharpen", "Sharpen", 3, 3, {0, -1, 0, -1, 5, -1, 0, -1, 0}},
        {"sharpen_strong", "Sharpen (strong)", 3, 3, {-1, -1, -1, -1, 9, -1, -1, -1, -1}},
        {"unsharp5", "Unsharp mask 5×5", 5, 5, {-1, -4, -6, -4, -1, -4, -16, -24, -16, -4, -6, -24, 476, -24, -6, -4, -16, -24, -16, -4, -1, -4, -6, -4, -1}},
        {"laplacian4", "Laplacian (4 neighbours)", 3, 3, {0, 1, 0, 1, -4, 1, 0, 1, 0}},
        {"laplacian8", "Laplacian (8 neighbours)", 3, 3, {1, 1, 1, 1, -8, 1, 1, 1, 1}},
        {"outline", "Edge detection (outline)", 3, 3, {-1, -1, -1, -1, 8, -1, -1, -1, -1}},
        {"sobel_x", "Sobel X", 3, 3, {-1, 0, 1, -2, 0, 2, -1, 0, 1}},
        {"sobel_y", "Sobel Y", 3, 3, {-1, -2, -1, 0, 0, 0, 1, 2, 1}},
        {"prewitt_x", "Prewitt X", 3, 3, {-1, 0, 1, -1, 0, 1, -1, 0, 1}},
        {"prewitt_y", "Prewitt Y", 3, 3, {-1, -1, -1, 0, 0, 0, 1, 1, 1}},
        {"scharr_x", "Scharr X", 3, 3, {-3, 0, 3, -10, 0, 10, -3, 0, 3}},
        {"scharr_y", "Scharr Y", 3, 3, {-3, -10, -3, 0, 0, 0, 3, 10, 3}},
        {"emboss", "Emboss", 3, 3, {-2, -1, 0, -1, 1, 1, 0, 1, 2}},
    };
}

/// |v| + δ, redondeado y saturado al rango del tipo T.
template <typename T>
void absToDepth(const cv::Mat& f, cv::Mat& out, double delta) {
    const double top = sizeof(T) == 1 ? 255.0 : 65535.0;
    const std::size_t n = static_cast<std::size_t>(f.cols) * f.channels();
    for (int y = 0; y < f.rows; ++y) {
        const float* src = f.ptr<float>(y);
        T* dst = out.ptr<T>(y);
        for (std::size_t i = 0; i < n; ++i) {
            const double v = std::fabs(static_cast<double>(src[i])) + delta;
            dst[i] = static_cast<T>(v <= 0.0 ? 0.0 : (v >= top ? top : std::nearbyint(v))); // como cvRound
        }
    }
}

/// Filtro de convolución con núcleo libre.
class Convolution final : public Operation {
public:
    std::string id() const override { return "filter.convolution"; }
    std::string menu() const override { return "edit/filters"; }
    std::string label() const override { return "Convolution (custom kernel)"; }
    int order() const override { return 95; }
    bool channelWise() const override { return true; }
    std::vector<ParamSpec> params() const override {
        return {
            ParamSpec::matrix("kernel", "Kernel", 3, kMaxKernel, presets()),
            ParamSpec::boolean("normalize", "Divide by the sum of the kernel", true),
            ParamSpec::boolean("flip", "Rotate kernel 180° (strict convolution)", false),
            ParamSpec::boolean("absolute", "Absolute value of the result", false),
            ParamSpec::real("offset", "Offset (% of range)", 0.0, -100.0, 100.0, 1.0),
            ParamSpec::choice("border", "Border", {"Reflect", "Replicate", "Mirror", "Zero"}, 0),
        };
    }
    cv::Mat apply(const cv::Mat& in, const ParamValues& p) const override {
        if (in.depth() != CV_8U && in.depth() != CV_16U) throw Error("operation_failed", "Unsupported image depth");
        static const int kBorders[] = {cv::BORDER_REFLECT_101, cv::BORDER_REPLICATE, cv::BORDER_REFLECT, cv::BORDER_CONSTANT};
        int rows = 1, cols = 1;
        const std::vector<double> values = getMatrix(p, "kernel", rows, cols);
        double sum = 0.0;
        for (double v : values) sum += v;
        const double scale = (getBool(p, "normalize") && std::fabs(sum) > 1e-12) ? 1.0 / sum : 1.0;
        const bool flip = getBool(p, "flip");

        cv::Mat kernel(rows, cols, CV_64F);
        for (int r = 0; r < rows; ++r) {
            double* k = kernel.ptr<double>(r);
            for (int c = 0; c < cols; ++c) {
                const int i = flip ? (rows - 1 - r) * cols + (cols - 1 - c) : r * cols + c;
                k[c] = values[static_cast<std::size_t>(i)] * scale;
            }
        }
        const double delta = getReal(p, "offset") / 100.0 * maxValue(in);
        const int border = kBorders[std::clamp(getInt(p, "border"), 0, 3)];
        cv::Mat out;
        if (!getBool(p, "absolute")) {
            cv::filter2D(in, out, -1, kernel, cv::Point(-1, -1), delta, border);
            return out;
        }
        cv::Mat f; // resultado con signo, para tomar el valor absoluto antes de saturar
        cv::filter2D(in, f, CV_32F, kernel, cv::Point(-1, -1), 0.0, border);
        out = cv::Mat(in.rows, in.cols, CV_MAKETYPE(in.depth(), in.channels()));
        if (in.depth() == CV_16U) {
            absToDepth<std::uint16_t>(f, out, delta);
        } else {
            absToDepth<std::uint8_t>(f, out, delta);
        }
        return out;
    }
};

CVCORE_REGISTER_OPERATION(Convolution)

} // namespace
