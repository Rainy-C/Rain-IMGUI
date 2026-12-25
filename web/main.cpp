#include <SDL.h>
#include <GLES3/gl3.h>
#include <emscripten.h>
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

static void frame() {
    SDL_Event event;
    while (SDL_PollEvent(&event))
        ImGui_ImplSDL2_ProcessEvent(&event);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(12,12), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(480,400), ImGuiCond_FirstUseEver);
    ImGui::Begin("Rain-IMGUI / Web Preview");
    ImGui::Text("Renderer: WebGL 2 | ImGui %s", IMGUI_VERSION);
    if (ImGui::Combo("Theme", &theme, "Light\0Dark\0Classic\0")) {
        if (theme == 0) ImGui::StyleColorsLight();
        else if (theme == 1) ImGui::StyleColorsDark();
        else ImGui::StyleColorsClassic();
    }
    ImGui::Separator();
    if (ImGui::Button("Test interaction", ImVec2(-1,48))) ++counter;
    ImGui::Text("Button presses: %d", counter);
    const char* labels[] = {"Grid","Labels","Guides","Details","Animation","Status"};
    for (int i=0;i<6;++i) {
        ImGui::Checkbox(labels[i], &options[i]);
        if (i%2==0) ImGui::SameLine(170);
    }
    ImGui::SliderFloat("Preview rate", &refresh, 60.f, 144.f, "%.0f");
    ImGui::Checkbox("ImGui demo window", &demo);
    ImGui::Separator();
    ImGui::BulletText("Platform: WebAssembly");
    ImGui::BulletText("Data: local UI demo only");
    ImGui::TextColored(ImVec4(.25f,.55f,.85f,1.f), "%.1f FPS", ImGui::GetIO().Framerate);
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
    window=SDL_CreateWindow("Rain-IMGUI",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,540,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
    if (!window) return 2;
    context=SDL_GL_CreateContext(window);
    if (!context) return 3;
    SDL_GL_MakeCurrent(window,context);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename=nullptr;
    ImGui::StyleColorsLight();
    ImGui_ImplSDL2_InitForOpenGL(window,context);
    ImGui_ImplOpenGL3_Init("#version 300 es");
    emscripten_set_main_loop(frame,0,true);
    return 0;
}
