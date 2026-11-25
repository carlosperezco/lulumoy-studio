/**
 * @file param_editor.cpp
 * @brief Implementación de la tabla de controles de parámetros.
 */
#include "param_editor.h"

#include <algorithm>
#include <cmath>

namespace cvgui {

using cvcore::ParamSpec;
using cvcore::ParamType;

// ---------------------------------------------------------------------------
// Editor de matrices
// ---------------------------------------------------------------------------

/**
 * @brief Tabla de números de tamaño variable para un parámetro de tipo matriz.
 *
 * Arriba, el tamaño (filas × columnas) y la lista de matrices predefinidas;
 * debajo, una celda por elemento y la suma de todos ellos. Al cambiar el
 * tamaño, la matriz conserva su centro (útil para núcleos de convolución).
 */
struct ParamEditor::MatrixEditor {
    ParamEditor* owner = nullptr;
    ParamSpec spec;
    GtkWidget* box = nullptr;
    GtkWidget* rowsSpin = nullptr;
    GtkWidget* colsSpin = nullptr;
    GtkWidget* preset = nullptr;
    GtkWidget* scroller = nullptr;
    GtkWidget* holder = nullptr; ///< Caja fija dentro de la zona desplazable; la tabla se rehace dentro.
    GtkWidget* grid = nullptr;
    GtkWidget* sum = nullptr;
    std::string sumText;
    int rows = 1, cols = 1;
    std::vector<double> values;       ///< rows × cols, por filas.
    std::vector<GtkWidget*> cells;
    bool updating = false;            ///< Cambios hechos por el programa: no se notifican.

