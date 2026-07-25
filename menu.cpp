#include <cmath>
#include "cfg.hpp"
#include "bar.hpp"
#include "theme/theme.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include "Android_draw/draw.h"
#include <atomic>
#include <map>
#include <string>
#include <cstring>
#include <vector>
#include <fstream>
#include <dirent.h>
#include <sys/stat.h>
#include <cstdlib>
#include <ctime>
#include "protect/oxorany.hpp"
#include "stb_image.h"
#include "fonts/menu/pixeloperator.h"
#include "fonts/menu/comicsans.h"
#include "fonts/menu/minecraft.h"
#include "fonts/menu/comfortaa.h"
#include "fonts/menu/comicneue.h"
#include "fonts/menu/farabee.h"
#include "fonts/menu/pangolin.h"
#include "fonts/menu/russoone.h"
#include "fonts/menu/smoochsans.h"
#include "fonts/menu/verdana0.h"
#include "fonts/menu/arteks.h"
#include "fonts/menu/konstruktor.h"
#include "fonts/menu/hero.h"
#define esp esp_font_data
#include "fonts/esp/esp.h"
#undef esp
#include "fonts/esp/comfortaa1.h"
#include "fonts/esp/comicsans1.h"
#include "fonts/esp/minecraft1.h"
#include "fonts/esp/pixeloperator1.h"
#include "fonts/esp/verdana1.h"
#include "fonts/esp/arteks1.h"
#include "fonts/esp/hero1.h"
#include "fonts/esp/konstruktor1.h"
#include "fonts/esp/pangolin1.h"
#include "fonts/esp/russoone1.h"

#include "fonts/devices_icon/androidd.h"
#include "fonts/devices_icon/ios.h"
#include "recorder.hpp"

// Объявляем внешнюю переменную
extern Recorder g_recorder;

// Глобальная переменная для окна записи
static bool show_recorder_window = false;
static float recording_animation = 0.0f;
static float recording_timer = 0.0f;

// Функция для форматирования времени
static std::string FormatTime(float seconds) {
    int secs = (int)seconds;
    int mins = secs / 60;
    secs = secs % 60;
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%02d:%02d", mins, secs);
    return std::string(buffer);
}

static bool show_aimbot_window = false;

static unsigned int loadTextureFromMemoryPreview(const unsigned char* data, size_t size) {
    if (!data || size == 0) return 0;
    int width, height, channels;
    unsigned char* imageData = stbi_load_from_memory(data, size, &width, &height, &channels, 4);
    if (!imageData) return 0;
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, imageData);
    stbi_image_free(imageData);
    return texture;
}

static const char* get_watermark_text() {
    static std::string result;
    if (!result.empty()) return result.c_str();
    
    result = oxorany("atom4ik");
    result += oxorany(" | ");
    result += oxorany("t.me/atom4ik_s");
    result += oxorany(" | ");
    result += oxorany("0.39.2");
    
    return result.c_str();
}

extern std::atomic<bool> g_running;
extern ImFont* espFont;
extern ImFont* fontBold;
extern ImFont* fontMedium;
extern ImFont* fontDesc;
extern ImFont* weapon;

namespace ui::menu {
static bool show_keyboard_popup = false;
bool g_showMenu = true;
static bool g_firstFrame = true;
static int g_selectedTab = 0;
static float g_menuAlpha = 0.0f;
static ImVec2 g_menuPos;
static float g_baseWidth = 981.0f;
static float g_baseHeight = 2080.0f;

static std::vector<ImVec2> particles;
static std::vector<float> particle_speeds;
static std::vector<float> particle_sizes;
static bool effect_initialized = false;

// ===== TOUCH RIPPLE EFFECT =====
struct RippleEffect {
    ImVec2 pos;
    float timer;
    float max_time;
    ImVec4 color;
};
static std::vector<RippleEffect> g_ripples;

static bool show_esp_preview = false;
static ImVec2 esp_preview_pos;
static float esp_preview_alpha = 0.0f;
static ImVec4 current_accent_color = ImVec4(1.0f, 1.0f, 1.0f, 1.f);
static ImVec4 dark_bg = ImVec4(0.08f, 0.08f, 0.10f, 0.95f);
static ImVec4 lighter_bg = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);

static bool show_system_info = false;
static ImVec2 system_info_pos;
static float system_info_alpha = 0.0f;

static float game_fps = 0.0f;
static float game_fps_timer = 0.0f;
static int game_fps_counter = 0;

// ФУНКЦИЯ ОБНОВЛЕНИЯ FPS
static void update_game_fps() {
    static float last_time = 0.0f;
    float current_time = ImGui::GetTime();
    float delta = current_time - last_time;
    
    if (delta > 0.0f) {
        game_fps_counter++;
    }
    
    if (current_time - game_fps_timer >= 1.0f) {
        game_fps = (float)game_fps_counter;
        game_fps_counter = 0;
        game_fps_timer = current_time;
    }
    last_time = current_time;
}

static std::string config_dir = oxorany("/storage/emulated/0/atom4ikCFGsystem");
static std::vector<std::string> config_files;
static int selected_config = -1;
static char new_config_name[64] = "";
static std::string keyboard_buffer;
static ImFont* keyboard_font = nullptr;
static int selected_font = 0;
static const char* font_names[] = { 
    "Comic Sans", 
    "Pixel(ENG)", 
    "Minecraft", 
    "Comforta",
    "Comic Neue(ENG)",
    "Farabee",
    "Pangolin",
    "RussoOne",
    "Smooch Sans(ENG)",
    "Verdana",
    "Artek", 
    "Konstruktor",
    "Hero"
};

static ImVec4 box_col_preview = ImVec4(1.f, 1.f, 1.f, 1.f);
static ImVec4 fill_col_preview = ImVec4(1.f, 1.f, 1.f, 1.f);
static ImVec4 snaplines_col_preview = ImVec4(1.f, 1.f, 1.f, 1.f);
static ImVec4 name_col_preview = ImVec4(1.f, 1.f, 1.f, 1.f);
static ImVec4 health_col_preview = ImVec4(1.f, 1.f, 1.f, 1.f);
static ImVec4 distance_col_preview = ImVec4(1.f, 1.f, 1.f, 1.f);
static ImVec4 weapon_col_preview = ImVec4(1.f, 1.f, 1.f, 1.f);

