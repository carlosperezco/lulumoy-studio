/**
 * @file histogram.cpp
 * @brief Implementación del histograma y del umbral de Otsu.
 */
#include "cvcore/histogram.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include "cvcore/error.h"

namespace cvcore {

namespace {

/// Recorre la imagen una vez; cada canal incrementa su propia tabla.
template <typename T, int CH>
void count(const cv::Mat& image, Histogram& h) {
    std::uint32_t* bins[4] = {nullptr, nullptr, nullptr, nullptr};
    for (int c = 0; c < CH; ++c) bins[c] = h.counts[c].data();
    for (int y = 0; y < image.rows; ++y) {
        const T* p = image.ptr<T>(y);
        const T* const end = p + static_cast<std::size_t>(image.cols) * CH;
        for (; p != end; p += CH) {
            for (int c = 0; c < CH; ++c) ++bins[c][p[c]];
        }
    }
}

template <typename T>
void countDepth(const cv::Mat& image, Histogram& h) {
    switch (image.channels()) {
        case 1: count<T, 1>(image, h); break;
        case 3: count<T, 3>(image, h); break;
        case 4: count<T, 4>(image, h); break;
        default: throw Error("operation_failed", "Unsupported number of channels", std::to_string(image.channels()));
    }
}

} // namespace

Histogram computeHistogram(const cv::Mat& image) {
    Histogram h;
    if (image.empty()) return h;
    if (image.depth() != CV_8U && image.depth() != CV_16U) throw Error("operation_failed", "Unsupported image depth");
    h.levels = image.depth() == CV_16U ? 65536 : 256;
    h.channels = image.channels();
    h.pixels = static_cast<std::uint64_t>(image.rows) * static_cast<std::uint64_t>(image.cols);
    for (int c = 0; c < h.channels && c < 4; ++c) h.counts[c].assign(h.levels, 0u);
    if (image.depth() == CV_16U) {
        countDepth<std::uint16_t>(image, h);
    } else {
        countDepth<std::uint8_t>(image, h);
    }
    return h;
}

ChannelStats channelStats(const Histogram& h, int index) {
    ChannelStats s;
    if (index < 0 || index >= h.channels || h.pixels == 0) return s;
    const std::vector<std::uint32_t>& bins = h.counts[index];
    int first = -1, last = -1;
    double sum = 0.0, sum2 = 0.0;
    std::uint64_t cumulative = 0;
    const std::uint64_t half = (h.pixels + 1) / 2;
    bool medianFound = false;
    for (int v = 0; v < h.levels; ++v) {
        const std::uint32_t n = bins[v];
        if (n == 0) continue;
        if (first < 0) first = v;
        last = v;
        const double dn = n;
        sum += dn * v;
        sum2 += dn * v * static_cast<double>(v);
        cumulative += n;
        if (!medianFound && cumulative >= half) {
            s.median = v;
            medianFound = true;
        }
    }
    const double total = static_cast<double>(h.pixels);
    s.min = first;
    s.max = last;
    s.mean = sum / total;
    s.stddev = std::sqrt(std::max(0.0, sum2 / total - s.mean * s.mean));
    return s;
}

int otsuLevel(const std::vector<std::uint32_t>& counts) {
    const int levels = static_cast<int>(counts.size());
    double total = 0.0, mu = 0.0;
    for (int i = 0; i < levels; ++i) {
        total += counts[i];
        mu += static_cast<double>(i) * counts[i];
    }
    if (total <= 0.0) return 0;
    const double scale = 1.0 / total;
    mu *= scale;
    // Mismo recorrido que la implementación de OpenCV (getThreshVal_Otsu).
    double q1 = 0.0, mu1 = 0.0, maxSigma = 0.0;
    int best = 0;
    for (int i = 0; i < levels; ++i) {
        const double p = counts[i] * scale;
        mu1 *= q1;
        q1 += p;
        const double q2 = 1.0 - q1;
        if (std::min(q1, q2) < FLT_EPSILON || std::max(q1, q2) > 1.0 - FLT_EPSILON) continue;
        mu1 = (mu1 + i * p) / q1;
        const double mu2 = (mu - q1 * mu1) / q2;
        const double sigma = q1 * q2 * (mu1 - mu2) * (mu1 - mu2);
        if (sigma > maxSigma) {
            maxSigma = sigma;
            best = i;
        }
    }
    return best;
}

} // namespace cvcore
