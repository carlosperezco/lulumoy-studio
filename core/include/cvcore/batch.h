/**
 * @file batch.h
 * @brief Aplicar una cadena de comandos a todas las imágenes de una carpeta.
 *
 * Los resultados se guardan en una subcarpeta nueva, `lulumoy_AAAA-MM-DD`
 * (fecha del día). Si ya existe, se usa `lulumoy_AAAA-MM-DD_2`, `_3`... Nunca
 * se escribe en una carpeta existente ni se sobrescribe ningún archivo.
 */
#pragma once

#include <cstddef>
#include <ctime>
#include <functional>
#include <string>
#include <vector>

#include "cvcore/pipeline.h"

namespace cvcore {

/// Una imagen que no se pudo procesar.
struct BatchFailure {
    std::string file;   ///< Nombre del archivo (sin carpeta).
    std::string code;   ///< Código de cvcore::Error ("" si fue otro error).
    std::string message;///< Mensaje en inglés.
};

/// Resultado de aplicar una cadena a una carpeta.
struct BatchResult {
    std::string outputDir;              ///< Subcarpeta creada (UTF-8).
    std::size_t total = 0;              ///< Imágenes encontradas.
    std::size_t done = 0;               ///< Imágenes guardadas.
    std::vector<BatchFailure> failures; ///< Imágenes con error.
    bool cancelled = false;             ///< Se detuvo antes de terminar.
};

/**
 * @brief Progreso: (procesadas, total, archivo actual). Devolver false cancela.
 *
 * Se llama desde el hilo que ejecuta applyChainToFolder().
 */
using BatchProgress = std::function<bool(std::size_t done, std::size_t total, const std::string& file)>;

/// ¿La extensión (con o sin punto, cualquier mayúscula) es de una imagen que se puede abrir?
bool isImageExtension(const std::string& extension);

/// Imágenes de la carpeta (sin entrar en subcarpetas), ordenadas por nombre. Rutas UTF-8.
std::vector<std::string> listImages(const std::string& folder);

/**
 * @brief Crea la subcarpeta de resultados para la fecha dada.
 *
 * `lulumoy_AAAA-MM-DD` y, si existe, `lulumoy_AAAA-MM-DD_2`, `_3`...
 * @return Ruta UTF-8 de la carpeta creada.
 * @throws cvcore::Error ("write_failed") si no se puede crear.
 */
std::string createBatchFolder(const std::string& folder, const std::tm& date);

/// Fecha local de hoy.
std::tm today();

/**
 * @brief Aplica la cadena a cada imagen de la carpeta.
 *
 * Cada resultado se guarda con el mismo nombre en la subcarpeta nueva. Si la
 * imagen resultante es de 16 bits y el formato original no los admite (JPEG,
 * BMP, WebP), se guarda como PNG. Un error en una imagen no detiene las demás.
 * @throws cvcore::Error si la carpeta no tiene imágenes ("no_images") o si no
 *         se puede crear la subcarpeta. Entonces no se crea nada.
 */
BatchResult applyChainToFolder(const Pipeline& chain, const std::string& folder, const BatchProgress& progress = {});

} // namespace cvcore