    MatrixEditor(ParamEditor* editor, const I18n& i18n, const std::string& key, const ParamSpec& s,
                 const cvcore::ParamValues& initial)
        : owner(editor), spec(s) {
        values = cvcore::getMatrix(initial, spec.key, rows, cols);
        sumText = i18n.tr("matrix.sum", "Sum");

        box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        // Primera fila: matriz predefinida; segunda: tamaño (filas × columnas).
        GtkWidget* top = gtk_grid_new();
        gtk_grid_set_column_spacing(GTK_GRID(top), 6);
        gtk_grid_set_row_spacing(GTK_GRID(top), 6);
        int row = 0;
        if (!spec.presets.empty()) {
            preset = gtk_combo_box_text_new();
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(preset), i18n.tr("matrix.custom", "Custom").c_str());
            for (const cvcore::MatrixPreset& p : spec.presets) {
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(preset), i18n.tr(key + "." + p.id, p.label).c_str());
            }
            gtk_combo_box_set_active(GTK_COMBO_BOX(preset), 0);
            GtkWidget* label = gtk_label_new(i18n.tr("matrix.preset", "Preset").c_str());
            gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
            gtk_grid_attach(GTK_GRID(top), label, 0, row, 1, 1);
            gtk_grid_attach(GTK_GRID(top), preset, 1, row, 3, 1);
            g_signal_connect(preset, "changed", G_CALLBACK(&MatrixEditor::onPreset), this);
            ++row;
        }
        rowsSpin = gtk_spin_button_new_with_range(1, spec.max, 1);
        colsSpin = gtk_spin_button_new_with_range(1, spec.max, 1);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(rowsSpin), rows);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(colsSpin), cols);
        gtk_entry_set_width_chars(GTK_ENTRY(rowsSpin), 2);
        gtk_entry_set_width_chars(GTK_ENTRY(colsSpin), 2);
        GtkWidget* sizeLabel = gtk_label_new(i18n.tr("matrix.size", "Size").c_str());
        gtk_label_set_xalign(GTK_LABEL(sizeLabel), 0.0f);
        gtk_grid_attach(GTK_GRID(top), sizeLabel, 0, row, 1, 1);
        gtk_grid_attach(GTK_GRID(top), rowsSpin, 1, row, 1, 1);
        gtk_grid_attach(GTK_GRID(top), gtk_label_new("\xC3\x97"), 2, row, 1, 1);
        gtk_grid_attach(GTK_GRID(top), colsSpin, 3, row, 1, 1);
        g_signal_connect(rowsSpin, "value-changed", G_CALLBACK(&MatrixEditor::onSize), this);
        g_signal_connect(colsSpin, "value-changed", G_CALLBACK(&MatrixEditor::onSize), this);

        scroller = gtk_scrolled_window_new(nullptr, nullptr);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroller), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
        holder = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_container_add(GTK_CONTAINER(scroller), holder); // GTK le pone un visor una sola vez
        sum = gtk_label_new("");
        gtk_label_set_xalign(GTK_LABEL(sum), 0.0f);
        gtk_box_pack_start(GTK_BOX(box), top, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(box), scroller, TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(box), sum, FALSE, FALSE, 0);
        rebuild();
    }

    /// Vuelve a crear las celdas para el tamaño actual.
    void rebuild() {
        updating = true;
        if (grid) gtk_widget_destroy(grid);
        cells.clear();
        grid = gtk_grid_new();
        gtk_grid_set_row_spacing(GTK_GRID(grid), 3);
        gtk_grid_set_column_spacing(GTK_GRID(grid), 3);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                GtkWidget* cell = gtk_entry_new();
                gtk_entry_set_width_chars(GTK_ENTRY(cell), 6);
                gtk_entry_set_alignment(GTK_ENTRY(cell), 1.0f);
                gtk_entry_set_text(GTK_ENTRY(cell), cvcore::formatNumber(values[static_cast<std::size_t>(r) * cols + c]).c_str());
                gtk_entry_set_activates_default(GTK_ENTRY(cell), TRUE);
                g_signal_connect(cell, "changed", G_CALLBACK(&MatrixEditor::onCell), this);
                gtk_grid_attach(GTK_GRID(grid), cell, c, r, 1, 1);
                cells.push_back(cell);
            }
        }
        gtk_box_pack_start(GTK_BOX(holder), grid, FALSE, FALSE, 0);
        // Ocupa lo que necesitan las celdas, hasta un máximo; más allá aparecen las barras.
        gtk_widget_set_size_request(scroller, std::min(cols * 64 + 6, 470), std::min(rows * 36 + 6, 300));
        gtk_widget_show_all(scroller);
        updating = false;
        updateSum();
    }

    void updateSum() {
        double s = 0.0;
        for (double v : values) s += v;
        gtk_label_set_text(GTK_LABEL(sum), (sumText + ": " + cvcore::formatNumber(s)).c_str());
    }

    /// Lee una celda; acepta coma o punto decimal. Las celdas vacías valen 0.
    static bool parse(const char* text, double& value) {
        std::string s = text ? text : "";
        std::replace(s.begin(), s.end(), ',', '.');
        s.erase(0, s.find_first_not_of(" \t"));
        s.erase(s.find_last_not_of(" \t") + 1);
        if (s.empty()) {
            value = 0.0;
            return true;
        }
        return cvcore::parseNumber(s, value) && std::isfinite(value);
    }

    static void onCell(GtkWidget* cell, gpointer self) {
        auto* m = static_cast<MatrixEditor*>(self);
        if (m->updating) return;
        auto it = std::find(m->cells.begin(), m->cells.end(), cell);
        if (it == m->cells.end()) return;
        double v = 0.0;
        GtkStyleContext* style = gtk_widget_get_style_context(cell);
        if (parse(gtk_entry_get_text(GTK_ENTRY(cell)), v)) {
            gtk_style_context_remove_class(style, "error");
            m->values[static_cast<std::size_t>(it - m->cells.begin())] = v;
        } else {
            gtk_style_context_add_class(style, "error"); // se queda con el último valor válido
        }
        m->updateSum();
        if (m->preset && gtk_combo_box_get_active(GTK_COMBO_BOX(m->preset)) != 0) {
            m->updating = true;
            gtk_combo_box_set_active(GTK_COMBO_BOX(m->preset), 0); // ya no es la predefinida
            m->updating = false;
        }
        m->owner->notify();
    }

    /// Cambia el tamaño conservando el centro de la matriz.
    static void onSize(GtkWidget*, gpointer self) {
        auto* m = static_cast<MatrixEditor*>(self);
        if (m->updating) return;
        const int nr = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(m->rowsSpin));
        const int nc = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(m->colsSpin));
        std::vector<double> resized(static_cast<std::size_t>(nr) * nc, 0.0);
        const int dr = nr / 2 - m->rows / 2, dc = nc / 2 - m->cols / 2;
        for (int r = 0; r < m->rows; ++r) {
            for (int c = 0; c < m->cols; ++c) {
                const int tr = r + dr, tc = c + dc;
                if (tr >= 0 && tr < nr && tc >= 0 && tc < nc) {
                    resized[static_cast<std::size_t>(tr) * nc + tc] = m->values[static_cast<std::size_t>(r) * m->cols + c];
                }
            }
        }
        m->rows = nr;
        m->cols = nc;
        m->values.swap(resized);
        if (m->preset) {
            m->updating = true;
            gtk_combo_box_set_active(GTK_COMBO_BOX(m->preset), 0);
            m->updating = false;
        }
        m->rebuild();
        m->owner->notify();
    }

    static void onPreset(GtkWidget* combo, gpointer self) {
        auto* m = static_cast<MatrixEditor*>(self);
        const int index = gtk_combo_box_get_active(GTK_COMBO_BOX(combo)) - 1;
        if (m->updating || index < 0 || index >= static_cast<int>(m->spec.presets.size())) return;
        const cvcore::MatrixPreset& p = m->spec.presets[static_cast<std::size_t>(index)];
        m->updating = true;
        m->rows = std::clamp(p.rows, 1, static_cast<int>(m->spec.max));
        m->cols = std::clamp(p.cols, 1, static_cast<int>(m->spec.max));
        m->values.assign(static_cast<std::size_t>(m->rows) * m->cols, 0.0);
        for (std::size_t i = 0; i < m->values.size() && i < p.values.size(); ++i) m->values[i] = p.values[i];
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(m->rowsSpin), m->rows);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(m->colsSpin), m->cols);
        m->updating = false;
        m->rebuild();
        m->owner->notify();
    }

    void write(cvcore::ParamValues& out) const {
        out[spec.key + ".rows"] = rows;
        out[spec.key + ".cols"] = cols;
        for (std::size_t i = 0; i < values.size(); ++i) out[spec.key + "." + std::to_string(i)] = values[i];
    }
};

