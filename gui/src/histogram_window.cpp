/**
 * @file histogram_window.cpp
 * @brief Implementación de la ventana del histograma.
 */
#include "histogram_window.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "help.h"

namespace cvgui {

namespace {

const int kBars = 256;
const double kMargin = 10.0; ///< Margen del gráfico (px).

/// Color de cada canal en orden OpenCV (B, G, R) y del gris.
struct Rgb { double r, g, b; };
const Rgb kColors[3] = {{0.20, 0.42, 0.90}, {0.18, 0.66, 0.30}, {0.88, 0.22, 0.22}};
const Rgb kGray = {0.30, 0.32, 0.30};

/// Índice OpenCV del canal que muestra la casilla c (R, G, B).
int cvIndex(int c) { return 2 - c; }

std::string number(double v, int decimals) {
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.*f", decimals, v);
    return buffer;
}

} // namespace

HistogramWindow::HistogramWindow(GtkWindow* parent, const I18n& i18n) : i18n_(i18n) {
    window_ = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    g_object_add_weak_pointer(G_OBJECT(window_), reinterpret_cast<gpointer*>(&window_)); // queda nulo si GTK la destruye
    gtk_window_set_title(GTK_WINDOW(window_), i18n.tr("hist.title", "Histogram").c_str());
    gtk_window_set_transient_for(GTK_WINDOW(window_), parent);
    gtk_window_set_destroy_with_parent(GTK_WINDOW(window_), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(window_), GDK_WINDOW_TYPE_HINT_UTILITY);
    gtk_window_set_default_size(GTK_WINDOW(window_), 600, 440);
    g_signal_connect(window_, "delete-event", G_CALLBACK(&HistogramWindow::onDelete), this);

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);
    gtk_container_add(GTK_CONTAINER(window_), box);

    // Opciones: canales visibles y escala.
    GtkWidget* bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    static const char* const kNames[] = {"R", "G", "B"};
    for (int c = 0; c < 3; ++c) {
        show_[c] = gtk_check_button_new_with_label(kNames[c]);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(show_[c]), TRUE);
        g_signal_connect(show_[c], "toggled", G_CALLBACK(&HistogramWindow::onOption), this);
        gtk_box_pack_start(GTK_BOX(bar), show_[c], FALSE, FALSE, 0);
    }
    scale_ = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(scale_), i18n.tr("hist.linear", "Linear scale").c_str());
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(scale_), i18n.tr("hist.log", "Logarithmic scale").c_str());
    gtk_combo_box_set_active(GTK_COMBO_BOX(scale_), 0);
    g_signal_connect(scale_, "changed", G_CALLBACK(&HistogramWindow::onOption), this);
    if (hasHelp("histogram")) {
        GtkWidget* help = gtk_button_new_with_label(i18n.tr("dialog.help", "Help").c_str());
        g_signal_connect_swapped(help, "clicked", G_CALLBACK(+[](gpointer w) { openHelp(GTK_WINDOW(w), "histogram"); }),
                                 window_);
        gtk_box_pack_end(GTK_BOX(bar), help, FALSE, FALSE, 0);
    }
    gtk_box_pack_end(GTK_BOX(bar), scale_, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), bar, FALSE, FALSE, 0);

    area_ = gtk_drawing_area_new();
    gtk_widget_set_size_request(area_, 520, 220);
    gtk_widget_set_vexpand(area_, TRUE);
    gtk_widget_add_events(area_, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(area_, "draw", G_CALLBACK(&HistogramWindow::onDraw), this);
    g_signal_connect(area_, "motion-notify-event", G_CALLBACK(&HistogramWindow::onMotion), this);
    g_signal_connect(area_, "leave-notify-event", G_CALLBACK(&HistogramWindow::onLeave), this);
    gtk_box_pack_start(GTK_BOX(box), area_, TRUE, TRUE, 0);

    info_ = gtk_label_new(" ");
    gtk_label_set_xalign(GTK_LABEL(info_), 0.0f);
    gtk_box_pack_start(GTK_BOX(box), info_, FALSE, FALSE, 0);

    stats_ = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(stats_), 18);
    gtk_grid_set_row_spacing(GTK_GRID(stats_), 2);
    gtk_box_pack_start(GTK_BOX(box), stats_, FALSE, FALSE, 0);
}

HistogramWindow::~HistogramWindow() {
    if (window_) {
        g_object_remove_weak_pointer(G_OBJECT(window_), reinterpret_cast<gpointer*>(&window_));
        gtk_widget_destroy(window_);
    }
}

void HistogramWindow::present() {
    gtk_widget_show_all(window_);
    gtk_window_present(GTK_WINDOW(window_));
    if (dirty_) recompute();
}

bool HistogramWindow::visible() const { return window_ && gtk_widget_get_visible(window_); }

