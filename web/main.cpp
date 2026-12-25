#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <algorithm>
#include <cmath>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"

static int theme = 0;
static bool options[6] = {true,false,true,false,false,true};
static float refresh = 60.0f;
static bool demo = false;
static int counter = 0;
static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context;
static int pixel_w = 0, pixel_h = 0;
static float logical_w = 0, logical_h = 0, density = 1;
static double last_frame = 0;
static const char* title = "Rain-IMGUI v0.4###RainPreview";

extern "C" {
EMSCRIPTEN_KEEPALIVE void rain_pointer(float x, float y, int button, int down, int touch) {
    ImGuiIO& io = ImGui::GetIO();
    io.AddMouseSourceEvent(touch ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
    io.AddMousePosEvent(x,y);
    if (button >= 0 && button < 5) io.AddMouseButtonEvent(button,down != 0);
}
EMSCRIPTEN_KEEPALIVE void rain_wheel(float x, float y) {
    ImGui::GetIO().AddMouseWheelEvent(x,y);
}
EMSCRIPTEN_KEEPALIVE void rain_focus(int focused) {
    ImGui::GetIO().AddFocusEvent(focused != 0);
}
EMSCRIPTEN_KEEPALIVE void rain_char(unsigned int c) {
    ImGui::GetIO().AddInputCharacter(c);
}
EMSCRIPTEN_KEEPALIVE void rain_key(int index,int down,int ctrl,int shift,int alt,int super) {
    static const ImGuiKey keys[] = {
        ImGuiKey_Tab, ImGuiKey_LeftArrow, ImGuiKey_RightArrow, ImGuiKey_UpArrow, ImGuiKey_DownArrow,
        ImGuiKey_PageUp, ImGuiKey_PageDown, ImGuiKey_Home, ImGuiKey_End, ImGuiKey_Insert,
        ImGuiKey_Delete, ImGuiKey_Backspace, ImGuiKey_Space, ImGuiKey_Enter, ImGuiKey_Escape,
        ImGuiKey_A, ImGuiKey_C, ImGuiKey_V, ImGuiKey_X, ImGuiKey_Y, ImGuiKey_Z
    };
    ImGuiIO& io=ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Ctrl,ctrl!=0);
    io.AddKeyEvent(ImGuiMod_Shift,shift!=0);
    io.AddKeyEvent(ImGuiMod_Alt,alt!=0);
    io.AddKeyEvent(ImGuiMod_Super,super!=0);
    if (index>=0 && index<static_cast<int>(sizeof(keys)/sizeof(keys[0]))) io.AddKeyEvent(keys[index],down!=0);
}
}

EM_JS(void, install_input, (), {
    const c=Module.canvas;
    c.style.touchAction='none';
    c.tabIndex=0;
    const buttons=[0,2,1,3,4];
    let activeTouch=null;
    function pointer(e,button,down) {
        const r=c.getBoundingClientRect();
        _rain_pointer(e.clientX-r.left,e.clientY-r.top,button,down,e.pointerType==='touch'?1:0);
    }
    c.addEventListener('pointerdown',e=>{
        if(e.pointerType==='touch') {
            if(activeTouch!==null) return;
            activeTouch=e.pointerId;
        }
        e.preventDefault();
        c.focus({preventScroll:true});
        c.setPointerCapture(e.pointerId);
        pointer(e,buttons[e.button]??0,1);
    });
    c.addEventListener('pointermove',e=>{
        if(e.pointerType==='touch' && activeTouch!==e.pointerId) return;
        pointer(e,-1,0);
    });
    function release(e) {
        if(e.pointerType==='touch' && activeTouch!==e.pointerId) return;
        if(e.type==='pointercancel') {
            for(let i=0;i<5;i++) pointer(e,i,0);
        } else pointer(e,buttons[e.button]??0,0);
        if(e.pointerType==='touch') activeTouch=null;
    }
    c.addEventListener('pointerup',release);
    c.addEventListener('pointercancel',release);
    c.addEventListener('lostpointercapture',e=>{
        if(e.pointerType==='touch' && activeTouch===e.pointerId) {
            pointer(e,0,0); activeTouch=null;
        }
    });
    c.addEventListener('wheel',e=>{
        e.preventDefault();
        const scale=e.deltaMode===1?1:e.deltaMode===2?10:0.01;
        _rain_wheel(-e.deltaX*scale,-e.deltaY*scale);
    },{passive:false});
    c.addEventListener('contextmenu',e=>e.preventDefault());
    c.addEventListener('focus',()=>_rain_focus(1));
    c.addEventListener('blur',()=>_rain_focus(0));
    window.addEventListener('blur',()=>_rain_focus(0));
    const codes=['Tab','ArrowLeft','ArrowRight','ArrowUp','ArrowDown','PageUp','PageDown','Home','End','Insert','Delete','Backspace','Space','Enter','Escape','KeyA','KeyC','KeyV','KeyX','KeyY','KeyZ'];
    function key(e,down) {
        _rain_key(codes.indexOf(e.code),down,e.ctrlKey?1:0,e.shiftKey?1:0,e.altKey?1:0,e.metaKey?1:0);
        if(down&&!e.ctrlKey&&!e.metaKey&&!e.altKey&&[...e.key].length===1) _rain_char(e.key.codePointAt(0));
        if(codes.includes(e.code)&&!e.ctrlKey&&!e.metaKey) e.preventDefault();
    }
    c.addEventListener('keydown',e=>key(e,1));
    c.addEventListener('keyup',e=>key(e,0));
});

