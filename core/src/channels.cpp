/**
 * @file channels.cpp
 * @brief Implementación de las operaciones por canal.
 *
 * Todas las rutinas recorren la imagen por filas con punteros. Las plantillas
 * fijan el tipo de dato (8 o 16 bits) y el número de canales en tiempo de
 * compilación, de modo que el bucle interior no tiene decisiones por píxel y
 * el compilador puede vectorizarlo.
 */
#include "cvcore/channels.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <vector>

#include "cvcore/error.h"

namespace cvcore {

namespace {

/// Imagen nueva del mismo tamaño y profundidad, con `channels` canales.
cv::Mat newLike(const cv::Mat& image, int channels) {
    return cv::Mat(image.rows, image.cols, CV_MAKETYPE(image.depth(), channels));
}

template <typename T>
constexpr T maxOf() {
    return static_cast<T>(sizeof(T) == 1 ? 255 : 65535);
}

// --------------------------------------------------------------------------- restaurar canales
template <typename T, int CH>
void restoreImpl(const cv::Mat& original, cv::Mat& result, const bool keep[4]) {
    for (int y = 0; y < original.rows; ++y) {
        const T* src = original.ptr<T>(y);
        T* dst = result.ptr<T>(y);
        for (int x = 0; x < original.cols; ++x, src += CH, dst += CH) {
            for (int c = 0; c < CH; ++c) {
                if (keep[c]) dst[c] = src[c];
            }
        }
    }
}

// --------------------------------------------------------------------------- extraer
template <typename T, int CH>
void extractImpl(const cv::Mat& image, cv::Mat& out, int index) {
    for (int y = 0; y < image.rows; ++y) {
        const T* src = image.ptr<T>(y) + index;
        T* dst = out.ptr<T>(y);
        for (int x = 0; x < image.cols; ++x, src += CH) dst[x] = *src;
    }
}

// --------------------------------------------------------------------------- invertir (XOR con el máximo)
// Se prepara una fila de máscara con el patrón de canales y cada fila se trata
// como un bloque plano: dst = src XOR máscara, un bucle que el compilador vectoriza.
template <typename T, int CH>
void invertImpl(const cv::Mat& image, cv::Mat& out, const T mask[4]) {
    const std::size_t n = static_cast<std::size_t>(image.cols) * CH;
    std::vector<T> rowMask(n);
    for (std::size_t i = 0; i < n; ++i) rowMask[i] = mask[i % CH];
    const T* m = rowMask.data();
    for (int y = 0; y < image.rows; ++y) {
        const T* src = image.ptr<T>(y);
        T* dst = out.ptr<T>(y);
        for (std::size_t i = 0; i < n; ++i) dst[i] = static_cast<T>(src[i] ^ m[i]);
    }
}

// --------------------------------------------------------------------------- tablas por canal
template <typename T, int CH>
void lutImpl(const cv::Mat& image, cv::Mat& out, const std::vector<T> (&lut)[3]) {
    const T* lb = lut[0].data();
    const T* lg = lut[1].data();
    const T* lr = lut[2].data();
    for (int y = 0; y < image.rows; ++y) {
        const T* src = image.ptr<T>(y);
        T* dst = out.ptr<T>(y);
        for (int x = 0; x < image.cols; ++x, src += CH, dst += CH) {
            dst[0] = lb[src[0]];
            dst[1] = lg[src[1]];
            dst[2] = lr[src[2]];
            if (CH == 4) dst[3] = src[3];
        }
    }
}

// --------------------------------------------------------------------------- reordenar
template <typename T, int CH>
void reorderImpl(const cv::Mat& image, cv::Mat& out, const int from[3]) {
    // from[c] = índice de canal de origen (orden OpenCV), −1 = cero, −2 = máximo.
    const T top = maxOf<T>();
    for (int y = 0; y < image.rows; ++y) {
        const T* src = image.ptr<T>(y);
        T* dst = out.ptr<T>(y);
        for (int x = 0; x < image.cols; ++x, src += CH, dst += CH) {
            for (int c = 0; c < 3; ++c) dst[c] = from[c] >= 0 ? src[from[c]] : (from[c] == -1 ? T(0) : top);
            if (CH == 4) dst[3] = src[3];
        }
    }
}

/// Llama a la plantilla adecuada según la profundidad y el número de canales (1, 3 o 4).
template <template <typename, int> class F, typename... Args>
void dispatch(const cv::Mat& image, Args&&... args) {
    const bool wide = image.depth() == CV_16U;
    switch (image.channels()) {
        case 1: wide ? F<uint16_t, 1>::run(image, args...) : F<uint8_t, 1>::run(image, args...); break;
        case 3: wide ? F<uint16_t, 3>::run(image, args...) : F<uint8_t, 3>::run(image, args...); break;
        case 4: wide ? F<uint16_t, 4>::run(image, args...) : F<uint8_t, 4>::run(image, args...); break;
        default: throw Error("operation_failed", "Unsupported number of channels", std::to_string(image.channels()));
    }
}

template <typename T, int CH>
struct Restore {
    static void run(const cv::Mat& a, cv::Mat& b, const bool* keep) { restoreImpl<T, CH>(a, b, keep); }
};
template <typename T, int CH>
struct Extract {
    static void run(const cv::Mat& a, cv::Mat& b, int index) { extractImpl<T, CH>(a, b, index); }
};

void checkSupported(const cv::Mat& image) {
    if (image.empty()) throw Error("no_image", "No image is open");
    if (image.depth() != CV_8U && image.depth() != CV_16U) {
        throw Error("operation_failed", "Unsupported image depth");
    }
}

} // namespace

int cvChannelIndex(Channel channel) {
    static const int kIndex[] = {2, 1, 0, 3};
    return kIndex[channel];
}

ParamValues sanitizeStep(const Operation& op, const ParamValues& values) {
    ParamValues clean = sanitize(op.params(), values);
    if (op.channelWise()) {
        auto it = values.find(kChannelsKey);
        if (it != values.end() && std::isfinite(it->second)) {
            const int mask = std::clamp(static_cast<int>(std::lround(it->second)), 0, kChannelsAll);
            if (mask != kChannelsAll) clean[kChannelsKey] = mask;
        }
    }
    return clean;
}

cv::Mat applyStep(const Operation& op, const cv::Mat& input, const ParamValues& values) {
    const ParamValues clean = sanitizeStep(op, values);
    cv::Mat result;
    try {
        result = op.apply(input, clean);
    } catch (const Error&) {
        throw;
    } catch (const std::exception& e) {
        throw Error("operation_failed", "The operation failed", op.id() + " - " + e.what());
    }
    if (result.empty()) throw Error("operation_failed", "The operation failed", op.id());
    auto mask = clean.find(kChannelsKey);
    if (mask != clean.end()) restoreChannels(input, result, static_cast<int>(mask->second));
    return result;
}

void restoreChannels(const cv::Mat& original, cv::Mat& result, int mask) {
    const int ch = original.channels();
    if ((mask & kChannelsAll) == kChannelsAll || ch < 3 || result.channels() != ch || result.depth() != original.depth() ||
        result.rows != original.rows || result.cols != original.cols) {
        return;
    }
    bool keep[4] = {false, false, false, false}; // en orden OpenCV
    for (int c = ChannelR; c <= ChannelA; ++c) {
        const int index = cvChannelIndex(static_cast<Channel>(c));
        if (index < ch) keep[index] = (mask & (1 << c)) == 0;
    }
    if (!keep[0] && !keep[1] && !keep[2] && !keep[3]) return;
    if (keep[0] && keep[1] && keep[2] && (ch == 3 || keep[3])) { // ningún canal elegido: la imagen no cambia
        result = original.clone();
        return;
    }
    dispatch<Restore>(original, result, static_cast<const bool*>(keep));
}

cv::Mat extractChannel(const cv::Mat& image, Channel channel) {
    checkSupported(image);
    if (image.channels() < 3) throw Error("needs_color", "This operation needs a color image");
    if (channel == ChannelA && image.channels() < 4) throw Error("no_alpha", "The image has no alpha channel");
    cv::Mat out = newLike(image, 1);
    dispatch<Extract>(image, out, cvChannelIndex(channel));
    return out;
}

namespace {
template <typename T, int CH>
struct Invert {
    static void run(const cv::Mat& a, cv::Mat& b, int mask) {
        T m[4] = {0, 0, 0, 0};
        if (CH == 1) {
            m[0] = (mask & (kChannelBitR | kChannelBitG | kChannelBitB)) ? maxOf<T>() : T(0);
        } else {
            for (int c = ChannelR; c <= ChannelA; ++c) {
                const int index = cvChannelIndex(static_cast<Channel>(c));
                if (index < CH && (mask & (1 << c))) m[index] = maxOf<T>();
            }
        }
        invertImpl<T, CH>(a, b, m);
    }
};

template <typename T, int CH>
struct Levels {
    static void run(const cv::Mat& a, cv::Mat& b, const std::array<double, 3>& gain, const std::array<double, 3>& offset) {
        if constexpr (CH == 1) {
            (void)a; (void)b; (void)gain; (void)offset;
        } else {
            const int levels = static_cast<int>(maxOf<T>()) + 1;
            const double top = maxOf<T>();
            std::vector<T> lut[3]; // orden OpenCV: B, G, R
            for (int c = ChannelR; c <= ChannelB; ++c) {
                std::vector<T>& table = lut[cvChannelIndex(static_cast<Channel>(c))];
                table.resize(levels);
                const double g = gain[c], o = offset[c] * top;
                // Redondeo al par más cercano en los empates (.5), como cvRound / convertTo de OpenCV.
                for (int v = 0; v < levels; ++v) table[v] = static_cast<T>(std::clamp(std::nearbyint(g * v + o), 0.0, top));
            }
            lutImpl<T, CH>(a, b, lut);
        }
    }
};

template <typename T, int CH>
struct Reorder {
    static void run(const cv::Mat& a, cv::Mat& b, const int* from) {
        if constexpr (CH == 1) {
            (void)a; (void)b; (void)from;
        } else {
            reorderImpl<T, CH>(a, b, from);
        }
    }
};
} // namespace

cv::Mat invertChannels(const cv::Mat& image, int mask) {
    checkSupported(image);
    cv::Mat out = newLike(image, image.channels());
    dispatch<Invert>(image, out, mask);
    return out;
}

cv::Mat channelLevels(const cv::Mat& image, const std::array<double, 3>& gain, const std::array<double, 3>& offset) {
    checkSupported(image);
    if (image.channels() < 3) throw Error("needs_color", "This operation needs a color image");
    cv::Mat out = newLike(image, image.channels());
    dispatch<Levels>(image, out, gain, offset);
    return out;
}

cv::Mat channelReorder(const cv::Mat& image, const std::array<ChannelSource, 3>& sources) {
    checkSupported(image);
    if (image.channels() < 3) throw Error("needs_color", "This operation needs a color image");
    int from[3]; // por canal de salida en orden OpenCV (B, G, R)
    for (int c = ChannelR; c <= ChannelB; ++c) {
        const ChannelSource s = sources[c];
        const int value = s == ChannelSource::Zero ? -1
                        : s == ChannelSource::Max  ? -2
                                                   : cvChannelIndex(static_cast<Channel>(static_cast<int>(s)));
        from[cvChannelIndex(static_cast<Channel>(c))] = value;
    }
    cv::Mat out = newLike(image, image.channels());
    dispatch<Reorder>(image, out, static_cast<const int*>(from));
    return out;
}

} // namespace cvcore
