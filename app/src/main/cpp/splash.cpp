#include "imgui.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <GLES3/gl3.h>
static GLuint g_tex=0; static int g_w=0,g_h=0; static bool g_done=false; static double g_start=0.0;
static const double DUR=2.5, FADE=0.35;
extern "C" void load_ghost(const char* path){
    int n=0; unsigned char* data=stbi_load(path,&g_w,&g_h,&n,4); if(!data)return;
    glGenTextures(1,&g_tex); glBindTexture(GL_TEXTURE_2D,g_tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,g_w,g_h,0,GL_RGBA,GL_UNSIGNED_BYTE,data); stbi_image_free(data);
}
extern "C" void splash_reset(){ g_done=false; g_start=ImGui::GetTime(); }
extern "C" bool splash_render(){
    if(g_done)return false; double now=ImGui::GetTime(), t=now-g_start;
    if(t>=DUR){ g_done=true; return false; }
    float alpha=1.0f; if(t>DUR-FADE) alpha=(float)((DUR-t)/FADE);
    ImDrawList* dl=ImGui::GetBackgroundDrawList(); ImVec2 disp=ImGui::GetIO().DisplaySize;
    dl->AddRectFilled(ImVec2(0,0),disp,IM_COL32(0,0,0,(int)(255*alpha)));
    if(g_tex){ float target=disp.x*0.55f, scale=target/(float)g_w; ImVec2 sz(g_w*scale,g_h*scale);
        ImVec2 pos((disp.x-sz.x)*0.5f,(disp.y-sz.y)*0.5f-disp.y*0.05f);
        dl->AddImage((ImTextureID)(intptr_t)g_tex,pos,ImVec2(pos.x+sz.x,pos.y+sz.y),ImVec2(0,0),ImVec2(1,1),IM_COL32(255,255,255,(int)(255*alpha))); }
    const char* text="Проект принадлежит @ErzyCrack"; float fs=disp.x*0.045f; ImVec2 ts=ImGui::CalcTextSize(text);
    ImVec2 tp((disp.x-ts.x)*0.5f,disp.y-disp.y*0.12f);
    dl->AddText(ImGui::GetFont(),fs,ImVec2(tp.x+2,tp.y+2),IM_COL32(0,0,0,(int)(180*alpha)),text);
    dl->AddText(ImGui::GetFont(),fs,tp,IM_COL32(255,255,255,(int)(255*alpha)),text);
    return true;
}
