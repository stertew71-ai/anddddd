#pragma once

#include "../other/memory.hpp"
#include "offsets.hpp"
#include <stdint.h>

struct matrix {
    float m11, m12, m13, m14;
    float m21, m22, m23, m24;
    float m31, m32, m33, m34;
    float m41, m42, m43, m44;

    float operator[](int i) const {
        const float* arr = &m11;
        return arr[i];
    }
};

template<typename T = uint64_t>
inline T get_static(uint64_t type_offset) noexcept {
    if (proc::lib == 0) return 0;
    uint64_t cls = rpm<uint64_t>(proc::lib + type_offset);
    if (!cls) return 0;
    uint64_t obj = rpm<uint64_t>(cls + offsets::manager::ptr1());  // 0x90
    if (!obj) return 0;
    uint64_t fields = rpm<uint64_t>(obj + offsets::manager::ptr2()); // 0x10
    if (!fields) return 0;
    // В новой версии StaticClass указывает напрямую на данные
    if (fields > 0x100000 && fields < 0x7FFFFFFFFFFF) {
        return reinterpret_cast<T>(fields);  // прямой указатель
    }
    return rpm<T>(fields);  // старый путь через чтение
}

inline uint64_t get_player_manager() noexcept {
    return get_static(offsets::base::player_manager());
}