// ---------------------------------------------------------------------------
// Tabla de parámetros
// ---------------------------------------------------------------------------

ParamEditor::ParamEditor(const I18n& i18n, std::string prefix, std::vector<ParamSpec> specs,
                         const cvcore::ParamValues& initial)
    : specs_(std::move(specs)), initial_(cvcore::sanitize(specs_, initial)) {
    grid_ = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid_), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid_), 12);
    gtk_container_set_border_width(GTK_CONTAINER(grid_), 12);

    int row = 0;
    for (const ParamSpec& spec : specs_) {
        matrices_.push_back(nullptr);
        if (spec.type == ParamType::Point) { // se elige con el ratón, no aquí
            editors_.push_back(nullptr);
            continue;
        }
        const std::string key = prefix + "." + spec.key;
        const double value = cvcore::getReal(initial_, spec.key);

        GtkWidget* label = gtk_label_new(i18n.tr(key, spec.label).c_str());
        gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
        gtk_grid_attach(GTK_GRID(grid_), label, 0, row, 1, 1);

        GtkWidget* editor = nullptr;
        switch (spec.type) {
            case ParamType::Int:
            case ParamType::Double:
                editor = gtk_spin_button_new_with_range(spec.min, spec.max, spec.step > 0.0 ? spec.step : 1.0);
                gtk_spin_button_set_digits(GTK_SPIN_BUTTON(editor), spec.type == ParamType::Int ? 0 : 2);
                gtk_spin_button_set_value(GTK_SPIN_BUTTON(editor), value);
                gtk_entry_set_activates_default(GTK_ENTRY(editor), TRUE);
                g_signal_connect(editor, "value-changed", G_CALLBACK(&ParamEditor::changed), this);
                break;
            case ParamType::Bool:
                editor = gtk_check_button_new();
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(editor), value != 0.0);
                g_signal_connect(editor, "toggled", G_CALLBACK(&ParamEditor::changed), this);
                break;
            case ParamType::Choice:
                editor = gtk_combo_box_text_new();
                for (const std::string& choice : spec.choices) {
                    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(editor),
                                                   i18n.tr(key + "." + choice, choice).c_str());
                }
                gtk_combo_box_set_active(GTK_COMBO_BOX(editor), static_cast<int>(value));
                g_signal_connect(editor, "changed", G_CALLBACK(&ParamEditor::changed), this);
                break;
            case ParamType::Matrix:
                matrices_.back() = std::make_unique<MatrixEditor>(this, i18n, key, spec, initial_);
                editor = matrices_.back()->box;
                gtk_widget_set_valign(label, GTK_ALIGN_START);
                break;
            case ParamType::Point:
                break;
        }
        gtk_widget_set_hexpand(editor, TRUE);
        gtk_grid_attach(GTK_GRID(grid_), editor, 1, row, 1, 1);
        editors_.push_back(editor);
        ++row;
    }
}

ParamEditor::~ParamEditor() = default;

bool ParamEditor::hasControls() const {
    for (GtkWidget* editor : editors_) {
        if (editor) return true;
    }
    return false;
}

void ParamEditor::commit() {
    for (std::size_t i = 0; i < specs_.size(); ++i) {
        const ParamType type = specs_[i].type;
        if (editors_[i] && (type == ParamType::Int || type == ParamType::Double)) {
            gtk_spin_button_update(GTK_SPIN_BUTTON(editors_[i]));
        }
    }
}

cvcore::ParamValues ParamEditor::values() const {
    cvcore::ParamValues chosen = initial_; // conserva los puntos elegidos con el ratón
    for (std::size_t i = 0; i < specs_.size(); ++i) {
        GtkWidget* editor = editors_[i];
        if (!editor) continue;
        switch (specs_[i].type) {
            case ParamType::Int:
            case ParamType::Double:
                chosen[specs_[i].key] = gtk_spin_button_get_value(GTK_SPIN_BUTTON(editor));
                break;
            case ParamType::Bool:
                chosen[specs_[i].key] = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(editor)) ? 1.0 : 0.0;
                break;
            case ParamType::Choice:
                chosen[specs_[i].key] = gtk_combo_box_get_active(GTK_COMBO_BOX(editor));
                break;
            case ParamType::Matrix:
                matrices_[i]->write(chosen);
                break;
            case ParamType::Point:
                break;
        }
    }
    return cvcore::sanitize(specs_, chosen);
}

void ParamEditor::changed(GtkWidget*, gpointer self) {
    static_cast<ParamEditor*>(self)->notify();
}

} // namespace cvgui
