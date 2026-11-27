cmake_minimum_required(VERSION 3.10)
project(OpenDXF)

set(CMAKE_CXX_STANDARD 20)
include(FetchContent)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

FetchContent_Declare(
        glm
        GIT_REPOSITORY	https://github.com/g-truc/glm.git
        GIT_TAG 	8d1fd52e5ab5590e2c81768ace50c72bae28f2ed #refs/tags/1.0.3
)
FetchContent_MakeAvailable(glm)

FetchContent_Declare(
        dxfrw
        GIT_REPOSITORY https://github.com/codelibs/libdxfrw.git
        GIT_TAG 0bde85180a9a5a76ced21bf1db641c2dec6923aa
)
FetchContent_MakeAvailable(dxfrw)

set(IMGUI_FILES
        src/imgui/imgui.cpp
        src/imgui/imgui_impl_glfw.cpp
        src/imgui/imgui_impl_opengl3.cpp
        src/imgui/imgui_tables.cpp
        src/imgui/imgui_widgets.cpp
        src/imgui/imgui_draw.cpp
)

add_compile_definitions(GL_SILENCE_DEPRECATION)

add_executable(OpenDXF src/main.cpp
        src/interface.cpp
        src/opendxf.cpp
        src/rw.cpp
        ${IMGUI_FILES}
        src/tinyfiledialogs/tinyfiledialogs.cpp
)

find_library(ICONV_LIBRARY iconv)
target_link_libraries(OpenDXF PRIVATE OpenGL::GL glm::glm glfw dxfrw ${ICONV_LIBRARY})
target_include_directories(OpenDXF PRIVATE ${dxfrw_SOURCE_DIR}/src)