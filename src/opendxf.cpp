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