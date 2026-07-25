#include "visuals.hpp"
#include "../game/game.hpp"
#include "../game/math.hpp"
#include "../game/player.hpp"
#include "../game/offsets.hpp"
#include "../ui/theme/theme.hpp"
#include "../ui/cfg.hpp"
#include "imgui.h"
#include <cmath>
#include <cstring>
#include <algorithm>
#include <map>
#include <deque>
#include <unordered_map>
#include <unordered_set>

// Подключаем иконки устройств
#include "fonts/devices_icon/androidd.h"
#include "fonts/devices_icon/ios.h"
#include "stb_image.h"  
#include <GLES3/gl3.h>
#include <EGL/egl.h>

// Подключаем иконки гранат
#include "fonts/grenades/he.h"
#include "fonts/grenades/flash.h"
#include "fonts/grenades/smoke.h"
#include "fonts/grenades/molotov.h"
#include "fonts/grenades/Incendiary.h"

#ifndef IM_PI
#define IM_PI 3.14159265358979323846f
#endif

// ОПРЕДЕЛЕНИЯ СТАТИЧЕСКИХ ПЕРЕМЕННЫХ
namespace visuals {
    std::unordered_map<uint64_t, GrenadeInfo> g_grenades;
    std::unordered_map<uint64_t, std::deque<GrenadeTrailPoint>> g_grenadeTrails;
    std::vector<FootstepCircle3D> g_footstep_circles;
    std::map<uint64_t, float> g_last_footstep_time;
}

// Статические переменные для текстур гранат
static unsigned int g_tex_he = 0;
static unsigned int g_tex_flash = 0;
static unsigned int g_tex_smoke = 0;
static unsigned int g_tex_molotov = 0;
static unsigned int g_tex_incendiary = 0;
static bool g_grenade_tex_loaded = false;