void HistogramWindow::setImage(const cv::Mat& image) {
    const bool same = !image.empty() && !image_.empty() && image.ptr(0) == image_.ptr(0) &&
                      image.rows == image_.rows && image.cols == image_.cols &&
                      image.channels() == image_.channels() && image.depth() == image_.depth();
    if (same || (image.empty() && image_.empty())) return;
    image_ = image; // se guarda la referencia: mientras exista, nadie puede reutilizar esa memoria
    dirty_ = true;
    if (visible()) recompute();
}

/// Calcula el histograma exacto y lo agrupa en 256 barras para dibujarlo.
void HistogramWindow::recompute() {
    dirty_ = false;
    histogram_ = cvcore::computeHistogram(image_);
    maxBar_ = 0.0;
    hoverBar_ = -1;
    const int group = histogram_.levels > 0 ? histogram_.levels / kBars : 1;
    for (int c = 0; c < histogram_.channels && c < 4; ++c) {
        const std::uint32_t* counts = histogram_.counts[c].data();
        for (int b = 0; b < kBars; ++b) {
            double sum = 0.0;
            for (int k = 0; k < group; ++k) sum += counts[b * group + k];
            bars_[c][b] = sum;
            if (c < 3) maxBar_ = std::max(maxBar_, sum); // el alfa no se dibuja
        }
    }
    const bool color = histogram_.channels >= 3;
    for (int c = 0; c < 3; ++c) gtk_widget_set_visible(show_[c], color);
    updateStats();
    gtk_label_set_text(GTK_LABEL(info_), " ");
    gtk_widget_queue_draw(area_);
}

void HistogramWindow::updateStats() {
    GList* children = gtk_container_get_children(GTK_CONTAINER(stats_));
    for (GList* l = children; l; l = l->next) gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(children);
    if (histogram_.levels == 0) return;

    static const char* const kHeads[] = {"hist.channel", "hist.min", "hist.max", "hist.mean", "hist.stddev", "hist.median"};
    static const char* const kDefaults[] = {"Channel", "Min", "Max", "Mean", "Std. dev.", "Median"};
    for (int i = 0; i < 6; ++i) {
        GtkWidget* head = gtk_label_new(nullptr);
        const std::string text = "<b>" + i18n_.tr(kHeads[i], kDefaults[i]) + "</b>";
        gtk_label_set_markup(GTK_LABEL(head), text.c_str());
        gtk_label_set_xalign(GTK_LABEL(head), i == 0 ? 0.0f : 1.0f);
        gtk_grid_attach(GTK_GRID(stats_), head, i, 0, 1, 1);
    }
    const bool color = histogram_.channels >= 3;
    const int rows = color ? histogram_.channels : 1;
    static const char* const kColorNames[] = {"B", "G", "R", "A"};
    for (int r = 0; r < rows; ++r) {
        const int index = color ? (r < 3 ? cvIndex(r) : 3) : 0; // R, G, B, A
        const cvcore::ChannelStats s = cvcore::channelStats(histogram_, index);
        const std::string name = color ? kColorNames[index] : i18n_.tr("info.level", "level");
        const std::string cells[6] = {name, number(s.min, 0), number(s.max, 0), number(s.mean, 2),
                                      number(s.stddev, 2), number(s.median, 0)};
        for (int i = 0; i < 6; ++i) {
            GtkWidget* cell = gtk_label_new(cells[i].c_str());
            gtk_label_set_xalign(GTK_LABEL(cell), i == 0 ? 0.0f : 1.0f);
            gtk_label_set_selectable(GTK_LABEL(cell), i > 0);
            gtk_grid_attach(GTK_GRID(stats_), cell, i, r + 1, 1, 1);
        }
    }
    gtk_widget_show_all(stats_);
}

