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

    std::string& get_current_file_name() {
        return current_file_name;
    }

    std::vector<object>& get_document() {
        return document;
    }

    bool loop() {
        const auto info = interface::update(&document[0], document.size());

        if (!info.remove_indices.empty()) {
            std::vector<int> sorted = info.remove_indices;
            std::sort(sorted.begin(), sorted.end(), std::greater<int>{});
            for (int i : sorted) {
                document.erase(document.begin() + i);
            }
        }

        if (info.has_new_obj) document.push_back(info.new_obj);

        return info.running;
    }

    int run() {
        interface::init();
        while (loop()){}
        interface::quit();
        return 0;
    }
}