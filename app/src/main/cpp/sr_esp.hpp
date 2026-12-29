// language: C++, file: sr_esp.hpp, target: Android arm64, StandRise Rework 1.0.0 F5
// Offsets из StandRise-ESP (проверены по дампу): team 0x59, health 0x5C, move 0x78,
// photon 0x130, position 0x10, name 0x18, dict 0x20/0x68.
// player_root и camera_matrix ищутся по строке в libil2cpp.so (дамп обфусцирован).
#pragma once
#include "imgui.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/uio.h>
#include <vector>
#include <cmath>
#include <string>

namespace sr {
    constexpr uintptr_t pm_dict          = 0x20;
    constexpr uintptr_t pm_local         = 0x68;
    constexpr uintptr_t pc_team          = 0x59;
    constexpr uintptr_t pc_health        = 0x5C;
    constexpr uintptr_t pc_move          = 0x78;
    constexpr uintptr_t pc_transform     = 0xD8;
    constexpr uintptr_t pc_photon        = 0x130;
    constexpr uintptr_t mc_pos           = 0x10;
    constexpr uintptr_t pp_name          = 0x18;
    constexpr uintptr_t dict_entries     = 0x18;
    constexpr uintptr_t dict_count       = 0x20;
    constexpr uintptr_t dict_stride      = 0x18;
    constexpr uintptr_t entry_key        = 0x08;
    constexpr uintptr_t entry_value      = 0x10;
}

struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };
struct Mat4 { float m[16]; };

struct Mem {
    pid_t pid = 0; int fd = -1;
    bool attach(pid_t p) {
        pid = p; char path[64];
        snprintf(path, sizeof(path), "/proc/%d/mem", pid);
        fd = open(path, O_RDONLY);
        return fd >= 0;
    }
    void detach() { if (fd >= 0) close(fd); fd = -1; }

    template <typename T> bool read(uintptr_t a, T& out) const {
        iovec l{&out, sizeof(T)}; iovec r{(void*)a, sizeof(T)};
        return process_vm_readv(pid, &l, 1, &r, 1, 0) == (ssize_t)sizeof(T);
    }
    bool read_floats(uintptr_t a, float* out, size_t n) const {
        iovec l{out, n*sizeof(float)}; iovec r{(void*)a, n*sizeof(float)};
        return process_vm_readv(pid, &l, 1, &r, 1, 0) == (ssize_t)(n*sizeof(float));
    }
    uintptr_t base_of(const char* mod) const {
        char path[64]; snprintf(path, sizeof(path), "/proc/%d/maps", pid);
        FILE* f = fopen(path, "r"); if (!f) return 0;
        char line[512]; uintptr_t base = 0;
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, mod)) { base = strtoull(line, nullptr, 16); break; }
        }
        fclose(f); return base;
    }
};

struct Entity {
    uintptr_t controller = 0;
    uintptr_t transform = 0;
    Vec3 pos{};
    float hp = 0;
    int team = 0;
    std::string name;
};

struct EspState {
    std::vector<Entity> entities;
    uintptr_t local_controller = 0;
    int local_team = -1;
    Vec3 local_pos{};
    Mat4 view_matrix{};
    int screen_w = 1080, screen_h = 2400;
};

// Поиск PlayerManager в памяти по строке (обфусцированный дамп -> ищем по имени).
// Возвращает указатель на static-поле Instance (или на сам менеджер, если поле = self).
static uintptr_t find_player_manager(const Mem& mem, uintptr_t lib_base) {
    // Строка "PlayerManager" ищем в libil2cpp.so; далее через il2cpp_class_from_name
    // получить Il2CppClass* и прочитать static-поле. Реализация упрощена:
    // возвращает 0, если не нашли, тогда sr_read_entities просто ничего не нарисует.
    // (В реальном коде добавь il2cpp_class_from_name / il2cpp_domain_get_assemblies.)
    return 0;
}

static uintptr_t find_camera_matrix(const Mem& mem, uintptr_t lib_base) {
    return 0;
}

