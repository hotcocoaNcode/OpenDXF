//
// Created by Ember Lee on 4/23/25.
//

#include "interface.h"
#include "opendxf.h"
#include "rw.h"

#include <iostream>
#include <ostream>
#include <cmath>
#define GLFW_INCLUDE_GLCOREARB
#include <complex>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <GLFW/glfw3.h>

#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

namespace opendxf::interface {
    auto shader_vertex2d = "\
    #version 330 core\
    layout (location = 0) in vec2 pos;\
    uniform vec2 object_transform[2];\
    uniform vec4 world_transform;\
    \
    void main()\
    {\
        vec2 transformed = (object_transform[gl_VertexID] - world_transform.zw)*world_transform.xy;\
        gl_Position = vec4(transformed.x, transformed.y, 0.0, 1.0);\
    }";

    auto shader_fragment2d = "\
    #version 330 core\
    out vec4 FragColor;\
    uniform vec3 object_color;\
    \
    void main()\
    {\
        FragColor = vec4(object_color, 1.0f);\
    }";

    auto bg_vertex2d = "\
    #version 330 core\
    layout (location = 0) in vec2 pos;\
    out vec2 uv;\
    uniform vec4 world_transform;\
    \
    void main()\
    {\
        uv = (pos);\
        gl_Position = vec4(pos.xy, 0.0, 1.0);\
    }";

    auto bg_fragment2d = "\
    #version 330 core\
    \
    in vec2 uv;\
    out vec4 out_color;\
    uniform vec4 world_transform;\
    uniform vec2 grid_space;\
    \
    const float width = 0.15f;\
    \
    void main(){\
        vec2 uv_in = mod((uv/world_transform.xy+world_transform.zw), grid_space);\
        vec2 lines = smoothstep(vec2(1.0 - width), vec2(1.0), uv_in / grid_space);\
        out_color = vec4(vec3(min(round(dot(lines.xy, vec2(1.0))), 1.0))*vec3(0.1), 1.0);\
    }";

    float quad_vertices[] = {
        -1., -1.,
        -1., 1.,
        1., -1.,
        -1., 1.,
        1., 1.,
        1., -1.
    };

    float line_vertices[] = {
        -1., -1.,
        1., 1.,
    };

    // Graphics things
    unsigned int global_vertex_shader_id;
    unsigned int
    vaos[OBJECT_TYPE_MAX_VALUE],
    vbos[OBJECT_TYPE_MAX_VALUE],
    programs[OBJECT_TYPE_MAX_VALUE],
    global_ubo_locs[OBJECT_TYPE_MAX_VALUE],
    object_ubo_locs[OBJECT_TYPE_MAX_VALUE],
    object_col_locs[OBJECT_TYPE_MAX_VALUE],
    draw_modes[OBJECT_TYPE_MAX_VALUE];

    unsigned int bg_vao, bg_vbo, bg_program, bg_global_ubo_loc, bg_grid_space_loc;

    // Backend things
    unsigned int fbuf_width, fbuf_height;
    ImGuiIO* imgui_io;
    GLFWwindow* window = nullptr;

    // Input things
    vec2 view{};
    int view_width, view_height;
    double mouse_last_x = 0.0, mouse_last_y = 0.0;
    float sensitivity = 0.0025f;
    float scale = 0.25f;
    float get_scale() { return scale; }
    bool plus_held = false, minus_held = false, backspace_held = false;
    std::vector<bool> selections;
    int vertex_drag_obj = -1, vertex_drag_vert = -1;
    bool vertex_drag_active = false;
    int vertex_drag_pending_obj = -1, vertex_drag_pending_vert = -1;
    vec2 vertex_drag_pending_pos;
    inline float screen_to_world(float screen_pixels) { return screen_pixels / (scale * 600.0f); }

    void fbuf_callback(GLFWwindow* window, int width, int height)
    {
        glViewport(0, 0, width, height);
        fbuf_width = width;
        fbuf_height = height;

        glfwGetWindowSize(window, &view_width, &view_height);
    }

    unsigned int createShaderProgram(const char* frag_text) {
        const unsigned int frag_shader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(frag_shader, 1, &frag_text, nullptr);
        glCompileShader(frag_shader);

        const unsigned int shader_program = glCreateProgram();
        glAttachShader(shader_program, global_vertex_shader_id);
        glAttachShader(shader_program, frag_shader);
        glLinkProgram(shader_program);
        glDeleteShader(frag_shader);

        return shader_program;
    }

    void register_otype_resources(object_type type, float* vertices, size_t vertices_size, const char* shader_text, unsigned int draw_mode) {
        //Vbo/Vao
        glGenVertexArrays(1, &vaos[type]);
        glGenBuffers(1, &vbos[type]);

        glBindVertexArray(vaos[type]);

        glBindBuffer(GL_ARRAY_BUFFER, vbos[type]);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices_size), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        programs[type] = createShaderProgram(shader_fragment2d);
        global_ubo_locs[type] = glGetUniformLocation(programs[type], "world_transform");
        object_ubo_locs[type] = glGetUniformLocation(programs[type], "object_transform");
        object_col_locs[type] = glGetUniformLocation(programs[type], "object_color");

