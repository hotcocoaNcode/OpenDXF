//
// Created by Ember Lee on 4/23/25.
//

#ifndef RENDER_H
#define RENDER_H

#include <vector>

#ifdef __APPLE__
#define CTRL_KEY "Cmd"
#else
#define CTRL_KEY "Ctrl"
#endif

#define _OPENDXF_WINDOW_BASE_WIDTH 800
#define _OPENDXF_WINDOW_BASE_HEIGHT 600
#include "opendxf.h"

namespace opendxf::interface {
    struct update_information {
        bool running = true;
        std::vector<int> remove_indices;
        bool has_new_obj = false;
        object new_obj{};
        bool rect_select_active = false;
        vec2 rect_select_start{};
        vec2 rect_select_end{};
    };

    void init();
    update_information update(void* _objects, unsigned int count);
    void quit();
    float get_scale();
}

#endif //RENDER_H
