/**
 * @file histogram_window.h
 * @brief Ventana no modal con el histograma de la imagen actual.
 */
#pragma once

#include <gtk/gtk.h>

#include <opencv2/core.hpp>

#include "cvcore/histogram.h"
#include "cvgui/i18n.h"

namespace cvgui {

/**
 * @brief Histograma por canal con escala lineal o logarítmica y estadísticas.
 *
 * Muestra los canales R, G y B superpuestos (o el nivel de gris), cada uno
 * con su casilla para ocultarlo. Al pasar el ratón indica el nivel y el número
 * de píxeles. Debajo, mínimo, máximo, media, desviación típica y mediana
 * de cada canal. El histograma es exacto (65536 niveles en 16 bits); para
 * dibujarlo se agrupa en 256 barras.
 *
 * Cerrar la ventana solo la oculta. El objeto debe vivir mientras la ventana
 * principal; no se puede copiar.
 */
class HistogramWindow {
public:
    HistogramWindow(GtkWindow* parent, const I18n& i18n);
    ~HistogramWindow();
    HistogramWindow(const HistogramWindow&) = delete;
    HistogramWindow& operator=(const HistogramWindow&) = delete;

    /// Muestra la ventana (y la trae al frente).
    void present();
    /// @return true si la ventana está visible.
    bool visible() const;
    /**
     * @brief Cambia la imagen. Solo recalcula si la ventana está visible y la imagen es otra.
     *
     * Se puede llamar en cada refresco de la ventana principal: si la imagen no
     * cambió (mismo bloque de memoria y tamaño), no hace nada.
     */
    void setImage(const cv::Mat& image);

private:
    void recompute();
    void updateStats();
    void draw(cairo_t* cr, int width, int height);
    void hover(double x);

    static gboolean onDraw(GtkWidget* widget, cairo_t* cr, gpointer self);
    static gboolean onMotion(GtkWidget* widget, GdkEvent* event, gpointer self);
    static gboolean onLeave(GtkWidget* widget, GdkEvent* event, gpointer self);
    static gboolean onDelete(GtkWidget* widget, GdkEvent* event, gpointer self);
    static void onOption(GtkWidget* widget, gpointer self);

    const I18n& i18n_;
    GtkWidget* window_ = nullptr;
    GtkWidget* area_ = nullptr;
    GtkWidget* scale_ = nullptr;     ///< Lineal / logarítmica.
    GtkWidget* show_[3] = {nullptr, nullptr, nullptr}; ///< Casillas R, G, B.
    GtkWidget* info_ = nullptr;      ///< Nivel y recuentos bajo el ratón.
    GtkWidget* stats_ = nullptr;     ///< Tabla de estadísticas.

    cv::Mat image_;                  ///< Imagen del histograma (comparte memoria con la de la ventana principal).
    bool dirty_ = true;              ///< Hay que recalcular al mostrar.
    cvcore::Histogram histogram_;
    double bars_[4][256] = {};       ///< Recuentos agrupados en 256 barras, por canal (orden OpenCV).
    double maxBar_ = 0.0;
    int hoverBar_ = -1;
};

} // namespace cvgui