        draw_modes[type] = draw_mode;
    }

    void set_window_title() {
        std::string title = "OpenDXF - " + get_current_file_name();
        glfwSetWindowTitle(window, title.c_str());
    }

    void center_view_on_content() {
        const auto& doc = get_document();
        if (doc.empty()) {
            view = {0.11111, 0.11111}; //offset
            return;
        }
        float cx = 0, cy = 0;
        int verts = 0;
        for (const auto& obj : doc) {
            for (const auto& v : obj.vertices) {
                cx += v.x;
                cy += v.y;
                verts++;
            }
        }
        if (verts > 0) {
            view = {cx / verts, cy / verts};
        }
    }

    void init_glfw() {
        glfwInit();

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

        window = glfwCreateWindow(_OPENDXF_WINDOW_BASE_WIDTH, _OPENDXF_WINDOW_BASE_HEIGHT, "OpenDXF - Loading...", nullptr, nullptr);
        if (window == nullptr)
        {
            glfwTerminate();
            throw std::runtime_error("Couldn't create GLFW window");
        }
        glfwMakeContextCurrent(window);
        glfwSetFramebufferSizeCallback(window, fbuf_callback);
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        fbuf_callback(window, w, h);
        set_window_title();
    }

    void init_gl() {
        const unsigned int bg_vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(bg_vertex, 1, &bg_vertex2d, nullptr);
        glCompileShader(bg_vertex);

        const unsigned int bg_frag = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(bg_frag, 1, &bg_fragment2d, nullptr);
        glCompileShader(bg_frag);
        glGetError();
        char info_log[512];
        glGetShaderInfoLog(bg_frag, 512, nullptr, info_log);
        std::cout << info_log << std::endl;

        bg_program = glCreateProgram();
        glAttachShader(bg_program, bg_vertex);
        glAttachShader(bg_program, bg_frag);
        glLinkProgram(bg_program);
        glDeleteShader(bg_vertex);
        glDeleteShader(bg_frag);

        bg_global_ubo_loc = glGetUniformLocation(bg_program, "world_transform");
        bg_grid_space_loc = glGetUniformLocation(bg_program, "grid_space");

        // Set up background grid resources
        glGenVertexArrays(1, &bg_vao);
        glGenBuffers(1, &bg_vbo);

        glBindVertexArray(bg_vao);

        glBindBuffer(GL_ARRAY_BUFFER, bg_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // Rest of the resources
        global_vertex_shader_id = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(global_vertex_shader_id, 1, &shader_vertex2d, nullptr);
        glCompileShader(global_vertex_shader_id);

        register_otype_resources(LINE, line_vertices, sizeof(line_vertices), shader_fragment2d, GL_LINES);

        //glEnable(GL_BLEND);
        //glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        ImGui::CreateContext();
        imgui_io = &(ImGui::GetIO());
        imgui_io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
        imgui_io->ConfigNavCaptureKeyboard = false;

        ImGui_ImplGlfw_InitForOpenGL(window, true);          // Second param install_callback=true will install GLFW callbacks and chain to existing ones.
        ImGui_ImplOpenGL3_Init();
    }

    void init_editor() {
        selections = {};
    }

    void init() {
        init_glfw();
        init_gl();
        init_editor();
        center_view_on_content();
    }

    void quit() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        glfwTerminate();
    }

    void action_undo() {
        opendxf::undo();
        selections.clear();
        selections.resize(get_document().size(), false);
    }

    void action_redo() {
        opendxf::redo();
        selections.clear();
        selections.resize(get_document().size(), false);
    }

    void action_new_point(update_information& info) {
        info.has_new_obj = true;
        info.new_obj.type = POINT;
        info.new_obj.vertices = {view}; //point
    }

    void action_new_line(update_information& info) {
        info.has_new_obj = true;
        info.new_obj.type = LINE;
        info.new_obj.vertices = {view + vec2{-1, -1}, view + vec2{1, 1}}; //line
    }

    void action_new_polyline(update_information& info) {
        info.has_new_obj = true;
        info.new_obj.type = POLYLINE;
        info.new_obj.vertices = {view + vec2{-1, -1}, view + vec2{0, 1}, view + vec2{1, -1}}; //triangle
    }

    void action_new_circle(update_information& info) {
        info.has_new_obj = true;
        info.new_obj.type = CIRCLE;
        info.new_obj.vertices = {view, view + vec2{1.0f, 0.0f}};
    }

    void action_new_arc(update_information& info) {
        info.has_new_obj = true;
        info.new_obj.type = ARC;
        float r = 1.0f;
        info.new_obj.vertices = {
            view,
            {view.x + r, view.y},
            {view.x + r * cosf(1.57f), view.y + r * sinf(1.57f)}
        };
    }

    void action_new_ellipse(update_information& info) {
        info.has_new_obj = true;
        info.new_obj.type = ELLIPSE;
        info.new_obj.vertices = {
            view,
            view + vec2{1.5f, 0.0f},
            view + vec2{0.0f, 0.75f}
        };
    }

    void action_quantize_all() {
        opendxf::save_state();
        opendxf::quantize_all();
        opendxf::save_state();
    }

    void action_select_all() {
        selections.clear();
        selections.resize(get_document().size(), true);
    }

    void action_purge_dead(int count) {
        opendxf::save_state();
        opendxf::purge_dead_geometry();
        opendxf::save_state();
        selections.clear();
        selections.resize(count, false);
    }

    void render(const object* objects, const unsigned int count, const vec2 mpos, update_information& info) {
        // Compute a nice grid step that scales with zoom (powers of 2)
        float raw_step = 1.0f / (10.0f * scale);
        float grid_step = powf(2.0f, floorf(log2f(raw_step)));

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("OpenDXF", nullptr, ImGuiWindowFlags_MenuBar);
        ImGui::BeginMenuBar();
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New")) {
                rw::reset();
                set_window_title();
                center_view_on_content();
            }
            if (ImGui::MenuItem("Open")) {
                if(rw::read()) {
                    set_window_title();
                    center_view_on_content();
                }
            }
            if (ImGui::MenuItem("Save as...")) {
                if (rw::write(objects, count)) {
                    set_window_title();
                }
            }
            ImGui::EndMenu();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal)) {
            action_undo();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal)) {
            action_redo();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_G, ImGuiInputFlags_RouteGlobal)) {
            action_quantize_all();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_A, ImGuiInputFlags_RouteGlobal)) {
            action_select_all();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_P, ImGuiInputFlags_RouteGlobal)) {
            action_purge_dead(count);
        }
        bool open_create_menu = false;
        if (ImGui::Shortcut(ImGuiKey_N, ImGuiInputFlags_RouteGlobal)) {
            ImGui::OpenPopup("Edit");
            open_create_menu = true;
        }
        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Undo", (CTRL_KEY + std::string("+Z")).c_str())) {
                action_undo();
            }
            if (ImGui::MenuItem("Redo", (CTRL_KEY + std::string("+Shift+Z")).c_str())) {
                action_redo();
            }
            if (ImGui::MenuItem("Select All", (std::string(CTRL_KEY) + "+A").c_str())) {
                action_select_all();
            }
            if (ImGui::MenuItem("Grid-align All", (std::string(CTRL_KEY) + "+G").c_str())) {
                action_quantize_all();
            }
            if (open_create_menu) {
                ImGui::OpenPopup("Create new...");
            }
            if (ImGui::Shortcut(ImGuiKey_P, ImGuiInputFlags_RouteGlobal)) {
                action_new_point(info);
            }
            if (ImGui::Shortcut(ImGuiKey_L, ImGuiInputFlags_RouteGlobal)) {
                action_new_line(info);
            }
            if (ImGui::Shortcut(ImGuiKey_W, ImGuiInputFlags_RouteGlobal)) {
                action_new_polyline(info);
            }
            if (ImGui::Shortcut(ImGuiKey_C, ImGuiInputFlags_RouteGlobal)) {
                action_new_circle(info);
            }
            if (ImGui::Shortcut(ImGuiKey_A, ImGuiInputFlags_RouteGlobal)) {
                action_new_arc(info);
            }
            if (ImGui::Shortcut(ImGuiKey_E, ImGuiInputFlags_RouteGlobal)) {
                action_new_ellipse(info);
            }
            if (ImGui::BeginMenu("Create new...", "N")) {
                if (ImGui::MenuItem("Point", "P")) {
                    action_new_point(info);
                }
                if (ImGui::MenuItem("Line", "L")) {
                    action_new_line(info);
                }
                if (ImGui::MenuItem("Polyline", "W")) {
                    action_new_polyline(info);
                }
                if (ImGui::MenuItem("Circle", "C")) {
                    action_new_circle(info);
                }
                if (ImGui::MenuItem("Arc", "A")) {
                    action_new_arc(info);
                }
                if (ImGui::MenuItem("Ellipse", "E")) {
                    action_new_ellipse(info);
                }
                ImGui::EndMenu();
            }
            if (ImGui::MenuItem("Purge Dead Geometry", (std::string(CTRL_KEY) + "+P").c_str())) {
                action_purge_dead(count);
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();

        ImGui::Text("Object Count: %u", count);
        ImGui::Text("Mouse: %f %f", mpos.x, mpos.y);
        char grid_label[64];
        snprintf(grid_label, sizeof(grid_label), "Units per Grid Line: %g", grid_step);
        ImGui::Text("%s", grid_label);
        if (ImGui::CollapsingHeader("Selected Items", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Spacing();
            bool sel = false;
            for (int i = 0; i < count; i++) {
                if (selections[i]) {
                    const auto& obj = objects[i];
                    std::string label = obj.type == LINE ? ("Line " + std::to_string(i))
                         : obj.type == POINT ? ("Point " + std::to_string(i))
                         : obj.type == POLYLINE ? ("Polyline " + std::to_string(i)) 
                         : obj.type == CIRCLE ? ("Circle " + std::to_string(i))
                         : obj.type == ARC ? ("Arc " + std::to_string(i))
                         : obj.type == ELLIPSE ? ("Ellipse " + std::to_string(i))
                         : ("Object " + std::to_string(i));
                    if (ImGui::TreeNode(label.c_str())) {
                        ImGui::PushID(i);
                        for (size_t v = 0; v < obj.vertices.size(); v++) {
                            char buf[32];
                            snprintf(buf, sizeof(buf), "V%zu", v);
                            ImGui::InputFloat2(buf, const_cast<float*>(&obj.vertices[v].x));
                        }
                        if (obj.type == POLYLINE && obj.vertices.size() >= 2) {
                            if (ImGui::SmallButton("Add New Vertex")) {
                                const_cast<object&>(obj).vertices.push_back(view);
                                selections[i] = true;
                            }
                            if (ImGui::SmallButton("Remove Last Vertex")) {
                                const_cast<object&>(obj).vertices.pop_back();
                            }
                        }
                        if (ImGui::SmallButton("Delete")) {
                            info.remove_indices.push_back(i);
                            selections[i] = false;
                        }
                        ImGui::PopID();
                        ImGui::TreePop();
                    }
                    ImGui::Spacing();
                    sel = true;
                }
            }
            if (!sel) {ImGui::Text("Nothing selected!\nClick (LMB) to select items.");}
            else {ImGui::Text("(Click empty space to deselect all.)");}
        }
        ImGui::End();

        glClear(GL_COLOR_BUFFER_BIT);

        const float world_transform[4] = {(static_cast<float>(fbuf_height) / static_cast<float>(fbuf_width))*scale, (1.0f)*scale, view.x, view.y};

        vec2 grid_space_vec{grid_step, grid_step};
        glUseProgram(bg_program);
        glBindVertexArray(bg_vao);
        glUniform4fv(static_cast<GLint>(bg_global_ubo_loc), 1, world_transform);
        glUniform2fv(static_cast<GLint>(bg_grid_space_loc), 1, reinterpret_cast<const float*>(&grid_space_vec));
        glBindBuffer(GL_ARRAY_BUFFER, bg_vbo);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        constexpr vec3 col_nrm = {1.0f, 1.0f, 1.0f};
        constexpr vec3 col_sel = {0.0f, 1.0f, 1.0f};

        object_type last_bound_type = OBJECT_TYPE_MAX_VALUE;
        for (unsigned int i = 0; i < count; i++) {
            const auto& object = objects[i];
            if (last_bound_type != LINE) {
                glUseProgram(programs[LINE]);
                glBindVertexArray(vaos[LINE]);
                glUniform4fv(static_cast<GLint>(global_ubo_locs[LINE]), 1, world_transform);
                last_bound_type = LINE;
            }
            if (selections[i]) {
                glUniform3fv(static_cast<GLint>(object_col_locs[LINE]), 1, reinterpret_cast<const float*>(&col_sel));
            } else {
                glUniform3fv(static_cast<GLint>(object_col_locs[LINE]), 1, reinterpret_cast<const float*>(&col_nrm));
            }
            if (object.type == POLYLINE) {
                if (object.vertices.size() < 2) continue;
                const auto& verts = object.vertices;
                for (size_t v = 0; v + 1 < verts.size(); v++) {
                    glUniform2fv(static_cast<GLint>(object_ubo_locs[LINE]), 2, reinterpret_cast<const float*>(&verts[v]));
                    glDrawArrays(GL_LINES, 0, 2);
                }
            } else if (object.type == LINE) {
                if (object.vertices.size() < 2) continue;
                glUniform2fv(static_cast<GLint>(object_ubo_locs[LINE]), 2, reinterpret_cast<const float*>(&object.vertices[0]));
                glDrawArrays(GL_LINES, 0, 2);
            } else if (object.type == POINT) {
                const vec2 p = object.vertices[0];
                const float r = screen_to_world(12.0f);
                vec2 seg_ends[12] = {};
                for (int s = 0; s < 6; s++) {
                    float a0 = float(s) * 3.14159265f / 3.0f;
                    float a1 = float(s + 1) * 3.14159265f / 3.0f;
                    seg_ends[s * 2]     = {p.x + cosf(a0) * r, p.y + sinf(a0) * r};
                    seg_ends[s * 2 + 1] = {p.x + cosf(a1) * r, p.y + sinf(a1) * r};
                }
                for (int s = 0; s < 6; s++) {
                    glUniform2fv(static_cast<GLint>(object_ubo_locs[LINE]), 2, reinterpret_cast<const float*>(&seg_ends[s * 2]));
                    glDrawArrays(GL_LINES, 0, 2);
                }
            } else if (object.type == CIRCLE) {
                float r = (object.vertices[1] - object.vertices[0]).length();
                int segCount = std::max(36, (int)(4.0f * r * scale));
                std::vector<vec2> circleVerts;
                circleVerts.reserve(segCount + 1);
                for (int i = 0; i <= segCount; i++) {
                    float angle = (2.0f * M_PI * i) / segCount;
                    circleVerts.push_back({
                        object.vertices[0].x + r * cosf(angle),
                        object.vertices[0].y + r * sinf(angle)
                    });
                }
                for (size_t v = 0; v + 1 < circleVerts.size(); v++) {
                    glUniform2fv(static_cast<GLint>(object_ubo_locs[LINE]), 2, reinterpret_cast<const float*>(&circleVerts[v]));
                    glDrawArrays(GL_LINES, 0, 2);
                }
            } else if (object.type == ARC) {
                float r = (object.vertices[1] - object.vertices[0]).length();
                float startA = atan2f(object.vertices[1].y - object.vertices[0].y, object.vertices[1].x - object.vertices[0].x);
                float endA = atan2f(object.vertices[2].y - object.vertices[0].y, object.vertices[2].x - object.vertices[0].x);
                float ea = endA;
                if (ea < startA) ea += 2.0f * M_PI;
                float angleRange = ea - startA;
                int segCount = std::max(36, (int)(4.0f * r * scale * angleRange / (2.0f * M_PI)));
                std::vector<vec2> arcVerts;
                arcVerts.reserve(segCount + 1);
                for (int i = 0; i <= segCount; i++) {
                    float t = static_cast<float>(i) / segCount;
                    float angle = startA + t * angleRange;
                    arcVerts.push_back({
                        object.vertices[0].x + r * cosf(angle),
                        object.vertices[0].y + r * sinf(angle)
                    });
                }
                for (size_t v = 0; v + 1 < arcVerts.size(); v++) {
                    glUniform2fv(static_cast<GLint>(object_ubo_locs[LINE]), 2, reinterpret_cast<const float*>(&arcVerts[v]));
                    glDrawArrays(GL_LINES, 0, 2);
                }
            } else if (object.type == ELLIPSE) {
                float majorLen = (object.vertices[1] - object.vertices[0]).length();
                float minorLen = (object.vertices[2] - object.vertices[0]).length();
                float cosA = (object.vertices[1].x - object.vertices[0].x) / majorLen;
                float sinA = (object.vertices[1].y - object.vertices[0].y) / majorLen;
                int segCount = std::max(36, (int)(4.0f * (majorLen + minorLen) * scale));
                std::vector<vec2> ellVerts;
                ellVerts.reserve(segCount + 1);
                for (int i = 0; i <= segCount; i++) {
                    float t = static_cast<float>(i) / segCount;
                    float param = 2.0f * M_PI * t;
                    float ex = majorLen * cosf(param);
                    float ey = minorLen * sinf(param);
                    ellVerts.push_back({
                        object.vertices[0].x + ex * cosA - ey * sinA,
                        object.vertices[0].y + ex * sinA + ey * cosA
                    });
                }
                for (size_t v = 0; v + 1 < ellVerts.size(); v++) {
                    glUniform2fv(static_cast<GLint>(object_ubo_locs[LINE]), 2, reinterpret_cast<const float*>(&ellVerts[v]));
                    glDrawArrays(GL_LINES, 0, 2);
                }
            }
        }

        // Draw vertex markers for selected objects
        constexpr vec3 col_vert = {1.0f, 1.0f, 0.0f};
        for (unsigned int i = 0; i < count; i++) {
            if (!selections[i]) continue;
            const auto& object = objects[i];
            glUseProgram(programs[LINE]);
            glBindVertexArray(vaos[LINE]);
            glUniform4fv(static_cast<GLint>(global_ubo_locs[LINE]), 1, world_transform);
            glUniform3fv(static_cast<GLint>(object_col_locs[LINE]), 1, reinterpret_cast<const float*>(&col_vert));
            for (size_t v = 0; v < object.vertices.size(); v++) {
                const vec2& p = object.vertices[v];
                float r = screen_to_world(8.0f);
                vec2 seg_ends[12] = {};
                for (int s = 0; s < 6; s++) {
                    float a0 = float(s) * 3.14159265f / 3.0f;
                    float a1 = float(s + 1) * 3.14159265f / 3.0f;
                    seg_ends[s * 2]     = {p.x + cosf(a0) * r, p.y + sinf(a0) * r};
                    seg_ends[s * 2 + 1] = {p.x + cosf(a1) * r, p.y + sinf(a1) * r};
                }
                for (int s = 0; s < 6; s++) {
                    glUniform2fv(static_cast<GLint>(object_ubo_locs[LINE]), 2, reinterpret_cast<const float*>(&seg_ends[s * 2]));
                    glDrawArrays(GL_LINES, 0, 2);
                }
            }
            glBindVertexArray(0);
        }

        // Draw rect select box
        if (info.rect_select_active && !vertex_drag_active) {
            // World -> screen (reverse of true_mouse_pos)
            auto w2s = [&](const vec2& w) -> ImVec2 {
                vec2 r = {(float)view_height / (float)view_width, -1.0f};
                vec2 sp = (w - view) * (scale / 2.0f);
                return {
                    (sp.x * r.x + 0.5f) * view_width,
                    (sp.y * r.y + 0.5f) * view_height
                };
            };
            ImVec2 p0 = w2s(info.rect_select_start);
            ImVec2 p1 = w2s(info.rect_select_end);
            ImDrawList* dl = ImGui::GetBackgroundDrawList();
            dl->AddRect(p0, p1, IM_COL32(0, 255, 255, 180), 0.0f, ImDrawFlags_None, 2.0f);
            ImVec2 center = {((p0.x + p1.x) * 0.5f), ((p0.y + p1.y) * 0.5f)};
            float d = std::max(4.0f, fabsf(p1.x - p0.x) * 0.05f);
            dl->AddLine({center.x - d, center.y}, {center.x + d, center.y}, IM_COL32(0, 255, 255, 120), 1.5f);
            dl->AddLine({center.x, center.y - d}, {center.x, center.y + d}, IM_COL32(0, 255, 255, 120), 1.5f);
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    bool lastTickLMB = false;
    vec2 rect_select_start{};
    bool rect_select_active = false;

    update_information update(void* _objects, const unsigned int count) {
        glfwPollEvents();
        update_information info = {};
        const auto objects = static_cast<object*>(_objects);
        info.running = !glfwWindowShouldClose(window);

        double mouse_x, mouse_y;
        glfwGetCursorPos(window, &mouse_x, &mouse_y);

        // I just screwed with this until it worked.
        // Don't touch unless you know what I did. I don't.
        const vec2 mouse_screen_pos =
            {
            static_cast<float>(mouse_x)/static_cast<float>(view_width) - 0.5f,
            static_cast<float>(mouse_y)/static_cast<float>(view_height) - 0.5f
            };
        const vec2 ratio = {(static_cast<float>(fbuf_height) / static_cast<float>(fbuf_width)), -1.0f};
        const vec2 true_mouse_pos = (mouse_screen_pos/ratio)/(scale/2.0f) + view;

        // Update rect select end during drag
        if (rect_select_active) {
            info.rect_select_active = true;
            info.rect_select_start = rect_select_start;
            info.rect_select_end = true_mouse_pos;
        }

        if (selections.size() < count) {
            selections.resize(count, false);
        }
        if (!imgui_io->WantCaptureMouse) {
            if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
                // update position while held
                if (vertex_drag_obj >= 0 && vertex_drag_vert >= 0) {
                    vec2 pos = true_mouse_pos;
                    if (!imgui_io->KeyShift) {
                        float snap = 0.25f / (scale*4.0f);
                        pos = {snap * roundf(pos.x / snap), snap * roundf(pos.y / snap)};
                    }
                    // Arc: force both endpoints to same radius when dragging either
                    if (objects[vertex_drag_obj].type == ARC && vertex_drag_vert >= 1 && vertex_drag_vert <= 2) {
                        vec2& center = objects[vertex_drag_obj].vertices[0];
                        objects[vertex_drag_obj].vertices[vertex_drag_vert] = pos;
                        float newR = (objects[vertex_drag_obj].vertices[vertex_drag_vert] - center).length();
                        // Snap both endpoints to new radius
                        for (int ep = 1; ep <= 2; ep++) {
                            if (ep == vertex_drag_vert) continue;
                            vec2 dir = objects[vertex_drag_obj].vertices[ep] - center;
                            float oldR = dir.length();
                            if (oldR > 1e-6f) {
                                objects[vertex_drag_obj].vertices[ep] = center + (dir / oldR) * newR;
                            }
                        }
                    } else {
                        objects[vertex_drag_obj].vertices[vertex_drag_vert] = pos;
                    }
                }
                float vertex_hit_r2 = screen_to_world(10.0f) * screen_to_world(10.0f);
                float drag_threshold2 = screen_to_world(5.0f) * screen_to_world(5.0f);
                // Vertex hit detection on click
                bool hit_vertex = false;
                if (!lastTickLMB && vertex_drag_obj < 0 && vertex_drag_pending_obj < 0) {
                    for (unsigned int i = 0; i < count && !hit_vertex; i++) {
                        for (size_t v = 0; v < objects[i].vertices.size(); v++) {
                            if (objects[i].vertices[v].sqdist(true_mouse_pos) < vertex_hit_r2) {
                                if (!selections[i]) {
                                    for (unsigned int j = 0; j < count; j++) selections[j] = false;
                                    selections[i] = true;
                                }
                                vertex_drag_pending_obj = static_cast<int>(i);
                                vertex_drag_pending_vert = static_cast<int>(v);
                                vertex_drag_pending_pos = true_mouse_pos;
                                hit_vertex = true;
                            }
                        }
                    }
                }
                // Promote pending drag to active drag if mouse moved past threshold
                if (vertex_drag_pending_obj >= 0 && vertex_drag_obj < 0) {
                    float dx = true_mouse_pos.x - vertex_drag_pending_pos.x;
                    float dy = true_mouse_pos.y - vertex_drag_pending_pos.y;
                    if (dx * dx + dy * dy > drag_threshold2) {
                        vertex_drag_obj = vertex_drag_pending_obj;
                        vertex_drag_vert = vertex_drag_pending_vert;
                        vertex_drag_active = true;
                        vertex_drag_pending_obj = -1;
                        vertex_drag_pending_vert = -1;
                    }
                }
                if (!lastTickLMB && !hit_vertex && vertex_drag_pending_obj < 0) {
                    bool foundNone = true;
                    for (unsigned int i = 0; i < count; i++) {
                        if (objects[i].type == LINE || objects[i].type == POLYLINE) {
                            const auto& verts = objects[i].vertices;
                            for (size_t s = 0; s + 1 < verts.size(); s++) {
                                vec2 line_vec = verts[s+1] - verts[s];
                                vec2 mouse_vec = true_mouse_pos - verts[s];
                                vec2 projected = line_vec.proj(mouse_vec);
                                float t2 = projected.dot(projected);
                                float seg2 = line_vec.dot(line_vec);
                                if (t2 > seg2) continue; // beyond end of segment
                                vec2 proj_point = verts[s] + projected;
                                vec2 error = proj_point - true_mouse_pos;
                                if (error.dot(error) < 0.05f) {
                                    selections[i] = true ^ selections[i];
                                    foundNone = false;
                                    break;
                                }
                            }
                        } else if (objects[i].type == POINT) {
                            if (objects[i].vertices[0].sqdist(true_mouse_pos) < vertex_hit_r2) {
                                selections[i] = true ^ selections[i];
                                foundNone = false;
                            }
                        } else if (objects[i].type == CIRCLE) {
                            vec2 center = objects[i].vertices[0];
                            float r = (objects[i].vertices[1] - center).length();
                            float dist = (true_mouse_pos - center).length() - r;
                            if (std::abs(dist) < screen_to_world(8.0f)) {
                                selections[i] = true ^ selections[i];
                                foundNone = false;
                            }
                        } else if (objects[i].type == ARC) {
                            vec2 center = objects[i].vertices[0];
                            float r = (objects[i].vertices[1] - center).length();
                            float startA = atan2f(objects[i].vertices[1].y - center.y, objects[i].vertices[1].x - center.x);
                            float endA = atan2f(objects[i].vertices[2].y - center.y, objects[i].vertices[2].x - center.x);
                            float ea = endA;
                            if (ea < startA) ea += 2.0f * M_PI;
                            float mouseAngle = atan2f(true_mouse_pos.y - center.y, true_mouse_pos.x - center.x);
                            float ma = mouseAngle;
                            if (ma < startA) ma += 2.0f * M_PI;
                            if (ma >= startA && ma <= ea) {
                                float dist = (true_mouse_pos - center).length() - r;
                                if (std::abs(dist) < screen_to_world(8.0f)) {
                                    selections[i] = true ^ selections[i];
                                    foundNone = false;
                                }
                            }
                        } else if (objects[i].type == ELLIPSE) {
                            vec2 center = objects[i].vertices[0];
                            vec2 majorDir = objects[i].vertices[1] - center;
                            float a = majorDir.length();
                            float b = (objects[i].vertices[2] - center).length();
                            float cosA = (a > 1e-6f) ? (majorDir.x / a) : 1.0f;
                            float sinA = (a > 1e-6f) ? (majorDir.y / a) : 0.0f;
                            // Use high-res segment check (same as rendering but denser)
                            int segCount = std::max(72, (int)(8.0f * (a + b) * scale));
                            const float hitW = screen_to_world(12.0f);
                            for (int s = 0; s < segCount; s++) {
                                float t0 = 2.0f * M_PI * s / segCount;
                                float t1 = 2.0f * M_PI * (s + 1) / segCount;
                                float ex0 = a * cosf(t0), ey0 = b * sinf(t0);
                                float ex1 = a * cosf(t1), ey1 = b * sinf(t1);
                                vec2 p0 = {center.x + ex0 * cosA - ey0 * sinA, center.y + ex0 * sinA + ey0 * cosA};
                                vec2 p1 = {center.x + ex1 * cosA - ey1 * sinA, center.y + ex1 * sinA + ey1 * cosA};
                                // Perpendicular distance from mouse to segment p0->p1
                                vec2 line = p1 - p0;
                                float lineLen2 = line.x * line.x + line.y * line.y;
                                if (lineLen2 < 1e-10f) continue;
                                vec2 toMouse = true_mouse_pos - p0;
                                float t = (toMouse.x * line.x + toMouse.y * line.y) / lineLen2;
                                t = std::max(0.0f, std::min(1.0f, t));
                                vec2 closest = p0 + line * t;
                                float dist2 = (true_mouse_pos - closest).x * (true_mouse_pos - closest).x + (true_mouse_pos - closest).y * (true_mouse_pos - closest).y;
                                if (dist2 < hitW * hitW) {
                                    selections[i] = true ^ selections[i];
                                    foundNone = false;
                                    break;
                                }
                            }
                        }
                    }
                    if (foundNone) {
                        for (unsigned int i = 0; i < count; i++) selections[i] = false;
                        // Start rectangle select if no hit at all
                        rect_select_start = true_mouse_pos;
                        rect_select_active = true;
                        info.rect_select_active = true;
                        info.rect_select_start = rect_select_start;
                        info.rect_select_end = rect_select_start;
                    }
                    lastTickLMB = true;
                }
            } else {
                lastTickLMB = false;
                if (vertex_drag_active) {
                    opendxf::save_state();
                    // Dragging clears selection on the dragged object
                    if (vertex_drag_obj >= 0 && vertex_drag_obj < (int)selections.size()) {
                        selections[vertex_drag_obj] = false;
                    }
                    vertex_drag_active = false;
                }
                // Execute rectangle selection
                if (rect_select_active) {
                    opendxf::save_state();
                    vec2 rMin = {std::min(rect_select_start.x, true_mouse_pos.x), std::min(rect_select_start.y, true_mouse_pos.y)};
                    vec2 rMax = {std::max(rect_select_start.x, true_mouse_pos.x), std::max(rect_select_start.y, true_mouse_pos.y)};
                    bool anyHit = false;
                    for (unsigned int i = 0; i < count; i++) {
                        bool inRect = false;
                        if (objects[i].type == POINT) {
                            inRect = (objects[i].vertices[0].x >= rMin.x && objects[i].vertices[0].x <= rMax.x &&
                                      objects[i].vertices[0].y >= rMin.y && objects[i].vertices[0].y <= rMax.y);
                        } else if (objects[i].type == LINE || objects[i].type == POLYLINE) {
                            for (const auto& v : objects[i].vertices) {
                                if (v.x >= rMin.x && v.x <= rMax.x && v.y >= rMin.y && v.y <= rMax.y) {
                                    inRect = true;
                                    break;
                                }
                            }
                        } else if (objects[i].type == CIRCLE) {
                            inRect = (objects[i].vertices[0].x >= rMin.x && objects[i].vertices[0].x <= rMax.x &&
                                      objects[i].vertices[0].y >= rMin.y && objects[i].vertices[0].y <= rMax.y);
                        } else if (objects[i].type == ARC) {
                            inRect = ((objects[i].vertices[1].x >= rMin.x && objects[i].vertices[1].x <= rMax.x &&
                                       objects[i].vertices[1].y >= rMin.y && objects[i].vertices[1].y <= rMax.y) ||
                                      (objects[i].vertices[2].x >= rMin.x && objects[i].vertices[2].x <= rMax.x &&
                                       objects[i].vertices[2].y >= rMin.y && objects[i].vertices[2].y <= rMax.y));
                        } else if (objects[i].type == ELLIPSE) {
                            inRect = (objects[i].vertices[0].x >= rMin.x && objects[i].vertices[0].x <= rMax.x &&
                                      objects[i].vertices[0].y >= rMin.y && objects[i].vertices[0].y <= rMax.y);
                        }
                        if (inRect) {
                            selections[i] = true;
                            anyHit = true;
                        }
                    }
                    rect_select_active = false;
                    info.rect_select_active = false;
                }
                // Clear pending drag (click on vertex, released without moving)
                vertex_drag_pending_obj = -1;
                vertex_drag_pending_vert = -1;
                vertex_drag_obj = -1;
                vertex_drag_vert = -1;
            }

            if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
                const double diff_x = mouse_x - mouse_last_x;
                const double diff_y = mouse_y - mouse_last_y;
                view.x -= static_cast<float>(diff_x)*sensitivity/scale;
                view.y += static_cast<float>(diff_y)*sensitivity/scale;
            }

            mouse_last_x = mouse_x;
            mouse_last_y = mouse_y;
        }

        if (!imgui_io->WantCaptureKeyboard) {
            if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) {
                if (!plus_held) {
                    scale *= 2;
                    plus_held = true;
                }
            } else {
                plus_held = false;
            }
            if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) {
                if (!minus_held) {
                    scale /= 2;
                    minus_held = true;
                }
            } else {
                minus_held = false;
            }
            if (glfwGetKey(window, GLFW_KEY_BACKSPACE) == GLFW_PRESS) {
                if (!backspace_held) {
                    if (vertex_drag_active) {
                        opendxf::save_state();
                        vertex_drag_active = false;
                    }
                    for (unsigned int i = 0; i < count; i++) {
                        if (selections[i]) {
                            info.remove_indices.push_back(i);
                            selections[i] = false;
                        }
                    }
                    backspace_held = true;
                }
            } else {
                backspace_held = false;
            }
        }

        render(objects, count, true_mouse_pos, info);

        return info;
    }
}
