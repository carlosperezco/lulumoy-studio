/**
 * @file channels.h
 * @brief Operaciones por canal de color y aplicación de una operación a canales elegidos.
 *
 * En toda la aplicación los canales se nombran como los ve el usuario:
 * R, G, B y A. OpenCV los guarda en el orden B, G, R, A; estas funciones
 * hacen la traducción.
 *
 * Las rutinas trabajan directamente sobre la memoria de la imagen, con
 * plantillas por tipo de dato y número de canales, para que el compilador
 * genere bucles sin saltos por píxel.
 */
#pragma once

#include <array>
#include <string>

#include <opencv2/core.hpp>

#include "cvcore/operation.h"
#include "cvcore/params.h"

namespace cvcore {

/// Canales en el orden del usuario.
enum Channel { ChannelR = 0, ChannelG = 1, ChannelB = 2, ChannelA = 3 };

/// Bits de la máscara de canales: R = 1, G = 2, B = 4, A = 8.
constexpr int kChannelBitR = 1, kChannelBitG = 2, kChannelBitB = 4, kChannelBitA = 8, kChannelsAll = 15;

/**
 * @brief Clave reservada con la máscara de canales a la que se aplica una operación.
 *
 * Solo se usa con operaciones que declaran Operation::channelWise(). Si falta
 * o vale 15, la operación se aplica a todos los canales.
 */
inline constexpr const char* kChannelsKey = "channels";

/// Índice OpenCV (B, G, R, A) del canal del usuario.
int cvChannelIndex(Channel channel);

/**
 * @brief Valida los valores de un paso de una cadena.
 *
 * Igual que sanitize(), pero conserva la máscara de canales cuando la operación
 * la admite y no es "todos".
 */
ParamValues sanitizeStep(const Operation& op, const ParamValues& values);

/**
 * @brief Aplica una operación como lo hace una cadena: valida los valores, la
 *        aplica y, si hay máscara de canales, conserva los canales no elegidos.
 * @throws cvcore::Error si la operación falla o no devuelve imagen.
 */
cv::Mat applyStep(const Operation& op, const cv::Mat& input, const ParamValues& values);

/**
 * @brief Copia de `original` a `result` los canales que no están en `mask`.
 *
 * Solo actúa si las dos imágenes tienen el mismo tamaño, profundidad y número
 * de canales (3 o 4); si no, deja `result` como está.
 */
void restoreChannels(const cv::Mat& original, cv::Mat& result, int mask);

/**
 * @brief Extrae un canal como imagen de un solo canal de la misma profundidad.
 * @throws cvcore::Error ("needs_color" o "no_alpha") si la imagen no tiene ese canal.
 */
cv::Mat extractChannel(const cv::Mat& image, Channel channel);

/// Invierte (v → máximo − v) los canales de `mask`. En una imagen en grises basta con R, G o B.
cv::Mat invertChannels(const cv::Mat& image, int mask);

/**
 * @brief Ganancia y desplazamiento por canal: v' = ganancia · v + desplazamiento · máximo.
 *
 * Se calcula con una tabla por canal (256 o 65536 entradas), así que el coste por
 * píxel es una lectura de memoria. El canal alfa no cambia.
 * @param gain,offset Valores para R, G y B; el desplazamiento es una fracción del máximo (−1 a 1).
 * @throws cvcore::Error ("needs_color") si la imagen es en grises.
 */
cv::Mat channelLevels(const cv::Mat& image, const std::array<double, 3>& gain, const std::array<double, 3>& offset);

/// Origen de un canal de salida en channelReorder().
enum class ChannelSource { R = 0, G = 1, B = 2, Zero = 3, Max = 4 };

/**
 * @brief Reordena los canales: cada canal de salida R, G y B toma su valor de
 *        otro canal, de 0 o del máximo. El canal alfa no cambia.
 * @throws cvcore::Error ("needs_color") si la imagen es en grises.
 */
cv::Mat channelReorder(const cv::Mat& image, const std::array<ChannelSource, 3>& sources);

} // namespace cvcore