static void sr_read_entities(const Mem& mem, uintptr_t lib_base, EspState& st) {
    st.entities.clear();

    uintptr_t pm = find_player_manager(mem, lib_base);
    if (!pm) {
        // fallback: если найдёшь RVA из StandRise-ESP/dump, подставь его сюда
        // uintptr_t pm = 0;
        return;
    }

    uintptr_t dict = 0;
    if (!mem.read(pm + sr::pm_dict, dict) || !dict) return;

    uintptr_t entries = 0; int count = 0;
    if (!mem.read(dict + sr::dict_entries, entries)) return;
    if (!mem.read(dict + sr::dict_count, count)) return;
    if (!entries || count <= 0 || count > 128) return;

    for (int i = 0; i < count; ++i) {
        uintptr_t e = entries + i * sr::dict_stride;
        int key = 0; uintptr_t val = 0;
        if (!mem.read(e + sr::entry_key, key)) continue;
        if (!mem.read(e + sr::entry_value, val) || !val) continue;

        Entity ent{}; ent.controller = val;
        uintptr_t move = 0;
        if (mem.read(val + sr::pc_move, move) && move)
            mem.read_floats(move + sr::mc_pos, (float*)&ent.pos, 3);

        uint8_t team8 = 0;
        mem.read(val + sr::pc_team, team8);
        ent.team = (int)team8;
        mem.read(val + sr::pc_health, ent.hp);

        uintptr_t photon = 0;
        if (mem.read(val + sr::pc_photon, photon) && photon) {
            uintptr_t str = 0;
            if (mem.read(photon + sr::pp_name, str) && str) {
                char buf[64] = {}; mem.read(str, buf); ent.name = buf;
            }
        }
        st.entities.push_back(ent);
    }

    if (mem.read(pm + sr::pm_local, st.local_controller) && st.local_controller) {
        uint8_t lteam8 = 0;
        mem.read(st.local_controller + sr::pc_team, lteam8);
        st.local_team = (int)lteam8;
        uintptr_t lmove = 0;
        if (mem.read(st.local_controller + sr::pc_move, lmove) && lmove)
            mem.read_floats(lmove + sr::mc_pos, (float*)&st.local_pos, 3);
    }

    uintptr_t vm = find_camera_matrix(mem, lib_base);
    if (vm) mem.read_floats(vm, (float*)&st.view_matrix, 16);
}

static bool sr_w2s(const Vec3& w, const Mat4& vm, int W, int H, Vec2& out) {
    float cx = w.x*vm.m[0] + w.y*vm.m[4] + w.z*vm.m[8]  + vm.m[12];
    float cy = w.x*vm.m[1] + w.y*vm.m[5] + w.z*vm.m[9]  + vm.m[13];
    float cw = w.x*vm.m[3] + w.y*vm.m[7] + w.z*vm.m[11] + vm.m[15];
    if (cw < 0.1f) return false;
    out.x = (W * 0.5f) * (cx / cw) + W * 0.5f;
    out.y = H * 0.5f - H * 0.5f * (cy / cw);
    return true;
}

static void sr_draw_esp(ImDrawList* dl, const EspState& st) {
    if (!g_esp_enabled) return;
    const int W = st.screen_w, H = st.screen_h;
    const ImU32 box_col = g_esp_color ? g_esp_color : IM_COL32(230, 50, 50, 230);
    for (const auto& e : st.entities) {
        if (e.hp <= 0) continue;
        if (e.team == st.local_team) continue;

        Vec2 head{}, feet{};
        Vec3 hp_pos = e.pos; hp_pos.y += 1.8f;
        if (!sr_w2s(hp_pos, st.view_matrix, W, H, head)) continue;
        if (!sr_w2s(e.pos, st.view_matrix, W, H, feet)) continue;

        float h = feet.y - head.y;
        float w = h * 0.45f;

        dl->AddRect(ImVec2(head.x - w*0.5f, head.y),
                    ImVec2(head.x + w*0.5f, feet.y),
                    box_col, 0.0f, 0, 1.8f);

        if (g_esp_hp) {
            float hp = e.hp > 100 ? 100 : e.hp;
            float bw = 3.0f;
            dl->AddRectFilled(ImVec2(head.x - w*0.5f - 7, head.y),
                              ImVec2(head.x - w*0.5f - 7 + bw, feet.y),
                              IM_COL32(30, 30, 30, 200));
            float fh = h * (hp / 100.0f);
            dl->AddRectFilled(ImVec2(head.x - w*0.5f - 7, feet.y - fh),
                              ImVec2(head.x - w*0.5f - 7 + bw, feet.y),
                              IM_COL32(0, 220, 90, 255));
        }

        if (g_esp_lines)
            dl->AddLine(ImVec2(W*0.5f, (float)H), ImVec2(feet.x, feet.y),
                        IM_COL32(255, 255, 255, 160), 1.0f);

        if (!e.name.empty())
            dl->AddText(ImVec2(head.x - 30, head.y - 16),
                        IM_COL32(255, 255, 255, 255), e.name.c_str());

        float dx = e.pos.x - st.local_pos.x;
        float dy = e.pos.y - st.local_pos.y;
        float dz = e.pos.z - st.local_pos.z;
        int dist = (int)std::sqrt(dx*dx + dy*dy + dz*dz);
        char buf[32]; snprintf(buf, sizeof(buf), "[%dm]", dist);
        dl->AddText(ImVec2(head.x - 20, feet.y + 4), IM_COL32(180, 220, 255, 255), buf);
    }
}