// ========== ФУНКЦИЯ ЗАГРУЗКИ ТЕКСТУР ==========
static unsigned int loadTextureFromMemory(const unsigned char* data, size_t size) {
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

static void LoadGrenadeTextures() {
    if (g_grenade_tex_loaded) return;
    
    g_tex_he = loadTextureFromMemory(__he, sizeof(__he));
    g_tex_flash = loadTextureFromMemory(__flash, sizeof(__flash));
    g_tex_smoke = loadTextureFromMemory(__smoke, sizeof(__smoke));
    g_tex_molotov = loadTextureFromMemory(__molotov, sizeof(__molotov));
    g_tex_incendiary = loadTextureFromMemory(__Incendiary, sizeof(__Incendiary));
    
    g_grenade_tex_loaded = true;
}

static unsigned int GetGrenadeTexture(int id) {
    if (!g_grenade_tex_loaded) return 0;
    
    switch(id) {
        case 91: return g_tex_he;
        case 92: return g_tex_smoke;
        case 93: return g_tex_flash;
        case 94: return g_tex_molotov;
        case 95: return g_tex_incendiary;
        default: return 0;
    }
}

// ========== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ==========
static ImU32 get_grenade_rgb_color(float alpha = 255) {
    if (!cfg::esp::grenade_rgb) {
        return IM_COL32(
            (int)(cfg::esp::grenade_color.x * 255),
            (int)(cfg::esp::grenade_color.y * 255),
            (int)(cfg::esp::grenade_color.z * 255),
            (int)alpha
        );
    }
    static float rgb_timer = 0.0f;
    rgb_timer += ImGui::GetIO().DeltaTime * cfg::esp::grenade_rgb_speed;
    float r = (sinf(rgb_timer) + 1.0f) * 0.5f;
    float g = (sinf(rgb_timer + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
    float b = (sinf(rgb_timer + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
    return IM_COL32((int)(r * 255), (int)(g * 255), (int)(b * 255), (int)alpha);
}

void visuals::draw_crosshair() {
    if (!cfg::crosshair::enable) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    float center_x = g_sw * 0.5f;
    float center_y = g_sh * 0.5f;
    float size = cfg::crosshair::size;
    float thick = cfg::crosshair::thickness;
    float gap = cfg::crosshair::gap;
    
    ImU32 color;
    if (cfg::crosshair::rgb) {
        float time = ImGui::GetTime();
        float r = (sinf(time * cfg::crosshair::rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::crosshair::rgb_speed + 2.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::crosshair::rgb_speed + 4.0f) + 1.0f) * 0.5f;
        color = IM_COL32(r * 255, g * 255, b * 255, 255);
    } else {
        color = IM_COL32(
            cfg::crosshair::color.x * 255,
            cfg::crosshair::color.y * 255,
            cfg::crosshair::color.z * 255,
            cfg::crosshair::color.w * 255
        );
    }
    
    switch (cfg::crosshair::type) {
        case 0:
            dl->AddCircleFilled(ImVec2(center_x, center_y), size * 0.5f, color);
            break;
        case 1:
            dl->AddLine(ImVec2(center_x - size - gap, center_y), ImVec2(center_x - gap, center_y), color, thick);
            dl->AddLine(ImVec2(center_x + gap, center_y), ImVec2(center_x + size + gap, center_y), color, thick);
            dl->AddLine(ImVec2(center_x, center_y - size - gap), ImVec2(center_x, center_y - gap), color, thick);
            dl->AddLine(ImVec2(center_x, center_y + gap), ImVec2(center_x, center_y + size + gap), color, thick);
            break;
        case 2:
            dl->AddCircle(ImVec2(center_x, center_y), size, color, 0, thick);
            break;
        case 3:
            dl->AddLine(ImVec2(center_x - size, center_y), ImVec2(center_x - thick, center_y), color, thick);
            dl->AddLine(ImVec2(center_x + thick, center_y), ImVec2(center_x + size, center_y), color, thick);
            dl->AddLine(ImVec2(center_x, center_y - size), ImVec2(center_x, center_y - thick), color, thick);
            dl->AddLine(ImVec2(center_x, center_y + thick), ImVec2(center_x, center_y + size), color, thick);
            break;
        case 4:
            dl->AddLine(ImVec2(center_x - size, center_y), ImVec2(center_x + size, center_y), color, thick);
            dl->AddLine(ImVec2(center_x, center_y), ImVec2(center_x, center_y + size), color, thick);
            break;
    }
}

// ==================== ФУНКЦИИ ДЛЯ КОСТЕЙ (СКЕЛЕТ) ====================

Vector3 GetTransformPosition(uint64_t transform) {
    Vector3 result = {0, 0, 0};

    uint64_t transObj = rpm<uint64_t>(transform + 0x10);
    if (!transObj) return result;

    uint64_t matrix = rpm<uint64_t>(transObj + 0x28);
    if (!matrix) return result;

    uint64_t index = rpm<uint64_t>(transObj + 0x30);
    
    uint64_t matrix_list = rpm<uint64_t>(matrix + 0x18);
    uint64_t matrix_indices = rpm<uint64_t>(matrix + 0x20);
    
    struct BoneMatrix {
        float position[4];
        float rotation[4];
        float scale[4];
    };
    
    BoneMatrix boneMatrix = rpm<BoneMatrix>(matrix_list + sizeof(BoneMatrix) * index);
    
    result.x = boneMatrix.position[0];
    result.y = boneMatrix.position[1];
    result.z = boneMatrix.position[2];
    
    int transformIndex = rpm<int>(matrix_indices + sizeof(int) * index);
    
    int depth = 0;
    const int MAX_DEPTH = 256;
    while(transformIndex >= 0 && depth < MAX_DEPTH) { 
        depth++;
        BoneMatrix parentMatrix = rpm<BoneMatrix>(matrix_list + sizeof(BoneMatrix) * transformIndex);
        
        float rotX = parentMatrix.rotation[0];
        float rotY = parentMatrix.rotation[1];
        float rotZ = parentMatrix.rotation[2];
        float rotW = parentMatrix.rotation[3];
        
        float scaleX = result.x * parentMatrix.scale[0];
        float scaleY = result.y * parentMatrix.scale[1];
        float scaleZ = result.z * parentMatrix.scale[2];
        
        result.x = parentMatrix.position[0] + scaleX +
            (scaleX * ((rotY * rotY * -2.0) - (rotZ * rotZ * 2.0))) +
            (scaleY * ((rotW * rotZ * -2.0) - (rotY * rotX * -2.0))) +
            (scaleZ * ((rotZ * rotX * 2.0) - (rotW * rotY * -2.0)));
            
        result.y = parentMatrix.position[1] + scaleY +
            (scaleX * ((rotX * rotY * 2.0) - (rotW * rotZ * -2.0))) +
            (scaleY * ((rotZ * rotZ * -2.0) - (rotX * rotX * 2.0))) +
            (scaleZ * ((rotW * rotX * -2.0) - (rotZ * rotY * -2.0)));
            
        result.z = parentMatrix.position[2] + scaleZ +
            (scaleX * ((rotW * rotY * -2.0) - (rotX * rotZ * -2.0))) +
            (scaleY * ((rotY * rotZ * 2.0) - (rotW * rotX * -2.0))) +
            (scaleZ * ((rotX * rotX * -2.0) - (rotY * rotY * 2.0)));
        
        transformIndex = rpm<int>(matrix_indices + sizeof(int) * transformIndex);
    }
    
    return result;
}

Vector3 GetBonePosition(uint64_t player, uint64_t boneOffset) {
    uint64_t view = rpm<uint64_t>(player + 0x48);
    if (!view) return Vector3::Zero();

    uint64_t bipedmap = rpm<uint64_t>(view + 0x48);
    if (!bipedmap) return Vector3::Zero();

    uint64_t transform = rpm<uint64_t>(bipedmap + boneOffset);
    if (!transform) return Vector3::Zero();

    return GetTransformPosition(transform);
}

// ==================== SKELETON  ==================
struct SkelFreshness {
    Vector3 last_hip           = {0.f, 0.f, 0.f};
    Vector3 last_net           = {0.f, 0.f, 0.f};
    double  last_hip_change_ms = 0.0;
    double  last_seen_time     = 0.0;
    int     stale_frames_div   = 0;
    int     cached_frame       = -1;
    bool    cached_stale       = false;
    Vector3 cached_net         = {0.f, 0.f, 0.f}; 

    Vector3 rel_from_net[24]   = {};
    bool    pose_cached        = false;
    double  pose_cached_time   = 0.0;   // last refresh timestamp
};
static std::unordered_map<uint64_t, SkelFreshness> g_skel_fresh;

static constexpr double kStaleTimeoutSec = 0.25;

static bool bones_are_stale(uint64_t player) {
    if (!player) return true;

    auto& sf = g_skel_fresh[player];
    int frame = ImGui::GetFrameCount();
    if (sf.cached_frame == frame) return sf.cached_stale;

    double now = ImGui::GetTime();

    Vector3 net_pos;
    {
        uint64_t mc = rpm<uint64_t>(player + 0x98);       //movement_controller
        if (!mc) { sf.cached_frame = frame; sf.cached_stale = true; return true; }
        uint64_t td = rpm<uint64_t>(mc + 0xB0);           // translation_data
        if (!td) { sf.cached_frame = frame; sf.cached_stale = true; return true; }
        net_pos = rpm<Vector3>(td + 0x44);
    }

    // Hip bone position 
    Vector3 hip_pos = GetBonePosition(player, 0x88);

    if (sf.last_seen_time == 0.0) {
        sf.last_hip = hip_pos;
        sf.last_net = net_pos;
        sf.last_hip_change_ms = now;
        sf.last_seen_time = now;
        sf.cached_frame = frame;
        sf.cached_stale = false;
        return false;
    }

    float dx_hip = hip_pos.x - sf.last_hip.x;
    float dy_hip = hip_pos.y - sf.last_hip.y;
    float dz_hip = hip_pos.z - sf.last_hip.z;
    float hip_d2 = dx_hip*dx_hip + dy_hip*dy_hip + dz_hip*dz_hip;
    const float kHipMoveThresh = 0.00000025f; 

    if (hip_d2 > kHipMoveThresh) {
        sf.last_hip_change_ms = now;
    }

    float dx_net = net_pos.x - sf.last_net.x;
    float dy_net = net_pos.y - sf.last_net.y;
    float dz_net = net_pos.z - sf.last_net.z;
    float net_d2 = dx_net*dx_net + dy_net*dy_net + dz_net*dz_net;
    const float kNetMoveThresh = 0.0001f;
    bool net_moving = net_d2 > kNetMoveThresh;
    bool hip_moving = hip_d2 > kNetMoveThresh;

    if (net_moving && !hip_moving) sf.stale_frames_div++;
    else                            sf.stale_frames_div = 0;

    sf.last_hip = hip_pos;
    sf.last_net = net_pos;
    sf.last_seen_time = now;

    bool stale_time = (now - sf.last_hip_change_ms) > kStaleTimeoutSec;
    bool stale_div  = sf.stale_frames_div >= 3;
    bool stale_jump = (net_d2 > 0.04f) && !hip_moving;  
    bool stale = stale_time || stale_div || stale_jump;

    if (g_skel_fresh.size() > 128) {
        for (auto it = g_skel_fresh.begin(); it != g_skel_fresh.end();) {
            if (now - it->second.last_seen_time > 30.0) it = g_skel_fresh.erase(it);
            else ++it;
        }
    }

    sf.cached_net   = net_pos;
    sf.cached_frame = frame;
    sf.cached_stale = stale;
    return stale;
}

static Vector3 SmartBonePos(uint64_t player, uint64_t bone_off, int bone_slot) {
    if (!player) return Vector3::Zero();
    Vector3 raw = GetBonePosition(player, bone_off);

    bones_are_stale(player);
    auto& sf = g_skel_fresh[player];

    const bool is_fresh = !sf.cached_stale;
    const Vector3 net   = sf.cached_net;

    const bool raw_valid = (raw.x != 0.f || raw.y != 0.f || raw.z != 0.f);
    if (is_fresh && raw_valid && bone_slot >= 0 && bone_slot < 24) {

        float dx = raw.x - net.x;
        float dy = raw.y - net.y;
        float dz = raw.z - net.z;
        if (dx*dx + dy*dy + dz*dz < 9.f) {
            sf.rel_from_net[bone_slot] = { dx, dy, dz };
            sf.pose_cached_time = ImGui::GetTime();
            sf.pose_cached = true;
        }
        return raw;
    }


    if (!is_fresh && sf.pose_cached && bone_slot >= 0 && bone_slot < 24) {
        Vector3 rel = sf.rel_from_net[bone_slot];

        if (rel.x != 0.f || rel.y != 0.f || rel.z != 0.f) {
            return { net.x + rel.x, net.y + rel.y, net.z + rel.z };
        }
    }

    return raw;
}

extern ImFont* espFont;
extern ImFont* weapon;

static ImU32 get_color_with_rgb(bool rgb_enabled, float rgb_speed, ImVec4 color, float alpha) {
    if (!rgb_enabled) {
        return IM_COL32(color.x * 255, color.y * 255, color.z * 255, color.w * 255 * alpha);
    }
    
    float time = ImGui::GetTime();
    float r = (sinf(time * rgb_speed) + 1.0f) * 0.5f;
    float g = (sinf(time * rgb_speed + 2.0f) + 1.0f) * 0.5f;
    float b = (sinf(time * rgb_speed + 4.0f) + 1.0f) * 0.5f;
    
    return IM_COL32(r * 255, g * 255, b * 255, color.w * 255 * alpha);
}

static int get_player_weapon_id(uint64_t player) {
    if (!player) return 0;

    uint64_t weaponry = rpm<uint64_t>(player + 0x88);
    if (!weaponry) return 0;

    uint8_t id = rpm<uint8_t>(weaponry + 0x88);
    if (id > 0 && id < 96) return (int)id;
    
    uint64_t weaponCtrl = rpm<uint64_t>(weaponry + 0xA0);
    if (!weaponCtrl) return 0;
    
    int id2 = rpm<int>(weaponCtrl + 0x18);
    if (id2 > 0) return id2;
    
    uint64_t gunParams = rpm<uint64_t>(weaponCtrl + 0x168);
    if (gunParams) {
        int id3 = rpm<int>(gunParams + 0x18);
        if (id3 > 0) return id3;
    }
    
    return 0;
}

static const char* get_weapon_icon(const std::string& weaponName) {
    if (weaponName.find("AKR") != std::string::npos) return "e";
    if (weaponName.find("AK-47") != std::string::npos) return "b";
    if (weaponName.find("M4A1") != std::string::npos) return "w";
    if (weaponName.find("FAMAS") != std::string::npos) return "t";
    if (weaponName.find("VAL") != std::string::npos) return "v";
    if (weaponName.find("AWP") != std::string::npos || weaponName.find("AWM") != std::string::npos) return "n";
    if (weaponName.find("M110") != std::string::npos) return "o";
    if (weaponName.find("M60") != std::string::npos) return "z";
    if (weaponName.find("USP") != std::string::npos) return "a";
    if (weaponName.find("G22") != std::string::npos) return "c";
    if (weaponName.find("P350") != std::string::npos) return "y";
    if (weaponName.find("Five") != std::string::npos || weaponName.find("SeveN") != std::string::npos) return "u";
    if (weaponName.find("Desert") != std::string::npos || weaponName.find("Eagle") != std::string::npos) return "f";
    if (weaponName.find("Dual") != std::string::npos) return "s";
    if (weaponName.find("UZI") != std::string::npos) return "d";
    if (weaponName.find("UMP") != std::string::npos) return "q";
    if (weaponName.find("MAC-10") != std::string::npos || weaponName.find("MAC10") != std::string::npos) return "l";
    if (weaponName.find("P90") != std::string::npos) return "m";
    if (weaponName.find("MPT") != std::string::npos || weaponName.find("MP7") != std::string::npos) return "d";
    if (weaponName.find("Nova") != std::string::npos ||
        weaponName.find("XM1014") != std::string::npos ||
        weaponName.find("Sawed") != std::string::npos ||
        weaponName.find("MAG-7") != std::string::npos ||
        weaponName.find("SPAS") != std::string::npos) return "k";
    if (weaponName.find("M249") != std::string::npos || weaponName.find("Negev") != std::string::npos) return "j";
    if (weaponName.find("Knife") != std::string::npos || 
        weaponName.find("Bayonet") != std::string::npos ||
        weaponName.find("Scorpion") != std::string::npos ||
        weaponName.find("Karambit") != std::string::npos ||
        weaponName.find("Butterfly") != std::string::npos) return "j";
    if (weaponName.find("HE") != std::string::npos || weaponName.find("Grenade") != std::string::npos) return "O";
    if (weaponName.find("Smoke") != std::string::npos) return "P";
    if (weaponName.find("Flash") != std::string::npos) return "Q";
    
    return "?";
}

void visuals::dheadcircle(uint64_t player, float a) {
    if (a < 0.01f) return;
    if (!cfg::esp::head_circle) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    uint64_t PlayerManager = get_player_manager();
    if (!PlayerManager) return;
    
    uint64_t LocalPlayer = rpm<uint64_t>(PlayerManager + offsets::manager::local());
    if (!LocalPlayer) return;
    
    matrix ViewMatrix = player::view_matrix(LocalPlayer);
    
    Vector3 head_pos = SmartBonePos(player, 0x20, 0);
    if (head_pos.x == 0 && head_pos.y == 0 && head_pos.z == 0) return;
    
    ImVec2 head_2d;
    if (world_to_screen(head_pos, ViewMatrix, head_2d)) {
        ImU32 color;
        if (cfg::esp::head_circle_rgb) {
            float time = ImGui::GetTime();
            float r = (sinf(time * cfg::esp::head_circle_rgb_speed) + 1.0f) * 0.5f;
            float g = (sinf(time * cfg::esp::head_circle_rgb_speed + 2.0f) + 1.0f) * 0.5f;
            float b = (sinf(time * cfg::esp::head_circle_rgb_speed + 4.0f) + 1.0f) * 0.5f;
            color = IM_COL32(r * 255, g * 255, b * 255, (int)(255 * a));
        } else {
            color = IM_COL32(
                cfg::esp::head_circle_col.x * 255,
                cfg::esp::head_circle_col.y * 255,
                cfg::esp::head_circle_col.z * 255,
                (int)(255 * a)
            );
        }
        
        dl->AddCircle(head_2d, 10.0f, color, 0, cfg::esp::head_circle_thickness);
    }
}

void visuals::dskeleton(uint64_t player, const matrix& viewMatrix, float a) {
    if (a < 0.01f) return;
    if (!cfg::esp::skeleton) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    
    ImU32 skeleton_color;
    if (cfg::esp::skeleton_rgb) {
        float time = ImGui::GetTime();
        float r = (sinf(time * cfg::esp::skeleton_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::skeleton_rgb_speed + 2.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::skeleton_rgb_speed + 4.0f * IM_PI / 3.0f) + 1.0f) * 0.5f;
        skeleton_color = IM_COL32(r * 255, g * 255, b * 255, (int)(255 * a));
    } else {
        skeleton_color = IM_COL32(
            cfg::esp::skeleton_col.x * 255,
            cfg::esp::skeleton_col.y * 255,
            cfg::esp::skeleton_col.z * 255,
            (int)(255 * a)
        );
    }
    
    auto getBoneScreen = [&](uint64_t boneOffset, int bone_slot, bool& visible) -> ImVec2 {
        Vector3 pos = SmartBonePos(player, boneOffset, bone_slot);
        ImVec2 screen;
        visible = world_to_screen(pos, viewMatrix, screen);
        return screen;
    };

    bool visible[20];
    ImVec2 bones[20];

bones[0]  = getBoneScreen(0x20,  0, visible[0]);   // head
bones[1]  = getBoneScreen(0x28,  1, visible[1]);   // neck
bones[2]  = getBoneScreen(0x30,  2, visible[2]);   // spine
bones[3]  = getBoneScreen(0x38,  3, visible[3]);   // spine1
bones[4]  = getBoneScreen(0x40,  4, visible[4]);   // spine2
bones[5]  = getBoneScreen(0x88,  5, visible[5]);   // hip
bones[6]  = getBoneScreen(0x48,  6, visible[6]);   // left_shoulder
bones[7]  = getBoneScreen(0x50,  7, visible[7]);   // left_upperarm
bones[8]  = getBoneScreen(0x58,  8, visible[8]);   // left_forearm
bones[9]  = getBoneScreen(0x60,  9, visible[9]);   // left_hand
bones[10] = getBoneScreen(0x68, 10, visible[10]);  // right_shoulder
bones[11] = getBoneScreen(0x70, 11, visible[11]);  // right_upperarm
bones[12] = getBoneScreen(0x78, 12, visible[12]);  // right_forearm
bones[13] = getBoneScreen(0x80, 13, visible[13]);  // right_hand
bones[14] = getBoneScreen(0x90, 14, visible[14]);  // left_upleg
bones[15] = getBoneScreen(0x98, 15, visible[15]);  // left_leg
bones[16] = getBoneScreen(0xA0, 16, visible[16]);  // left_foot
bones[17] = getBoneScreen(0xB0, 17, visible[17]);  // right_upleg
bones[18] = getBoneScreen(0xB8, 18, visible[18]);  // right_leg
bones[19] = getBoneScreen(0xC0, 19, visible[19]);  // right_foot
    
    auto drawLine = [&](int i1, int i2) {
        if (visible[i1] && visible[i2]) {
            dl->AddLine(bones[i1], bones[i2], skeleton_color, cfg::esp::skeleton_thickness);
        }
    };
    
    drawLine(0, 1);
    drawLine(1, 2);
    drawLine(2, 3);
    drawLine(3, 4);
    drawLine(4, 5);
    drawLine(4, 6);
    drawLine(6, 7);
    drawLine(7, 8);
    drawLine(8, 9);
    drawLine(4, 10);
    drawLine(10, 11);
    drawLine(11, 12);
    drawLine(12, 13);
    drawLine(5, 14);
    drawLine(14, 15);
    drawLine(15, 16);
    drawLine(5, 17);
    drawLine(17, 18);
    drawLine(18, 19);
}

void visuals::ddevice(uint64_t player, const ImVec2& box_min, const ImVec2& box_max, float a) {
    if (a < 0.01f) return;
    if (!cfg::esp::device_icon) return;
    
    int platformVal = player::platform(player);
    if (platformVal == 0) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    
    ImU32 color;
    if (cfg::esp::device_rgb) {
        float time = ImGui::GetTime();
        float r = (sinf(time * cfg::esp::device_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::device_rgb_speed + 2.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::device_rgb_speed + 4.0f) + 1.0f) * 0.5f;
        color = IM_COL32(r * 255, g * 255, b * 255, (int)(255 * a));
    } else {
        color = IM_COL32(
            cfg::esp::device_col.x * 255,
            cfg::esp::device_col.y * 255,
            cfg::esp::device_col.z * 255,
            (int)(255 * a)
        );
    }
    
    static unsigned int androidTex = 0;
    static unsigned int iosTex = 0;
    static bool loaded = false;
    
    if (!loaded) {
        androidTex = loadTextureFromMemory(androidd_png, androidd_size);
        iosTex = loadTextureFromMemory(ios_png, ios_size);
        loaded = true;
    }
    
    unsigned int tex = (platformVal == 1) ? androidTex : iosTex;
    if (!tex) return;
    
    float iconSize = 25.0f;
    ImVec2 iconPos(box_max.x + 5.0f, box_min.y);
    
    dl->AddImage((void*)(intptr_t)tex, 
                 ImVec2(iconPos.x, iconPos.y),
                 ImVec2(iconPos.x + iconSize, iconPos.y + iconSize),
                 ImVec2(0, 0), ImVec2(1, 1), color);
}

// ==================== FOOTSTEP CIRCLES ====================

void visuals::add_footstep_circle(uint64_t player_id, const Vector3& foot_pos) {
    FootstepCircle3D newCircle;
    newCircle.position = foot_pos;
    newCircle.spawn_time = ImGui::GetTime();
    newCircle.alpha = 1.0f;
    newCircle.radius = cfg::footstep_circles_size;
    newCircle.player_id = player_id;
    
    visuals::g_footstep_circles.push_back(newCircle);
    
    if (visuals::g_footstep_circles.size() > 30) {
        visuals::g_footstep_circles.erase(visuals::g_footstep_circles.begin());
    }
}

void visuals::update_footstep_circles() {
    float current_time = ImGui::GetTime();
    float lifetime = cfg::footstep_circles_lifetime;
    
    for (auto it = visuals::g_footstep_circles.begin(); it != visuals::g_footstep_circles.end();) {
        if (current_time - it->spawn_time >= lifetime) {
            it = visuals::g_footstep_circles.erase(it);
        } else {
            it->alpha = 1.0f - ((current_time - it->spawn_time) / lifetime);

            it->radius = cfg::footstep_circles_size;
            ++it;
        }
    }
}

void visuals::draw_footstep_circle_3d(const Vector3& pos, float radius, float alpha, ImU32 color) {
    uint64_t PlayerManager = get_player_manager();
    if (!PlayerManager) return;
    
    uint64_t LocalPlayer = rpm<uint64_t>(PlayerManager + offsets::manager::local());
    if (!LocalPlayer) return;
    
    matrix ViewMatrix = player::view_matrix(LocalPlayer);
    
    // Ограничиваем радиус отрисовки, чтобы круг не уходил за экран
    float draw_radius = radius;
    if (draw_radius > 50.0f) draw_radius = 50.0f;
    
    const int segments = 32;
    ImVec2 prev_screen;
    bool prev_valid = false;
    
    for (int i = 0; i <= segments; i++) {
        float angle = (float)i / segments * IM_PI * 2.0f;
        float x = pos.x + cosf(angle) * draw_radius;
        float z = pos.z + sinf(angle) * draw_radius;
        Vector3 point_pos(x, pos.y + 0.1f, z);
        
        ImVec2 screen;
        if (world_to_screen(point_pos, ViewMatrix, screen)) {
            if (prev_valid) {
                ImGui::GetBackgroundDrawList()->AddLine(prev_screen, screen, color, 1.5f);
            }
            prev_screen = screen;
            prev_valid = true;
        } else {
            prev_valid = false;
        }
    }
}

void visuals::draw_footstep_circles() {
    if (!cfg::footstep_circles || visuals::g_footstep_circles.empty()) return;
    
    float current_time = ImGui::GetTime();
    
    for (const auto& circle : visuals::g_footstep_circles) {
        if (circle.alpha <= 0.05f) continue;
        
        ImU32 color;
        if (cfg::footstep_circles_rgb) {
            float r = (sinf(current_time * cfg::footstep_circles_rgb_speed) + 1.0f) * 0.5f;
            float g = (sinf(current_time * cfg::footstep_circles_rgb_speed + 2.0f) + 1.0f) * 0.5f;
            float b = (sinf(current_time * cfg::footstep_circles_rgb_speed + 4.0f) + 1.0f) * 0.5f;
            color = IM_COL32(r * 255, g * 255, b * 255, (int)(255 * circle.alpha));
        } else {
            color = IM_COL32(
                cfg::footstep_circles_color.x * 255,
                cfg::footstep_circles_color.y * 255,
                cfg::footstep_circles_color.z * 255,
                (int)(255 * circle.alpha)
            );
        }
        
        draw_footstep_circle_3d(circle.position, circle.radius, circle.alpha, color);
    }
}

// ==================== ОСНОВНАЯ ФУНКЦИЯ DRAW ====================

void visuals::draw() {
    bool any = cfg::esp::box || cfg::esp::name || cfg::esp::health || cfg::esp::distance || 
               cfg::esp::snaplines || cfg::esp::filled_box || cfg::esp::weapon_icon || 
               cfg::esp::head_circle || cfg::esp::skeleton || cfg::esp::device_icon ||
               cfg::footstep_circles || cfg::esp::grenade_esp ||
               cfg::esp::chams_outline;
    if (!any) return;

    uint64_t PlayerManager = get_player_manager();
    if (!PlayerManager) return;

    uint64_t LocalPlayer = rpm<uint64_t>(PlayerManager + offsets::manager::local());
    if (!LocalPlayer) return;

    // ВЫНЕСЛИ ViewMatrix ЗА ЦИКЛ (ОПТИМИЗАЦИЯ)
    matrix ViewMatrix = player::view_matrix(LocalPlayer);
    Vector3 LocalPosition = player::position(LocalPlayer);
    int LocalTeam = rpm<uint8_t>(LocalPlayer + offsets::player::team());

    uint64_t PlayerList = rpm<uint64_t>(PlayerManager + offsets::manager::list());
    if (!PlayerList) return;

    int PlayerCount = rpm<int>(PlayerList + offsets::manager::list_size());
    if (PlayerCount <= 0 || PlayerCount > 64) return;

    uint64_t ListBuffer = rpm<uint64_t>(PlayerList + offsets::list::buffer());
    if (!ListBuffer) return;

    for (int i = 0; i < PlayerCount; i++) {
        uint64_t Player = rpm<uint64_t>(ListBuffer + offsets::list::entry() + offsets::list::stride() * i);
        if (!Player || Player == LocalPlayer) continue;

        uint8_t PlayerTeam = rpm<uint8_t>(Player + offsets::player::team());
        if (PlayerTeam == static_cast<uint8_t>(LocalTeam)) continue;

        Vector3 PlayerPosition = player::position(Player);
        if (PlayerPosition.x == 0.f && PlayerPosition.y == 0.f && PlayerPosition.z == 0.f) continue;

        int Health = player::health(Player);
        if (Health <= 0) continue;

        float Distance = calculate_distance(PlayerPosition, LocalPosition);
        if (Distance > 500.f) continue;
        
        if (cfg::footstep_circles) {
            float current_time = ImGui::GetTime();
            
            auto it = visuals::g_last_footstep_time.find(Player);
            float last_time = (it != visuals::g_last_footstep_time.end()) ? it->second : 0.0f;
            
            if (current_time - last_time >= 1.5f) {

                Vector3 footPosition = SmartBonePos(Player, 0x88, 5);  // hip slot=5
                if (footPosition.x == 0 && footPosition.y == 0 && footPosition.z == 0) {
                    footPosition = PlayerPosition;
                }
                footPosition.y = PlayerPosition.y + 0.1f;
                add_footstep_circle(Player, footPosition);
                visuals::g_last_footstep_time[Player] = current_time;
            }
        }

        Vector3 HeadPosition(PlayerPosition.x, PlayerPosition.y + 1.67f, PlayerPosition.z);

        ImVec2 ScreenHead, ScreenFoot;
        bool HeadVisible = world_to_screen(HeadPosition, ViewMatrix, ScreenHead);
        bool FootVisible = world_to_screen(PlayerPosition, ViewMatrix, ScreenFoot);
        if (!HeadVisible || !FootVisible) continue;

        float x1 = roundf(ScreenHead.x);
        float y1 = roundf(fminf(ScreenHead.y, ScreenFoot.y));
        float x2 = roundf(ScreenFoot.x);
        float y2 = roundf(fmaxf(ScreenHead.y, ScreenFoot.y));

        float bh = fabsf(y2 - y1);
        float bw = roundf(bh * 0.25f);
        float cx = roundf((x1 + x2) * 0.5f);

        ImVec2 BoxMin(cx - bw, y1);
        ImVec2 BoxMax(cx + bw, y2);

        float font_sz = cfg::visuals::esp_font_size;

        if (cfg::esp::snaplines) visuals::dsnaplines(BoxMin, BoxMax, 1.0f);
        if (cfg::esp::filled_box) visuals::dfill(BoxMin, BoxMax, 1.0f);
        if (cfg::esp::box) visuals::dbox(BoxMin, BoxMax, 1.0f);
        if (cfg::esp::health) visuals::dhp(Health, BoxMin, BoxMax, bh, 1.0f);
        
        if (cfg::esp::name) {
            read_string PlayerName = player::name(Player);
            std::string ns = PlayerName.as_utf8();
            if (!ns.empty()) visuals::dnick(ns.c_str(), BoxMin, cx, font_sz, 1.0f);
        }

        if (cfg::esp::weapon_icon) visuals::dweapon(Player, BoxMin, BoxMax, 1.0f);
        if (cfg::esp::device_icon) visuals::ddevice(Player, BoxMin, BoxMax, 1.0f);
        if (cfg::esp::distance) visuals::ddist(Distance, BoxMax.x, BoxMin.y, font_sz, 1.0f);
        if (cfg::esp::head_circle) visuals::dheadcircle(Player, 1.0f);
        if (cfg::esp::skeleton) visuals::dskeleton(Player, ViewMatrix, 1.0f);
    }

    if (cfg::footstep_circles) {
        update_footstep_circles();
        draw_footstep_circles();
    } else {
        visuals::g_footstep_circles.clear();
    }
    
    if (cfg::esp::grenade_esp) {
        draw_grenades();
    } else {
        visuals::g_grenades.clear();
        visuals::g_grenadeTrails.clear();
    }
}

// ==================== ОСТАЛЬНЫЕ ФУНКЦИИ ====================

void visuals::dweapon(uint64_t player, const ImVec2& box_min, const ImVec2& box_max, float a) {
    if (!cfg::esp::weapon_icon) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl || !weapon) return;
    
    std::string ws;

    uint64_t weapry = rpm<uint64_t>(player + 0x88);
    if (weapry) {
        uint64_t weap = rpm<uint64_t>(weapry + 0xA0);
        if (weap) {
            uint64_t weapp = rpm<uint64_t>(weap + 0xA8);
            if (weapp) {
                uint64_t strPtr = rpm<uint64_t>(weapp + 0x20);
                if (strPtr) {
                    read_string s = rpm<read_string>(strPtr);
                    ws = s.as_utf8();
                }
            }
        }
    }
    if (ws.empty()) return;
    
    const char* icon = get_weapon_icon(ws);
    if (!icon || icon[0] == '?') return;
    
    float cx = (box_min.x + box_max.x) * 0.5f;
    float weaponY = box_max.y + 5.0f;
    
    ImU32 icon_color;
    if (cfg::esp::weapon_rgb) {
        float time = ImGui::GetTime();
        float r = (sinf(time * cfg::esp::weapon_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::weapon_rgb_speed + 2.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::weapon_rgb_speed + 4.0f) + 1.0f) * 0.5f;
        icon_color = IM_COL32(r * 255, g * 255, b * 255, (int)(255 * a));
    } else {
        icon_color = IM_COL32(
            cfg::esp::weapon_col.x * 255,
            cfg::esp::weapon_col.y * 255,
            cfg::esp::weapon_col.z * 255,
            (int)(255 * a)
        );
    }
    
    float weapon_size = cfg::visuals::esp_font_size * 2.2f;
    if (weapon_size < 24.0f) weapon_size = 24.0f;
    if (weapon_size > 50.0f) weapon_size = 50.0f;
    
    ImVec2 textSize = weapon->CalcTextSizeA(weapon_size, FLT_MAX, 0.0f, icon);
    ImVec2 textPos(cx - textSize.x * 0.5f, weaponY);
    
    dl->AddText(weapon, weapon_size, ImVec2(textPos.x + 1, textPos.y + 1), 
        IM_COL32(0, 0, 0, (int)(180 * a)), icon);
    dl->AddText(weapon, weapon_size, textPos, icon_color, icon);
}

void visuals::dbox(const ImVec2& t, const ImVec2& b, float a) {
    if (a < 0.01f) return;
    if (!cfg::esp::box) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    float x1 = t.x, y1 = t.y, x2 = b.x, y2 = b.y;
    float r = cfg::esp::box_rounding;
    ImU32 col = get_color_with_rgb(cfg::esp::box_rgb, cfg::esp::box_rgb_speed, cfg::esp::box_col, a);

    if (cfg::esp::box_type == 0) {
        if (cfg::esp::box_shadow) {
            dl->AddRect(ImVec2(x1 + 2.f, y1 + 2.f), ImVec2(x2 + 2.f, y2 + 2.f), IM_COL32(0, 0, 0, (int)(100 * a)), r, 0, 2.f);
            dl->AddRect(ImVec2(x1 - 1.f, y1 - 1.f), ImVec2(x2 + 1.f, y2 + 1.f), IM_COL32(0, 0, 0, (int)(180 * a)), r, 0, 1.f);
        }
        dl->AddRect(ImVec2(x1, y1), ImVec2(x2, y2), col, r, 0, 1.f);
    } else {
        float w = x2 - x1, h = y2 - y1;
        float sz = std::min(w, h) * 0.25f;
        float cr = std::min(r, sz * 0.5f);
        
        ImU32 s1 = cfg::esp::box_shadow ? IM_COL32(0, 0, 0, (int)(100 * a)) : col;
        ImU32 s2 = cfg::esp::box_shadow ? IM_COL32(0, 0, 0, (int)(180 * a)) : col;

        auto corner = [&](float cx, float cy, float dx, float dy) {
            if (cr > 0.5f) {
                float arc_cx = cx + dx * cr;
                float arc_cy = cy + dy * cr;
                float angle_start, angle_end;
                if (dx > 0 && dy > 0) { angle_start = 3.14159265f; angle_end = 4.71238898f; }
                else if (dx < 0 && dy > 0) { angle_start = 4.71238898f; angle_end = 6.28318530f; }
                else if (dx > 0 && dy < 0) { angle_start = 1.57079632f; angle_end = 3.14159265f; }
                else { angle_start = 0.f; angle_end = 1.57079632f; }

                if (cfg::esp::box_shadow) {
                    dl->PathArcTo(ImVec2(arc_cx + 2.f * (dx > 0 ? 1 : -1), arc_cy + 2.f * (dy > 0 ? 1 : -1)), cr, angle_start, angle_end, 8);
                    dl->PathStroke(s1, 0, 2.f);
                    dl->AddLine(ImVec2(cx + dx * cr, cy + 2.f * (dy > 0 ? 1 : -1)), ImVec2(cx + dx * sz, cy + 2.f * (dy > 0 ? 1 : -1)), s1, 2.f);
                    dl->AddLine(ImVec2(cx + 2.f * (dx > 0 ? 1 : -1), cy + dy * cr), ImVec2(cx + 2.f * (dx > 0 ? 1 : -1), cy + dy * sz), s1, 2.f);

                    dl->PathArcTo(ImVec2(arc_cx, arc_cy), cr, angle_start, angle_end, 8);
                    dl->PathStroke(s2, 0, 1.f);
                    dl->AddLine(ImVec2(cx + dx * cr, cy), ImVec2(cx + dx * sz, cy), s2, 1.f);
                    dl->AddLine(ImVec2(cx, cy + dy * cr), ImVec2(cx, cy + dy * sz), s2, 1.f);
                }

                dl->PathArcTo(ImVec2(arc_cx, arc_cy), cr, angle_start, angle_end, 8);
                dl->PathStroke(col, 0, 1.f);
                dl->AddLine(ImVec2(cx + dx * cr, cy), ImVec2(cx + dx * sz, cy), col, 1.f);
                dl->AddLine(ImVec2(cx, cy + dy * cr), ImVec2(cx, cy + dy * sz), col, 1.f);
            } else {
                if (cfg::esp::box_shadow) {
                    dl->AddLine(ImVec2(cx + 2.f * (dx > 0 ? 1 : -1), cy + 2.f * (dy > 0 ? 1 : -1)), ImVec2(cx + dx * sz + 2.f * (dx > 0 ? 1 : -1), cy + 2.f * (dy > 0 ? 1 : -1)), s1, 2.f);
                    dl->AddLine(ImVec2(cx + 2.f * (dx > 0 ? 1 : -1), cy + 2.f * (dy > 0 ? 1 : -1)), ImVec2(cx + 2.f * (dx > 0 ? 1 : -1), cy + dy * sz + 2.f * (dy > 0 ? 1 : -1)), s1, 2.f);
                    dl->AddLine(ImVec2(cx, cy), ImVec2(cx + dx * sz, cy), s2, 1.f);
                    dl->AddLine(ImVec2(cx, cy), ImVec2(cx, cy + dy * sz), s2, 1.f);
                }
                dl->AddLine(ImVec2(cx, cy), ImVec2(cx + dx * sz, cy), col, 1.f);
                dl->AddLine(ImVec2(cx, cy), ImVec2(cx, cy + dy * sz), col, 1.f);
            }
        };
        corner(x1, y1, 1, 1);
        corner(x2, y1, -1, 1);
        corner(x1, y2, 1, -1);
        corner(x2, y2, -1, -1);
    }
}

void visuals::dhp(int hp, const ImVec2& t, const ImVec2& b, float box_h, float a) {
    if (a < 0.01f) return;
    if (!cfg::esp::health) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    hp = std::clamp(hp, 0, 100);
    float pct = hp / 100.f;
    float bx = roundf(t.x - 6.f);
    float bw = 3.f;
    float bh = roundf(b.y - t.y);
    float fh = bh * pct;
    float bot_y = b.y;
    float fill_top = roundf(bot_y - fh);

    dl->AddRectFilled(ImVec2(bx - 2.f, t.y - 2.f), ImVec2(bx + bw + 2.f, bot_y + 2.f), IM_COL32(0, 0, 0, (int)(120 * a)), 1.f);
    dl->AddRectFilled(ImVec2(bx - 1.f, t.y - 1.f), ImVec2(bx + bw + 1.f, bot_y + 1.f), IM_COL32(0, 0, 0, (int)(200 * a)), 0.f);
    dl->AddRect(ImVec2(bx - 1.f, t.y - 1.f), ImVec2(bx + bw + 1.f, bot_y + 1.f), IM_COL32(30, 30, 30, (int)(255 * a)), 0, 0, 1.f);

    ImU32 col_top = get_color_with_rgb(cfg::esp::health_rgb, cfg::esp::health_rgb_speed, cfg::esp::health_col, a);
    ImU32 col_bot = IM_COL32(
        static_cast<int>(cfg::esp::health_col.x * 180),
        static_cast<int>(cfg::esp::health_col.y * 180),
        static_cast<int>(cfg::esp::health_col.z * 180),
        static_cast<int>(cfg::esp::health_col.w * 255 * a)
    );

    if (fh > 1.f) dl->AddRectFilledMultiColor(ImVec2(bx, fill_top), ImVec2(bx + bw, bot_y), col_top, col_top, col_bot, col_bot);

    if (hp < 100 && espFont && bh > 20.f) {
        char txt[8];
        snprintf(txt, sizeof(txt), "%d", hp);
        float fs = cfg::visuals::esp_font_size * 0.6f;
        if (fs < 8.0f) fs = 8.0f;
        ImVec2 ts = espFont->CalcTextSizeA(fs, FLT_MAX, 0.f, txt);
        float tx = roundf(bx + (bw - ts.x) * 0.5f);
        float ty = roundf(fill_top - ts.y * 0.5f);
        if (ty < t.y) ty = t.y;
        if (ty + ts.y > bot_y) ty = bot_y - ts.y;
        draw_text_outlined(dl, espFont, fs, ImVec2(tx, ty), IM_COL32(255, 255, 255, (int)(255 * a)), txt);
    }
}

void visuals::dnick(const char* name, const ImVec2& box_min, float cx, float sz, float a) {
    if (!cfg::esp::name) return;
    if (!espFont || a < 0.01f || !name) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 ts = espFont->CalcTextSizeA(sz, FLT_MAX, 0.f, name);
    ImVec2 tp(roundf(cx - ts.x * 0.5f), roundf(box_min.y - ts.y - 4.f));
    ImU32 col = get_color_with_rgb(cfg::esp::name_rgb, cfg::esp::name_rgb_speed, cfg::esp::name_col, a);
    draw_text_outlined(dl, espFont, sz, tp, col, name);
}

void visuals::ddist(float dist, float x, float y, float sz, float a) {
    if (!cfg::esp::distance) return;
    if (!espFont || a < 0.01f) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    char txt[16];
    snprintf(txt, sizeof(txt), "%dm", static_cast<int>(dist));
    ImVec2 tp(roundf(x + 5.f), roundf(y + 25.f));
    ImU32 col = get_color_with_rgb(cfg::esp::distance_rgb, cfg::esp::distance_rgb_speed, cfg::esp::distance_col, a);
    draw_text_outlined(dl, espFont, sz, tp, col, txt);
}

void visuals::dsnaplines(const ImVec2& box_min, const ImVec2& box_max, float a) {
    if (a < 0.01f) return;
    if (!cfg::esp::snaplines) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImU32 col = get_color_with_rgb(cfg::esp::snaplines_rgb, cfg::esp::snaplines_rgb_speed, cfg::esp::snaplines_col, a);
    float cx = (box_min.x + box_max.x) * 0.5f;
    ImVec2 target, start;

    switch (cfg::esp::snaplines_type) {
        case 0: target = ImVec2(cx, box_max.y); start = ImVec2(g_sw * 0.5f, g_sh); break;
        case 1: target = ImVec2(cx, box_min.y); start = ImVec2(g_sw * 0.5f, 0); break;
        case 2: target = ImVec2(cx, (box_min.y + box_max.y) * 0.5f); start = ImVec2(g_sw * 0.5f, g_sh * 0.5f); break;
    }

    dl->AddLine(start, target, IM_COL32(0, 0, 0, (int)(180 * a)), 2.f);
    dl->AddLine(start, target, col, 1.f);
}

void visuals::dfill(const ImVec2& box_min, const ImVec2& box_max, float a) {
    if (a < 0.01f) return;
    if (!cfg::esp::filled_box) return;
    
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    
    ImU32 fill_color;
    if (cfg::esp::fill_rgb) {
        float time = ImGui::GetTime();
        float r = (sinf(time * cfg::esp::fill_rgb_speed) + 1.0f) * 0.5f;
        float g = (sinf(time * cfg::esp::fill_rgb_speed + 2.0f) + 1.0f) * 0.5f;
        float b = (sinf(time * cfg::esp::fill_rgb_speed + 4.0f) + 1.0f) * 0.5f;
        int alpha = static_cast<int>(cfg::esp::fill_opacity * 255 * a);
        fill_color = IM_COL32(r * 255, g * 255, b * 255, alpha);
    } else {
        int r = static_cast<int>(cfg::esp::fill_col.x * 255);
        int g = static_cast<int>(cfg::esp::fill_col.y * 255);
        int b = static_cast<int>(cfg::esp::fill_col.z * 255);
        int alpha = static_cast<int>(cfg::esp::fill_opacity * 255 * a);
        fill_color = IM_COL32(r, g, b, alpha);
    }

    if (cfg::esp::fill_type == 0) {
        dl->AddRectFilled(box_min, box_max, fill_color);
    } else {
        if (cfg::esp::fill_rgb) {
            dl->AddRectFilledMultiColor(box_min, box_max, 
                fill_color, fill_color, 
                IM_COL32((fill_color >> 0) & 0xFF, (fill_color >> 8) & 0xFF, (fill_color >> 16) & 0xFF, 0),
                IM_COL32((fill_color >> 0) & 0xFF, (fill_color >> 8) & 0xFF, (fill_color >> 16) & 0xFF, 0));
        } else {
            int r = static_cast<int>(cfg::esp::fill_col.x * 255);
            int g = static_cast<int>(cfg::esp::fill_col.y * 255);
            int b = static_cast<int>(cfg::esp::fill_col.z * 255);
            int alpha = static_cast<int>(cfg::esp::fill_opacity * 255 * a);
            dl->AddRectFilledMultiColor(box_min, box_max, 
                IM_COL32(r, g, b, 0), IM_COL32(r, g, b, 0), 
                IM_COL32(r, g, b, alpha), IM_COL32(r, g, b, alpha));
        }
    }
}

void visuals::draw_text_outlined(ImDrawList* dl, ImFont* font, float size, const ImVec2& pos, ImU32 color, const char* text) {
    if (!font || !dl) return;
    int a = (color >> IM_COL32_A_SHIFT) & 0xFF;
    int s1 = static_cast<int>(a * 0.4f);
    int s2 = static_cast<int>(a * 0.7f);
    dl->AddText(font, size, ImVec2(pos.x + 2.f, pos.y + 2.f), IM_COL32(0, 0, 0, s1), text);
    dl->AddText(font, size, ImVec2(pos.x + 1.f, pos.y + 1.f), IM_COL32(0, 0, 0, s2), text);
    dl->AddText(font, size, pos, color, text);
}

// ==================== GRENADES ESP ====================

const char* visuals::get_grenade_name(int id) {
    switch(id) {
        case 91: return "HE";
        case 92: return "Smoke";
        case 93: return "Flash";
        case 94: return "Molotov";
        case 95: return "Incendiary";
        default: return "Nade";
    }
}

void visuals::update_grenades() {
    if (!cfg::esp::grenade_esp) {
        visuals::g_grenades.clear();
        visuals::g_grenadeTrails.clear();
        return;
    }
    
    LoadGrenadeTextures();
    
    uint64_t cls = rpm<uint64_t>(proc::lib + 151529784ULL);
    if (!cls) return;
    uint64_t p1 = rpm<uint64_t>(cls + 0x20);
    if (!p1) return;
    uint64_t p2 = rpm<uint64_t>(p1 + 0x30);
    if (!p2) return;
    uint64_t inst = rpm<uint64_t>(p2);
    if (!inst) return;
    
    uint64_t dict = rpm<uint64_t>(inst + 0x30);
    if (!dict) return;
    int cnt = rpm<int>(dict + 0x20);
    if (cnt <= 0 || cnt > 512) return;
    uint64_t entries = rpm<uint64_t>(dict + 0x18);
    if (!entries) return;
    
    float now = ImGui::GetTime();
    std::unordered_set<uint64_t> activeGrens;
    
    for (int i = 0; i < cnt; i++) {
        uint64_t gren = rpm<uint64_t>(entries + 0x20 + 0x18 * (uint64_t)i + 0x10);
        if (!gren || gren < 0x100000) continue;
        activeGrens.insert(gren);
        
        uint64_t transform = rpm<uint64_t>(gren + 0x40);
        Vector3 wp = transform ? GetTransformPosition(transform) : Vector3::Zero();
        if (wp.x == 0 && wp.y == 0 && wp.z == 0) continue;
        
        int gid = rpm<int>(gren + 0xC8);
        
        auto& info = visuals::g_grenades[gren];
        info.pos = wp;
        info.id = gid;
        info.lastSeen = now;
        info.active = true;
        info.memDur = (gid == 92) ? 20.0f : ((gid == 94 || gid == 95) ? 10.0f : 0.0f);
        
        if (cfg::esp::grenade_trail) {
            auto& trail = visuals::g_grenadeTrails[gren];
            if (trail.empty() || (wp - trail.back().pos).magnitude() > 0.05f) {
                trail.push_back({wp, now});
            }
            while (!trail.empty() && now - trail.front().time > cfg::esp::grenade_trail_duration) {
                trail.pop_front();
            }
        }
    }
    
    uint64_t pm = rpm<uint64_t>(rpm<uint64_t>(rpm<uint64_t>(rpm<uint64_t>(
        proc::lib + 152160984) + 0x20) + 0x30) + 0x0);
    if (!pm) return;
    uint64_t lp = rpm<uint64_t>(pm + 0x70);
    if (!lp) return;
    uint64_t cam = rpm<uint64_t>(rpm<uint64_t>(rpm<uint64_t>(lp + 0xE8) + 0x20) + 0x10);
    if (!cam) return;
    matrix ViewMatrix = rpm<matrix>(cam + 0xF0);
    
    float currentTime = ImGui::GetTime();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    
    for (auto it = visuals::g_grenades.begin(); it != visuals::g_grenades.end(); ) {
        auto& info = it->second;
        
        if (activeGrens.count(it->first)) {
            ++it;
            continue;
        }
        
        if (info.active) {
            info.active = false;
            info.lastSeen = currentTime;
        }
        
        float age = currentTime - info.lastSeen;
        if (info.memDur > 0.0f && age <= info.memDur) {
            int alpha = (int)(220.0f * (1.0f - age / info.memDur));
            ImU32 col = get_grenade_rgb_color(alpha);
            
            ImVec2 screenPos;
            bool onScreen = world_to_screen(info.pos, ViewMatrix, screenPos);
            
            if (cfg::esp::grenade_circle && (info.id == 92 || info.id == 94 || info.id == 95)) {
                float radius_m = (info.id == 92) ? 2.9f : 3.14f;
                const int cseg = 64;
                
                if (cfg::esp::grenade_fill_circle) {
                    float fillAlpha = alpha * cfg::esp::grenade_fill_alpha;
                    ImU32 fillCol = get_grenade_rgb_color(fillAlpha);
                    
                    for (int s = 0; s < cseg; s++) {
                        float a0 = (float)s / cseg * 2.0f * (float)M_PI;
                        float a1 = (float)(s + 1) / cseg * 2.0f * (float)M_PI;
                        Vector3 p0 = {
                            info.pos.x + cosf(a0) * radius_m,
                            info.pos.y - 0.05f,
                            info.pos.z + sinf(a0) * radius_m
                        };
                        Vector3 p1 = {
                            info.pos.x + cosf(a1) * radius_m,
                            info.pos.y - 0.05f,
                            info.pos.z + sinf(a1) * radius_m
                        };
                        Vector3 center = {info.pos.x, info.pos.y - 0.05f, info.pos.z};
                        ImVec2 sc0, sc1, sCenter;
                        bool v0 = world_to_screen(p0, ViewMatrix, sc0);
                        bool v1 = world_to_screen(p1, ViewMatrix, sc1);
                        bool vCenter = world_to_screen(center, ViewMatrix, sCenter);
                        if (v0 && v1 && vCenter) {
                            dl->AddTriangleFilled(sc0, sc1, sCenter, fillCol);
                        }
                    }
                }
                
                ImU32 cc = get_grenade_rgb_color(alpha / 2);
                ImVec2 prev_screen;
                bool prev_valid = false;
                for (int s = 0; s <= cseg; s++) {
                    float a0 = (float)s / cseg * 2.0f * (float)M_PI;
                    Vector3 p0 = {
                        info.pos.x + cosf(a0) * radius_m,
                        info.pos.y - 0.05f,
                        info.pos.z + sinf(a0) * radius_m
                    };
                    ImVec2 s0;
                    bool v0 = world_to_screen(p0, ViewMatrix, s0);
                    if (v0 && prev_valid) {
                        dl->AddLine(prev_screen, s0, cc, 2.0f);
                    }
                    prev_screen = s0;
                    prev_valid = v0;
                }
            }
            
            if (onScreen) {
                ImU32 col2 = get_grenade_rgb_color(alpha);
                float prog = 1.0f - age / info.memDur;
                
                dl->AddCircleFilled(screenPos, 11.0f, get_grenade_rgb_color((int)(alpha * 0.3f)));
                dl->AddCircle(screenPos, 13.0f, col2, 32, 2.0f);
                
                int seg = 32;
                float sa = -(float)M_PI * 0.5f;
                for (int s = 0; s < seg; s++) {
                    float a0 = sa + (float)s / seg * 2.0f * (float)M_PI;
                    float a1 = sa + (float)(s + 1) / seg * 2.0f * (float)M_PI;
                    if (a0 > sa + prog * 2.0f * (float)M_PI) break;
                    a1 = std::min(a1, sa + prog * 2.0f * (float)M_PI);
                    dl->AddLine(
                        ImVec2(screenPos.x + cosf(a0) * 17.0f, screenPos.y + sinf(a0) * 17.0f),
                        ImVec2(screenPos.x + cosf(a1) * 17.0f, screenPos.y + sinf(a1) * 17.0f),
                        col2, 2.5f
                    );
                }
            }
            
            ++it;
        } else {
            visuals::g_grenadeTrails.erase(it->first);
            it = visuals::g_grenades.erase(it);
        }
    }
}

void visuals::draw_grenades() {
    if (!cfg::esp::grenade_esp) return;
    
    uint64_t pm = rpm<uint64_t>(rpm<uint64_t>(rpm<uint64_t>(rpm<uint64_t>(
        proc::lib + 152178664) + 0x190) + 0x198) + 0x0);
    if (!pm) return;
    uint64_t lp = rpm<uint64_t>(pm + 0x70);
    if (!lp) return;
    uint64_t cam = rpm<uint64_t>(rpm<uint64_t>(rpm<uint64_t>(lp + 0xE8) + 0x20) + 0x10);
    if (!cam) return;
    matrix ViewMatrix = rpm<matrix>(cam + 0xF0);
    
    float now = ImGui::GetTime();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    
    for (auto& [grenPtr, info] : visuals::g_grenades) {
        if (!info.active) continue;
        
        ImVec2 screenPos;
        if (!world_to_screen(info.pos, ViewMatrix, screenPos)) continue;
        
        ImU32 col = get_grenade_rgb_color(255);
        
        if (cfg::esp::grenade_trail) {
            auto it = visuals::g_grenadeTrails.find(grenPtr);
            if (it != visuals::g_grenadeTrails.end()) {
                auto& trail = it->second;
                for (size_t ti = 1; ti < trail.size(); ti++) {
                    float age0 = now - trail[ti-1].time;
                    float age1 = now - trail[ti].time;
                    int a0 = (int)(220.0f * (1.0f - age0 / cfg::esp::grenade_trail_duration));
                    int a1 = (int)(220.0f * (1.0f - age1 / cfg::esp::grenade_trail_duration));
                    
                    ImVec2 s0, s1;
                    bool v0 = world_to_screen(trail[ti-1].pos, ViewMatrix, s0);
                    bool v1 = world_to_screen(trail[ti].pos, ViewMatrix, s1);
                    if (v0 && v1) {
                        dl->AddLine(s0, s1, get_grenade_rgb_color(std::max(a0, a1)), 
                                    cfg::esp::grenade_trail_thickness);
                    }
                }
            }
        }
        
        dl->AddCircleFilled(screenPos, 13.0f, get_grenade_rgb_color(50));
        dl->AddCircle(screenPos, 15.0f, col, 32, 2.0f);
        
        if (cfg::esp::grenade_icon) {
            unsigned int tex = GetGrenadeTexture(info.id);
            if (tex) {
                float iconSize = 20.0f;
                dl->AddImage((void*)(intptr_t)tex,
                    ImVec2(screenPos.x - iconSize/2, screenPos.y - iconSize/2),
                    ImVec2(screenPos.x + iconSize/2, screenPos.y + iconSize/2),
                    ImVec2(0, 0), ImVec2(1, 1), col);
            }
        }
        
        if (cfg::esp::grenade_text) {
            const char* gn = get_grenade_name(info.id);
            ImVec2 ts = ImGui::CalcTextSize(gn);
            dl->AddText(ImVec2(screenPos.x - ts.x * 0.5f + 1, screenPos.y + 17), IM_COL32(0, 0, 0, 180), gn);
            dl->AddText(ImVec2(screenPos.x - ts.x * 0.5f, screenPos.y + 16), col, gn);
        }
    }
    
    update_grenades();
}