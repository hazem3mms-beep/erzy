#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/native_window_jni.h>
#include <thread>
#include <chrono>
#include <atomic>
#include "imgui.h"
#include "imgui_impl_opengl3.h"

extern "C" void render_menu(float fps);
extern "C" bool splash_render();
extern "C" void menu_set_splash_done();
extern "C" void on_touch_event(float x, float y, bool down);

static EGLDisplay g_disp = EGL_NO_DISPLAY;
static EGLSurface g_surf = EGL_NO_SURFACE;
static EGLContext g_ctx = EGL_NO_CONTEXT;
static std::atomic<bool> g_run{false};
static bool g_was_splash = false;

extern "C" JNIEXPORT void JNICALL
Java_com_erzy_external_OverlayService_nativeTouch(JNIEnv*, jobject, jfloat x, jfloat y, jboolean down) {
    on_touch_event(x, y, down);
}

extern "C" void nativeSetSurface(JNIEnv* env, jobject, jobject jSurface) {
    ANativeWindow* win = ANativeWindow_fromSurface(env, jSurface);
    if (!win) return;
    if (g_disp == EGL_NO_DISPLAY) {
        g_disp = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        eglInitialize(g_disp, nullptr, nullptr);
    }
    EGLint cfg_attr[] = { EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                          EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
                          EGL_ALPHA_SIZE, 8, EGL_NONE };
    EGLConfig cfg; EGLint n = 0;
    eglChooseConfig(g_disp, cfg_attr, &cfg, 1, &n);
    g_surf = eglCreateWindowSurface(g_disp, cfg, win, nullptr);
    EGLint ctx_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    if (g_ctx == EGL_NO_CONTEXT) g_ctx = eglCreateContext(g_disp, cfg, EGL_NO_CONTEXT, ctx_attr);
    eglMakeCurrent(g_disp, g_surf, g_surf, g_ctx);
    ANativeWindow_release(win);

    if (!g_run.exchange(true)) {
        std::thread([] {
            IMGUI_CHECKVERSION();
            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO();
            io.IniFilename = nullptr;
            io.DisplaySize = ImVec2(1080, 2400);
            ImGui_ImplOpenGL3_Init("#version 300 es");
            while (g_run) {
                if (eglMakeCurrent(g_disp, g_surf, g_surf, g_ctx) != EGL_TRUE) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(16));
                    continue;
                }
                ImGui_ImplOpenGL3_NewFrame();
                ImGui::NewFrame();
                bool splash = splash_render();
                if (g_was_splash && !splash) menu_set_splash_done();
                g_was_splash = splash;
                if (!splash) render_menu(60.0f);
                ImGui::Render();
                glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
                glClearColor(0, 0, 0, 0);
                glClear(GL_COLOR_BUFFER_BIT);
                ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
                eglSwapBuffers(g_disp, g_surf);
                std::this_thread::sleep_for(std::chrono::milliseconds(16));
            }
            ImGui_ImplOpenGL3_Shutdown();
            ImGui::DestroyContext();
        }).detach();
    }
}

extern "C" void nativeDestroySurface() {
    if (g_surf != EGL_NO_SURFACE) {
        eglMakeCurrent(g_disp, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroySurface(g_disp, g_surf);
        g_surf = EGL_NO_SURFACE;
    }
}
