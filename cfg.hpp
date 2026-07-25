#pragma once

#include "imgui.h"
#include <cstdint>

namespace cfg {
    // ==================== ESP НАСТРОЙКИ ====================
    namespace esp {
        // Основные переключатели
        inline bool box = false;
        inline bool box_shadow = true;
        inline bool name = false;
        inline bool health = false;
        inline bool distance = false;
        inline bool snaplines = false;
        inline bool weapon_icon = false;
        inline bool filled_box = false;
        inline bool team_check = false;
        
        // Типы
        inline int box_type = 0;
        inline int snaplines_type = 0;
        inline int fill_type = 0;
        
        // Параметры
        inline float box_rounding = 0.f;
        inline float fill_opacity = 0.4f;
        
        // RGB настройки
        inline bool box_rgb = false;
        inline float box_rgb_speed = 1.0f;
        inline bool fill_rgb = false;
        inline float fill_rgb_speed = 1.0f;
        inline bool snaplines_rgb = false;
        inline float snaplines_rgb_speed = 1.0f;
        inline bool name_rgb = false;
        inline float name_rgb_speed = 1.0f;
        inline bool health_rgb = false;
        inline float health_rgb_speed = 1.0f;
        inline bool distance_rgb = false;
        inline float distance_rgb_speed = 1.0f;
        inline bool weapon_rgb = false;
        inline float weapon_rgb_speed = 1.0f;
        
        // Цвета
        inline ImVec4 box_col = ImVec4(162/255.f, 144/255.f, 225/255.f, 1.f);
        inline ImVec4 name_col = ImVec4(1.f, 1.f, 1.f, 1.f);
        inline ImVec4 health_col = ImVec4(162/255.f, 144/255.f, 225/255.f, 1.f);
        inline ImVec4 distance_col = ImVec4(162/255.f, 144/255.f, 225/255.f, 1.f);
        inline ImVec4 snaplines_col = ImVec4(1.f, 1.f, 1.f, 1.f);
        inline ImVec4 fill_col = ImVec4(1.f, 1.f, 1.f, 1.f);
        inline ImVec4 weapon_col = ImVec4(1.f, 1.f, 1.f, 1.f);
        
        // Настройки для круга на голове
        inline bool head_circle = false;
        inline bool head_circle_rgb = false;
        inline float head_circle_rgb_speed = 1.0f;
        inline ImVec4 head_circle_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        inline float head_circle_thickness = 2.0f;
        
        // Настройки для скелета
        inline bool skeleton = false;
        inline bool skeleton_rgb = false;
        inline float skeleton_rgb_speed = 1.0f;
        inline ImVec4 skeleton_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        inline float skeleton_thickness = 1.5f;
        
        // Device Icon настройки
        inline bool device_icon = false;
        inline bool device_rgb = false;
        inline float device_rgb_speed = 1.0f;
        inline ImVec4 device_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

// Grenades ESP
inline bool grenade_esp = false;
inline bool grenade_trail = false;
inline bool grenade_circle = false;
inline bool grenade_fill_circle = false;
inline float grenade_fill_alpha = 0.3f;
inline bool grenade_text = true;
inline bool grenade_icon = false;
inline bool grenade_rgb = false;
inline float grenade_rgb_speed = 1.0f;
inline float grenade_trail_duration = 2.0f;
inline float grenade_trail_thickness = 2.0f;
inline ImVec4 grenade_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

// Pseudo-Chams Outline ЭТО СТАРАЯ ХУЙНЯ ЗАБЕЙТЕ ХУЙ,ЕЁ НЕТУ!
inline bool chams_outline = false;
inline bool chams_outline_rgb = false;
inline float chams_outline_rgb_speed = 1.0f;
inline ImVec4 chams_outline_col = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
inline float chams_outline_thickness = 2.0f;
inline bool chams_fill = false;
inline float chams_fill_alpha = 0.15f;
    }

namespace crosshair {
    inline bool enable = false;
    inline int type = 0;           // 0 - Dot, 1 - Cross, 2 - Circle, 3 - Crosshair, 4 - TShape
    inline bool rgb = false;
    inline float rgb_speed = 1.0f;
    inline ImVec4 color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    inline float size = 20.0f;     // размер прицела
    inline float thickness = 2.0f; // толщина линий
    inline float gap = 4.0f;       // зазор между линиями (для cross)
}

// Footstep Circles 
inline bool footstep_circles = false;  
inline bool footstep_circles_rgb = false;
inline float footstep_circles_rgb_speed = 1.0f;
inline ImVec4 footstep_circles_color = ImVec4(1.f, 1.f, 1.f, 1.f);  
inline float footstep_circles_size = 0.5f;      // размер круга (в юнитах игры)
inline float footstep_circles_lifetime = 1.5f;   // живёт 1.5 секунды
inline float footstep_circles_thickness = 2.0f;

namespace visuals {
    inline int esp_font = 0;           // 0 - Standart (esp.h), 1 - Comfortaa, 2 - Comicsans, 3 - Minecraft, 4 - Pixeloperator, 5 - Verdana
    inline float esp_font_size = 18.0f; // размер шрифта
    inline bool esp_font_outline = true; // обводка текста
    inline float esp_font_outline_thickness = 1.0f; // толщина обводки
}
    
    // ==================== НАСТРОЙКИ ИНТЕРФЕЙСА ====================
namespace settings {
    inline bool background = false;
    inline float background_opacity = 0.27f;
    inline ImVec4 background_color = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    inline bool background_rgb = false;
    inline float rgb_speed = 1.0f;
    inline bool menu_effect = false; 
    inline int effect_type = 0;                // 0 - snow, 1 - rain, 2 - heart, 3 - star
    inline float effect_size = 2.0f;           // размер частиц
    inline bool effect_rgb = false;            // RGB для эффекта
    inline float effect_rgb_speed = 1.0f;      // скорость RGB
    inline ImVec4 effect_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);  // цвет эффекта
    inline ImVec4 accent_color = ImVec4(1.0f, 1.0f, 1.0f, 1.f);
    inline bool accent_rgb = false;
    inline float accent_rgb_speed = 1.0f;
    inline bool ripple_enabled = false;       // Ripple on tap (по умолчанию выкл)
    inline bool keyboard_small = false;  // false = Big, true = Small
inline bool tab_anim_enabled = false;     // Animation Section (по умолчанию выкл)
}
    
    // ==================== НАСТРОЙКИ ВАТЕРМАРКА ====================
namespace watermark {
    inline bool enable = true;
    inline bool show_fps = false;
    inline bool show_telegram = true;
    inline bool show_time = false;
    inline bool show_color_picker = false;
    inline bool text_rgb = false;
    inline float text_rgb_speed = 1.0f;
    inline bool stripe_rgb = false;
    inline float stripe_rgb_speed = 1.0f;
    inline ImVec4 text_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    inline ImVec4 bg_color = ImVec4(10/255.f, 10/255.f, 15/255.f, 200/255.f);
    inline ImVec4 stripe_color = ImVec4(255/255.f, 255/255.f, 255/255.f, 1.0f);
   }
   
namespace aim {
    inline bool enabled = false;
    inline float fov = 150.0f;
    inline float smooth = 5.0f;
    inline int bone = 0;
    inline bool visible_check = true;
    inline bool show_fov = false;
    inline float fov_size = 30.0f;
    inline bool fov_rgb = false;
    inline float fov_rgb_speed = 1.0f;
    inline ImVec4 fov_color = ImVec4(1.0f, 1.0f, 1.0f, 0.3f);
    inline float fov_glow = 0.0f;        // (0 - нет свечения, 1-5 - толщина)
}
}