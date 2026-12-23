#include "imgui.h"
#include <GLES3/gl3.h>
static bool g_active = false;
static double g_start = 0.0;
static const double DUR = 2.5, FADE = 0.35;

extern "C" void splash_trigger() { g_active = true; g_start = ImGui::GetTime(); }
extern "C" bool splash_render() {
    if (!g_active) return false;
    double now = ImGui::GetTime(), t = now - g_start;
    if (t >= DUR) { g_active = false; return false; }
    float alpha = 1.0f;
    if (t > DUR - FADE) alpha = (float)((DUR - t) / FADE);
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 disp = ImGui::GetIO().DisplaySize;
    dl->AddRectFilled(ImVec2(0, 0), disp, IM_COL32(0, 0, 0, (int)(255 * alpha)));
    const char* text = "Проект принадлежит @ErzyCrack";
    float fs = disp.x * 0.045f;
    ImVec2 ts = ImGui::CalcTextSize(text);
    ImVec2 tp((disp.x - ts.x) * 0.5f, disp.y - disp.y * 0.12f);
    dl->AddText(ImGui::GetFont(), fs, ImVec2(tp.x + 2, tp.y + 2), IM_COL32(0, 0, 0, (int)(180 * alpha)), text);
    dl->AddText(ImGui::GetFont(), fs, tp, IM_COL32(255, 255, 255, (int)(255 * alpha)), text);
    return true;
}
