//
// Created by Ember Lee on 4/23/25.
//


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

        if (info.remove != -1) document.erase(document.begin() + info.remove);

        if (info.has_new_obj) document.push_back(info.new_obj);

        return info.running;
    }

    int run() {
        interface::init();
        document.push_back({POINT, {{0., 0.}}});
        document.push_back({LINE, {{-1., -1.}, {-1.,  1.}}});
        document.push_back({LINE, {{-1.,  1.}, { 1.,  1.}}});
        document.push_back({LINE, {{ 1.,  1.}, { 1., -1.}}});
        document.push_back({LINE, {{ 1., -1.}, {-1., -1.}}});
        document.push_back({POLYLINE, {{-2., -2.}, { 2., -2.}, { 2.,  2.}, {-2.,  2.}, {-2., -2.}}});
        while (loop()){}
        interface::quit();
        return 0;
    }
}