static void sync_canvas() {
    double w=0,h=0;
    if (emscripten_get_element_css_size("#canvas",&w,&h)!=EMSCRIPTEN_RESULT_SUCCESS) return;
    logical_w=std::max(1.0f,static_cast<float>(w));
    logical_h=std::max(1.0f,static_cast<float>(h));
    density=std::clamp(static_cast<float>(emscripten_get_device_pixel_ratio()),1.0f,3.0f);
    const int pw=std::max(1,static_cast<int>(std::lround(logical_w*density)));
    const int ph=std::max(1,static_cast<int>(std::lround(logical_h*density)));
    if(pw!=pixel_w || ph!=pixel_h) {
        emscripten_set_canvas_element_size("#canvas",pw,ph);
        pixel_w=pw;pixel_h=ph;
    }
    emscripten_webgl_get_drawing_buffer_size(context,&pixel_w,&pixel_h);
    ImGuiIO& io=ImGui::GetIO();
    io.DisplaySize=ImVec2(logical_w,logical_h);
    io.DisplayFramebufferScale=ImVec2(pixel_w/logical_w,pixel_h/logical_h);
}

static bool load_font(float scale) {
    ImGuiIO& io=ImGui::GetIO();
    static ImVector<ImWchar> ranges;
    ImFontGlyphRangesBuilder builder;
    builder.AddRanges(io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
    builder.AddText("·网页预览渲染主题浅色深色经典交互测试点击次数网格标签辅助线详情动画状态预览频率官方演示窗口英文平台数据本地界面帧率：（）");
    builder.BuildRanges(&ranges);
    ImFontConfig config;
    config.OversampleH=1;
    config.OversampleV=1;
    config.PixelSnapH=true;
    ImFont* font=io.Fonts->AddFontFromFileTTF("/fonts/chinese.ttc",15.0f*scale,&config,ranges.Data);
    if(!font) return false;
    io.FontDefault=font;
    io.FontGlobalScale=1.0f/scale;
    return true;
}

static void frame() {
    sync_canvas();
    ImGuiIO& io=ImGui::GetIO();
    double now=emscripten_get_now();
    io.DeltaTime=last_frame>0?std::clamp(static_cast<float>((now-last_frame)/1000.0),0.001f,0.1f):1.0f/60.0f;
    last_frame=now;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    const ImVec2 screen=io.DisplaySize;
    const float margin=8.0f;
    const float max_w=std::max(1.0f,screen.x-2*margin);
    const float max_h=std::max(1.0f,screen.y-2*margin);
    const float width=std::min(340.0f,max_w*0.88f);
    const float height=std::min(345.0f,max_h);
    ImVec2 pos((screen.x-width)*.5f,(screen.y-height)*.5f);
    if (ImGuiWindow* previous=ImGui::FindWindowByName(title)) pos=previous->Pos;
    pos.x=std::clamp(pos.x,0.0f,std::max(0.0f,screen.x-width));
    pos.y=std::clamp(pos.y,0.0f,std::max(0.0f,screen.y-height));
    // Apply position BEFORE Begin computes window and content clip rectangles.
    ImGui::SetNextWindowPos(pos,ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width,height),ImGuiCond_Always);
    const bool visible=ImGui::Begin(title,nullptr,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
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
    glViewport(0,0,pixel_w,pixel_h);
    glClearColor(.13f,.15f,.18f,1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

int main() {
    EmscriptenWebGLContextAttributes attrs;
    emscripten_webgl_init_context_attributes(&attrs);
    attrs.majorVersion=2;
    attrs.minorVersion=0;
    attrs.alpha=EM_FALSE;
    attrs.depth=EM_FALSE;
    attrs.stencil=EM_FALSE;
    attrs.antialias=EM_FALSE;
    context=emscripten_webgl_create_context("#canvas",&attrs);
    if(context<=0 || emscripten_webgl_make_context_current(context)!=EMSCRIPTEN_RESULT_SUCCESS) return 1;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.BackendPlatformName="rain_web_pointer";
    io.ConfigWindowsMoveFromTitleBarOnly=true;
    sync_canvas();
    if(!load_font(density)) return 2;
    ImGui::StyleColorsLight();
    ImGuiStyle& style=ImGui::GetStyle();
    style.FramePadding=ImVec2(6,5);
    style.ItemSpacing=ImVec2(7,5);
    style.TouchExtraPadding=ImVec2(2,2);
    style.WindowMinSize=ImVec2(1,1);
    if(!ImGui_ImplOpenGL3_Init("#version 300 es")) return 3;
    install_input();
    emscripten_set_main_loop(frame,0,true);
    return 0;
}
