#include <SDL.h>
#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <algorithm>
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"

static SDL_Window* window = nullptr;
static SDL_GLContext context = nullptr;
static int theme = 0;
static bool options[6] = {true,false,true,false,false,true};
static float refresh = 60.0f;
static bool demo = false;
static int counter = 0;
static int canvas_w = 0, canvas_h = 0;

static void sync_canvas() {
    double w = 0, h = 0;
    if (emscripten_get_element_css_size("#canvas", &w, &h) != EMSCRIPTEN_RESULT_SUCCESS) return;
    const int next_w = std::max(1, static_cast<int>(w + .5));
    const int next_h = std::max(1, static_cast<int>(h + .5));
    if (next_w != canvas_w || next_h != canvas_h) {
        SDL_SetWindowSize(window, next_w, next_h);
        canvas_w = next_w;
        canvas_h = next_h;
    }
}

static void frame() {
    sync_canvas();
    SDL_Event event;
    while (SDL_PollEvent(&event))
        ImGui_ImplSDL2_ProcessEvent(&event);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float margin = 10.0f;
    const float max_w = std::max(32.0f, screen.x - margin * 2);
    const float max_h = std::max(32.0f, screen.y - margin * 2);
    const float width = std::min(360.0f, max_w * 0.84f);
    const float height = std::min(350.0f, max_h * 0.78f);
    ImGui::SetNextWindowPos(ImVec2((screen.x-width)*.5f, (screen.y-height)*.5f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(width,height), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(180.0f,max_w),std::min(100.0f,max_h)),ImVec2(max_w,max_h));
    const bool visible = ImGui::Begin("Rain-IMGUI v0.3###RainPreview");
    const ImVec2 pos = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
    const ImVec2 bounded(
        std::clamp(pos.x, 0.0f, std::max(0.0f, screen.x-size.x)),
        std::clamp(pos.y, 0.0f, std::max(0.0f, screen.y-size.y)));
    if (bounded.x != pos.x || bounded.y != pos.y) ImGui::SetWindowPos(bounded);
    if (visible) {
        ImGui::Text("网页预览 · WebGL 2");
        ImGui::SetNextItemWidth(std::max(80.0f, ImGui::GetContentRegionAvail().x-58.0f));
        if (ImGui::Combo("主题", &theme, "浅色\0深色\0经典\0")) {
            if (theme == 0) ImGui::StyleColorsLight();
            else if (theme == 1) ImGui::StyleColorsDark();
            else ImGui::StyleColorsClassic();
        }
        ImGui::Separator();
        if (ImGui::Button("交互测试", ImVec2(-1,32))) ++counter;
        ImGui::Text("点击次数：%d", counter);
        const char* labels[] = {"网格","标签","辅助线","详情","动画","状态"};
        for (int i=0;i<6;++i) {
            ImGui::Checkbox(labels[i], &options[i]);
            if (i%2==0 && ImGui::GetWindowWidth() > 220.f) ImGui::SameLine(ImGui::GetWindowWidth()*0.48f);
        }
        ImGui::SetNextItemWidth(std::max(70.0f, ImGui::GetContentRegionAvail().x-80.0f));
        ImGui::SliderFloat("预览频率", &refresh, 60.f, 144.f, "%.0f");
        ImGui::Checkbox("官方演示窗口（英文）", &demo);
        ImGui::Separator();
        ImGui::TextUnformatted("本地界面演示");
        ImGui::TextColored(ImVec4(.25f,.55f,.85f,1.f), "帧率：%.1f FPS", ImGui::GetIO().Framerate);
    }
    ImGui::End();
    if (demo) ImGui::ShowDemoWindow(&demo);
    ImGui::Render();
    int w,h;
    SDL_GL_GetDrawableSize(window,&w,&h);
    glViewport(0,0,w,h);
    glClearColor(.13f,.15f,.18f,1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)!=0) return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
    double w=0,h=0;
    emscripten_get_element_css_size("#canvas",&w,&h);
    window=SDL_CreateWindow("Rain-IMGUI",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        w>0?static_cast<int>(w):960,h>0?static_cast<int>(h):540,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
    if (!window) return 2;
    context=SDL_GL_CreateContext(window);
    if (!context) return 3;
    SDL_GL_MakeCurrent(window,context);
    sync_canvas();
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    static ImVector<ImWchar> ranges;
    ImFontGlyphRangesBuilder builder;
    builder.AddRanges(io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
    builder.AddText("·网页预览渲染主题浅色深色经典交互测试点击次数网格标签辅助线详情动画状态预览频率官方演示窗口英文平台数据本地界面帧率：（）");
    builder.BuildRanges(&ranges);
    if (ImFont* font=io.Fonts->AddFontFromFileTTF("/fonts/chinese.ttc",15.0f,nullptr,ranges.Data))
        io.FontDefault=font;
    else { SDL_Log("Chinese font failed to load"); return 4; }
    ImGui::StyleColorsLight();
    ImGuiStyle& style=ImGui::GetStyle();
    style.FramePadding=ImVec2(6,5);
    style.ItemSpacing=ImVec2(7,5);
    style.TouchExtraPadding=ImVec2(2,2);
    ImGui_ImplSDL2_InitForOpenGL(window,context);
    ImGui_ImplOpenGL3_Init("#version 300 es");
    emscripten_set_main_loop(frame,0,true);
    return 0;
}
