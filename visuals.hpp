#pragma once

#include "imgui.h"
#include <cstdint>
#include <map>
#include <vector>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include "../other/vector3.h"
#include "../game/math.hpp"

// Структура для TMatrix
struct TMatrix {
    float position[4];
    float rotation[4];
    float scale[4];
};

// Структура для анимации ESP
struct PlayerAnimState {
    bool was_alive = true;
    float death_time = 0.0f;
    float alpha = 1.0f;
};

// Структура для Footstep Circles 3D
struct FootstepCircle3D {
    Vector3 position;
    float spawn_time;
    float alpha;
    float radius;
    uint64_t player_id;
    
    FootstepCircle3D() : position(Vector3::Zero()), spawn_time(0.0f), alpha(1.0f), radius(30.0f), player_id(0) {}
    FootstepCircle3D(Vector3 pos, float time, float rad, uint64_t id) : position(pos), spawn_time(time), alpha(1.0f), radius(rad), player_id(id) {}
};

// Структура для гранат
struct GrenadeInfo {
    Vector3 pos;
    int id;
    float lastSeen;
    float memDur;
    bool active;
    bool isLocal;
};

struct GrenadeTrailPoint {
    Vector3 pos;
    float time;
};

namespace visuals {
    // Хранилища для гранат 
    extern std::unordered_map<uint64_t, GrenadeInfo> g_grenades;
    extern std::unordered_map<uint64_t, std::deque<GrenadeTrailPoint>> g_grenadeTrails;
    extern std::vector<FootstepCircle3D> g_footstep_circles;
    extern std::map<uint64_t, float> g_last_footstep_time;
    
    // Функции
    void draw();
    void dbox(const ImVec2& t, const ImVec2& b, float a);
    void dhp(int hp, const ImVec2& t, const ImVec2& b, float box_h, float a);
    void dnick(const char* name, const ImVec2& box_min, float cx, float sz, float a);
    void ddist(float dist, float x, float y, float sz, float a);
    void dsnaplines(const ImVec2& box_min, const ImVec2& box_max, float a);
    void dfill(const ImVec2& box_min, const ImVec2& box_max, float a);
    void draw_text_outlined(ImDrawList* dl, ImFont* font, float size, const ImVec2& pos, ImU32 color, const char* text);
    void dweapon(uint64_t player, const ImVec2& box_min, const ImVec2& box_max, float a);
    void dskeleton(uint64_t player, const matrix& viewMatrix, float a);
    void draw_crosshair();
    void ddevice(uint64_t player, const ImVec2& box_min, const ImVec2& box_max, float a);
    void dheadcircle(uint64_t player, float a);
    void dchams_outline(uint64_t player, const matrix& viewMatrix, float a);
    
    // Footstep Circles функции
    void add_footstep_circle(uint64_t player_id, const Vector3& foot_pos);
    void update_footstep_circles();
    void draw_footstep_circles();
    void draw_footstep_circle_3d(const Vector3& pos, float radius, float alpha, ImU32 color);
    
    // Grenades ESP функции
    void draw_grenades();
    void update_grenades();
    const char* get_grenade_name(int id);
}