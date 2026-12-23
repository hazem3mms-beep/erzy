#include "imgui.h"
#include <cstdio>

struct Config {
    bool silent_aim = true, esp_grenades = false, esp_weapons = true, esp_players = true;
    bool chams_grenades = false, chams_players = true, chams_weapons = false;
    bool anti_flash = true, anti_smoke = false;
};
static Config g_cfg;
static bool g_menu_open = false;
static bool g_splash_pending = false;
static float g_anim[16] = {0};

static const ImVec4 k_bg = ImVec4(0.045f, 0.040f, 0.065f, 0.94f);
static const ImVec4 k_border = ImVec4(0.42f, 0.28f, 0.78f, 0.85f);
static const ImVec4 k_accent = ImVec4(0.58f, 0.35f, 0.95f, 1.0f);
static const ImVec4 k_track_off = ImVec4(0.10f, 0.10f, 0.12f, 1.0f);
static const ImVec4 k_knob_off = ImVec4(0.78f, 0.80f, 0.85f, 1.0f);
static const ImVec4 k_text = ImVec4(0.95f, 0.95f, 0.98f, 1.0f);
static const ImVec4 k_sep = ImVec4(0.30f, 0.22f, 0.50f, 0.65f);

extern "C" void splash_trigger();

static bool toggle_switch(const char* id, bool v) {
    ImGui::PushID(id);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos(), sz(52, 28);
    ImGui::InvisibleButton("##t", sz);
    bool clicked = ImGui::IsItemClicked();
    int idx = ImGui::GetID(id) & 15;
    g_anim[idx] += ((v ? 1.0f : 0.0f) - g_anim[idx]) * 0.25f;
    float t = g_anim[idx], r = sz.y * 0.5f;
    dl->AddRectFilled(p, ImVec2(p.x + sz.x, p.y + sz.y), ImGui::GetColorU32(v ? k_accent : k_track_off), r);
    if (v) dl->AddRect(p, ImVec2(p.x + sz.x, p.y + sz.y), ImGui::GetColorU32(ImVec4(k_accent.x, k_accent.y, k_accent.z, 0.35f)), r, 0, 2.0f);
    dl->AddCircleFilled(ImVec2(p.x + r + (sz.x - r * 2.0f) * t, p.y + r), r - 4.0f, ImGui::GetColorU32(v ? ImVec4(1, 1, 1, 1) : k_knob_off), 24);
    ImGui::PopID();
    return clicked ? !v : v;
}
static void row_toggle(const char* label, bool* value) {
    float w = ImGui::GetContentRegionAvail().x;
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(w - 52.0f);
    if (toggle_switch(label, *value)) *value = !(*value);
}
static void sep_line() {
    ImGui::Spacing(); ImVec2 p = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + w, p.y), ImGui::GetColorU32(k_sep), 1.2f);
    ImGui::Dummy(ImVec2(0, 6));
}

static void draw_badge() {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const char* badge = "Eternal  |  @ErzyCrack";
    ImVec2 pos(14, 14), ts = ImGui::CalcTextSize(badge), pad(12, 6);
    ImVec2 max(pos.x + ts.x + pad.x * 2, pos.y + ts.y + pad.y * 2);
    dl->AddRectFilled(pos, max, ImGui::GetColorU32(ImVec4(0.03f, 0.03f, 0.05f, 0.80f)), 6.0f);
    dl->AddRect(pos, max, ImGui::GetColorU32(ImVec4(k_accent.x, k_accent.y, k_accent.z, 0.35f)), 6.0f);
    dl->AddText(ImVec2(pos.x + pad.x, pos.y + pad.y), ImGui::GetColorU32(k_text), badge);
}

static void draw_menu_window() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 10.0f; s.WindowBorderSize = 1.5f;
    s.WindowPadding = ImVec2(22, 18); s.ItemSpacing = ImVec2(10, 12);
    s.Colors[ImGuiCol_WindowBg] = k_bg; s.Colors[ImGuiCol_Border] = k_border;
    s.Colors[ImGuiCol_Text] = k_text; s.Colors[ImGuiCol_Separator] = k_sep;

    ImGui::SetNextWindowSize(ImVec2(640, 320), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("##eternal", &g_menu_open,
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
        ImGui::PushStyleColor(ImGuiCol_Text, k_accent);
        ImGui::TextUnformatted("Eternal");
        ImGui::PopStyleColor();
        sep_line();
        ImGui::Columns(2, "cols", true);
        ImGui::SetColumnWidth(0, 300);

        row_toggle("Silent aim", &g_cfg.silent_aim);
        sep_line();
        ImGui::TextUnformatted("ESP"); ImGui::Indent(12);
        row_toggle("Grenades", &g_cfg.esp_grenades);
        row_toggle("Weapons", &g_cfg.esp_weapons);
        row_toggle("Players", &g_cfg.esp_players);
        ImGui::Unindent(12);

        ImGui::NextColumn();
        ImGui::TextUnformatted("Chams"); ImGui::Indent(12);
        row_toggle("Grenades", &g_cfg.chams_grenades);
        row_toggle("Players", &g_cfg.chams_players);
        row_toggle("Weapons", &g_cfg.chams_weapons);
        ImGui::Unindent(12);
        sep_line();
        row_toggle("Anti flash", &g_cfg.anti_flash);
        row_toggle("Anti smoke", &g_cfg.anti_smoke);
        ImGui::Columns(1);
    }
    ImGui::End();
}

extern "C" void on_touch_event(float x, float y, bool down) {
    if (!down) return;
    if (x >= 14 && x <= 300 && y >= 14 && y <= 46) {
        if (!g_menu_open && !g_splash_pending) {
            g_splash_pending = true;
            splash_trigger();
        } else {
            g_menu_open = !g_menu_open;
        }
    }
}
extern "C" void on_key_event(int keycode, bool down) {
    if (keycode == 21 && down && !g_menu_open) { g_splash_pending = true; splash_trigger(); }
}
extern "C" void menu_set_splash_done() { g_splash_pending = false; g_menu_open = true; }
extern "C" void render_menu(float fps) {
    draw_badge();
    if (g_menu_open) draw_menu_window();
}
