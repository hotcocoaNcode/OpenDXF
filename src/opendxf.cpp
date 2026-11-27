//
// Created by Ember Lee on 4/23/25.
//


#include <algorithm>
#include <iostream>
#include "opendxf.h"
#include "interface.h"

namespace opendxf {
    std::string current_file_name = "drawing.dxf";
    std::vector<object> document{};
    std::vector<std::vector<object>> undo_history{};
    int undo_idx = -1;

    void save_state() {
        // Discard any redo states past current index
        if (undo_idx < (int)undo_history.size() - 1) {
            undo_history.resize(static_cast<size_t>(undo_idx + 1));
        }
        undo_history.push_back(document);
        undo_idx = static_cast<int>(undo_history.size()) - 1;
        // Keep history manageable
        if ((int)undo_history.size() > 50) {
            undo_history.erase(undo_history.begin());
            undo_idx--;
        }
    }

    void undo() {
        if (undo_idx > 0) {
            undo_idx--;
            document = undo_history[static_cast<size_t>(undo_idx)];
        }
    }

    void redo() {
        if (undo_idx < (int)undo_history.size() - 1) {
            undo_idx++;
            document = undo_history[static_cast<size_t>(undo_idx)];
        }
    }

    void quantize_all() {
        float raw_step = 1.0f / (10.0f * interface::get_scale());
        float grid_step = powf(2.0f, floorf(log2f(raw_step)));
        for (auto& obj : document) {
            for (auto& v : obj.vertices) {
                v.x = grid_step * roundf(v.x / grid_step);
                v.y = grid_step * roundf(v.y / grid_step);
            }
        }
    }

    void purge_dead_geometry() {
        // First prune zero-length polylines
        for (auto& obj : document) {
            if (obj.type == POLYLINE && obj.vertices.size() >= 2) {
                auto it = obj.vertices.begin();
                auto next = std::next(it);
                while (next != obj.vertices.end()) {
                    if (it->sqdist(*next) < 1e-6f) {
                        next = obj.vertices.erase(next);
                    } else {
                        ++it;
                        ++next;
                    }
                }
            }
        }
        // Then remove dead objects
        document.erase(
            std::remove_if(document.begin(), document.end(),
                [](const object& obj) {
                    if (obj.type == LINE && obj.vertices.size() == 2) {
                        return obj.vertices[0].sqdist(obj.vertices[1]) < 1e-6f;
                    }
                    if (obj.type == POLYLINE) {
                        return obj.vertices.size() < 2;
                    }
                    return false;
                }),
            document.end());
    }

    std::string& get_current_file_name() {
        return current_file_name;
    }

    std::vector<object>& get_document() {
        return document;
    }

    bool loop() {
        const auto info = interface::update(&document[0], document.size());

        if (!info.remove_indices.empty()) {
            save_state();
            std::vector<int> sorted = info.remove_indices;
            std::sort(sorted.begin(), sorted.end(), std::greater<int>{});
            for (int i : sorted) {
                document.erase(document.begin() + i);
            }
        }

        if (info.has_new_obj) {
            save_state();
            document.push_back(info.new_obj);
            save_state();
        }

        return info.running;
    }

    int run() {
        interface::init();
        while (loop()){}
        interface::quit();
        return 0;
    }
}