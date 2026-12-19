#pragma once

#include <algorithm>
#include <deque>
#include <utility>
#include "chart_model.hpp"
#include "diag_model.hpp"
#include "math_model.hpp"
#include "text.hpp"

namespace md {

// One modal editing session. Only the active model is populated. Cursor and
// selection belong to the snapshot, but moving them is not an undo step.
struct VisualDraft {
    MathNode formula_edit = math_seq({});
    std::vector<int> formula_path;
    int formula_off = 0;
    DiagModel diag_edit;
    int diag_sel = -1;
    bool diag_sel_edge = false;
    int diag_off = 0;
    ChartModel chart_edit;
    int chart_sel = -1; // -1 selects the chart title
    bool chart_sel_value = false;
    int chart_off = 0;
    int field_anchor = -1;

    static bool same_tree(const MathNode& a, const MathNode& b) {
        return a.type == b.type && a.text == b.text &&
               std::equal(a.slots.begin(), a.slots.end(), b.slots.begin(), b.slots.end(), same_tree);
    }

    bool same_content(const VisualDraft& other) const {
        const auto& d = other.diag_edit;
        const auto& c = other.chart_edit;
        return chart_edit.kind == c.kind && chart_edit.title == c.title && chart_edit.labels == c.labels &&
               chart_edit.values == c.values && diag_edit.lr == d.lr && diag_edit.kind == d.kind &&
               std::equal(diag_edit.nodes.begin(), diag_edit.nodes.end(), d.nodes.begin(), d.nodes.end(),
                          [](const DiagNode& a, const DiagNode& b) {
                              return a.id == b.id && a.label == b.label && a.shape == b.shape;
                          }) &&
               std::equal(diag_edit.edges.begin(), diag_edit.edges.end(), d.edges.begin(), d.edges.end(),
                          [](const DiagEdge& a, const DiagEdge& b) {
                              return a.from == b.from && a.to == b.to && a.label == b.label &&
                                     a.dashed == b.dashed;
                          }) &&
               same_tree(formula_edit, other.formula_edit);
    }

    std::pair<int, int> field_range(int off) const {
        if (field_anchor < 0) return {off, off};
        return std::minmax(field_anchor, off);
    }

    bool erase_selection(std::string& text, int& off) {
        auto [a, b] = field_range(off);
        field_anchor = -1;
        if (a == b) return false;
        text.erase(a, b - a);
        off = a;
        return true;
    }
};

struct VisualHistory {
    std::deque<VisualDraft> undo, redo;

    void record(VisualDraft before, const VisualDraft& after) {
        if (before.same_content(after)) return;
        if (undo.size() >= 64) undo.pop_front();
        undo.push_back(std::move(before));
        redo.clear();
    }

    void step(VisualDraft& draft, bool forward) {
        auto& from = forward ? redo : undo;
        auto& to = forward ? undo : redo;
        if (from.empty()) return;
        to.push_back(std::move(draft));
        draft = std::move(from.back());
        from.pop_back();
    }
};

} // namespace md
