/**
 * @file histogram.h
 * @brief Histograma por canal, estadísticas y umbral de Otsu.
 */
#pragma once

#include <cstdint>
#include <vector>

#include <opencv2/core.hpp>

namespace cvcore {

/**
 * @brief Histograma exacto de una imagen: un contador por nivel y canal.
 *
 * Tiene 256 niveles en imágenes de 8 bits y 65536 en las de 16 bits, así que
 * las estadísticas calculadas a partir de él son exactas.
 */
struct Histogram {
    int levels = 0;   ///< 256 o 65536.
    int channels = 0; ///< Canales de la imagen (1, 3 o 4), en el orden de OpenCV (B, G, R, A).
    std::uint64_t pixels = 0;
    std::vector<std::uint32_t> counts[4]; ///< counts[canal][nivel].
};

/// Estadísticas de un canal.
struct ChannelStats {
    double min = 0.0;
    double max = 0.0;
    double mean = 0.0;
    double stddev = 0.0; ///< Desviación típica de la población.
    double median = 0.0; ///< Menor nivel con al menos la mitad de los píxeles por debajo o en él.
};

/**
 * @brief Calcula el histograma en una sola pasada por la imagen.
 *
 * Imágenes de 8 o 16 bits con 1, 3 o 4 canales. Una imagen vacía devuelve un
 * histograma vacío (levels = 0).
 */
Histogram computeHistogram(const cv::Mat& image);

/// Estadísticas del canal `index` (orden OpenCV) a partir del histograma.
ChannelStats channelStats(const Histogram& histogram, int index);

/**
 * @brief Umbral de Otsu: nivel t que maximiza la varianza entre las clases
 *        "≤ t" y "> t". Es el mismo criterio que usa OpenCV (THRESH_OTSU).
 * @param counts Histograma de un canal.
 * @return Nivel t; los píxeles con valor > t son la clase alta.
 */
int otsuLevel(const std::vector<std::uint32_t>& counts);

} // namespace cvcore
