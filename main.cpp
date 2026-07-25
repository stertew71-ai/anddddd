#include "Android_draw/draw.h"
#include "ui/theme/theme.hpp"
#include "ui/menu.hpp"
#include "ui/bar.hpp"
#include "other/memory.hpp"
#include "game/game.hpp"
#include "func/visuals.hpp"
#include "protect/oxorany.hpp"
#include "func/aimbot.hpp"

#include <cstdio>
#include <unistd.h>
#include <atomic>
#include <mutex>
#include <signal.h>
#include <cstring>

#include "recorder.hpp"

std::atomic<bool> g_running{true};
std::mutex g_mutex;

Recorder g_recorder;

// ─── Определение эмулятора ────────────────────────────────────────────────────
// Проверяем конкретные свойства, а не "Android" которое есть у всех устройств
static bool is_emulator() {
    static bool checked = false;
    static bool result  = false;
    if (checked) return result;
    checked = true;

    // На реальном ARM устройстве эмулятором считать нет смысла
#if !defined(__x86_64__) && !defined(__i386__)
    return false;
#endif

    auto check_prop = [](const char* key, const char* value) -> bool {
        char prop[256] = {0};
        char cmd[128];
        snprintf(cmd, sizeof(cmd), "getprop %s", key);
        FILE* fp = popen(cmd, "r");
        if (!fp) return false;
        fgets(prop, sizeof(prop), fp);
        pclose(fp);
        return strstr(prop, value) != nullptr;
    };

    result = check_prop("ro.kernel.qemu",            "1")           ||
             check_prop("ro.product.board",          "goldfish")    ||
             check_prop("ro.product.board",          "ranchu")      ||
             check_prop("ro.product.manufacturer",   "BlueStacks")  ||
             check_prop("ro.product.manufacturer",   "MSI")         ||
             check_prop("ro.product.manufacturer",   "Microvirt")   ||
             check_prop("ro.product.manufacturer",   "LDPlayer")    ||
             check_prop("ro.product.model",          "Android SDK") ||
             check_prop("ro.build.tags",             "test-keys");
    return result;
}

// ─── Сплеш-экран (логика здесь, рендер через drawBegin/drawEnd) ───────────────
static void show_splash_screen() {
    if (!g_logo_loaded || !g_logo_texture) return;

    float start_time = ImGui::GetTime();

    while (true) {
        float elapsed = ImGui::GetTime() - start_time;
        float alpha;

        if      (elapsed <= 1.0f) alpha = elapsed;
        else if (elapsed <= 2.0f) alpha = 1.0f;
        else if (elapsed <= 3.0f) alpha = 1.0f - (elapsed - 2.0f);
        else break;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplAndroid_NewFrame(native_window_screen_x, native_window_screen_y);
        ImGui::NewFrame();

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(g_sw, g_sh),
                          IM_COL32(0, 0, 0, (int)(255 * alpha)));

        float logo_size = 300.0f;
        float logo_x    = (g_sw - logo_size) / 2.0f;
        float logo_y    = (g_sh - logo_size) / 2.0f;
        dl->AddImage((ImTextureID)(uintptr_t)g_logo_texture,
                     ImVec2(logo_x, logo_y),
                     ImVec2(logo_x + logo_size, logo_y + logo_size),
                     ImVec2(0, 0), ImVec2(1, 1),
                     IM_COL32(255, 255, 255, (int)(255 * alpha)));

        ImGui::Render();
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        eglSwapBuffers(display, surface);

        usleep(16000);
    }
}

void signal_handler(int sig) {
    if (sig == SIGINT) g_running = false;
}

void run_cheat() {
    printf("%s", oxorany("▶ Запуск Standoff 2...\n"));
    system(oxorany("monkey -p com.axlebolt.standoff2 -c android.intent.category.LAUNCHER 1 >/dev/null 2>&1"));
    printf("%s", oxorany("⏳ Ожидание игры...\n"));

    int pid = -1;
    for (int i = 0; i < 10; i++) {
        pid = get_pid();
        if (pid >= 0) break;
        sleep(1);
        printf("%s", oxorany("."));
        fflush(stdout);
    }
    printf("%s", oxorany("\n"));

    if (pid < 0) {
        printf("%s", oxorany("\n❌ Игра не найдена!\n"));
        printf("%s", oxorany("\nНажмите Enter..."));
        getchar(); getchar();
        return;
    }

    printf("%s", oxorany("\n✅ Игра найдена!\n"));
    proc::pid = pid;

    printf("%s", oxorany("🛠 Инициализация...\n"));

    screen_config();

    int max_size = (displayInfo.height > displayInfo.width ? displayInfo.height : displayInfo.width);
    int min_size = (displayInfo.height < displayInfo.width ? displayInfo.height : displayInfo.width);

    g_sw = static_cast<float>(max_size);
    g_sh = static_cast<float>(min_size);

    native_window_screen_x = max_size;
    native_window_screen_y = max_size;

    if (!initGUI_draw(native_window_screen_x, native_window_screen_y, true)) {
        printf("%s", oxorany("❌ Ошибка инициализации!\n"));
        printf("%s", oxorany("\nНажмите Enter..."));
        getchar(); getchar();
        return;
    }

    touch::init(max_size, min_size, static_cast<uint8_t>(displayInfo.orientation));
    game::init();

    bool emu = is_emulator();
    if (emu) printf("%s", oxorany("⚠ Эмулятор обнаружен! Включен режим совместимости\n"));

    printf("%s", oxorany("\n✅ Чит запущен!\n"));
    printf("%s", oxorany("t.me/atom4ik_s\n\n"));

    signal(SIGINT, signal_handler);

    float alpha = 0.0f;
    bool splash_shown = false;

    while (g_running) {
        drawBegin();

        bool run = game::valid();

        // Сплеш показываем один раз когда игра нашлась
        if (run && !splash_shown) {
            splash_shown = true;
            show_splash_screen();
            // После сплеша начинаем новый фрейм
            continue;
        }

        if (emu) run = true;

        // Ориентация: на x86_64 эмуляторах 0/2 = landscape, на ARM 1/3 = landscape
        bool is_landscape;
        if (emu) {
            is_landscape = true;
        } else {
#if defined(__x86_64__)
            is_landscape = (displayInfo.orientation == 0 || displayInfo.orientation == 2);
#else
            is_landscape = (displayInfo.orientation == 1 || displayInfo.orientation == 3);
#endif
        }

        if (is_landscape) {
            ImGuiIO& io = ImGui::GetIO();
            float dt = io.DeltaTime;
            if (dt <= 0.0f || dt > 0.1f) dt = 0.016f;

            g_recorder.UpdateRecordingTime(dt);

            float target = run ? 1.0f : 0.0f;
            float spd    = run ? 4.0f : 6.0f;

            if (alpha < target) { alpha += dt * spd; if (alpha > target) alpha = target; }
            else if (alpha > target) { alpha -= dt * spd; if (alpha < target) alpha = target; }

            ui::bar::set_game_alpha(alpha);

            if (alpha > 0.001f || emu) {
                ui::bar::render();
                ui::menu::render();
            }

            if (run && proc::lib != 0) {
                game::check_lib(get_player_manager());
                visuals::draw();
                aimbot::handle();
                aimbot::draw_fov_circle();
            }
        }

        visuals::draw_crosshair();

        drawEnd();
        usleep(1);
    }

    touch::shutdown();
    shutdown();

    printf("%s", oxorany("Вы вышли с чита\n"));
}

int main() {
    run_cheat();
    return 0;
}
