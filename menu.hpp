#pragma once
#include "imgui.h"

namespace ui::menu {
    static float gui_width = 981.0f;
    static float gui_height = 2080.0f;
    
    void render();
    extern bool g_showMenu;
    void updateESPFont();
    ImFont* getCurrentESPFont();
}