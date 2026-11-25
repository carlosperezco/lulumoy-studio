/**
 * @file filters_adaptive.cpp
 * @brief Módulo: umbral adaptativo (media o gaussiano local).
 *
 * Cada píxel se compara con un umbral propio, T(x, y) = m(x, y) − C, donde m es la
 * media (uniforme o ponderada con una gaussiana) de su vecindad de b × b píxeles.
 * Es el criterio de cv::adaptiveThreshold, con dos diferencias pensadas para que
 * el resultado sea el mismo en 8 y en 16 bits: la media no se redondea a entero
 * y la constante C se da en % del rango. En color se umbraliza cada canal por
 * separado (como el umbral normal); el canal alfa se conserva.
 *
 * La media uniforme se calcula con sumas acumuladas por columnas y por filas:
 * el coste por píxel es constante, sea cual sea el tamaño de la ventana, y solo
 * se necesita una fila de memoria auxiliar. Los bordes se tratan replicando el
 * píxel del borde, como OpenCV (BORDER_REPLICATE).
 */
#include <algorithm>
#include <cstdint>
#include <vector>

#include <opencv2/imgproc.hpp>

#include "cvcore/error.h"
#include "cvcore/image_io.h"
#include "cvcore/registry.h"

namespace {

using namespace cvcore;

/**
 * @brief Umbral adaptativo con media uniforme sobre el canal `c` de una imagen de CH canales.
 * @param r Radio de la ventana (b = 2r + 1).
 * @param delta Constante C en niveles.
 */
template <typename T, int CH>
void adaptiveMean(const cv::Mat& in, cv::Mat& out, int c, int r, double delta, bool invert) {
    const int rows = in.rows, cols = in.cols;
    const T top = static_cast<T>(sizeof(T) == 1 ? 255 : 65535);
    const T hi = invert ? T(0) : top;
    const T lo = invert ? top : T(0);
    const double invN = 1.0 / (static_cast<double>(2 * r + 1) * (2 * r + 1));
    std::vector<std::uint32_t> colSum(cols, 0u); // suma vertical de la ventana en cada columna
    auto rowPtr = [&](int y) { return in.ptr<T>(std::clamp(y, 0, rows - 1)) + c; };

    for (int k = -r; k <= r; ++k) { // ventana de la fila 0
        const T* p = rowPtr(k);
        for (int x = 0; x < cols; ++x) colSum[x] += p[static_cast<std::size_t>(x) * CH];
    }
    for (int y = 0; y < rows; ++y) {
        if (y > 0) { // desliza la ventana una fila: entra y + r, sale y − r − 1
            const T* add = rowPtr(y + r);
            const T* sub = rowPtr(y - r - 1);
            for (int x = 0; x < cols; ++x) {
                const std::size_t i = static_cast<std::size_t>(x) * CH;
                colSum[x] += add[i];
                colSum[x] -= sub[i];
            }
        }
        // Suma horizontal deslizante de las columnas, con bordes replicados.
        std::uint64_t sum = 0;
        for (int k = -r; k <= r; ++k) sum += colSum[std::clamp(k, 0, cols - 1)];
        const T* src = in.ptr<T>(y) + c;
        T* dst = out.ptr<T>(y) + c;
        for (int x = 0; x < cols; ++x) {
            const std::size_t i = static_cast<std::size_t>(x) * CH;
            dst[i] = (static_cast<double>(src[i]) > static_cast<double>(sum) * invN - delta) ? hi : lo;
            sum += colSum[std::min(x + r + 1, cols - 1)];
            sum -= colSum[std::max(x - r, 0)];
        }
    }
}

/// Umbral adaptativo gaussiano sobre el canal `c`: la media local se obtiene con cv::GaussianBlur en coma flotante.
template <typename T, int CH>
void adaptiveGaussian(const cv::Mat& in, cv::Mat& out, int c, int block, double delta, bool invert) {
    const int rows = in.rows, cols = in.cols;
    const T top = static_cast<T>(sizeof(T) == 1 ? 255 : 65535);
    const T hi = invert ? T(0) : top;
    const T lo = invert ? top : T(0);
    cv::Mat plane(rows, cols, CV_32F);
    for (int y = 0; y < rows; ++y) {
        const T* src = in.ptr<T>(y) + c;
        float* dst = plane.ptr<float>(y);
        for (int x = 0; x < cols; ++x) dst[x] = static_cast<float>(src[static_cast<std::size_t>(x) * CH]);
    }
    cv::Mat mean;
    cv::GaussianBlur(plane, mean, cv::Size(block, block), 0.0, 0.0, cv::BORDER_REPLICATE);
    for (int y = 0; y < rows; ++y) {
        const T* src = in.ptr<T>(y) + c;
        const float* m = mean.ptr<float>(y);
        T* dst = out.ptr<T>(y) + c;
        for (int x = 0; x < cols; ++x) {
            const std::size_t i = static_cast<std::size_t>(x) * CH;
            dst[i] = (static_cast<double>(src[i]) > m[x] - delta) ? hi : lo;
        }
    }
}

template <typename T, int CH>
void adaptiveImage(const cv::Mat& in, cv::Mat& out, bool gaussian, int block, double delta, bool invert) {
    const int colorChannels = CH == 4 ? 3 : CH;
    for (int c = 0; c < colorChannels; ++c) {
        if (gaussian) {
            adaptiveGaussian<T, CH>(in, out, c, block, delta, invert);
        } else {
            adaptiveMean<T, CH>(in, out, c, block / 2, delta, invert);
        }
    }
    if (CH == 4) { // el canal alfa se conserva
        for (int y = 0; y < in.rows; ++y) {
            const T* src = in.ptr<T>(y) + 3;
            T* dst = out.ptr<T>(y) + 3;
            for (int x = 0; x < in.cols; ++x) dst[static_cast<std::size_t>(x) * 4] = src[static_cast<std::size_t>(x) * 4];
        }
    }
}

template <typename T>
void adaptiveDepth(const cv::Mat& in, cv::Mat& out, bool gaussian, int block, double delta, bool invert) {
    switch (in.channels()) {
        case 1: adaptiveImage<T, 1>(in, out, gaussian, block, delta, invert); break;
        case 3: adaptiveImage<T, 3>(in, out, gaussian, block, delta, invert); break;
        case 4: adaptiveImage<T, 4>(in, out, gaussian, block, delta, invert); break;
        default: throw Error("operation_failed", "Unsupported number of channels");
    }
}

/// Umbral adaptativo.
class AdaptiveThreshold final : public Operation {
public:
    std::string id() const override { return "filter.adaptive_threshold"; }
    std::string menu() const override { return "edit/filters"; }
    std::string label() const override { return "Adaptive threshold"; }
    int order() const override { return 75; }
    bool channelWise() const override { return true; }
    std::vector<ParamSpec> params() const override {
        return {
            ParamSpec::choice("method", "Local mean", {"Mean", "Gaussian"}, 0),
            ParamSpec::integer("block", "Window size (px)", 15, 3, 401, 2),
            ParamSpec::real("offset", "Constant C (% of range)", 2.0, -50.0, 50.0, 0.5),
            ParamSpec::boolean("invert", "Invert", false),
        };
    }
    cv::Mat apply(const cv::Mat& in, const ParamValues& p) const override {
        if (in.depth() != CV_8U && in.depth() != CV_16U) throw Error("operation_failed", "Unsupported image depth");
        const int block = std::max(3, getInt(p, "block") | 1); // impar
        const double delta = getReal(p, "offset") / 100.0 * maxValue(in);
        cv::Mat out(in.rows, in.cols, CV_MAKETYPE(in.depth(), in.channels()));
        if (in.depth() == CV_16U) {
            adaptiveDepth<std::uint16_t>(in, out, getInt(p, "method") == 1, block, delta, getBool(p, "invert"));
        } else {
            adaptiveDepth<std::uint8_t>(in, out, getInt(p, "method") == 1, block, delta, getBool(p, "invert"));
        }
        return out;
    }
};

CVCORE_REGISTER_OPERATION(AdaptiveThreshold)

} // namespace