void HistogramWindow::draw(cairo_t* cr, int width, int height) {
    const double x0 = kMargin, y0 = kMargin;
    const double w = width - 2 * kMargin, h = height - 2 * kMargin - 16; // abajo, las etiquetas del eje
    cairo_set_source_rgb(cr, 0.98, 0.98, 0.97);
    cairo_rectangle(cr, x0, y0, w, h);
    cairo_fill(cr);
    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.10); // cuartos del rango
    for (int q = 1; q < 4; ++q) {
        cairo_move_to(cr, std::floor(x0 + w * q / 4.0) + 0.5, y0);
        cairo_line_to(cr, std::floor(x0 + w * q / 4.0) + 0.5, y0 + h);
    }
    cairo_stroke(cr);

    if (histogram_.levels > 0 && maxBar_ > 0.0) {
        const bool log = gtk_combo_box_get_active(GTK_COMBO_BOX(scale_)) == 1;
        const double top = log ? std::log1p(maxBar_) : maxBar_;
        const bool color = histogram_.channels >= 3;
        const double bw = w / kBars;
        for (int c = 0; c < (color ? 3 : 1); ++c) {
            if (color && !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(show_[c]))) continue;
            const int index = color ? cvIndex(c) : 0;
            const Rgb col = color ? kColors[index] : kGray;
            cairo_new_path(cr);
            cairo_move_to(cr, x0, y0 + h);
            for (int b = 0; b < kBars; ++b) {
                const double v = log ? std::log1p(bars_[index][b]) : bars_[index][b];
                const double y = y0 + h - h * v / top;
                cairo_line_to(cr, x0 + b * bw, y);
                cairo_line_to(cr, x0 + (b + 1) * bw, y);
            }
            cairo_line_to(cr, x0 + w, y0 + h);
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, col.r, col.g, col.b, color ? 0.30 : 0.45);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, col.r, col.g, col.b, 0.95);
            cairo_set_line_width(cr, 1.2);
            cairo_stroke(cr);
        }
        if (hoverBar_ >= 0) {
            cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.35);
            cairo_set_line_width(cr, 1.0);
            const double xh = std::floor(x0 + (hoverBar_ + 0.5) * bw) + 0.5;
            cairo_move_to(cr, xh, y0);
            cairo_line_to(cr, xh, y0 + h);
            cairo_stroke(cr);
        }
    }
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.35);
    cairo_rectangle(cr, x0 + 0.5, y0 + 0.5, w - 1, h - 1);
    cairo_stroke(cr);

    // Eje horizontal: 0, cuartos y máximo.
    const int levels = histogram_.levels > 0 ? histogram_.levels : 256;
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 10.0);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.7);
    for (int q = 0; q <= 4; ++q) {
        const std::string text = std::to_string(q == 4 ? levels - 1 : levels * q / 4);
        cairo_text_extents_t te;
        cairo_text_extents(cr, text.c_str(), &te);
        double x = x0 + w * q / 4.0 - te.x_advance / 2.0;
        x = std::clamp(x, x0, x0 + w - te.x_advance);
        cairo_move_to(cr, x, y0 + h + 13);
        cairo_show_text(cr, text.c_str());
    }
}

/// Texto con el intervalo de niveles de la barra y el recuento de cada canal visible.
void HistogramWindow::hover(double x) {
    const int width = gtk_widget_get_allocated_width(area_);
    const double w = width - 2 * kMargin;
    if (histogram_.levels == 0 || w <= 0) return;
    const int bar = static_cast<int>((x - kMargin) / w * kBars);
    if (bar < 0 || bar >= kBars) {
        onLeave(area_, nullptr, this);
        return;
    }
    hoverBar_ = bar;
    const int group = histogram_.levels / kBars;
    std::string text = i18n_.tr("hist.level", "Level") + " " + std::to_string(bar * group);
    if (group > 1) text += "\xE2\x80\x93" + std::to_string(bar * group + group - 1);
    const double total = static_cast<double>(histogram_.pixels);
    auto part = [&](const std::string& name, int index) {
        const double n = bars_[index][bar];
        text += "    " + name + ": " + number(n, 0) + " (" + number(100.0 * n / total, 2) + " %)";
    };
    if (histogram_.channels >= 3) {
        static const char* const kNames[] = {"R", "G", "B"};
        for (int c = 0; c < 3; ++c) {
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(show_[c]))) part(kNames[c], cvIndex(c));
        }
    } else {
        part(i18n_.tr("hist.pixels", "pixels"), 0);
    }
    gtk_label_set_text(GTK_LABEL(info_), text.c_str());
    gtk_widget_queue_draw(area_);
}

gboolean HistogramWindow::onDraw(GtkWidget* widget, cairo_t* cr, gpointer self) {
    static_cast<HistogramWindow*>(self)->draw(cr, gtk_widget_get_allocated_width(widget),
                                              gtk_widget_get_allocated_height(widget));
    return TRUE;
}

gboolean HistogramWindow::onMotion(GtkWidget*, GdkEvent* event, gpointer self) {
    gdouble x = 0.0, y = 0.0;
    if (gdk_event_get_coords(event, &x, &y)) static_cast<HistogramWindow*>(self)->hover(x);
    return FALSE;
}

gboolean HistogramWindow::onLeave(GtkWidget*, GdkEvent*, gpointer self) {
    auto* w = static_cast<HistogramWindow*>(self);
    w->hoverBar_ = -1;
    gtk_label_set_text(GTK_LABEL(w->info_), " ");
    gtk_widget_queue_draw(w->area_);
    return FALSE;
}

gboolean HistogramWindow::onDelete(GtkWidget* widget, GdkEvent*, gpointer) {
    gtk_widget_hide(widget); // se oculta; vuelve a aparecer con Ver › Histograma
    return TRUE;
}

void HistogramWindow::onOption(GtkWidget*, gpointer self) {
    gtk_widget_queue_draw(static_cast<HistogramWindow*>(self)->area_);
}

} // namespace cvgui