void updateESPFont() {
    ImGuiIO& io = ImGui::GetIO();
    
    ImFontConfig font_config;
    font_config.OversampleH = 4;
    font_config.OversampleV = 4;
    font_config.PixelSnapH = false;
    
    switch (cfg::visuals::esp_font) {
        case 0:  // Standart
            espFont = io.Fonts->AddFontFromMemoryTTF(esp_font_data, 2391, cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 1:  // Comfortaa
            espFont = io.Fonts->AddFontFromMemoryTTF(comfortaa1, sizeof(comfortaa1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 2:  // Comicsans
            espFont = io.Fonts->AddFontFromMemoryTTF(comicsans1, sizeof(comicsans1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 3:  // Minecraft
            espFont = io.Fonts->AddFontFromMemoryTTF(minecraft1, sizeof(minecraft1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 4:  // Pixeloperator
            espFont = io.Fonts->AddFontFromMemoryTTF(pixeloperator1, sizeof(pixeloperator1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 5:  // Verdana
            espFont = io.Fonts->AddFontFromMemoryTTF(verdana1, sizeof(verdana1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        // ========== НОВЫЕ ESP ШРИФТЫ ==========
        case 6:  // Artek
            espFont = io.Fonts->AddFontFromMemoryTTF(arteks1, sizeof(arteks1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 7:  // Hero
            espFont = io.Fonts->AddFontFromMemoryTTF(hero1, sizeof(hero1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 8:  // Konstruktor
            espFont = io.Fonts->AddFontFromMemoryTTF(konstruktor1, sizeof(konstruktor1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 9:  // Pangolin
            espFont = io.Fonts->AddFontFromMemoryTTF(pangolin1, sizeof(pangolin1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 10: // RussoOne
            espFont = io.Fonts->AddFontFromMemoryTTF(russoone1, sizeof(russoone1), cfg::visuals::esp_font_size, &font_config, io.Fonts->GetGlyphRangesCyrillic());
            break;
    }
    
    // Если шрифт не загрузился - используй дефолтный
    if (!espFont) {
        espFont = io.Fonts->AddFontDefault();
    }
    
    ImGui_ImplOpenGL3_DestroyFontsTexture();
    ImGui_ImplOpenGL3_CreateFontsTexture();
}

static float getScale() {
    float scaleX = g_sw / g_baseWidth;
    float scaleY = g_sh / g_baseHeight;
    return (scaleX + scaleY) / 2.0f;
}

static void EnsureConfigDirectory() {
    struct stat st;
    if (stat(config_dir.c_str(), &st) == -1) {
        mkdir(config_dir.c_str(), 0700);
    }
}

static GLuint esp_preview_texture = 0;

static void ReloadFonts(int font_index) {
    ImGuiIO& io = ImGui::GetIO();
    switch(font_index) {
        case 0:  // Comic Sans
            fontBold = io.Fonts->AddFontFromMemoryTTF(comicsans, sizeof(comicsans), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(comicsans, sizeof(comicsans), 28, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(comicsans, sizeof(comicsans), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 1:  // Pixel
            fontBold = io.Fonts->AddFontFromMemoryTTF(pixeloperator, sizeof(pixeloperator), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(pixeloperator, sizeof(pixeloperator), 28, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(pixeloperator, sizeof(pixeloperator), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 2:  // Minecraft
            fontBold = io.Fonts->AddFontFromMemoryTTF(minecraft, sizeof(minecraft), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(minecraft, sizeof(minecraft), 20, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(minecraft, sizeof(minecraft), 20, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 3:  // Comfortaa
            fontBold = io.Fonts->AddFontFromMemoryTTF(comfortaa, sizeof(comfortaa), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(comfortaa, sizeof(comfortaa), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(comfortaa, sizeof(comfortaa), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 4:  // Comic Neue
            fontBold = io.Fonts->AddFontFromMemoryTTF(comicneue, sizeof(comicneue), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(comicneue, sizeof(comicneue), 28, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(comicneue, sizeof(comicneue), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 5:  // Farabee
            fontBold = io.Fonts->AddFontFromMemoryTTF(farabee, sizeof(farabee), 28, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(farabee, sizeof(farabee), 26, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(farabee, sizeof(farabee), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 6:  // Pangolin
            fontBold = io.Fonts->AddFontFromMemoryTTF(pangolin, sizeof(pangolin), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(pangolin, sizeof(pangolin), 28, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(pangolin, sizeof(pangolin), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 7:  // RussoOne
            fontBold = io.Fonts->AddFontFromMemoryTTF(russoone, sizeof(russoone), 28, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(russoone, sizeof(russoone), 26, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(russoone, sizeof(russoone), 26, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 8:  // Smooch Sans
            fontBold = io.Fonts->AddFontFromMemoryTTF(smoochsans, sizeof(smoochsans), 36, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(smoochsans, sizeof(smoochsans), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(smoochsans, sizeof(smoochsans), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        // ========== НОВЫЕ ШРИФТЫ ==========
        case 9:  // Verdana
            fontBold = io.Fonts->AddFontFromMemoryTTF(verdana0, sizeof(verdana0), 28, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(verdana0, sizeof(verdana0), 26, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(verdana0, sizeof(verdana0), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 10:  // Artek
            fontBold = io.Fonts->AddFontFromMemoryTTF(arteks, sizeof(arteks), 24, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(arteks, sizeof(arteks), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(arteks, sizeof(arteks), 20, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 11:  // Konstruktor
            fontBold = io.Fonts->AddFontFromMemoryTTF(konstruktor, sizeof(konstruktor), 30, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(konstruktor, sizeof(konstruktor), 24, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(konstruktor, sizeof(konstruktor), 24, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
        case 12:  // Hero
            fontBold = io.Fonts->AddFontFromMemoryTTF(hero, sizeof(hero), 32, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontMedium = io.Fonts->AddFontFromMemoryTTF(hero, sizeof(hero), 26, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            fontDesc = io.Fonts->AddFontFromMemoryTTF(hero, sizeof(hero), 22, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            break;
    }
    io.FontDefault = fontMedium;
    ImGui_ImplOpenGL3_DestroyFontsTexture();
    ImGui_ImplOpenGL3_CreateFontsTexture();
}

static void RefreshConfigList() {
    config_files.clear();
    EnsureConfigDirectory();
    DIR *dir;
    struct dirent *ent;
    if ((dir = opendir(config_dir.c_str())) != NULL) {
        while ((ent = readdir(dir)) != NULL) {
            std::string filename = ent->d_name;
            if (filename.size() > 4 && filename.substr(filename.size() - 4) == ".cfg") {
                config_files.push_back(filename);
            }
        }
        closedir(dir);
    }
}

static void SaveConfig(const std::string& name) {
    EnsureConfigDirectory();
    std::string path = config_dir + "/" + name + ".cfg";
    std::ofstream file(path);
    if (file.is_open()) {
        file << "[esp]\n";
        file << "box=" << cfg::esp::box << "\n";
        file << "box_shadow=" << cfg::esp::box_shadow << "\n";
        file << "name=" << cfg::esp::name << "\n";
        file << "health=" << cfg::esp::health << "\n";
        file << "distance=" << cfg::esp::distance << "\n";
        file << "snaplines=" << cfg::esp::snaplines << "\n";
        file << "weapon_icon=" << cfg::esp::weapon_icon << "\n";
        file << "filled_box=" << cfg::esp::filled_box << "\n";
        file << "team_check=" << cfg::esp::team_check << "\n";
        file << "box_rgb=" << cfg::esp::box_rgb << "\n";
        file << "box_rgb_speed=" << cfg::esp::box_rgb_speed << "\n";
        file << "fill_rgb=" << cfg::esp::fill_rgb << "\n";
        file << "fill_rgb_speed=" << cfg::esp::fill_rgb_speed << "\n";
        file << "snaplines_rgb=" << cfg::esp::snaplines_rgb << "\n";
        file << "snaplines_rgb_speed=" << cfg::esp::snaplines_rgb_speed << "\n";
        file << "name_rgb=" << cfg::esp::name_rgb << "\n";
        file << "name_rgb_speed=" << cfg::esp::name_rgb_speed << "\n";
        file << "health_rgb=" << cfg::esp::health_rgb << "\n";
        file << "health_rgb_speed=" << cfg::esp::health_rgb_speed << "\n";
        file << "distance_rgb=" << cfg::esp::distance_rgb << "\n";
        file << "distance_rgb_speed=" << cfg::esp::distance_rgb_speed << "\n";
        file << "weapon_rgb=" << cfg::esp::weapon_rgb << "\n";
        file << "weapon_rgb_speed=" << cfg::esp::weapon_rgb_speed << "\n";
        file << "box_type=" << cfg::esp::box_type << "\n";
        file << "snaplines_type=" << cfg::esp::snaplines_type << "\n";
        file << "fill_type=" << cfg::esp::fill_type << "\n";
        file << "box_rounding=" << cfg::esp::box_rounding << "\n";
        file << "fill_opacity=" << cfg::esp::fill_opacity << "\n";
        file << "box_col=" << cfg::esp::box_col.x << "," << cfg::esp::box_col.y << "," << cfg::esp::box_col.z << "," << cfg::esp::box_col.w << "\n";
        file << "name_col=" << cfg::esp::name_col.x << "," << cfg::esp::name_col.y << "," << cfg::esp::name_col.z << "," << cfg::esp::name_col.w << "\n";
        file << "health_col=" << cfg::esp::health_col.x << "," << cfg::esp::health_col.y << "," << cfg::esp::health_col.z << "," << cfg::esp::health_col.w << "\n";
        file << "distance_col=" << cfg::esp::distance_col.x << "," << cfg::esp::distance_col.y << "," << cfg::esp::distance_col.z << "," << cfg::esp::distance_col.w << "\n";
        file << "snaplines_col=" << cfg::esp::snaplines_col.x << "," << cfg::esp::snaplines_col.y << "," << cfg::esp::snaplines_col.z << "," << cfg::esp::snaplines_col.w << "\n";
        file << "fill_col=" << cfg::esp::fill_col.x << "," << cfg::esp::fill_col.y << "," << cfg::esp::fill_col.z << "," << cfg::esp::fill_col.w << "\n";
        file << "weapon_col=" << cfg::esp::weapon_col.x << "," << cfg::esp::weapon_col.y << "," << cfg::esp::weapon_col.z << "," << cfg::esp::weapon_col.w << "\n";
        file << "head_circle=" << cfg::esp::head_circle << "\n";
        file << "head_circle_rgb=" << cfg::esp::head_circle_rgb << "\n";
        file << "head_circle_rgb_speed=" << cfg::esp::head_circle_rgb_speed << "\n";
        file << "head_circle_col=" << cfg::esp::head_circle_col.x << "," << cfg::esp::head_circle_col.y << "," << cfg::esp::head_circle_col.z << "," << cfg::esp::head_circle_col.w << "\n";
        file << "head_circle_thickness=" << cfg::esp::head_circle_thickness << "\n";
        file << "skeleton=" << cfg::esp::skeleton << "\n";
        file << "skeleton_rgb=" << cfg::esp::skeleton_rgb << "\n";
        file << "skeleton_rgb_speed=" << cfg::esp::skeleton_rgb_speed << "\n";
        file << "skeleton_col=" << cfg::esp::skeleton_col.x << "," << cfg::esp::skeleton_col.y << "," << cfg::esp::skeleton_col.z << "," << cfg::esp::skeleton_col.w << "\n";
        file << "skeleton_thickness=" << cfg::esp::skeleton_thickness << "\n";
        file << "grenade_esp=" << cfg::esp::grenade_esp << "\n";
        file << "grenade_trail=" << cfg::esp::grenade_trail << "\n";
        file << "grenade_circle=" << cfg::esp::grenade_circle << "\n";
        file << "grenade_trail_duration=" << cfg::esp::grenade_trail_duration << "\n";
        file << "grenade_trail_thickness=" << cfg::esp::grenade_trail_thickness << "\n";
        file << "grenade_text=" << cfg::esp::grenade_text << "\n";
        file << "grenade_icon=" << cfg::esp::grenade_icon << "\n";
        file << "grenade_rgb=" << cfg::esp::grenade_rgb << "\n";
        file << "grenade_rgb_speed=" << cfg::esp::grenade_rgb_speed << "\n";
        file << "grenade_fill_circle=" << cfg::esp::grenade_fill_circle << "\n";
        file << "grenade_fill_alpha=" << cfg::esp::grenade_fill_alpha << "\n";
        file << "grenade_color=" << cfg::esp::grenade_color.x << "," << cfg::esp::grenade_color.y << "," << cfg::esp::grenade_color.z << "," << cfg::esp::grenade_color.w << "\n";
        file << "\n[settings]\n";
        file << "background=" << cfg::settings::background << "\n";
        file << "background_opacity=" << cfg::settings::background_opacity << "\n";
        file << "background_color=" << cfg::settings::background_color.x << "," << cfg::settings::background_color.y << "," << cfg::settings::background_color.z << "," << cfg::settings::background_color.w << "\n";
        file << "background_rgb=" << cfg::settings::background_rgb << "\n";
        file << "rgb_speed=" << cfg::settings::rgb_speed << "\n";
        file << "menu_effect=" << cfg::settings::menu_effect << "\n";
        file << "effect_type=" << cfg::settings::effect_type << "\n";
        file << "effect_size=" << cfg::settings::effect_size << "\n";
        file << "effect_rgb=" << cfg::settings::effect_rgb << "\n";
        file << "effect_rgb_speed=" << cfg::settings::effect_rgb_speed << "\n";
        file << "effect_color=" << cfg::settings::effect_color.x << "," << cfg::settings::effect_color.y << "," << cfg::settings::effect_color.z << "," << cfg::settings::effect_color.w << "\n";
        file << "accent_color=" << cfg::settings::accent_color.x << "," << cfg::settings::accent_color.y << "," << cfg::settings::accent_color.z << "," << cfg::settings::accent_color.w << "\n";
        file << "accent_rgb=" << cfg::settings::accent_rgb << "\n";
        file << "accent_rgb_speed=" << cfg::settings::accent_rgb_speed << "\n";
        file << "selected_font=" << selected_font << "\n";
        file << "\n[watermark]\n";
        file << "enable=" << cfg::watermark::enable << "\n";
        file << "show_fps=" << cfg::watermark::show_fps << "\n";
        file << "show_color_picker=" << cfg::watermark::show_color_picker << "\n";
        file << "text_rgb=" << cfg::watermark::text_rgb << "\n";
        file << "text_rgb_speed=" << cfg::watermark::text_rgb_speed << "\n";
        file << "stripe_rgb=" << cfg::watermark::stripe_rgb << "\n";
        file << "stripe_rgb_speed=" << cfg::watermark::stripe_rgb_speed << "\n";
        file << "text_color=" << cfg::watermark::text_color.x << "," << cfg::watermark::text_color.y << "," << cfg::watermark::text_color.z << "," << cfg::watermark::text_color.w << "\n";
        file << "bg_color=" << cfg::watermark::bg_color.x << "," << cfg::watermark::bg_color.y << "," << cfg::watermark::bg_color.z << "," << cfg::watermark::bg_color.w << "\n";
        file << "stripe_color=" << cfg::watermark::stripe_color.x << "," << cfg::watermark::stripe_color.y << "," << cfg::watermark::stripe_color.z << "," << cfg::watermark::stripe_color.w << "\n";
        file << "\n[visuals]\n";
        file << "esp_font=" << cfg::visuals::esp_font << "\n";
        file << "esp_font_size=" << cfg::visuals::esp_font_size << "\n";
        file << "\n[crosshair]\n";
        file << "enable=" << cfg::crosshair::enable << "\n";
        file << "type=" << cfg::crosshair::type << "\n";
        file << "rgb=" << cfg::crosshair::rgb << "\n";
        file << "rgb_speed=" << cfg::crosshair::rgb_speed << "\n";
        file << "color=" << cfg::crosshair::color.x << "," << cfg::crosshair::color.y << "," << cfg::crosshair::color.z << "," << cfg::crosshair::color.w << "\n";
        file << "size=" << cfg::crosshair::size << "\n";
        file << "thickness=" << cfg::crosshair::thickness << "\n";
        file << "gap=" << cfg::crosshair::gap << "\n";
        file << "device_icon=" << cfg::esp::device_icon << "\n";
        file << "device_rgb=" << cfg::esp::device_rgb << "\n";
        file << "device_rgb_speed=" << cfg::esp::device_rgb_speed << "\n";
        file << "device_col=" << cfg::esp::device_col.x << "," << cfg::esp::device_col.y << "," << cfg::esp::device_col.z << "," << cfg::esp::device_col.w << "\n";
        file << "\n[footstep]\n";
        file << "enable=" << cfg::footstep_circles << "\n";
        file << "rgb=" << cfg::footstep_circles_rgb << "\n";
        file << "rgb_speed=" << cfg::footstep_circles_rgb_speed << "\n";
        file << "color=" << cfg::footstep_circles_color.x << "," << cfg::footstep_circles_color.y << "," << cfg::footstep_circles_color.z << "," << cfg::footstep_circles_color.w << "\n";
        file << "lifetime=" << cfg::footstep_circles_lifetime << "\n";
        file << "\n[device]\n";
        file << "icon=" << cfg::esp::device_icon << "\n";
        file << "rgb=" << cfg::esp::device_rgb << "\n";
        file << "rgb_speed=" << cfg::esp::device_rgb_speed << "\n";
        file << "color=" << cfg::esp::device_col.x << "," << cfg::esp::device_col.y << "," << cfg::esp::device_col.z << "," << cfg::esp::device_col.w << "\n";
        file << "\n[aim]\n";
        file << "enabled=" << cfg::aim::enabled << "\n";
        file << "bone=" << cfg::aim::bone << "\n";
        file << "smooth=" << cfg::aim::smooth << "\n";
        file << "fov=" << cfg::aim::fov << "\n";
        file << "show_fov=" << cfg::aim::show_fov << "\n";
        file << "fov_color=" << cfg::aim::fov_color.x << "," << cfg::aim::fov_color.y << "," << cfg::aim::fov_color.z << "," << cfg::aim::fov_color.w << "\n";
        file << "visible_check=" << cfg::aim::visible_check << "\n";
        file << "fov_size=" << cfg::aim::fov_size << "\n";
        file << "fov_rgb=" << cfg::aim::fov_rgb << "\n";
        file << "fov_rgb_speed=" << cfg::aim::fov_rgb_speed << "\n";
        file << "fov_glow=" << cfg::aim::fov_glow << "\n";
        file << "ripple_enabled=" << cfg::settings::ripple_enabled << "\n";
        file << "keyboard_small=" << cfg::settings::keyboard_small << "\n";
file << "tab_anim_enabled=" << cfg::settings::tab_anim_enabled << "\n";
        file.close();
    }
}

static void LoadConfig(const std::string& name) {
    std::string path = config_dir + "/" + name;
    std::ifstream file(path);
    cfg::settings::accent_color = ImVec4(1.0f, 1.0f, 1.0f, 1.f);
    if (file.is_open()) {
        std::string line;
        std::string section;
        bool accent_color_loaded = false;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            if (line[0] == '[' && line.back() == ']') {
                section = line.substr(1, line.size() - 2);
                continue;
            }
            size_t eq_pos = line.find('=');
            if (eq_pos == std::string::npos) continue;
            std::string key = line.substr(0, eq_pos);
            std::string value = line.substr(eq_pos + 1);
            
            if (section == "esp") {
                if (key == "box") cfg::esp::box = (value == "1");
                else if (key == "box_shadow") cfg::esp::box_shadow = (value == "1");
                else if (key == "name") cfg::esp::name = (value == "1");
                else if (key == "health") cfg::esp::health = (value == "1");
                else if (key == "distance") cfg::esp::distance = (value == "1");
                else if (key == "weapon_icon") cfg::esp::weapon_icon = (value == "1");
                else if (key == "snaplines") cfg::esp::snaplines = (value == "1");
                else if (key == "filled_box") cfg::esp::filled_box = (value == "1");
                else if (key == "team_check") cfg::esp::team_check = (value == "1");
                else if (key == "box_type") cfg::esp::box_type = std::stoi(value);
                else if (key == "snaplines_type") cfg::esp::snaplines_type = std::stoi(value);
                else if (key == "fill_type") cfg::esp::fill_type = std::stoi(value);
                else if (key == "box_rounding") cfg::esp::box_rounding = std::stof(value);
                else if (key == "fill_opacity") cfg::esp::fill_opacity = std::stof(value);
                else if (key == "box_rgb") cfg::esp::box_rgb = (value == "1");
                else if (key == "box_rgb_speed") cfg::esp::box_rgb_speed = std::stof(value);
                else if (key == "fill_rgb") cfg::esp::fill_rgb = (value == "1");
                else if (key == "fill_rgb_speed") cfg::esp::fill_rgb_speed = std::stof(value);
                else if (key == "snaplines_rgb") cfg::esp::snaplines_rgb = (value == "1");
                else if (key == "snaplines_rgb_speed") cfg::esp::snaplines_rgb_speed = std::stof(value);
                else if (key == "name_rgb") cfg::esp::name_rgb = (value == "1");
                else if (key == "name_rgb_speed") cfg::esp::name_rgb_speed = std::stof(value);
                else if (key == "health_rgb") cfg::esp::health_rgb = (value == "1");
                else if (key == "health_rgb_speed") cfg::esp::health_rgb_speed = std::stof(value);
                else if (key == "distance_rgb") cfg::esp::distance_rgb = (value == "1");
                else if (key == "distance_rgb_speed") cfg::esp::distance_rgb_speed = std::stof(value);
                else if (key == "weapon_rgb") cfg::esp::weapon_rgb = (value == "1");
                else if (key == "weapon_rgb_speed") cfg::esp::weapon_rgb_speed = std::stof(value);
                else if (key == "head_circle") cfg::esp::head_circle = (value == "1");
                else if (key == "head_circle_rgb") cfg::esp::head_circle_rgb = (value == "1");
                else if (key == "head_circle_rgb_speed") cfg::esp::head_circle_rgb_speed = std::stof(value);
                else if (key == "head_circle_thickness") cfg::esp::head_circle_thickness = std::stof(value);
                else if (key == "skeleton") cfg::esp::skeleton = (value == "1");
                else if (key == "skeleton_rgb") cfg::esp::skeleton_rgb = (value == "1");
                else if (key == "skeleton_rgb_speed") cfg::esp::skeleton_rgb_speed = std::stof(value);
                else if (key == "skeleton_thickness") cfg::esp::skeleton_thickness = std::stof(value);
                else if (key == "device_icon") cfg::esp::device_icon = (value == "1");
                else if (key == "device_rgb") cfg::esp::device_rgb = (value == "1");
                else if (key == "device_rgb_speed") cfg::esp::device_rgb_speed = std::stof(value);
                else if (key == "device_col") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::esp::device_col = ImVec4(r, g, b, a);
                    }
                }
                else if (key.find("_col") != std::string::npos) {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        if (key == "box_col") cfg::esp::box_col = ImVec4(r, g, b, a);
                        else if (key == "name_col") cfg::esp::name_col = ImVec4(r, g, b, a);
                        else if (key == "health_col") cfg::esp::health_col = ImVec4(r, g, b, a);
                        else if (key == "distance_col") cfg::esp::distance_col = ImVec4(r, g, b, a);
                        else if (key == "snaplines_col") cfg::esp::snaplines_col = ImVec4(r, g, b, a);
                        else if (key == "fill_col") cfg::esp::fill_col = ImVec4(r, g, b, a);
                        else if (key == "weapon_col") cfg::esp::weapon_col = ImVec4(r, g, b, a);
                        else if (key == "head_circle_col") cfg::esp::head_circle_col = ImVec4(r, g, b, a);
                        else if (key == "skeleton_col") cfg::esp::skeleton_col = ImVec4(r, g, b, a);
                        else if (key == "grenade_esp") cfg::esp::grenade_esp = (value == "1");
                        else if (key == "grenade_trail") cfg::esp::grenade_trail = (value == "1");
                        else if (key == "grenade_circle") cfg::esp::grenade_circle = (value == "1");
                        else if (key == "grenade_trail_duration") cfg::esp::grenade_trail_duration = std::stof(value);
                        else if (key == "grenade_trail_thickness") cfg::esp::grenade_trail_thickness = std::stof(value);
                        else if (key == "grenade_text") cfg::esp::grenade_text = (value == "1");
                        else if (key == "grenade_icon") cfg::esp::grenade_icon = (value == "1");
                        else if (key == "grenade_rgb") cfg::esp::grenade_rgb = (value == "1");
                        else if (key == "grenade_rgb_speed") cfg::esp::grenade_rgb_speed = std::stof(value);
                        else if (key == "grenade_fill_circle") cfg::esp::grenade_fill_circle = (value == "1");
                        else if (key == "grenade_fill_alpha") cfg::esp::grenade_fill_alpha = std::stof(value);
                        else if (key == "grenade_color") {
                            size_t comma1 = value.find(',');
                            size_t comma2 = value.find(',', comma1 + 1);
                            size_t comma3 = value.find(',', comma2 + 1);
                            if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                                float r = std::stof(value.substr(0, comma1));
                                float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                                float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                                float a = std::stof(value.substr(comma3 + 1));
                                cfg::esp::grenade_color = ImVec4(r, g, b, a);
                            }
                        }
                    }
                }
            } else if (section == "settings") {
                if (key == "background") cfg::settings::background = (value == "1");
                else if (key == "background_opacity") cfg::settings::background_opacity = std::stof(value);
                else if (key == "background_color") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::settings::background_color = ImVec4(r, g, b, a);
                    }
                }
                else if (key == "background_rgb") cfg::settings::background_rgb = (value == "1");
                else if (key == "rgb_speed") cfg::settings::rgb_speed = std::stof(value);
                else if (key == "menu_effect") cfg::settings::menu_effect = (value == "1");
                else if (key == "effect_type") cfg::settings::effect_type = std::stoi(value);
                else if (key == "effect_size") cfg::settings::effect_size = std::stof(value);
                else if (key == "effect_rgb") cfg::settings::effect_rgb = (value == "1");
                else if (key == "effect_rgb_speed") cfg::settings::effect_rgb_speed = std::stof(value);
                else if (key == "effect_color") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::settings::effect_color = ImVec4(r, g, b, a);
                    }
                }
                else if (key == "selected_font") {
                    selected_font = std::stoi(value);
                    ReloadFonts(selected_font);
                }
                else if (key == "accent_color") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::settings::accent_color = ImVec4(r, g, b, a);
                        accent_color_loaded = true;
                    }
                }
                else if (key == "accent_rgb") cfg::settings::accent_rgb = (value == "1");
                else if (key == "accent_rgb_speed") cfg::settings::accent_rgb_speed = std::stof(value);
            } else if (section == "watermark") {
                if (key == "enable") cfg::watermark::enable = (value == "1");
                else if (key == "show_fps") cfg::watermark::show_fps = (value == "1");
                else if (key == "show_color_picker") cfg::watermark::show_color_picker = (value == "1");
                else if (key == "text_rgb") cfg::watermark::text_rgb = (value == "1");
                else if (key == "text_rgb_speed") cfg::watermark::text_rgb_speed = std::stof(value);
                else if (key == "stripe_rgb") cfg::watermark::stripe_rgb = (value == "1");
                else if (key == "stripe_rgb_speed") cfg::watermark::stripe_rgb_speed = std::stof(value);
                else if (key.find("_color") != std::string::npos) {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        if (key == "text_color") cfg::watermark::text_color = ImVec4(r, g, b, a);
                        else if (key == "bg_color") cfg::watermark::bg_color = ImVec4(r, g, b, a);
                        else if (key == "stripe_color") cfg::watermark::stripe_color = ImVec4(r, g, b, a);
                    }
                }
            } else if (section == "visuals") {
                if (key == "esp_font") cfg::visuals::esp_font = std::stoi(value);
                else if (key == "esp_font_size") cfg::visuals::esp_font_size = std::stof(value);
            } else if (section == "crosshair") {
                if (key == "enable") cfg::crosshair::enable = (value == "1");
                else if (key == "type") cfg::crosshair::type = std::stoi(value);
                else if (key == "rgb") cfg::crosshair::rgb = (value == "1");
                else if (key == "rgb_speed") cfg::crosshair::rgb_speed = std::stof(value);
                else if (key == "size") cfg::crosshair::size = std::stof(value);
                else if (key == "thickness") cfg::crosshair::thickness = std::stof(value);
                else if (key == "gap") cfg::crosshair::gap = std::stof(value);
                else if (key == "color") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::crosshair::color = ImVec4(r, g, b, a);
                    }
                }
            } else if (section == "footstep") {
                if (key == "enable") cfg::footstep_circles = (value == "1");
                else if (key == "rgb") cfg::footstep_circles_rgb = (value == "1");
                else if (key == "rgb_speed") cfg::footstep_circles_rgb_speed = std::stof(value);
                else if (key == "lifetime") cfg::footstep_circles_lifetime = std::stof(value);
                else if (key == "color") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::footstep_circles_color = ImVec4(r, g, b, a);
                    }
                }
            } else if (section == "device") {
                if (key == "icon") cfg::esp::device_icon = (value == "1");
                else if (key == "rgb") cfg::esp::device_rgb = (value == "1");
                else if (key == "rgb_speed") cfg::esp::device_rgb_speed = std::stof(value);
                else if (key == "color") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::esp::device_col = ImVec4(r, g, b, a);
                    }
                }
            } else if (section == "aim") {
                if (key == "enabled") cfg::aim::enabled = (value == "1");
                else if (key == "bone") cfg::aim::bone = std::stoi(value);
                else if (key == "smooth") cfg::aim::smooth = std::stof(value);
                else if (key == "fov") cfg::aim::fov = std::stof(value);
                else if (key == "show_fov") cfg::aim::show_fov = (value == "1");
                else if (key == "visible_check") cfg::aim::visible_check = (value == "1");
                else if (key == "fov_size") cfg::aim::fov_size = std::stof(value);
                else if (key == "fov_rgb") cfg::aim::fov_rgb = (value == "1");
                else if (key == "fov_rgb_speed") cfg::aim::fov_rgb_speed = std::stof(value);
                else if (key == "fov_glow") cfg::aim::fov_glow = std::stof(value);
                else if (key == "ripple_enabled") cfg::settings::ripple_enabled = (value == "1");
                else if (key == "keyboard_small") cfg::settings::keyboard_small = (value == "1");
                else if (key == "tab_anim_enabled") cfg::settings::tab_anim_enabled = (value == "1");
                else if (key == "fov_color") {
                    size_t comma1 = value.find(',');
                    size_t comma2 = value.find(',', comma1 + 1);
                    size_t comma3 = value.find(',', comma2 + 1);
                    if (comma1 != std::string::npos && comma2 != std::string::npos && comma3 != std::string::npos) {
                        float r = std::stof(value.substr(0, comma1));
                        float g = std::stof(value.substr(comma1 + 1, comma2 - comma1 - 1));
                        float b = std::stof(value.substr(comma2 + 1, comma3 - comma2 - 1));
                        float a = std::stof(value.substr(comma3 + 1));
                        cfg::aim::fov_color = ImVec4(r, g, b, a);
                    }
                }
            }
        }
        file.close();
        if (!accent_color_loaded) {
            cfg::settings::accent_color = ImVec4(1.0f, 1.0f, 1.0f, 1.f);
        }
    } else {
        cfg::settings::accent_color = ImVec4(1.0f, 1.0f, 1.0f, 1.f);
    }
}

static void ResetConfig() {
    cfg::esp::box = false;
    cfg::esp::box_shadow = true;
    cfg::esp::name = false;
    cfg::esp::health = false;
    cfg::esp::distance = false;
    cfg::esp::snaplines = false;
    cfg::esp::filled_box = false;
    cfg::esp::team_check = false;
    cfg::esp::weapon_icon = false;
    cfg::esp::box_type = 0;
    cfg::esp::snaplines_type = 0;
    cfg::esp::fill_type = 0;
    cfg::esp::box_rounding = 0.f;
    cfg::esp::fill_opacity = 0.4f;
    cfg::esp::box_col = ImVec4(162/255.f, 144/255.f, 225/255.f, 1.f);
    cfg::esp::name_col = ImVec4(1.f, 1.f, 1.f, 1.f);
    cfg::esp::health_col = ImVec4(162/255.f, 144/255.f, 225/255.f, 1.f);
    cfg::esp::distance_col = ImVec4(162/255.f, 144/255.f, 225/255.f, 1.f);
    cfg::esp::snaplines_col = ImVec4(1.f, 1.f, 1.f, 1.f);
    cfg::esp::fill_col = ImVec4(1.f, 1.f, 1.f, 1.f);
    cfg::esp::weapon_col = ImVec4(1.f, 1.f, 1.f, 1.f);
    cfg::esp::box_rgb = false;
    cfg::esp::box_rgb_speed = 1.0f;
    cfg::esp::fill_rgb = false;
    cfg::esp::fill_rgb_speed = 1.0f;
    cfg::esp::snaplines_rgb = false;
    cfg::esp::snaplines_rgb_speed = 1.0f;
    cfg::esp::name_rgb = false;
    cfg::esp::name_rgb_speed = 1.0f;
    cfg::esp::health_rgb = false;
    cfg::esp::health_rgb_speed = 1.0f;
    cfg::esp::distance_rgb = false;
    cfg::esp::distance_rgb_speed = 1.0f;
    cfg::esp::weapon_rgb = false;
    cfg::esp::weapon_rgb_speed = 1.0f;
    cfg::esp::head_circle = false;
    cfg::esp::head_circle_rgb = false;
    cfg::esp::head_circle_rgb_speed = 1.0f;
    cfg::esp::head_circle_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    cfg::esp::head_circle_thickness = 2.0f;
    cfg::esp::skeleton = false;
    cfg::esp::skeleton_rgb = false;
    cfg::esp::skeleton_rgb_speed = 1.0f;
    cfg::esp::skeleton_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    cfg::esp::skeleton_thickness = 1.5f;
    cfg::esp::grenade_esp = false;
cfg::esp::grenade_esp = false;
cfg::esp::grenade_trail = false;
cfg::esp::grenade_circle = false;
cfg::esp::grenade_text = true;
cfg::esp::grenade_icon = true;
cfg::esp::grenade_rgb = false;
cfg::esp::grenade_rgb_speed = 1.0f;
cfg::esp::grenade_fill_circle = false;
cfg::esp::grenade_fill_alpha = 0.3f;
cfg::esp::grenade_trail_duration = 2.0f;
cfg::esp::grenade_trail_thickness = 2.0f;
cfg::esp::grenade_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    cfg::settings::background = false;
    cfg::settings::background_opacity = 0.27f;
    cfg::settings::background_color = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    cfg::settings::background_rgb = false;
    cfg::settings::rgb_speed = 1.0f;
    cfg::settings::menu_effect = false;   
    cfg::settings::effect_type = 0;  
    cfg::settings::effect_size = 2.0f; 
    cfg::settings::effect_rgb = false;   
    cfg::settings::effect_rgb_speed = 1.0f;  
    cfg::settings::ripple_enabled   = false;
    cfg::settings::keyboard_small = false;
cfg::settings::tab_anim_enabled = false;
    cfg::settings::effect_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    cfg::settings::accent_color = ImVec4(1.0f, 1.0f, 1.0f, 1.f);
    cfg::settings::accent_rgb = false;
    cfg::settings::accent_rgb_speed = 1.0f;
    cfg::esp::device_icon = false;
cfg::esp::device_rgb = false;
cfg::esp::device_rgb_speed = 1.0f;
cfg::esp::device_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

//aim
cfg::aim::enabled = false;
cfg::aim::bone = 0;
cfg::aim::smooth = 5.0f;
cfg::aim::fov_size = 30.0f;
cfg::aim::show_fov = false;
cfg::aim::fov_rgb = false;
cfg::aim::fov_rgb_speed = 1.0f;
cfg::aim::fov_glow = 0.0f;  // ← ДОБАВИТЬ
cfg::aim::fov_color = ImVec4(1.0f, 1.0f, 1.0f, 0.3f);
// visible_check НЕ СБРАСЫВАЕМ — он всегда true

// Footstep настройки
cfg::footstep_circles = false;
cfg::footstep_circles_rgb = false;
cfg::footstep_circles_rgb_speed = 1.0f;
cfg::footstep_circles_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
cfg::footstep_circles_lifetime = 1.5f;
    
    // Watermark настройки
    cfg::watermark::enable = true;
    cfg::watermark::show_fps = false;
    cfg::watermark::show_telegram = true;
    cfg::watermark::show_time = false;
    cfg::watermark::show_color_picker = false;
    cfg::watermark::text_rgb = false;
    cfg::watermark::text_rgb_speed = 1.0f;
    cfg::watermark::stripe_rgb = false;
    cfg::watermark::stripe_rgb_speed = 1.0f;
    cfg::watermark::text_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    cfg::watermark::bg_color = ImVec4(10/255.f, 10/255.f, 15/255.f, 200/255.f);
    cfg::watermark::stripe_color = ImVec4(255/255.f, 255/255.f, 255/255.f, 1.0f);
    
    cfg::visuals::esp_font = 0;
cfg::visuals::esp_font_size = 18.0f;
ui::menu::updateESPFont();
cfg::crosshair::enable = false;
cfg::crosshair::type = 0;
cfg::crosshair::rgb = false;
cfg::crosshair::rgb_speed = 1.0f;
cfg::crosshair::color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
cfg::crosshair::size = 20.0f;
cfg::crosshair::thickness = 2.0f;
cfg::crosshair::gap = 4.0f;
    
    selected_font = 0;
    ReloadFonts(selected_font);
}

static bool CustomCheckbox(const char* label, bool* v) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;
    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
    const float square_sz = ImGui::GetFrameHeight();
    const ImVec2 pos = window->DC.CursorPos;
    const ImRect total_bb(pos, ImVec2(pos.x + square_sz + (label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f), pos.y + label_size.y + style.FramePadding.y * 2.0f));
    ImGui::ItemSize(total_bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(total_bb, id)) return false;
    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held);
    if (pressed) { *v = !(*v); ImGui::MarkItemEdited(id); }
    const ImRect check_bb(pos, ImVec2(pos.x + square_sz, pos.y + square_sz));
    ImGui::RenderNavHighlight(total_bb, id);
    window->DrawList->AddRectFilled(check_bb.Min, check_bb.Max, 
        ImGui::ColorConvertFloat4ToU32(hovered ? ImVec4(0.15f, 0.15f, 0.18f, 1.00f) : ImVec4(0.10f, 0.10f, 0.12f, 1.00f)), 4.0f);
    if (*v) {
        window->DrawList->AddRectFilled(
            ImVec2(check_bb.Min.x + 2, check_bb.Min.y + 2), 
            ImVec2(check_bb.Max.x - 2, check_bb.Max.y - 2), 
            ImGui::ColorConvertFloat4ToU32(current_accent_color), 2.0f);
    }
    window->DrawList->AddRect(check_bb.Min, check_bb.Max, ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 0.3f, 0.3f, 1.0f)), 4.0f);
    const ImVec2 label_pos = ImVec2(check_bb.Max.x + style.ItemInnerSpacing.x + 8, check_bb.Min.y + style.FramePadding.y);
    if (label_size.x > 0.0f) ImGui::RenderText(label_pos, label);
    return pressed;
}

static void drawBackground() {
    using namespace ui::menu;
    if (!cfg::settings::background || !g_showMenu) return;
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    ImVec4 color;
    if (cfg::settings::background_rgb) {
        static float rgb_timer = 0.0f;
        rgb_timer += ImGui::GetIO().DeltaTime * cfg::settings::rgb_speed;
        float r = (sinf(rgb_timer) + 1.0f) * 0.5f;
        float g = (sinf(rgb_timer + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(rgb_timer + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        color = ImVec4(r, g, b, cfg::settings::background_opacity);
    } else {
        color = cfg::settings::background_color;
        color.w = cfg::settings::background_opacity;
    }
    draw->AddRectFilled(ImVec2(0, 0), ImVec2(g_sw, g_sh), ImGui::ColorConvertFloat4ToU32(color));
}

static void drawWatermark() {
    using namespace ui::menu;
    
    if (!cfg::watermark::enable) return;
    
    update_game_fps();
    
    // Считаем масштаб относительно твоего референса
    float scale = g_sw / 2376.0f;
    
    ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
    
    std::string watermarkText = oxorany("atom4ik");
    if (cfg::watermark::show_telegram) watermarkText += oxorany(" | t.me/atom4ik_s");
    if (cfg::watermark::show_fps) {
        char fpsText[32];
        snprintf(fpsText, sizeof(fpsText), " | %.0f FPS", game_fps);
        watermarkText += fpsText;
    }
    if (cfg::watermark::show_time) {
        time_t now = time(nullptr);
        struct tm* t = localtime(&now);
        char time_str[16];
        strftime(time_str, sizeof(time_str), " | %H:%M:%S", t);
        watermarkText += time_str;
    }
    watermarkText += " | 0.39.2";
    
    const char* watermark_text = watermarkText.c_str();
    
    ImVec2 start_pos  = ImVec2(12.0f, 12.0f);
    ImVec2 padding    = ImVec2(10.0f, 6.0f);
    float stripe_height = 3.5f;
    float rounding    = 4.0f;
    
    ImVec2 text_size    = ImGui::CalcTextSize(watermark_text);
    ImVec2 top_left     = start_pos;
    ImVec2 bottom_right = ImVec2(
        start_pos.x + text_size.x + padding.x * 2.0f,
        start_pos.y + text_size.y + padding.y * 2.0f
    );
    
    // Фон
    draw_list->AddRectFilled(top_left, bottom_right,
        ImGui::ColorConvertFloat4ToU32(cfg::watermark::bg_color), rounding);
    
    // Полоска снизу
    ImVec2 stripe_start = ImVec2(top_left.x, bottom_right.y - stripe_height);
    ImU32 stripe_color;
    if (cfg::watermark::stripe_rgb) {
        static float stripe_rgb_timer = 0.0f;
        stripe_rgb_timer += ImGui::GetIO().DeltaTime * cfg::watermark::stripe_rgb_speed;
        float r = (sinf(stripe_rgb_timer) + 1.0f) * 0.5f;
        float g = (sinf(stripe_rgb_timer + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(stripe_rgb_timer + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        stripe_color = IM_COL32((int)(r*255),(int)(g*255),(int)(b*255),255);
    } else {
        stripe_color = ImGui::ColorConvertFloat4ToU32(cfg::watermark::stripe_color);
    }
    draw_list->AddRectFilled(stripe_start, bottom_right, stripe_color);
    
    // Текст
    ImU32 text_color;
    if (cfg::watermark::text_rgb) {
        static float text_rgb_timer = 0.0f;
        text_rgb_timer += ImGui::GetIO().DeltaTime * cfg::watermark::text_rgb_speed;
        float r = (sinf(text_rgb_timer) + 1.0f) * 0.5f;
        float g = (sinf(text_rgb_timer + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(text_rgb_timer + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        text_color = IM_COL32((int)(r*255),(int)(g*255),(int)(b*255),255);
    } else {
        text_color = ImGui::ColorConvertFloat4ToU32(cfg::watermark::text_color);
    }
    draw_list->AddText(
        ImVec2(start_pos.x + padding.x, start_pos.y + padding.y),
        text_color, watermark_text);
    
    // Клик по вотермарке
    ImGuiIO& io = ImGui::GetIO();
    if (io.MouseClicked[0]) {
        ImVec2 mp = io.MousePos;
        if (mp.x >= top_left.x && mp.x <= bottom_right.x &&
            mp.y >= top_left.y && mp.y <= bottom_right.y) {
            g_showMenu = !g_showMenu;
            io.MouseClicked[0] = false; // блокируем клик чтобы ImGui не перехватил
        }
    }
  }

static void drawRGBButton(bool* rgb_enabled, float* rgb_speed, const char* id) {
    using namespace ui::menu;
    float scale = getScale();
    float btn_width = 60.0f * scale;
    float btn_height = ImGui::GetFrameHeight();
    ImVec2 cursor_pos = ImGui::GetCursorScreenPos();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 btn_min = cursor_pos;
    ImVec2 btn_max = ImVec2(cursor_pos.x + btn_width, cursor_pos.y + btn_height);
    static float rgb_btn_anim = 0.0f;
    rgb_btn_anim += ImGui::GetIO().DeltaTime * 2.0f;
    if (!*rgb_enabled) {
        draw_list->AddRectFilled(btn_min, btn_max, ImGui::ColorConvertFloat4ToU32(ImVec4(0.12f, 0.12f, 0.14f, 1.0f)), 4.0f);
        const char* btn_text = "RGB";
        float text_width = ImGui::CalcTextSize(btn_text).x;
        float text_height = ImGui::GetTextLineHeight();
        draw_list->AddText(ImVec2(btn_min.x + (btn_width - text_width) * 0.5f, btn_min.y + (btn_height - text_height) * 0.5f), IM_COL32(220, 220, 220, 255), btn_text);
        draw_list->AddRect(btn_min, btn_max, ImGui::ColorConvertFloat4ToU32(ImVec4(0.3f, 0.3f, 0.3f, 1.0f)), 4.0f, 0, 1.0f);
    } else {
        float time = rgb_btn_anim;
        int segments = 5;
        float segment_width = btn_width / segments;
        for (int i = 0; i < segments; i++) {
            float hue = time + (float)i / segments;
            float r = (sinf(hue) + 1.0f) * 0.5f;
            float g = (sinf(hue + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
            float b = (sinf(hue + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
            ImVec4 segment_color = ImVec4(r, g, b, 1.0f);
            ImVec2 seg_min = ImVec2(btn_min.x + segment_width * i, btn_min.y);
            ImVec2 seg_max = ImVec2(btn_min.x + segment_width * (i + 1), btn_max.y);
            draw_list->AddRectFilled(seg_min, seg_max, ImGui::ColorConvertFloat4ToU32(segment_color));
        }
        const char* btn_text = "RGB";
        float text_width = ImGui::CalcTextSize(btn_text).x;
        float text_height = ImGui::GetTextLineHeight();
        draw_list->AddText(ImVec2(btn_min.x + (btn_width - text_width) * 0.5f, btn_min.y + (btn_height - text_height) * 0.5f), IM_COL32(255, 255, 255, 255), btn_text);
        draw_list->AddRect(btn_min, btn_max, IM_COL32(255, 255, 255, 200), 4.0f, 0, 1.5f);
    }
    ImVec2 mouse_pos = ImGui::GetIO().MousePos;
    bool is_hovered = (mouse_pos.x >= btn_min.x && mouse_pos.x <= btn_max.x && mouse_pos.y >= btn_min.y && mouse_pos.y <= btn_max.y);
    if (is_hovered) {
        if (!*rgb_enabled) {
            draw_list->AddRect(btn_min, btn_max, ImGui::ColorConvertFloat4ToU32(ImVec4(0.5f, 0.5f, 0.5f, 1.0f)), 4.0f, 0, 2.0f);
        } else {
            draw_list->AddRect(btn_min, btn_max, IM_COL32(255, 255, 255, 255), 4.0f, 0, 2.5f);
        }
    }
    if (ImGui::IsMouseClicked(0) && is_hovered) {
        *rgb_enabled = !*rgb_enabled;
    }
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + btn_width + 8.0f * scale);
}

static void drawEffect() {
    using namespace ui::menu;
    if (!cfg::settings::menu_effect || !g_showMenu) return;
    
    if (!effect_initialized) {
        static bool rand_initialized = false;
        if (!rand_initialized) {
            srand(static_cast<unsigned int>(time(NULL)));
            rand_initialized = true;
        }
        particles.clear();
        particle_speeds.clear();
        particle_sizes.clear();
        
        int particle_count = 80;
        for (int i = 0; i < particle_count; i++) {
            particles.push_back(ImVec2(static_cast<float>(rand() % static_cast<int>(g_sw)), static_cast<float>(rand() % static_cast<int>(g_sh))));
            particle_speeds.push_back(0.5f + static_cast<float>(rand() % 100) / 100.0f);
            particle_sizes.push_back(cfg::settings::effect_size + static_cast<float>(rand() % 10) / 5.0f);
        }
        effect_initialized = true;
    }
    
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    float delta_time = ImGui::GetIO().DeltaTime * 60.0f;
    float current_time = ImGui::GetTime();
    
    // Получаем цвет эффекта
    ImU32 effect_color;
    if (cfg::settings::effect_rgb) {
        static float rgb_timer = 0.0f;
        rgb_timer += ImGui::GetIO().DeltaTime * cfg::settings::effect_rgb_speed;
        float r = (sinf(rgb_timer) + 1.0f) * 0.5f;
        float g = (sinf(rgb_timer + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(rgb_timer + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        effect_color = IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), 180);
    } else {
        effect_color = ImGui::ColorConvertFloat4ToU32(cfg::settings::effect_color);
    }
    
    for (size_t i = 0; i < particles.size(); i++) {
        // Движение в зависимости от типа эффекта
        if (cfg::settings::effect_type == 0) { // Snow
            particles[i].y += particle_speeds[i] * delta_time;
            particles[i].x += sinf(current_time * 0.5f + i * 0.1f) * 0.5f;
        } else if (cfg::settings::effect_type == 1) { // Rain
            particles[i].y += particle_speeds[i] * delta_time * 2.0f;
            particles[i].x += 0.5f;
        } else if (cfg::settings::effect_type == 2) { // Heart
            particles[i].y += particle_speeds[i] * delta_time * 0.8f;
            particles[i].x += sinf(current_time * 2.0f + i) * 0.3f;
        } else if (cfg::settings::effect_type == 3) { // Star
            particles[i].y += particle_speeds[i] * delta_time * 0.6f;
            particles[i].x += cosf(current_time * 1.5f + i) * 0.4f;
        }
        
        // Сброс частиц
        if (particles[i].y > g_sh) {
            particles[i].y = -10.0f;
            particles[i].x = static_cast<float>(rand() % static_cast<int>(g_sw));
        }
        if (particles[i].x < -10.0f) particles[i].x = g_sw + 10.0f;
        if (particles[i].x > g_sw + 10.0f) particles[i].x = -10.0f;
        
        float alpha = 180.0f + sinf(current_time * 2.0f + i) * 40.0f;
        float size = particle_sizes[i];
        
        // Рисуем в зависимости от типа эффекта
        if (cfg::settings::effect_type == 0) { // Snow - круг
            draw->AddCircleFilled(particles[i], size, IM_COL32((effect_color >> 0) & 0xFF, (effect_color >> 8) & 0xFF, (effect_color >> 16) & 0xFF, (int)(alpha)));
        } else if (cfg::settings::effect_type == 1) { // Rain - линия
            draw->AddLine(particles[i], ImVec2(particles[i].x + 2, particles[i].y + size * 2), IM_COL32((effect_color >> 0) & 0xFF, (effect_color >> 8) & 0xFF, (effect_color >> 16) & 0xFF, (int)(alpha)), size);
        } else if (cfg::settings::effect_type == 2) { // Heart - сердечко
            ImVec2 pos = particles[i];
            float s = size;
            draw->AddCircleFilled(ImVec2(pos.x - s * 0.5f, pos.y - s * 0.5f), s * 0.7f, IM_COL32((effect_color >> 0) & 0xFF, (effect_color >> 8) & 0xFF, (effect_color >> 16) & 0xFF, (int)(alpha)));
            draw->AddCircleFilled(ImVec2(pos.x + s * 0.5f, pos.y - s * 0.5f), s * 0.7f, IM_COL32((effect_color >> 0) & 0xFF, (effect_color >> 8) & 0xFF, (effect_color >> 16) & 0xFF, (int)(alpha)));
            draw->AddTriangleFilled(ImVec2(pos.x - s, pos.y - s * 0.2f), ImVec2(pos.x + s, pos.y - s * 0.2f), ImVec2(pos.x, pos.y + s), IM_COL32((effect_color >> 0) & 0xFF, (effect_color >> 8) & 0xFF, (effect_color >> 16) & 0xFF, (int)(alpha)));
        } else if (cfg::settings::effect_type == 3) { // Star - звезда
            for (int j = 0; j < 5; j++) {
                float angle = j * 72.0f * 3.14159f / 180.0f;
                float x1 = particles[i].x + cosf(angle) * size;
                float y1 = particles[i].y + sinf(angle) * size;
                float x2 = particles[i].x + cosf(angle + 144.0f * 3.14159f / 180.0f) * size * 0.5f;
                float y2 = particles[i].y + sinf(angle + 144.0f * 3.14159f / 180.0f) * size * 0.5f;
                draw->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), IM_COL32((effect_color >> 0) & 0xFF, (effect_color >> 8) & 0xFF, (effect_color >> 16) & 0xFF, (int)(alpha)), size * 0.3f);
            }
        }
    }
}

static void updateAccentColor() {
    using namespace ui::menu;
    if (cfg::settings::accent_rgb) {
        static float accent_rgb_timer = 0.0f;
        accent_rgb_timer += ImGui::GetIO().DeltaTime * cfg::settings::accent_rgb_speed;
        float r = (sinf(accent_rgb_timer) + 1.0f) * 0.5f;
        float g = (sinf(accent_rgb_timer + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(accent_rgb_timer + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        current_accent_color = ImVec4(r, g, b, 1.0f);
    } else {
        current_accent_color = cfg::settings::accent_color;
    }
}

static void updateESPPreviewRGB() {
    using namespace ui::menu;
    float time = ImGui::GetTime();
    if (cfg::esp::box_rgb) {
        float r = (sinf(time * cfg::esp::box_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::box_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::box_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        box_col_preview = ImVec4(r, g, b, cfg::esp::box_col.w);
    } else { box_col_preview = cfg::esp::box_col; }
    if (cfg::esp::fill_rgb) {
        float r = (sinf(time * cfg::esp::fill_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::fill_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::fill_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        fill_col_preview = ImVec4(r, g, b, cfg::esp::fill_col.w);
    } else { fill_col_preview = cfg::esp::fill_col; }
    if (cfg::esp::snaplines_rgb) {
        float r = (sinf(time * cfg::esp::snaplines_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::snaplines_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::snaplines_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        snaplines_col_preview = ImVec4(r, g, b, cfg::esp::snaplines_col.w);
    } else { snaplines_col_preview = cfg::esp::snaplines_col; }
    if (cfg::esp::name_rgb) {
        float r = (sinf(time * cfg::esp::name_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::name_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::name_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        name_col_preview = ImVec4(r, g, b, cfg::esp::name_col.w);
    } else { name_col_preview = cfg::esp::name_col; }
    if (cfg::esp::health_rgb) {
        float r = (sinf(time * cfg::esp::health_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::health_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::health_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        health_col_preview = ImVec4(r, g, b, cfg::esp::health_col.w);
    } else { health_col_preview = cfg::esp::health_col; }
    if (cfg::esp::distance_rgb) {
        float r = (sinf(time * cfg::esp::distance_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::distance_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::distance_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        distance_col_preview = ImVec4(r, g, b, cfg::esp::distance_col.w);
    } else { distance_col_preview = cfg::esp::distance_col; }
    if (cfg::esp::weapon_rgb) {
        float r = (sinf(time * cfg::esp::weapon_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::weapon_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::weapon_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        weapon_col_preview = ImVec4(r, g, b, cfg::esp::weapon_col.w);
    } else { weapon_col_preview = cfg::esp::weapon_col; }
}

static void drawESPPreview() {
    using namespace ui::menu;
    if (!show_esp_preview || !g_showMenu) {
        esp_preview_alpha = 0.0f;
        return;
    }
    float targetAlpha = 1.0f;
    float speed = 20.0f * ImGui::GetIO().DeltaTime;  // ← было 8.0f
    if (esp_preview_alpha < targetAlpha) {
        esp_preview_alpha = (esp_preview_alpha + speed > targetAlpha) ? targetAlpha : esp_preview_alpha + speed;
    }
    if (esp_preview_alpha < 0.01f) return;
    float scale = getScale();
    float previewWidth = 400.0f * scale;
    float previewHeight = 500.0f * scale;
    if (esp_preview_pos.x == 0 && esp_preview_pos.y == 0) {
        esp_preview_pos = ImVec2(g_menuPos.x + 470.0f * scale, g_menuPos.y);
    }
    ImGui::SetNextWindowPos(esp_preview_pos, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(previewWidth, previewHeight), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.08f, 0.08f, 0.10f, 0.95f * esp_preview_alpha));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::Begin("ESP Preview", &show_esp_preview, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();
        ImVec2 window_pos = ImGui::GetWindowPos();
        esp_preview_pos = window_pos;
        draw->AddText(ImVec2(window_pos.x + 15*scale, window_pos.y + 15*scale), ImGui::ColorConvertFloat4ToU32(current_accent_color), "ESP Preview");
        ImVec2 center = ImVec2(window_pos.x + previewWidth/2, window_pos.y + previewHeight/2);
        float boxWidth = 100.0f * scale;
        float boxHeight = 200.0f * scale;
        ImVec2 boxMin(center.x - boxWidth/2, center.y - boxHeight/2);
        ImVec2 boxMax(center.x + boxWidth/2, center.y + boxHeight/2);
        ImVec4 box_color = box_col_preview;
        ImVec4 fill_color = fill_col_preview;
        ImVec4 name_color = name_col_preview;
        ImVec4 health_color = health_col_preview;
        ImVec4 dist_color = distance_col_preview;
        ImVec4 snap_color = snaplines_col_preview;
        ImVec4 weapon_color = weapon_col_preview;
        if (cfg::esp::snaplines) {
            float cx = (boxMin.x + boxMax.x) * 0.5f;
            ImVec2 target, start;
            switch (cfg::esp::snaplines_type) {
                case 0: target = ImVec2(cx, boxMax.y); start = ImVec2(window_pos.x + previewWidth/2, window_pos.y + previewHeight); break;
                case 1: target = ImVec2(cx, boxMin.y); start = ImVec2(window_pos.x + previewWidth/2, window_pos.y); break;
                case 2: target = ImVec2(cx, (boxMin.y + boxMax.y) * 0.5f); start = ImVec2(window_pos.x + previewWidth/2, window_pos.y + previewHeight/2); break;
            }
            draw->AddLine(start, target, IM_COL32(0, 0, 0, (int)(180 * esp_preview_alpha)), 2.f);
            draw->AddLine(start, target, ImGui::ColorConvertFloat4ToU32(snap_color), 1.f);
        }
        if (cfg::esp::filled_box) {
            int r = static_cast<int>(fill_color.x * 255);
            int g = static_cast<int>(fill_color.y * 255);
            int b = static_cast<int>(fill_color.z * 255);
            int alpha = static_cast<int>(cfg::esp::fill_opacity * 255 * esp_preview_alpha);
            if (cfg::esp::fill_type == 0) {
                draw->AddRectFilled(boxMin, boxMax, IM_COL32(r, g, b, alpha));
            } else {
                draw->AddRectFilledMultiColor(boxMin, boxMax, IM_COL32(r, g, b, 0), IM_COL32(r, g, b, 0), IM_COL32(r, g, b, alpha), IM_COL32(r, g, b, alpha));
            }
        }
        if (cfg::esp::box) {
            ImU32 box_col = IM_COL32((int)(box_color.x*255), (int)(box_color.y*255), (int)(box_color.z*255), (int)(255*esp_preview_alpha));
            if (cfg::esp::box_type == 0) {
                draw->AddRect(ImVec2(boxMin.x + 2.f, boxMin.y + 2.f), ImVec2(boxMax.x + 2.f, boxMax.y + 2.f), IM_COL32(0, 0, 0, (int)(100 * esp_preview_alpha)), cfg::esp::box_rounding, 0, 2.f);
                draw->AddRect(ImVec2(boxMin.x - 1.f, boxMin.y - 1.f), ImVec2(boxMax.x + 1.f, boxMax.y + 1.f), IM_COL32(0, 0, 0, (int)(180 * esp_preview_alpha)), cfg::esp::box_rounding, 0, 1.f);
                draw->AddRect(boxMin, boxMax, box_col, cfg::esp::box_rounding, 0, 1.f);
            } else {
                float corner_len = 25.0f * scale;
                float cr = std::min(cfg::esp::box_rounding * scale, corner_len * 0.5f);
                ImU32 box_col_shadow1 = IM_COL32(0, 0, 0, (int)(100 * esp_preview_alpha));
                ImU32 box_col_shadow2 = IM_COL32(0, 0, 0, (int)(180 * esp_preview_alpha));
                auto draw_corner = [&](float cx, float cy, float dx, float dy) {
                    ImVec2 corner_center(cx + dx * cr, cy + dy * cr);
                    float angle_start, angle_end;
                    if (dx > 0 && dy > 0) { angle_start = 3.14159265f; angle_end = 4.71238898f; }
                    else if (dx < 0 && dy > 0) { angle_start = 4.71238898f; angle_end = 6.28318530f; }
                    else if (dx > 0 && dy < 0) { angle_start = 1.57079632f; angle_end = 3.14159265f; }
                    else { angle_start = 0.f; angle_end = 1.57079632f; }
                    draw->PathArcTo(ImVec2(corner_center.x + 2.f, corner_center.y + 2.f), cr, angle_start, angle_end, 8);
                    draw->PathStroke(box_col_shadow1, 0, 2.f);
                    draw->AddLine(ImVec2(cx + dx * cr + 2.f, cy + 2.f), ImVec2(cx + dx * corner_len + 2.f, cy + 2.f), box_col_shadow1, 2.f);
                    draw->AddLine(ImVec2(cx + 2.f, cy + dy * cr + 2.f), ImVec2(cx + 2.f, cy + dy * corner_len + 2.f), box_col_shadow1, 2.f);
                    draw->PathArcTo(corner_center, cr, angle_start, angle_end, 8);
                    draw->PathStroke(box_col_shadow2, 0, 1.f);
                    draw->AddLine(ImVec2(cx + dx * cr, cy), ImVec2(cx + dx * corner_len, cy), box_col_shadow2, 1.f);
                    draw->AddLine(ImVec2(cx, cy + dy * cr), ImVec2(cx, cy + dy * corner_len), box_col_shadow2, 1.f);
                    draw->PathArcTo(corner_center, cr, angle_start, angle_end, 8);
                    draw->PathStroke(box_col, 0, 1.f);
                    draw->AddLine(ImVec2(cx + dx * cr, cy), ImVec2(cx + dx * corner_len, cy), box_col, 1.f);
                    draw->AddLine(ImVec2(cx, cy + dy * cr), ImVec2(cx, cy + dy * corner_len), box_col, 1.f);
                };
                draw_corner(boxMin.x, boxMin.y, 1, 1);
                draw_corner(boxMax.x, boxMin.y, -1, 1);
                draw_corner(boxMin.x, boxMax.y, 1, -1);
                draw_corner(boxMax.x, boxMax.y, -1, -1);
            }
        }
        if (cfg::esp::health) {
            float box_h = boxMax.y - boxMin.y;
            float health_percent = 0.8f;
            float bx = boxMin.x - 12.0f * scale;
            float bw = 6.0f * scale;
            float fh = box_h * health_percent;
            float fill_top = boxMax.y - fh;
            draw->AddRectFilled(ImVec2(bx - 2.f, boxMin.y - 2.f), ImVec2(bx + bw + 2.f, boxMax.y + 2.f), IM_COL32(0, 0, 0, (int)(120 * esp_preview_alpha)), 1.f);
            draw->AddRectFilled(ImVec2(bx - 1.f, boxMin.y - 1.f), ImVec2(bx + bw + 1.f, boxMax.y + 1.f), IM_COL32(0, 0, 0, (int)(200 * esp_preview_alpha)), 0.f);
            draw->AddRect(ImVec2(bx - 1.f, boxMin.y - 1.f), ImVec2(bx + bw + 1.f, boxMax.y + 1.f), IM_COL32(30, 30, 30, (int)(255 * esp_preview_alpha)), 0, 0, 1.f);
            ImU32 col_top = IM_COL32((int)(health_color.x*255), (int)(health_color.y*255), (int)(health_color.z*255), (int)(255*esp_preview_alpha));
            ImU32 col_bot = IM_COL32((int)(health_color.x*180), (int)(health_color.y*180), (int)(health_color.z*180), (int)(255*esp_preview_alpha));
            if (fh > 1.f) {
                draw->AddRectFilledMultiColor(ImVec2(bx, fill_top), ImVec2(bx + bw, boxMax.y), col_top, col_top, col_bot, col_bot);
            }
        }
if (cfg::esp::name) {
    ImU32 name_col = IM_COL32((int)(name_color.x*255), (int)(name_color.y*255), (int)(name_color.z*255), (int)(255*esp_preview_alpha));
    const char* name = "привет ^_^";
    float fontSize = cfg::visuals::esp_font_size * scale;
    ImVec2 textSize = espFont->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, name);
    float textX = center.x - textSize.x/2;
    float textY = boxMin.y - textSize.y - 8.0f * scale;
    
    draw->AddText(espFont, fontSize, ImVec2(textX, textY), name_col, name);
}
if (cfg::esp::distance) {
    ImU32 dist_col = IM_COL32((int)(dist_color.x*255), (int)(dist_color.y*255), (int)(dist_color.z*255), (int)(255*esp_preview_alpha));
    const char* dist = "15m";
    float fontSize = cfg::visuals::esp_font_size * scale;

    draw->AddText(espFont, fontSize, ImVec2(boxMax.x + 10.0f * scale, boxMin.y + 25.0f * scale), dist_col, dist);
}
        if (cfg::esp::weapon_icon) {
            const char* icon = "b";
            float cx = (boxMin.x + boxMax.x) * 0.5f;
            float weaponY = boxMax.y + 8.0f * scale;
            ImVec2 textSize = weapon->CalcTextSizeA(40.0f * scale, FLT_MAX, 0.0f, icon);
            ImVec2 textPos(cx - textSize.x * 0.5f, weaponY);
            ImU32 weap_col = IM_COL32((int)(weapon_color.x*255), (int)(weapon_color.y*255), (int)(weapon_color.z*255), (int)(255*esp_preview_alpha));
            draw->AddText(weapon, 40.0f * scale, ImVec2(textPos.x + 1.f, textPos.y + 1.f), IM_COL32(0, 0, 0, (int)(180 * esp_preview_alpha)), icon);
            draw->AddText(weapon, 40.0f * scale, textPos, weap_col, icon);
        }
        if (cfg::esp::device_icon) {
    // Рисуем иконку устройства
    ImU32 device_color;
    if (cfg::esp::device_rgb) {
        float time = ImGui::GetTime();
        float r = (sinf(time * cfg::esp::device_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::device_rgb_speed + 2.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::device_rgb_speed + 4.0f) + 1.0f) * 0.5f;
        device_color = IM_COL32(r * 255, g * 255, b * 255, (int)(255 * esp_preview_alpha));
    } else {
        device_color = IM_COL32(
            cfg::esp::device_col.x * 255,
            cfg::esp::device_col.y * 255,
            cfg::esp::device_col.z * 255,
            (int)(255 * esp_preview_alpha)
        );
    }
    
    // Android иконка для preview
    static unsigned int preview_android_tex = 0;
    if (preview_android_tex == 0) {
        preview_android_tex = loadTextureFromMemoryPreview(androidd_png, androidd_size);
    }
    
    float iconSize = 25.0f * scale;
    ImVec2 iconPos(boxMax.x + 5.0f, boxMin.y);
    draw->AddImage((void*)(intptr_t)preview_android_tex,
                   ImVec2(iconPos.x, iconPos.y),
                   ImVec2(iconPos.x + iconSize, iconPos.y + iconSize),
                   ImVec2(0, 0), ImVec2(1, 1), device_color);
}
        if (cfg::esp::head_circle) {
            ImU32 circle_color;
            if (cfg::esp::head_circle_rgb) {
                float time = ImGui::GetTime();
                float r = (sinf(time * cfg::esp::head_circle_rgb_speed) + 1.0f) * 0.5f;
                float g = (sinf(time * cfg::esp::head_circle_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
                float b = (sinf(time * cfg::esp::head_circle_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
                circle_color = IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), (int)(255 * esp_preview_alpha));
            } else {
                circle_color = IM_COL32((int)(cfg::esp::head_circle_col.x * 255), (int)(cfg::esp::head_circle_col.y * 255), (int)(cfg::esp::head_circle_col.z * 255), (int)(255 * esp_preview_alpha));
            }
            ImVec2 circlePos(center.x, boxMin.y + 10.0f * scale);
            draw->AddCircle(circlePos, 15.0f * scale, circle_color, 0, cfg::esp::head_circle_thickness * scale);
        }
        if (cfg::esp::skeleton) {
            ImU32 skeleton_color;
            if (cfg::esp::skeleton_rgb) {
                float time = ImGui::GetTime();
                float r = (sinf(time * cfg::esp::skeleton_rgb_speed) + 1.0f) * 0.5f;
                float g = (sinf(time * cfg::esp::skeleton_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
                float b = (sinf(time * cfg::esp::skeleton_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
                skeleton_color = IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), (int)(255 * esp_preview_alpha));
            } else {
                skeleton_color = IM_COL32((int)(cfg::esp::skeleton_col.x * 255), (int)(cfg::esp::skeleton_col.y * 255), (int)(cfg::esp::skeleton_col.z * 255), (int)(255 * esp_preview_alpha));
            }
            float thickness = cfg::esp::skeleton_thickness * scale;
            float headX = center.x;
            float headY = boxMin.y + 5.0f * scale;
            float neckY = headY + 20.0f * scale;
            float shoulderY = neckY + 5.0f * scale;
            float pelvisY = shoulderY + 75.0f * scale;
            float leftShoulderX = headX - 22.0f * scale;
            float rightShoulderX = headX + 22.0f * scale;
            float elbowY = shoulderY + 35.0f * scale;
            float handY = elbowY + 30.0f * scale;
            float leftHandX = leftShoulderX - 15.0f * scale;
            float rightHandX = rightShoulderX + 15.0f * scale;
            float kneeY = pelvisY + 35.0f * scale;
            float footY = kneeY + 35.0f * scale;
            float leftFootX = headX - 18.0f * scale;
            float rightFootX = headX + 18.0f * scale;
            draw->AddLine(ImVec2(headX, neckY), ImVec2(headX, pelvisY), skeleton_color, thickness);
            draw->AddLine(ImVec2(headX, headY + 15.0f * scale), ImVec2(headX, neckY), skeleton_color, thickness);
            draw->AddLine(ImVec2(leftShoulderX, shoulderY), ImVec2(rightShoulderX, shoulderY), skeleton_color, thickness);
            draw->AddLine(ImVec2(leftShoulderX, shoulderY), ImVec2(leftShoulderX - 12.0f * scale, elbowY), skeleton_color, thickness);
            draw->AddLine(ImVec2(leftShoulderX - 12.0f * scale, elbowY), ImVec2(leftHandX, handY), skeleton_color, thickness);
            draw->AddLine(ImVec2(rightShoulderX, shoulderY), ImVec2(rightShoulderX + 12.0f * scale, elbowY), skeleton_color, thickness);
            draw->AddLine(ImVec2(rightShoulderX + 12.0f * scale, elbowY), ImVec2(rightHandX, handY), skeleton_color, thickness);
            draw->AddLine(ImVec2(headX, pelvisY), ImVec2(headX - 12.0f * scale, pelvisY + 5.0f * scale), skeleton_color, thickness);
            draw->AddLine(ImVec2(headX, pelvisY), ImVec2(headX + 12.0f * scale, pelvisY + 5.0f * scale), skeleton_color, thickness);
            draw->AddLine(ImVec2(headX - 12.0f * scale, pelvisY + 5.0f * scale), ImVec2(leftFootX - 5.0f * scale, kneeY), skeleton_color, thickness);
            draw->AddLine(ImVec2(leftFootX - 5.0f * scale, kneeY), ImVec2(leftFootX, footY), skeleton_color, thickness);
            draw->AddLine(ImVec2(headX + 12.0f * scale, pelvisY + 5.0f * scale), ImVec2(rightFootX + 5.0f * scale, kneeY), skeleton_color, thickness);
            draw->AddLine(ImVec2(rightFootX + 5.0f * scale, kneeY), ImVec2(rightFootX, footY), skeleton_color, thickness);
        }
    }
    ImGui::End();
    ImGui::PopStyleVar(1);
    ImGui::PopStyleColor(1);
}

static void drawSystemInfo() {
    using namespace ui::menu;
    if (!show_system_info || !g_showMenu) {
        system_info_alpha = 0.0f;
        return;
    }
    
    update_game_fps();
    
    float targetAlpha = 1.0f;
    float speed = 20.0f * ImGui::GetIO().DeltaTime;
    if (system_info_alpha < targetAlpha) {
        system_info_alpha = (system_info_alpha + speed > targetAlpha) ? targetAlpha : system_info_alpha + speed;
    }
    if (system_info_alpha < 0.01f) return;
    
    float scale = getScale();
    float infoWidth = 350.0f * scale;
    float infoHeight = 230.0f * scale;
    
    if (system_info_pos.x == 0 && system_info_pos.y == 0) {
        system_info_pos = ImVec2(g_menuPos.x + 470.0f * scale, g_menuPos.y + 220.0f * scale);
    }
    
    ImGui::SetNextWindowPos(system_info_pos, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(infoWidth, infoHeight), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.08f, 0.08f, 0.10f, 0.95f * system_info_alpha));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(15, 15));
    
    ImGui::Begin("System Info", &show_system_info, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);
    {
        system_info_pos = ImGui::GetWindowPos();
        
        // Андроид версия
        static char android_version[64] = "Unknown";
        static bool android_checked = false;
        if (!android_checked) {
            FILE* fp = popen("getprop ro.build.version.release", "r");
            if (fp) {
                fgets(android_version, sizeof(android_version), fp);
                android_version[strcspn(android_version, "\n")] = 0;
                pclose(fp);
            }
            android_checked = true;
        }
        
        // Получение процента батареи
        static int battery_level = 0;
        static bool battery_checked = false;
        if (!battery_checked) {
            FILE* fp = popen("cat /sys/class/power_supply/battery/capacity", "r");
            if (fp) {
                char batt[16] = {0};
                fgets(batt, sizeof(batt), fp);
                battery_level = atoi(batt);
                pclose(fp);
            }
            battery_checked = true;
        }
        
        // Обновляем батарею раз в 30 секунд
        static float last_battery_update = 0.0f;
        float current_time = ImGui::GetTime();
        if (current_time - last_battery_update >= 30.0f) {
            FILE* fp = popen("cat /sys/class/power_supply/battery/capacity", "r");
            if (fp) {
                char batt[16] = {0};
                fgets(batt, sizeof(batt), fp);
                battery_level = atoi(batt);
                pclose(fp);
            }
            last_battery_update = current_time;
        }
        
        // Время
        static float last_time_update = 0.0f;
        static char time_str[64] = "00:00:00";
        if (current_time - last_time_update >= 1.0f) {
            time_t now = time(nullptr);
            struct tm* t = localtime(&now);
            strftime(time_str, sizeof(time_str), "%H:%M:%S", t);
            last_time_update = current_time;
        }
        
        ImGui::TextColored(current_accent_color, "System Information");
        ImGui::Separator();
        ImGui::Spacing();
        
        // Status - зелёным
        ImGui::Text("Status:");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0, 255, 0, 255), " Undetected");
        
        // Screen
        ImGui::Text("Screen: %.0f x %.0f", g_sw, g_sh);
        
        // FPS
        ImGui::Text("FPS: %.0f", game_fps);
        
        // Android
        ImGui::Text("Android: %s", android_version);
        
        // Time
        ImGui::Text("Time: %s", time_str);
        
        // Battery
        ImGui::Text("Battery: ");
        ImGui::SameLine();
        
        // Цвет батареи в зависимости от процента
        ImVec4 battery_color;
        if (battery_level >= 50) battery_color = ImVec4(0, 255, 0, 255);      // зелёный
        else if (battery_level >= 20) battery_color = ImVec4(255, 255, 0, 255); // жёлтый
        else battery_color = ImVec4(255, 0, 0, 255);                            // красный
        
        ImGui::TextColored(battery_color, "%d%%", battery_level);
    }
    ImGui::End();
    
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(1);
}

static void DrawRecorderWindow() {
    if (!show_recorder_window) return;

    // --- Логика таймера ---
    bool recording = g_recorder.IsRecording();
    static float timer = 0.0f;
    static float lastTime = 0.0f;
    float now = ImGui::GetTime();
    if (recording) timer += now - lastTime;
    lastTime = now;
    int minutes = (int)timer / 60;
    int seconds = (int)timer % 60;

    char titleBuffer[64];
    snprintf(titleBuffer, sizeof(titleBuffer), "Recorder | %02d:%02d###RecorderWindow", minutes, seconds);
    
    // 1. Цвета фона 
    ImVec4 menuBg = ImVec4(0.07f, 0.07f, 0.09f, 0.95f); 
    ImGui::PushStyleColor(ImGuiCol_WindowBg, menuBg);
    ImGui::PushStyleColor(ImGuiCol_TitleBg, menuBg);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, menuBg);
    
    // 2. Цвета границ (Border)
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.20f, 0.20f, 0.23f, 1.0f));
    
    // 3. Скругления и обводка
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f); 
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f); 
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 12));
    
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoCollapse | 
                                    ImGuiWindowFlags_NoResize | 
                                    ImGuiWindowFlags_NoScrollbar | 
                                    ImGuiWindowFlags_AlwaysAutoResize;

    ImGui::Begin(titleBuffer, NULL, window_flags);

    // --- СТИЛЬ КНОПОК ---
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.05f, 0.05f, 0.07f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.12f, 0.12f, 0.15f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.03f, 0.03f, 0.05f, 1.0f));
    
    // Кнопки
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 20.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f); // Обводка 

    ImVec2 buttonSize = ImVec2(180, 38);

    if (ImGui::Button("Screen", buttonSize)) {
        g_recorder.TakeScreenshot();
    }

    ImGui::Spacing();

    if (recording) {
        if (ImGui::Button("Stop", buttonSize)) {
            g_recorder.StopRecording();
            timer = 0.0f;
        }
    } else {
        if (ImGui::Button("Rec", buttonSize)) {
            g_recorder.StartRecording();
        }
    }


    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3); 
    
    ImGui::End();

    ImGui::PopStyleVar(3); 
    ImGui::PopStyleColor(4);
}

static void DrawAimbotWindow() {
    if (!show_aimbot_window) return;

    ImVec4 menuBg = ImVec4(0.07f, 0.07f, 0.09f, 0.95f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, menuBg);
    ImGui::PushStyleColor(ImGuiCol_TitleBg, menuBg);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, menuBg);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.20f, 0.20f, 0.23f, 1.0f));
    
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 12));
    
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoCollapse | 
                                    ImGuiWindowFlags_NoResize | 
                                    ImGuiWindowFlags_NoScrollbar | 
                                    ImGuiWindowFlags_AlwaysAutoResize;
    
    ImGui::Begin("Aimbot###AimbotWindow", NULL, window_flags);
    
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.05f, 0.05f, 0.07f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.12f, 0.12f, 0.15f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.03f, 0.03f, 0.05f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 20.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    
    ImVec2 buttonSize = ImVec2(180, 38);
    
    if (cfg::aim::enabled) {
        if (ImGui::Button("Aimbot [ON]", buttonSize)) {
            cfg::aim::enabled = false;
        }
    } else {
        if (ImGui::Button("Aimbot [OFF]", buttonSize)) {
            cfg::aim::enabled = true;
        }
    }
    
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
    
    ImGui::End();
    
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(4);
}

static void drawVisualsTab(float scale) {
    using namespace ui::menu;
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.12f, 0.14f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.18f, 0.22f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.22f, 0.22f, 0.26f, 1.00f));
    if (ImGui::Button(show_esp_preview ? "ESP Preview [ON]" : "ESP Preview [OFF]", ImVec2(150 * scale, 30 * scale))) {
        show_esp_preview = !show_esp_preview;
    }
    ImGui::PopStyleColor(3);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Show/hide ESP preview");
    ImGui::Spacing();
ImGui::Text("ESP Settings");
ImGui::Separator();
ImGui::Spacing();

//Box ESP
CustomCheckbox(oxorany("Box ESP"), &cfg::esp::box);
if (cfg::esp::box) {
    ImGui::SameLine(120 * scale);
    ImGui::ColorEdit4("##boxcolor", &cfg::esp::box_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    ImGui::SameLine(150 * scale);
    drawRGBButton(&cfg::esp::box_rgb, &cfg::esp::box_rgb_speed, "boxrgb");
    if (cfg::esp::box_rgb) {
        ImGui::SameLine(220 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(270 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##boxrgbspeed", &cfg::esp::box_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    
    // Кнопка Shadow (тень)
    ImGui::Spacing();
    ImGui::Indent(30 * scale);
    CustomCheckbox("Shadow", &cfg::esp::box_shadow);
    ImGui::Unindent(30 * scale);
    
    ImGui::Spacing();
    ImGui::Indent(30 * scale);
    ImGui::Text("Box Type:");
    ImGui::SameLine(120 * scale);
    ImGui::PushItemWidth(150 * scale);
    const char* box_types[] = { "Full", "Corner" };
    ImGui::Combo("##boxtype", &cfg::esp::box_type, box_types, 2);
    ImGui::PopItemWidth();
    ImGui::Text("Rounding:");
    ImGui::SameLine(120 * scale);
    ImGui::PushItemWidth(150 * scale);
    ImGui::SliderFloat("##boxrounding", &cfg::esp::box_rounding, 0.0f, 10.0f, "%.1f");
    ImGui::PopItemWidth();
    ImGui::SameLine(280 * scale);
    ImGui::Text("%.1f", cfg::esp::box_rounding);
    ImGui::Unindent(30 * scale);
}
    ImGui::Spacing();
    CustomCheckbox("Fill Box", &cfg::esp::filled_box);
    if (cfg::esp::filled_box) {
        ImGui::SameLine(120 * scale);
        ImGui::ColorEdit4("##fillcolor", &cfg::esp::fill_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(150 * scale);
        drawRGBButton(&cfg::esp::fill_rgb, &cfg::esp::fill_rgb_speed, "fillrgb");
        if (cfg::esp::fill_rgb) {
            ImGui::SameLine(220 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(270 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##fillrgbspeed", &cfg::esp::fill_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
        ImGui::Spacing();
        ImGui::Indent(30 * scale);
        ImGui::Text("Fill Type:");
        ImGui::SameLine(120 * scale);
        ImGui::PushItemWidth(150 * scale);
        const char* fill_types[] = { "Default", "Plut" };
        ImGui::Combo("##filltype", &cfg::esp::fill_type, fill_types, 2);
        ImGui::PopItemWidth();
        ImGui::Text("Opacity:");
        ImGui::SameLine(120 * scale);
        ImGui::PushItemWidth(150 * scale);
        ImGui::SliderFloat("##fillopacity", &cfg::esp::fill_opacity, 0.0f, 1.0f, "%.2f");
        ImGui::PopItemWidth();
        ImGui::SameLine(280 * scale);
        ImGui::Text("%.0f%%", cfg::esp::fill_opacity * 100.0f);
        ImGui::Unindent(30 * scale);
    }
    ImGui::Spacing();
    CustomCheckbox("Snaplines", &cfg::esp::snaplines);
    if (cfg::esp::snaplines) {
        ImGui::SameLine(125 * scale);
        ImGui::ColorEdit4("##snaplinescolor", &cfg::esp::snaplines_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(155 * scale);
        drawRGBButton(&cfg::esp::snaplines_rgb, &cfg::esp::snaplines_rgb_speed, "snaplinesrgb");
        if (cfg::esp::snaplines_rgb) {
            ImGui::SameLine(220 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(270 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##snaplinesrgbspeed", &cfg::esp::snaplines_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
        ImGui::Spacing();
        ImGui::Indent(30 * scale);
        ImGui::Text("Line Type:");
        ImGui::SameLine(120 * scale);
        ImGui::PushItemWidth(150 * scale);
        const char* line_types[] = { "Bottom", "Top", "Crosshair" };
        ImGui::Combo("##linetype", &cfg::esp::snaplines_type, line_types, 3);
        ImGui::PopItemWidth();
        ImGui::Unindent(30 * scale);
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    CustomCheckbox("Nicknames", &cfg::esp::name);
    if (cfg::esp::name) {
        ImGui::SameLine(130 * scale);
        ImGui::ColorEdit4("##namecolor", &cfg::esp::name_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(160 * scale);
        drawRGBButton(&cfg::esp::name_rgb, &cfg::esp::name_rgb_speed, "namergb");
        if (cfg::esp::name_rgb) {
            ImGui::SameLine(230 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(280 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##namergbspeed", &cfg::esp::name_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
    }
    ImGui::Spacing();
    CustomCheckbox("Health Bar", &cfg::esp::health);
    if (cfg::esp::health) {
        ImGui::SameLine(130 * scale);
        ImGui::ColorEdit4("##healthcolor", &cfg::esp::health_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(160 * scale);
        drawRGBButton(&cfg::esp::health_rgb, &cfg::esp::health_rgb_speed, "healthrgb");
        if (cfg::esp::health_rgb) {
            ImGui::SameLine(230 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(280 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##healthrgbspeed", &cfg::esp::health_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
    }
    ImGui::Spacing();
    CustomCheckbox("Distance", &cfg::esp::distance);
    if (cfg::esp::distance) {
        ImGui::SameLine(120 * scale);
        ImGui::ColorEdit4("##distancecolor", &cfg::esp::distance_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(150 * scale);
        drawRGBButton(&cfg::esp::distance_rgb, &cfg::esp::distance_rgb_speed, "distancergb");
        if (cfg::esp::distance_rgb) {
            ImGui::SameLine(220 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(270 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##distancergbspeed", &cfg::esp::distance_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
    }
    ImGui::Spacing();
    CustomCheckbox("Weapon Icon", &cfg::esp::weapon_icon);
    if (cfg::esp::weapon_icon) {
        ImGui::SameLine(145 * scale);
        ImGui::ColorEdit4("##weaponcolor", &cfg::esp::weapon_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(175 * scale);
        drawRGBButton(&cfg::esp::weapon_rgb, &cfg::esp::weapon_rgb_speed, "weaponrgb");
        if (cfg::esp::weapon_rgb) {
            ImGui::SameLine(245 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(295 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##weaponrgbspeed", &cfg::esp::weapon_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
    }
ImGui::Spacing();

// Device Icon 
CustomCheckbox("Device Icon", &cfg::esp::device_icon);
if (cfg::esp::device_icon) {
    ImGui::SameLine(140 * scale);
    ImGui::ColorEdit4("##devicecolor", &cfg::esp::device_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    ImGui::SameLine(170 * scale);
    drawRGBButton(&cfg::esp::device_rgb, &cfg::esp::device_rgb_speed, "devicergb");
    if (cfg::esp::device_rgb) {
        ImGui::SameLine(240 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(290 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##devicergbspeed", &cfg::esp::device_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
}

ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();

// Grenades Icon
CustomCheckbox("Grenades ESP", &cfg::esp::grenade_esp);
if (cfg::esp::grenade_esp) {
    ImGui::SameLine(155 * scale);
    ImGui::ColorEdit4("##grenadecolor", &cfg::esp::grenade_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel); 
    ImGui::SameLine(185 * scale);
    drawRGBButton(&cfg::esp::grenade_rgb, &cfg::esp::grenade_rgb_speed, "grenadergb");
    if (cfg::esp::grenade_rgb) {
        ImGui::SameLine(255 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(305 * scale);
        ImGui::PushItemWidth(95 * scale);
        ImGui::SliderFloat("##grenadergbspeed", &cfg::esp::grenade_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
}


if (cfg::esp::grenade_esp) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    
    CustomCheckbox("Icon Grenade", &cfg::esp::grenade_icon);
    CustomCheckbox("Text Grenade", &cfg::esp::grenade_text);
    CustomCheckbox("Grenade Trail", &cfg::esp::grenade_trail);
    if (cfg::esp::grenade_trail) {
        ImGui::Indent(30 * scale);
        ImGui::Text("Duration:");
        ImGui::SameLine(150 * scale);
        ImGui::PushItemWidth(180 * scale);
        ImGui::SliderFloat("##grenadetraildur", &cfg::esp::grenade_trail_duration, 0.5f, 5.0f, "%.1f sec");
        ImGui::PopItemWidth();
        
        ImGui::Text("Thickness:");
        ImGui::SameLine(150 * scale);
        ImGui::PushItemWidth(210 * scale);
        ImGui::SliderFloat("##grenadetrailthick", &cfg::esp::grenade_trail_thickness, 1.0f, 4.0f, "%.1f");
        ImGui::PopItemWidth();
        ImGui::Unindent(30 * scale);
    }
    
    CustomCheckbox("Area Circle (Smoke/Molotov)", &cfg::esp::grenade_circle);
    if (cfg::esp::grenade_circle) {
        ImGui::Indent(30 * scale);
        CustomCheckbox("Fill Area Circle", &cfg::esp::grenade_fill_circle);
        if (cfg::esp::grenade_fill_circle) {
            ImGui::Indent(30 * scale);
            ImGui::Text("null");
            ImGui::SameLine(70 * scale);
            ImGui::PushItemWidth(150 * scale);
            ImGui::SliderFloat("##fillalpha", &cfg::esp::grenade_fill_alpha, 0.0f, 1.0f, "%.2f");
            ImGui::PopItemWidth();
            ImGui::SameLine(230 * scale);
            ImGui::Text("%.0f%%", cfg::esp::grenade_fill_alpha * 100.0f);
            ImGui::Unindent(30 * scale);
        }
        ImGui::Unindent(30 * scale);
    }
    
    ImGui::Unindent(30 * scale);
}

ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    CustomCheckbox("Head Circle", &cfg::esp::head_circle);
    if (cfg::esp::head_circle) {
        ImGui::SameLine(140 * scale);
        ImGui::ColorEdit4("##headcirclecolor", &cfg::esp::head_circle_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(170 * scale);
        drawRGBButton(&cfg::esp::head_circle_rgb, &cfg::esp::head_circle_rgb_speed, "headcirclergb");
        if (cfg::esp::head_circle_rgb) {
            ImGui::SameLine(240 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(290 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##headcirclergbspeed", &cfg::esp::head_circle_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
        ImGui::Spacing();
        ImGui::Text("Thickness:");
        ImGui::SameLine(120 * scale);
        ImGui::PushItemWidth(150 * scale);
        ImGui::SliderFloat("##headcirclethickness", &cfg::esp::head_circle_thickness, 1.0f, 5.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    ImGui::Spacing();
    CustomCheckbox("Skeleton", &cfg::esp::skeleton);
    if (cfg::esp::skeleton) {
        ImGui::SameLine(120 * scale);
        ImGui::ColorEdit4("##skeletoncolor", &cfg::esp::skeleton_col.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::SameLine(150 * scale);
        drawRGBButton(&cfg::esp::skeleton_rgb, &cfg::esp::skeleton_rgb_speed, "skeletonrgb");
        if (cfg::esp::skeleton_rgb) {
            ImGui::SameLine(220 * scale);
            ImGui::Text("Speed:");
            ImGui::SameLine(270 * scale);
            ImGui::PushItemWidth(80 * scale);
            ImGui::SliderFloat("##skeletonrgbspeed", &cfg::esp::skeleton_rgb_speed, 0.1f, 3.0f, "%.1f");
            ImGui::PopItemWidth();
        }
        ImGui::Spacing();
        ImGui::Text("Thickness:");
        ImGui::SameLine(120 * scale);
        ImGui::PushItemWidth(150 * scale);
        ImGui::SliderFloat("##skeletonthickness", &cfg::esp::skeleton_thickness, 1.0f, 5.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    
// Font Settings
ImGui::Spacing();
ImGui::Text("Visuals Settings");
ImGui::Separator();
ImGui::Spacing();

static bool show_font_settings = false;
CustomCheckbox("ESP Font Settings", &show_font_settings);

if (show_font_settings) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    
    ImGui::Text("Font:");
    ImGui::SameLine(100 * scale);
    ImGui::PushItemWidth(200 * scale);
    const char* esp_font_names[] = { 
        "Standart", 
        "Comfortaa", 
        "Comicsans", 
        "Minecraft", 
        "Pixel(ENG)", 
        "Verdana",
        "Artek",        // ← новый
        "Hero",         // ← новый
        "Konstruktor",  // ← новый
        "Pangolin",     // ← новый
        "RussoOne"      // ← новый
    };
    if (ImGui::Combo("##esp_font_select", &cfg::visuals::esp_font, esp_font_names, 11)) {  // ← было 6, стало 11
        updateESPFont();
    }
    ImGui::PopItemWidth();
    
    ImGui::Text("Size:");
    ImGui::SameLine(100 * scale);
    ImGui::PushItemWidth(150 * scale);
    if (ImGui::SliderFloat("##esp_font_size_slider", &cfg::visuals::esp_font_size, 12.0f, 32.0f, "%.0f px")) {
        updateESPFont();
    }
    ImGui::PopItemWidth();
    ImGui::SameLine(260 * scale);
    ImGui::Text("%.0f", cfg::visuals::esp_font_size);
    
    ImGui::Unindent(30 * scale);
}

// Crosshair Settings
ImGui::Spacing();

CustomCheckbox("Custom Crosshair", &cfg::crosshair::enable);

if (cfg::crosshair::enable) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    
    ImGui::Text("Type:");
    ImGui::SameLine(100 * scale);
    ImGui::PushItemWidth(200 * scale);
    const char* crosshair_types[] = { "Dot", "Cross", "Circle", "Crosshair", "T-Shape" };
    ImGui::Combo("##crosshair_type", &cfg::crosshair::type, crosshair_types, 5);
    ImGui::PopItemWidth();
    
    ImGui::Text("Size:");
    ImGui::SameLine(100 * scale);
    ImGui::PushItemWidth(150 * scale);
    ImGui::SliderFloat("##crosshair_size", &cfg::crosshair::size, 10.0f, 40.0f, "%.0f px");
    ImGui::PopItemWidth();
    ImGui::SameLine(260 * scale);
    ImGui::Text("%.0f", cfg::crosshair::size);
    
    ImGui::Text("Thickness:");
    ImGui::SameLine(120 * scale);
    ImGui::PushItemWidth(170 * scale);
    ImGui::SliderFloat("##crosshair_thick", &cfg::crosshair::thickness, 1.0f, 5.0f, "%.1f");
    ImGui::PopItemWidth();
    ImGui::SameLine(280 * scale);
    ImGui::Text("%.1f", cfg::crosshair::thickness);
    
    if (cfg::crosshair::type == 1) {
        ImGui::Text("Gap:");
        ImGui::SameLine(100 * scale);
        ImGui::PushItemWidth(150 * scale);
        ImGui::SliderFloat("##crosshair_gap", &cfg::crosshair::gap, 0.0f, 15.0f, "%.0f px");
        ImGui::PopItemWidth();
        ImGui::SameLine(260 * scale);
        ImGui::Text("%.0f", cfg::crosshair::gap);
    }
    
    ImGui::Spacing();
    ImGui::Text("Color:");
    ImGui::SameLine(100 * scale);
    ImGui::ColorEdit4("##crosshair_color", &cfg::crosshair::color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    ImGui::SameLine(130 * scale);
    drawRGBButton(&cfg::crosshair::rgb, &cfg::crosshair::rgb_speed, "crosshair_rgb");
    if (cfg::crosshair::rgb) {
        ImGui::SameLine(200 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(250 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##crosshair_rgb_speed", &cfg::crosshair::rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    
    ImGui::Unindent(30 * scale);
}

ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();

// Footstep Circles
CustomCheckbox("Footstep Circles", &cfg::footstep_circles);

if (cfg::footstep_circles) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    
    ImGui::Text("Color:");
    ImGui::SameLine(100 * scale);
    ImGui::ColorEdit4("##footstepcolor", &cfg::footstep_circles_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    ImGui::SameLine(130 * scale);
    drawRGBButton(&cfg::footstep_circles_rgb, &cfg::footstep_circles_rgb_speed, "footsteprgb");
    if (cfg::footstep_circles_rgb) {
        ImGui::SameLine(200 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(250 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##footsteprgbspeed", &cfg::footstep_circles_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    
    ImGui::Spacing();
    ImGui::Text("Lifetime:");
    ImGui::SameLine(110 * scale);
    ImGui::PushItemWidth(160 * scale);
    ImGui::SliderFloat("##footsteplife", &cfg::footstep_circles_lifetime, 0.5f, 3.0f, "%.1f sec");
    ImGui::PopItemWidth();
    ImGui::SameLine(270 * scale);
    ImGui::Text("%.1f", cfg::footstep_circles_lifetime);
    
    ImGui::Unindent(30 * scale);
}
}

static void drawMiscTab(float scale) {
    using namespace ui::menu;
    ImGui::Spacing();
ImGui::Text("Interface Settings");
ImGui::Separator();
ImGui::Spacing();

CustomCheckbox("Menu Background", &cfg::settings::background);
if (cfg::settings::background) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    ImGui::Text("Opacity:");
    ImGui::SameLine(100 * scale);
    ImGui::PushItemWidth(150 * scale);
    ImGui::SliderFloat("##bgopacity", &cfg::settings::background_opacity, 0.0f, 1.0f, "%.2f");
    ImGui::PopItemWidth();
    ImGui::SameLine(260 * scale);
    ImGui::Text("%.0f%%", cfg::settings::background_opacity * 100.0f);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("Color:");
    ImGui::SameLine(100 * scale);
    ImGui::ColorEdit4("##bgcolor", &cfg::settings::background_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoSidePreview);
    ImGui::SameLine(130 * scale);
    drawRGBButton(&cfg::settings::background_rgb, &cfg::settings::rgb_speed, "bg");
    if (cfg::settings::background_rgb) {
        ImGui::SameLine(200 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(250 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##speed", &cfg::settings::rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    ImGui::Unindent(30 * scale);
}

ImGui::Spacing();

// Menu Effect
CustomCheckbox("Menu Effect", &cfg::settings::menu_effect);

if (cfg::settings::menu_effect) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    
    ImGui::Text("Type:");
    ImGui::SameLine(100 * scale);
    ImGui::PushItemWidth(150 * scale);
    const char* effect_types[] = { "Snow", "Rain", "Heart", "Star" };
    ImGui::Combo("##effecttype", &cfg::settings::effect_type, effect_types, 4);
    ImGui::PopItemWidth();
    
    ImGui::Spacing();
    ImGui::Text("Size:");
    ImGui::SameLine(100 * scale);
    ImGui::PushItemWidth(150 * scale);
    if (ImGui::SliderFloat("##effectsize", &cfg::settings::effect_size, 1.0f, 8.0f, "%.1f")) {

        effect_initialized = false;
        particles.clear();
        particle_speeds.clear();
        particle_sizes.clear();
    }
    ImGui::PopItemWidth();
    ImGui::SameLine(260 * scale);
    ImGui::Text("%.1f", cfg::settings::effect_size);
    
    ImGui::Spacing();
    ImGui::Text("Color:");
    ImGui::SameLine(100 * scale);
    ImGui::ColorEdit4("##effectcolor", &cfg::settings::effect_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoSidePreview);
    ImGui::SameLine(130 * scale);
    drawRGBButton(&cfg::settings::effect_rgb, &cfg::settings::effect_rgb_speed, "effectrgb");
    if (cfg::settings::effect_rgb) {
        ImGui::SameLine(200 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(250 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##effectrgbspeed", &cfg::settings::effect_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    
    ImGui::Unindent(30 * scale);
}

ImGui::Spacing();
CustomCheckbox("Ripple on tap", &cfg::settings::ripple_enabled);
ImGui::SameLine();
ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Effect when tapping");

ImGui::Spacing();
CustomCheckbox("Animation Section", &cfg::settings::tab_anim_enabled);
ImGui::SameLine();
ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Tab switch animation");

// ===== KEYBOARD SIZE =====
ImGui::Spacing();
ImGui::Text("Keyboard Size:");
ImGui::SameLine(130 * scale);
ImGui::PushItemWidth(100 * scale);

static int keyboard_size = cfg::settings::keyboard_small ? 0 : 1;
const char* size_names[] = { "Small", "Big" };

if (ImGui::Combo("##keyboard_size", &keyboard_size, size_names, 2)) {
    cfg::settings::keyboard_small = (keyboard_size == 0);
}
ImGui::PopItemWidth();

ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();
    ImGui::Text("Accent Color Settings");
    ImGui::Spacing();
    ImGui::Text("Menu Color:");
    ImGui::SameLine(100 * scale);
    ImGui::ColorEdit4("##accentcolor", &cfg::settings::accent_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoSidePreview);
    ImGui::SameLine(130 * scale);
    drawRGBButton(&cfg::settings::accent_rgb, &cfg::settings::accent_rgb_speed, "accent");
    if (cfg::settings::accent_rgb) {
        ImGui::SameLine(200 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(250 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##accentspeed", &cfg::settings::accent_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }

ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();

// ==================== AIMBOT SETTINGS ====================
ImGui::Text("Aimbot Settings");
ImGui::Spacing();

CustomCheckbox("AimBot (reading memory)", &cfg::aim::enabled);

if (cfg::aim::enabled) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();

ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.12f, 0.14f, 1.00f));
ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.18f, 0.22f, 1.00f));
ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.22f, 0.22f, 0.26f, 1.00f));

if (ImGui::Button(show_aimbot_window ? "Aimbot Window [ON]" : "Aimbot Window [OFF]", ImVec2(150 * scale, 30 * scale))) {
    show_aimbot_window = !show_aimbot_window;
}
ImGui::PopStyleColor(3);
ImGui::SameLine();
ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Show/hide Aimbot window");
ImGui::Spacing();
    
    // ===== TARGET в одну строку =====
    ImGui::Text("Target:");
    ImGui::SameLine(120 * scale);
    ImGui::PushItemWidth(200 * scale);
    const char* bone_names[] = { "Head", "Neck", "Chest", "Pelvis" };
    if (ImGui::Combo("##aim_bone", &cfg::aim::bone, bone_names, 4)) {}
    ImGui::PopItemWidth();
    
    ImGui::Spacing();
    
// ===== SMOOTH 1.0 - 20.0 =====
ImGui::Text("Smooth:");
ImGui::SameLine(120 * scale);
ImGui::PushItemWidth(200 * scale);
if (ImGui::SliderFloat("##aim_smooth", &cfg::aim::smooth, 5.0f, 20.0f, "%.1f")) {}
ImGui::PopItemWidth();
ImGui::SameLine(330 * scale);
ImGui::Text("%.1f", cfg::aim::smooth);
    
    ImGui::Spacing();
    
    ImGui::Text("FOV:");
    ImGui::SameLine(80 * scale);
    CustomCheckbox("##fov_enabled", &cfg::aim::show_fov);  
    
    ImGui::SameLine(130 * scale);
    ImGui::ColorEdit4("##fovcolor", &cfg::aim::fov_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    
    ImGui::SameLine(160 * scale);
    drawRGBButton(&cfg::aim::fov_rgb, &cfg::aim::fov_rgb_speed, "fovrgb");
    
if (cfg::aim::show_fov) {
    ImGui::Spacing();
    ImGui::Indent(30 * scale);
    
    // Size как у Smooth
    ImGui::Text("Size:");
    ImGui::SameLine(120 * scale);
    ImGui::PushItemWidth(200 * scale);
    if (ImGui::SliderFloat("##fov_size", &cfg::aim::fov_size, 0.0f, 50.0f, "%.0f px")) {}
    ImGui::PopItemWidth();
    ImGui::SameLine(330 * scale);
    ImGui::Text("%.0f", cfg::aim::fov_size);
    
    ImGui::Spacing();
    
    // ===== NEW GLOW SLIDER =====
    ImGui::Text("Glow:");
    ImGui::SameLine(120 * scale);
    ImGui::PushItemWidth(200 * scale);
    if (ImGui::SliderFloat("##fov_glow", &cfg::aim::fov_glow, 0.0f, 5.0f, "%.1f")) {}
    ImGui::PopItemWidth();
    ImGui::SameLine(330 * scale);
    ImGui::Text("%.1f", cfg::aim::fov_glow);
    
    ImGui::Unindent(30 * scale);
}
    
    ImGui::Spacing();
    
    // ===== КРАСНЫЙ ТЕКСТ ПРЕДУПРЕЖДЕНИЯ =====
    ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), 
        "If you make your aimbot too visible to other players,");
    ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), 
        "your trust level may decrease due to reports.");
    
    ImGui::Unindent(30 * scale);
}

ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();
ImGui::Text("Recording Settings");
ImGui::Spacing();

// Чекбокс Recorder Video/Screen
static bool recorder_enabled = false;
CustomCheckbox("Recorder Video/Screen", &recorder_enabled);

if (recorder_enabled) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    
    // Кнопка Recorder 
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.12f, 0.14f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.18f, 0.22f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.22f, 0.22f, 0.26f, 1.00f));
    
    if (ImGui::Button(show_recorder_window ? "Recorder [ON]" : "Recorder [OFF]", ImVec2(150 * scale, 30 * scale))) {
        show_recorder_window = !show_recorder_window;
    }
    ImGui::PopStyleColor(3);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Open recording window");
    
    ImGui::Spacing();
    
    // Bitrate настройка
    ImGui::Text("Video Bitrate:");
    ImGui::SameLine(150 * scale);
    ImGui::PushItemWidth(200 * scale);
    
    static int bitrate_values[] = { 5000000, 8000000, 12000000, 15000000, 20000000, 30000000 };
    static const char* bitrate_names[] = { "5 Mbps", "8 Mbps", "12 Mbps", "15 Mbps", "20 Mbps", "30 Mbps" };
    static int current_bitrate = 2;
    
    for (int i = 0; i < 6; i++) {
        if (g_recorder.GetBitrate() == bitrate_values[i]) {
            current_bitrate = i;
            break;
        }
    }
    
    if (ImGui::Combo("##bitrate_select", &current_bitrate, bitrate_names, 6)) {
        g_recorder.SetBitrate(bitrate_values[current_bitrate]);
    }
    ImGui::PopItemWidth();
    
    // Time limit настройка
    ImGui::Spacing();
    ImGui::Text("Time Limit:");
    ImGui::SameLine(150 * scale);
    ImGui::PushItemWidth(200 * scale);
    
    static int time_values[] = { 60, 120, 180, 300, 600 };
    static const char* time_names[] = { "1 min", "2 min", "3 min", "5 min", "10 min" };
    static int current_time = 3;
    
    for (int i = 0; i < 5; i++) {
        if (g_recorder.GetTimeLimit() == time_values[i]) {
            current_time = i;
            break;
        }
    }
    
    if (ImGui::Combo("##timelimit_select", &current_time, time_names, 5)) {
        g_recorder.SetTimeLimit(time_values[current_time]);
    }
    ImGui::PopItemWidth();
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Путь сохранения
    ImGui::Text("Save path:");
    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "/storage/emulated/0/DCIM/RecorderAtom4ik/");
    
    ImGui::Spacing();
    
    // Красный текст с предупреждением
    ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), 
        "This recording is specifically for recording a game");
    ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), 
        "with a cheat on Android 14 and higher.");
    
    ImGui::Unindent(30 * scale);
}

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
ImGui::Text("Watermark Settings");
ImGui::Spacing();

CustomCheckbox("Watermark", &cfg::watermark::enable);

if (cfg::watermark::enable) {
    ImGui::Indent(30 * scale);
    ImGui::Spacing();
    
    CustomCheckbox("Show FPS", &cfg::watermark::show_fps);
    CustomCheckbox("Telegram", &cfg::watermark::show_telegram);
    CustomCheckbox("Time", &cfg::watermark::show_time);
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    ImGui::Text("Text:");
    ImGui::SameLine(100 * scale);
    ImGui::ColorEdit4("##wmtextcolor", &cfg::watermark::text_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoSidePreview);
    ImGui::SameLine(130 * scale);
    drawRGBButton(&cfg::watermark::text_rgb, &cfg::watermark::text_rgb_speed, "wmtextrgb");
    if (cfg::watermark::text_rgb) {
        ImGui::SameLine(200 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(250 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##wmtextspeed", &cfg::watermark::text_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    
    ImGui::Spacing();
    ImGui::Text("Line:");
    ImGui::SameLine(100 * scale);
    ImGui::ColorEdit4("##wmlinecolor", &cfg::watermark::stripe_color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoSidePreview);
    ImGui::SameLine(130 * scale);
    drawRGBButton(&cfg::watermark::stripe_rgb, &cfg::watermark::stripe_rgb_speed, "wmstripergb");
    if (cfg::watermark::stripe_rgb) {
        ImGui::SameLine(200 * scale);
        ImGui::Text("Speed:");
        ImGui::SameLine(250 * scale);
        ImGui::PushItemWidth(80 * scale);
        ImGui::SliderFloat("##wmstripespeed", &cfg::watermark::stripe_rgb_speed, 0.1f, 3.0f, "%.1f");
        ImGui::PopItemWidth();
    }
    
    ImGui::Unindent(30 * scale);
}
ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();
ImGui::Text("Font Settings");
ImGui::Spacing();
ImGui::Text("Menu Font:");
ImGui::SameLine(100 * scale);
ImGui::PushItemWidth(150 * scale);
if (ImGui::Combo("##fontselect", &selected_font, font_names, 13)) { 
    ReloadFonts(selected_font);
}
ImGui::PopItemWidth();
ImGui::SameLine(260 * scale);
ImGui::Text("Current: %s", font_names[selected_font]);
ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();

// System Info кнопка
ImGui::Text("System Info");
ImGui::Spacing();

ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.12f, 0.14f, 1.00f));
ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.18f, 0.22f, 1.00f));
ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.22f, 0.22f, 0.26f, 1.00f));
if (ImGui::Button(show_system_info ? "System Info [ON]" : "System Info [OFF]", ImVec2(150 * scale, 30 * scale))) {
    show_system_info = !show_system_info;
}
ImGui::PopStyleColor(3);
ImGui::SameLine();
ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "Show/hide System Info");

ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();

float buttonWidth = 150.0f * scale;
float buttonHeight = 40.0f * scale;
if (ImGui::Button("Unload", ImVec2(buttonWidth, buttonHeight))) {
    g_running = false;
    }
}

static void drawConfigTab(float scale) {
    using namespace ui::menu;
    RefreshConfigList();
    ImGui::Spacing();
    ImGui::Text("Configuration System");
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("Create New Config:");
    ImGui::Spacing();
    
    ImGui::PushItemWidth(250 * scale);
    
// Поле ввода - при нажатии открывается клавиатура
    static bool kb_just_opened = false;
    if (ImGui::InputText("##newcfgname", new_config_name, sizeof(new_config_name))) {
        if (strlen(new_config_name) > 0) {
            keyboard_buffer = new_config_name;
            show_keyboard_popup = true;
            kb_just_opened = true;
        }
    }
    
    // Проверяем, нужно ли открыть клавиатуру
    if (ImGui::IsItemActive() && !show_keyboard_popup && strlen(new_config_name) == 0) {
        keyboard_buffer = new_config_name;
        show_keyboard_popup = true;
        kb_just_opened = true;
    }
    
    ImGui::PopItemWidth();
    
    // Кнопка Create
    ImGui::SameLine(270 * scale);
    if (ImGui::Button("Create", ImVec2(80 * scale, ImGui::GetFrameHeight()))) {
        if (strlen(new_config_name) > 0) {
            SaveConfig(new_config_name);
            RefreshConfigList();
            new_config_name[0] = '\0';
            keyboard_buffer.clear();
            show_keyboard_popup = false;
        }
    }
    
// ── Клавиатура ───
static float kb_slide = 0.0f;
kb_slide += (show_keyboard_popup ? 1.0f : -1.0f) * ImGui::GetIO().DeltaTime * 10.0f;
kb_slide = ImClamp(kb_slide, 0.0f, 1.0f);

// Закрытие по тапу вне окна
if (show_keyboard_popup) {
    if (ImGui::GetIO().MouseClicked[0]) {
        if (kb_just_opened) {
            kb_just_opened = false;
        } else {
float kw, kh;
if (cfg::settings::keyboard_small) {
    kw = 600.0f * getScale();
    kh = 260.0f * getScale();
} else {
    kw = 860.0f * getScale();
    kh = 360.0f * getScale();
}
            float kx = g_sw * 0.5f - kw * 0.5f;
            float ky = g_sh - kh;
            ImVec2 mp = ImGui::GetIO().MousePos;
            if (mp.x < kx || mp.x > kx + kw || mp.y < ky || mp.y > ky + kh) {
                show_keyboard_popup = false;
                keyboard_buffer.clear();
                new_config_name[0] = '\0';
            }
        }
    }
}

if (kb_slide > 0.01f) {
    float sc  = getScale();
float kw, kh;
if (cfg::settings::keyboard_small) {
    kw = 600.0f * getScale();
    kh = 260.0f * getScale();
} else {
    kw = 860.0f * getScale();
    kh = 360.0f * getScale();
}
float pos_y = g_sh - kh * kb_slide;

    ImGui::SetNextWindowPos(ImVec2(g_sw * 0.5f, pos_y),
        ImGuiCond_Always, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(kw, kh), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, kw * 0.016f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  ImVec2(kw * 0.014f, kh * 0.025f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,    ImVec2(0.0f, kh * 0.010f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.09f, 0.09f, 0.11f, 0.98f));

    ImGui::SetNextWindowFocus();
    ImGui::Begin("##keyboard_wnd", nullptr,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize    | ImGuiWindowFlags_NoMove     |
        ImGuiWindowFlags_NoCollapse);

    static bool  kb_ru   = false;
    static bool  kb_caps = false;
    static float kb_anim[5][11] = {};

    ImGuiStyle& st = ImGui::GetStyle();
    float old_rounding  = st.FrameRounding;
    float old_spacing_x = st.ItemSpacing.x;
    st.FrameRounding = kw * 0.009f;

    float dt    = ImGui::GetIO().DeltaTime;
    float win_w = ImGui::GetWindowWidth();
    float sp = kw * 0.005f;
    float btn_h = kh * 0.155f;

    // ── Поле ввода ───
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.14f, 0.14f, 0.17f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, kw * 0.009f);
    ImGui::BeginChild("##kbin", ImVec2(win_w - kw * 0.028f, kh * 0.090f), false);
    ImGui::SetCursorPos(ImVec2(kw * 0.012f, kh * 0.018f));
    if (keyboard_buffer.empty())
        ImGui::TextColored(ImVec4(0.40f, 0.40f, 0.40f, 1.f),
            kb_ru ? "Введите имя..." : "Enter name...");
    else
        ImGui::TextColored(ImVec4(1.f, 1.f, 1.f, 1.f),
            "%s|", keyboard_buffer.c_str());
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // ── Раскладки ───
    const char* en_rows[4]   = { "1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm" };
    const char* ru_lo[4][10] = {
        {"1","2","3","4","5","6","7","8","9","0"},
        {"й","ц","у","к","е","н","г","ш","щ","з"},
        {"ф","ы","в","а","п","р","о","л","д",nullptr},
        {"я","ч","с","м","и","т","ь",nullptr,nullptr,nullptr}
    };
    const char* ru_hi[4][10] = {
        {"1","2","3","4","5","6","7","8","9","0"},
        {"Й","Ц","У","К","Е","Н","Г","Ш","Щ","З"},
        {"Ф","Ы","В","А","П","Р","О","Л","Д",nullptr},
        {"Я","Ч","С","М","И","Т","Ь",nullptr,nullptr,nullptr}
    };
    int row_cnt[4] = { 10, 10, 9, 7 };

    for (int row = 0; row < 4; row++) {
        int  cnt     = row_cnt[row];
        bool has_bsp = (row == 3);
        float bsp_w  = kw * 0.058f;
        float used   = sp * (cnt - 1) + (has_bsp ? bsp_w + sp : 0.f);
        float btn_w  = (win_w - kw * 0.028f - used) / (float)cnt;
        float row_w  = btn_w * cnt + sp * (cnt - 1) + (has_bsp ? bsp_w + sp : 0.f);
        ImGui::SetCursorPosX((win_w - row_w) * 0.5f);

        if (has_bsp) {
            kb_anim[row][10] = ImMax(0.f, kb_anim[row][10] - dt * 8.f);
            float a = kb_anim[row][10];
            ImGui::PushStyleColor(ImGuiCol_Button,
                ImVec4(0.22f + a*0.18f, 0.10f, 0.10f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                ImVec4(0.32f, 0.14f, 0.14f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,
                ImVec4(0.45f, 0.20f, 0.20f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f,1.f,1.f,1.f));
            if (ImGui::Button("<##bsp", ImVec2(bsp_w, btn_h))) {
                kb_anim[row][10] = 1.0f;
                if (!keyboard_buffer.empty()) {
                    if ((keyboard_buffer.back() & 0x80) == 0) {
                        keyboard_buffer.pop_back();
                    } else {
                        while (!keyboard_buffer.empty() &&
                               (keyboard_buffer.back() & 0xC0) == 0x80)
                            keyboard_buffer.pop_back();
                        if (!keyboard_buffer.empty()) keyboard_buffer.pop_back();
                    }
                    strncpy(new_config_name, keyboard_buffer.c_str(),
                            sizeof(new_config_name)-1);
                }
            }
            ImGui::PopStyleColor(4);
            ImGui::SameLine(0, sp);
        }

        for (int i = 0; i < cnt; i++) {
            if (i > 0) ImGui::SameLine(0, sp);
            kb_anim[row][i] = ImMax(0.f, kb_anim[row][i] - dt * 8.f);
            float a = kb_anim[row][i];

            float bl = (row == 0) ? 0.22f : 0.15f;
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(
                bl + a * current_accent_color.x * 0.3f,
                bl + a * current_accent_color.y * 0.3f,
                bl + a * current_accent_color.z * 0.3f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                ImVec4(0.26f, 0.26f, 0.30f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(
                current_accent_color.x * 0.6f,
                current_accent_color.y * 0.6f,
                current_accent_color.z * 0.6f, 1.f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f,1.f,1.f,1.f));

            std::string lbl;
            if (kb_ru) {
                auto& lay = kb_caps ? ru_hi : ru_lo;
                lbl = lay[row][i] ? lay[row][i] : "";
            } else {
                char c = en_rows[row][i];
                if (kb_caps && c >= 'a' && c <= 'z') c -= 32;
                lbl = std::string(1, c);
            }

            std::string bid = lbl + "##" + std::to_string(row) + std::to_string(i);
            if (ImGui::Button(bid.c_str(), ImVec2(btn_w, btn_h)) && !lbl.empty()) {
                kb_anim[row][i] = 1.0f;
                keyboard_buffer += lbl;
                strncpy(new_config_name, keyboard_buffer.c_str(),
                        sizeof(new_config_name)-1);
                new_config_name[sizeof(new_config_name)-1] = '\0';
            }
            ImGui::PopStyleColor(4);
        }
        ImGui::Spacing();
    }

    // ── Нижняя панель ───
    float caps_w  = kw * 0.078f;
    float lang_w  = kw * 0.078f;
    float enter_w = kw * 0.135f;
    float space_w = win_w - kw * 0.028f - caps_w - lang_w - enter_w - sp*3;

    auto bot_btn = [&](const char* label, float w, ImVec4 col) -> bool {
        ImGui::PushStyleColor(ImGuiCol_Button,        col);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
            ImVec4(col.x*1.2f, col.y*1.2f, col.z*1.2f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,
            ImVec4(col.x*0.8f, col.y*0.8f, col.z*0.8f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f,1.f,1.f,1.f));
        bool r = ImGui::Button(label, ImVec2(w, btn_h));
        ImGui::PopStyleColor(4);
        return r;
    };

    ImVec4 col_dark      = ImVec4(0.16f, 0.16f, 0.20f, 1.f);
    ImVec4 col_accent    = ImVec4(current_accent_color.x*0.70f,
                                  current_accent_color.y*0.70f,
                                  current_accent_color.z*0.70f, 1.f);
    ImVec4 col_accent_hi = ImVec4(current_accent_color.x*0.45f,
                                  current_accent_color.y*0.45f,
                                  current_accent_color.z*0.45f, 1.f);

    if (bot_btn(kb_caps ? "ABC" : "abc", caps_w,
            kb_caps ? col_accent_hi : col_dark))
        kb_caps = !kb_caps;
    ImGui::SameLine(0, sp);

    bot_btn("Space", space_w, col_dark);
    if (ImGui::IsItemActivated()) {
        keyboard_buffer += " ";
        strncpy(new_config_name, keyboard_buffer.c_str(),
                sizeof(new_config_name)-1);
    }
    ImGui::SameLine(0, sp);

    if (bot_btn(kb_ru ? "EN" : "RU", lang_w,
            kb_ru ? col_accent_hi : col_dark))
        kb_ru = !kb_ru;
    ImGui::SameLine(0, sp);

    if (bot_btn("Enter", enter_w, col_accent)) {
        strncpy(new_config_name, keyboard_buffer.c_str(),
                sizeof(new_config_name)-1);
        new_config_name[sizeof(new_config_name)-1] = '\0';
        show_keyboard_popup = false;
        if (strlen(new_config_name) > 0) {
            SaveConfig(new_config_name);
            RefreshConfigList();
            new_config_name[0] = '\0';
            keyboard_buffer.clear();
        }
    }

    st.FrameRounding  = old_rounding;
    st.ItemSpacing.x  = old_spacing_x;
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("Available Configs:");
    ImGui::Spacing();
    if (config_files.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), "No configs found!");
        ImGui::Text("Create your first config above.");
    } else {
        ImGui::BeginChild("##configlist", ImVec2(0, 200 * scale), true);
        for (size_t i = 0; i < config_files.size(); i++) {
            bool is_selected = (selected_config == (int)i);
            if (ImGui::Selectable(config_files[i].c_str(), is_selected)) {
                selected_config = i;
            }
        }
        ImGui::EndChild();
        ImGui::Spacing();
        if (selected_config >= 0 && selected_config < (int)config_files.size()) {
            ImGui::Text("Selected: %s", config_files[selected_config].c_str());
            ImGui::Spacing();
            if (ImGui::Button("Load", ImVec2(80 * scale, 35 * scale))) {
                LoadConfig(config_files[selected_config]);
            }
            ImGui::SameLine(100 * scale);
            if (ImGui::Button("Save", ImVec2(80 * scale, 35 * scale))) {
                std::string name = config_files[selected_config];
                name = name.substr(0, name.size() - 4);
                SaveConfig(name);
            }
            ImGui::SameLine(190 * scale);
            if (ImGui::Button("Delete", ImVec2(80 * scale, 35 * scale))) {
                std::string path = config_dir + "/" + config_files[selected_config];
                remove(path.c_str());
                RefreshConfigList();
                selected_config = -1;
            }
        }
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    if (ImGui::Button("Reset to Default", ImVec2(150 * scale, 40 * scale))) {
        ResetConfig();
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    ImGui::Text("Config path:");
    ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "/storage/emulated/0/atom4ikCFGsystem");
}

static void drawRippleEffects() {
    if (!g_showMenu || !cfg::settings::ripple_enabled) return;
    
    ImGuiIO& io = ImGui::GetIO();
    float dt = io.DeltaTime;
    if (dt <= 0.f || dt > 0.1f) dt = 0.016f;

    static bool was_down = false;
    bool cur_down = io.MouseDown[0];

    bool is_moving   = ImGui::IsAnyItemActive();
    bool is_scrolling = io.MouseWheel != 0.f || io.MouseWheelH != 0.f;

    if (cur_down && !was_down && !is_moving && !is_scrolling) {
        RippleEffect r;
        r.pos      = io.MousePos;
        r.timer    = 0.f;
        r.max_time = 0.4f;
        r.color    = current_accent_color;
        g_ripples.push_back(r);
    }
    was_down = cur_down;

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    for (auto it = g_ripples.begin(); it != g_ripples.end(); ) {
        it->timer += dt;
        float t = it->timer / it->max_time;
        if (t >= 1.f) { it = g_ripples.erase(it); continue; }

        float radius = t * 80.f;
        float alpha  = (1.f - t) * 0.65f;

        dl->AddCircle(it->pos, radius,
            IM_COL32(
                (int)(it->color.x * 255),
                (int)(it->color.y * 255),
                (int)(it->color.z * 255),
                (int)(alpha * 255)
            ), 48, 2.0f);
        ++it;
    }
}

void render() {
    using namespace ui::bar;
    using namespace ui::menu;
    
static bool first_run = true;
if (first_run) {
    cfg::settings::accent_color = ImVec4(1.0f, 1.0f, 1.0f, 1.f);
    updateESPFont();
    ReloadFonts(selected_font);
    first_run = false;
}
    updateAccentColor();
    updateESPPreviewRGB();
    if (game_alpha() < 0.001f) return;
    
    static float real_sw = g_sw;
    static float real_sh = g_sh;
    
    // Временно подменяем для GUI
    float old_sw = g_sw;
    float old_sh = g_sh;
    
drawBackground();
drawWatermark();
drawEffect();
drawESPPreview();
drawSystemInfo();
DrawRecorderWindow();
DrawAimbotWindow();
drawRippleEffects();
    
    g_sw = old_sw;
    g_sh = old_sh;
    
float targetAlpha = g_showMenu ? 1.0f : 0.0f;
float speed = 20.0f * ImGui::GetIO().DeltaTime; 
if (g_menuAlpha < targetAlpha) g_menuAlpha = (g_menuAlpha + speed > targetAlpha) ? targetAlpha : g_menuAlpha + speed;
if (g_menuAlpha > targetAlpha) g_menuAlpha = (g_menuAlpha - speed < targetAlpha) ? targetAlpha : g_menuAlpha - speed;
if (g_menuAlpha < 0.01f) return;
    
    float scale = getScale();
    float menuWidth = 450.0f * scale;
    float menuHeight = 600.0f * scale;
    
    if (g_firstFrame) {
        float centerX = (g_sw - menuWidth) / 2.0f;
        float centerY = (g_sh - menuHeight) / 2.0f;
        g_menuPos = ImVec2(centerX, centerY);
        ImGui::SetNextWindowPos(g_menuPos);
        g_firstFrame = false;
    }
    
    ImGui::SetNextWindowSize(ImVec2(menuWidth, menuHeight), ImGuiCond_Always);
    
    if (show_esp_preview) {
        esp_preview_pos = ImVec2(g_menuPos.x + 470.0f * scale, g_menuPos.y);
    }
    
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(15, 15);
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(10, 8);
    style.WindowRounding = 10.0f;
    style.FrameRounding = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding = 4.0f;
    style.Alpha = g_menuAlpha * ui::bar::game_alpha();
    style.Colors[ImGuiCol_WindowBg] = dark_bg;
    style.Colors[ImGuiCol_ChildBg] = lighter_bg;
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.18f, 0.18f, 0.22f, 1.00f);
    style.Colors[ImGuiCol_Text] = current_accent_color;
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.6f, 0.6f, 0.6f, 1.00f);
    style.Colors[ImGuiCol_CheckMark] = current_accent_color;
    style.Colors[ImGuiCol_SliderGrab] = current_accent_color;
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(current_accent_color.x * 1.2f, current_accent_color.y * 1.2f, current_accent_color.z * 1.2f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.18f, 0.18f, 0.22f, 1.00f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.20f, 0.24f, 1.00f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.25f, 0.25f, 0.30f, 1.00f);
    style.Colors[ImGuiCol_Separator] = ImVec4(0.3f, 0.3f, 0.3f, 0.5f);
    
    ImGui::Begin("##menu", &g_showMenu, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);
    {
        g_menuPos = ImGui::GetWindowPos();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
        
        std::string header_text = get_watermark_text();
        ImGui::TextColored(current_accent_color, "%s", header_text.c_str());
        
        ImGui::Separator();
        ImGui::Spacing();
const char* tab_names[] = { "Visuals", "Misc", "Config" };
int tab_count = 3;
float tab_width = (menuWidth - style.WindowPadding.x * 2) / tab_count - style.ItemSpacing.x;

// Анимация подчёркивания
static float anim_x = 0.f;
static int   anim_prev_tab = 0;

for (int i = 0; i < tab_count; i++) {
    if (i > 0) ImGui::SameLine();
    bool is_selected = (g_selectedTab == i);
    ImVec4 tab_color = is_selected ? current_accent_color : ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, tab_color);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f,0.15f,0.18f,1.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.18f,0.18f,0.22f,1.f));

    if (ImGui::Button(tab_names[i], ImVec2(tab_width, 35))) {
        g_selectedTab = i;
        if (i == 2) RefreshConfigList();
    }

    // Запоминаем X позицию каждого таба
    if (i == g_selectedTab) {
        float target_x = ImGui::GetItemRectMin().x;
        float bar_y1   = ImGui::GetItemRectMax().y - 2;
        float bar_y2   = ImGui::GetItemRectMax().y;
        float bar_w    = ImGui::GetItemRectMax().x - ImGui::GetItemRectMin().x;

        if (cfg::settings::tab_anim_enabled) {
            // Плавное скольжение
            float dt = ImGui::GetIO().DeltaTime;
            if (anim_prev_tab != g_selectedTab) {
                anim_prev_tab = g_selectedTab;
            }
            anim_x += (target_x - anim_x) * ImMin(1.f, dt * 18.f);
        } else {
            anim_x = ImGui::GetItemRectMin().x;
        }

        ImVec2 p_min = ImVec2(anim_x,         bar_y1);
        ImVec2 p_max = ImVec2(anim_x + bar_w, bar_y2);
        ImGui::GetWindowDrawList()->AddRectFilled(p_min, p_max,
            ImGui::ColorConvertFloat4ToU32(current_accent_color));
    }

    ImGui::PopStyleColor(4);
}
        
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        
        ImGui::BeginChild("##content", ImVec2(0, 0), true);
        {
            switch (g_selectedTab) {
                case 0: drawVisualsTab(scale); break;
                case 1: drawMiscTab(scale); break;
                case 2: drawConfigTab(scale); break;
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
    
    g_sw = real_sw;
    g_sh = real_sh;
    
    style.Alpha = 1.0f;
}

} // namespace ui::menu