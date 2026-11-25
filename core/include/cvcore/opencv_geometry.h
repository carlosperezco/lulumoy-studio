/**
 * @file opencv_geometry.h
 * @brief Incluye las funciones de geometría 2D de OpenCV en las versiones 4 y 5.
 *
 * En OpenCV 4 están en imgproc. OpenCV 5 movió al módulo "geometry" los
 * contornos (contourArea, approxPolyDP...) y el cálculo de transformaciones
 * (getAffineTransform, getPerspectiveTransform, getRotationMatrix2D...).
 * Los archivos que usan esas funciones incluyen esta cabecera en lugar de
 * opencv2/imgproc.hpp, y CMake enlaza el módulo geometry cuando hace falta.
 */
#pragma once

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#if CV_VERSION_MAJOR >= 5
#  if __has_include(<opencv2/geometry.hpp>)
#    include <opencv2/geometry.hpp>
#  else
#    include <opencv2/geometry/2d.hpp>
#  endif
#endif
