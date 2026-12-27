#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <algorithm>
#include <cmath>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"
#include "GlassUI.h"
#include "../ui/material_settings.h"
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstring>

static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context;
static int pixel_w = 0, pixel_h = 0;
static float logical_w = 0, logical_h = 0, density = 1;
static double last_frame = 0;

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
    const keyboard=document.createElement("input");keyboard.type="text";keyboard.id="rain-search-input";keyboard.autocomplete="off";keyboard.setAttribute("aria-label","搜索歌曲或歌手");
    keyboard.style.cssText="position:fixed;z-index:5;display:none;box-sizing:border-box;padding:0;border:0;outline:none;background:transparent;color:transparent;caret-color:#888;font:16px system-ui;transform-origin:top left;";
    document.body.appendChild(keyboard);
    const sync=()=>{_rain_search_reset();for(const ch of keyboard.value)_rain_search_append(ch.codePointAt(0));};
    keyboard.addEventListener("input",sync);keyboard.addEventListener("compositionend",sync);
    keyboard.addEventListener("paste",()=>queueMicrotask(sync));
    keyboard.addEventListener("keydown",e=>{if(e.key==="Enter"||e.key==="Escape"){if(e.key==='Enter'&&!e.isComposing)_rain_music_search();keyboard.blur();c.focus({preventScroll:true});}});
    keyboard.addEventListener("focus",()=>_rain_focus(0));
    keyboard.addEventListener("blur",()=>_rain_focus(1));
    function pointer(e,button,down) {
        const r=c.getBoundingClientRect();
        _rain_pointer(e.clientX-r.left,e.clientY-r.top,button,down,e.pointerType==='touch'?1:0);
    }
    c.addEventListener('pointerdown',e=>{
        if(e.pointerType==='touch') {
            if(activeTouch!==null) return;
            activeTouch=e.pointerId;
        }
        keyboard.blur();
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
    builder.AddText("跨平台设置界面主页账户弹层语义色调表容器与对应内单矢量符号无需字体图标或彩集独立工作区旧系统音乐服装裤子鞋头饰罩手套枪械背包盔穿搭备默认万圣木乃伊血鸦雪地猎暗夜行者星空漫游黑白长都市机能战靴球红高帮短兜帽鸭舌发口骷髅银具绷带冰河黄金烈焰最小化还原大关闭窗预仅本选择搜索歌曲清完成未播放上一首暂停下结果接入验证浅深自动配务址");
    builder.BuildRanges(&ranges);
    ImFontConfig config;
    config.OversampleH=1;
    config.OversampleV=1;
    config.PixelSnapH=true;
    config.RasterizerMultiply=1.08f;
    ImFont* font=io.Fonts->AddFontFromFileTTF("/fonts/chinese.ttc",15.0f*scale,&config,ranges.Data);
    if(!font) return false;
    io.FontDefault=font;
    io.FontGlobalScale=1.0f/scale;
    return true;
}


static GLuint glass_program=0,glass_vao=0,wallpaper=0;
static float image_w=1,image_h=1;
static bool image_ready=false;
static ImVec2 panel_pos(-1,-1), drag_offset(0,0);
static bool dragging=false,closed=false;
extern "C" EMSCRIPTEN_KEEPALIVE void wallpaper_ready(int w,int h) {
    image_w=float(w); image_h=float(h); image_ready=w>0&&h>0;
}
EM_JS(void, load_wallpaper, (unsigned int id), {
    const img=new Image();
    img.onload=()=>{
        const gl=GL.currentContext.GLctx;
        const previous=gl.getParameter(gl.TEXTURE_BINDING_2D);
        const flip=gl.getParameter(gl.UNPACK_FLIP_Y_WEBGL);
        gl.bindTexture(gl.TEXTURE_2D,GL.textures[id]);
        gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL,false);
        gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,img);
        gl.generateMipmap(gl.TEXTURE_2D);
        gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL,flip);
        gl.bindTexture(gl.TEXTURE_2D,previous);
        _wallpaper_ready(img.naturalWidth,img.naturalHeight);
    };
    img.onerror=()=>console.error('Rain wallpaper failed to load');
    img.src=new URL('wallpaper.jpg',document.baseURI).href;
});
static GLuint compile_stage(GLenum kind,const char* code) {
    GLuint sh=glCreateShader(kind);
    glShaderSource(sh,1,&code,nullptr); glCompileShader(sh);
    GLint ok=0; glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[2048]={};glGetShaderInfoLog(sh,sizeof(log),nullptr,log);emscripten_log(EM_LOG_ERROR,"%s",log);glDeleteShader(sh);return 0;}
    return sh;
}

static bool init_wallpaper(){
    const char* vert=R"GLSL(#version 300 es
out vec2 uv;
void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));uv=vec2(p.x,1.0-p.y);gl_Position=vec4(p*2.0-1.0,0,1);}
)GLSL";
    const char* frag=R"GLSL(#version 300 es
precision highp float;
in vec2 uv;out vec4 color;
uniform sampler2D wallpaper;
uniform vec2 screen,imageSize;
uniform float ready;
void main(){float a=(screen.x/screen.y)/(imageSize.x/imageSize.y);
vec2 t=(uv-.5)*vec2(min(a,1.0),min(1.0/a,1.0))+.5;
color=vec4(ready>.5?texture(wallpaper,t).rgb:mix(vec3(.045,.09,.18),vec3(.19,.39,.56),uv.y),1);}
)GLSL";
    GLuint v=compile_stage(GL_VERTEX_SHADER,vert),f=compile_stage(GL_FRAGMENT_SHADER,frag);
    if(!v||!f)return false;
    glass_program=glCreateProgram();glAttachShader(glass_program,v);glAttachShader(glass_program,f);glLinkProgram(glass_program);
    glDeleteShader(v);glDeleteShader(f);
    GLint ok=0;glGetProgramiv(glass_program,GL_LINK_STATUS,&ok);if(!ok)return false;
    glGenVertexArrays(1,&glass_vao);glGenTextures(1,&wallpaper);glBindTexture(GL_TEXTURE_2D,wallpaper);
    unsigned char px[]={16,32,54,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,px);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);load_wallpaper(wallpaper);return true;
}

static GLuint scene_fbo=0,scene_rgba=0;
static int scene_w=0,scene_h=0,render_errors=0;
static unsigned int capture_count=0,paint_count=0;
static bool scene_ok=false;

EM_JS(void, publish_render_status,(int ready,int errors,int captures,int paints),{
    const c=Module.canvas;
    c.dataset.rainReady=String(ready);
    c.dataset.rainErrors=String(errors);
    c.dataset.rainCaptures=String(captures);
    c.dataset.rainPaints=String(paints);
});
static bool check_gl(const char* stage){
    bool ok=true;
    for(GLenum e=glGetError();e!=GL_NO_ERROR;e=glGetError()){
        if(render_errors<16)emscripten_log(EM_LOG_ERROR,"Rain GL %s: 0x%x",stage,unsigned(e));
        ++render_errors;ok=false;
        // WebGL CONTEXT_LOST_WEBGL (not declared in the GLES3 header).
        if(e==static_cast<GLenum>(0x9242))break;
    }
    return ok;
}
static bool ensure_scene(){
    if(scene_ok&&scene_w==pixel_w&&scene_h==pixel_h)return true;
    if(!scene_fbo)glGenFramebuffers(1,&scene_fbo);
    if(!scene_rgba)glGenTextures(1,&scene_rgba);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,scene_rgba);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,pixel_w,pixel_h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER,scene_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,scene_rgba,0);
    scene_ok=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    scene_w=pixel_w;scene_h=pixel_h;
    glBindTexture(GL_TEXTURE_2D,0);glBindFramebuffer(GL_FRAMEBUFFER,0);
    bool clean=check_gl("RGBA8 target");
    return scene_ok&&clean;
}
static void present_scene(){
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,scene_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
    glBlitFramebuffer(0,0,pixel_w,pixel_h,0,0,pixel_w,pixel_h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    check_gl("present");
}

static void draw_material_background(ImU32 background){
    glBindFramebuffer(GL_FRAMEBUFFER,scene_fbo);glViewport(0,0,pixel_w,pixel_h);
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
    ImVec4 c=ImGui::ColorConvertU32ToFloat4(background);
    glClearColor(c.x,c.y,c.z,1.f);glClear(GL_COLOR_BUFFER_BIT);
}

// SilentEaves/LiquidGlass-Cpp: original shaders and component code are linked unchanged.
// This adapter translates its canvas calls to Dear ImGui; panel jobs run in draw order.
class RainCanvas final : public lgx::CanvasBackend {
    const void* owner_=nullptr;
    bool blocked_=false;
    std::vector<ImVec2> verts_;
    static ImVec2 point(const lgx::Point& p){return ImVec2(p.x,p.y);}
    static ImVec2 lo(const lgx::Box& b){return ImVec2(b.left,b.top);}
    static ImVec2 hi(const lgx::Box& b){return ImVec2(b.right,b.bottom);}
    static ImU32 col(unsigned int argb){return IM_COL32((argb>>16)&255,(argb>>8)&255,argb&255,(argb>>24)&255);}
    ImDrawList* dl(){return ImGui::GetWindowDrawList();}
    void points(const lgx::Point* p,int n){verts_.resize(n);for(int i=0;i<n;i++)verts_[i]=point(p[i]);}
    static lgx::Box clip(const ImDrawCmd* cmd){return lgx::Box(cmd->ClipRect.x,cmd->ClipRect.y,cmd->ClipRect.z,cmd->ClipRect.w);}
    // Both capture and paint callbacks may be followed immediately by ordinary
    // ImGui indexed draws. Restore their original VAO (which owns the EBO)
    // and every GL state touched by the glass pipeline before returning.
    struct ScopedPanelState {
        GLint vao=0, program=0, array=0, element=0, active=0;
        GLint drawFbo=0, readFbo=0, viewport[4]={}, scissor[4]={};
        GLint tex[2]={}, sampler[2]={};
        GLint eqRgb=0,eqAlpha=0,srcRgb=0,dstRgb=0,srcAlpha=0,dstAlpha=0,unpack=0;
        GLboolean blend=0,scissorOn=0;
        ScopedPanelState(){
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
            glGetIntegerv(GL_CURRENT_PROGRAM,&program);
            glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&array);
            glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&element);
            glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
            glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawFbo);
            glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo);
            glGetIntegerv(GL_VIEWPORT,viewport);glGetIntegerv(GL_SCISSOR_BOX,scissor);
            glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRgb);glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqAlpha);
            glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb);glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);
            glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha);glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
            glGetIntegerv(GL_UNPACK_ALIGNMENT,&unpack);
            blend=glIsEnabled(GL_BLEND);scissorOn=glIsEnabled(GL_SCISSOR_TEST);
            for(int i=0;i<2;++i){
                glActiveTexture(GL_TEXTURE0+i);
                glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex[i]);
                glGetIntegerv(GL_SAMPLER_BINDING,&sampler[i]);
            }
            glActiveTexture(active);
        }
        ~ScopedPanelState(){
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawFbo);glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);
            glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
            glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);
            glBlendEquationSeparate(eqRgb,eqAlpha);
            glBlendFuncSeparate(srcRgb,dstRgb,srcAlpha,dstAlpha);
            if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);
            if(scissorOn)glEnable(GL_SCISSOR_TEST);else glDisable(GL_SCISSOR_TEST);
            glPixelStorei(GL_UNPACK_ALIGNMENT,unpack);
            for(int i=0;i<2;++i){
                glActiveTexture(GL_TEXTURE0+i);
                glBindTexture(GL_TEXTURE_2D,tex[i]);glBindSampler(i,sampler[i]);
            }
            glActiveTexture(active);glUseProgram(program);
            glBindVertexArray(vao);
            glBindBuffer(GL_ARRAY_BUFFER,array);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,element);
        }
        ScopedPanelState(const ScopedPanelState&)=delete;
        ScopedPanelState& operator=(const ScopedPanelState&)=delete;
    };
    static void prepare_panel(){
        glBindFramebuffer(GL_FRAMEBUFFER,scene_fbo);glViewport(0,0,pixel_w,pixel_h);
        glBindVertexArray(glass_vao);glBindSampler(0,0);glBindSampler(1,0);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,0);glBlendEquation(GL_FUNC_ADD);
    }
    static void capture(const ImDrawList*,const ImDrawCmd* cmd){
        {ScopedPanelState restore;prepare_panel();
        lgx::runPanelCapture(int(reinterpret_cast<intptr_t>(cmd->UserCallbackData))-1,clip(cmd));}
        if(check_gl("panel capture/restore"))++capture_count;
    }
    static void paint(const ImDrawList*,const ImDrawCmd* cmd){
        {ScopedPanelState restore;prepare_panel();
        lgx::runPanelPaint(int(reinterpret_cast<intptr_t>(cmd->UserCallbackData))-1,clip(cmd));}
        if(check_gl("panel paint/restore"))++paint_count;
    }
public:
    lgx::Box clipRect() override {auto a=dl()->GetClipRectMin(),b=dl()->GetClipRectMax();return lgx::Box(a.x,a.y,b.x,b.y);}
    void onFillRect(const lgx::Box& b,float r,unsigned int c) override {dl()->AddRectFilled(lo(b),hi(b),col(c),r);}
    void onStrokeRect(const lgx::Box& b,float r,float t,unsigned int c) override {dl()->AddRect(lo(b),hi(b),col(c),r,0,t);}
    void onFillPoly(const lgx::Point* p,int n,unsigned int c) override {if(n<3)return;points(p,n);dl()->AddConvexPolyFilled(verts_.data(),n,col(c));}
    void onFillConcave(const lgx::Point* p,int n,unsigned int c) override {if(n<3)return;points(p,n);dl()->AddConcavePolyFilled(verts_.data(),n,col(c));}
    void onStrokePoly(const lgx::Point* p,int n,float t,unsigned int c) override {if(n<2)return;points(p,n);dl()->AddPolyline(verts_.data(),n,col(c),0,t);}
    void onLine(const lgx::Point& a,const lgx::Point& b,unsigned int c,float t) override {dl()->AddLine(point(a),point(b),col(c),t);}
    void onFillCircle(const lgx::Point& p,float r,unsigned int c,int n) override {dl()->AddCircleFilled(point(p),r,col(c),n);}
    void onFillTriangle(const lgx::Point& a,const lgx::Point& b,const lgx::Point& c,unsigned int tint) override {dl()->AddTriangleFilled(point(a),point(b),point(c),col(tint));}
    void onFillArc(const lgx::Point& p,float r,float a,float b,unsigned int c,int n) override {
        auto* d=dl();d->PathClear();d->PathLineTo(point(p));d->PathArcTo(point(p),r,a,b,std::max(3,n));d->PathFillConvex(col(c));
    }
    void onText(const lgx::Point& p,float size,unsigned int c,const char* text,float wrap) override {if(text)dl()->AddText(ImGui::GetFont(),size,point(p),col(c),text,nullptr,wrap);}
    void onImage(unsigned int t,const lgx::Box& b,const lgx::Point& uv0,const lgx::Point& uv1,unsigned int c) override {dl()->AddImage((ImTextureID)(intptr_t)t,lo(b),hi(b),point(uv0),point(uv1),col(c));}
    void onPushClip(const lgx::Box& b) override {dl()->PushClipRect(lo(b),hi(b),true);}
    void onPopClip() override {dl()->PopClipRect();}
    void onPanelCapture(int i) override {dl()->AddCallback(capture,reinterpret_cast<void*>(intptr_t(i+1)));}
    void onPanelPaint(int i) override {dl()->AddCallback(paint,reinterpret_cast<void*>(intptr_t(i+1)));dl()->AddCallback(ImDrawCallback_ResetRenderState,nullptr);}
    lgx::PointerProbe onProbe(const lgx::Box& b,const void* owner,bool interactive) override {
        lgx::PointerProbe p;
        if(!interactive||!owner)return p;
        ImVec2 m=ImGui::GetIO().MousePos;
        bool over=b.holds(m.x,m.y)&&clipRect().holds(m.x,m.y);
        if(ImGui::IsMouseClicked(0)&&over&&!owner_&&!blocked_&&!dragging){owner_=owner;p.activated=true;}
        if(owner_==owner){
            p.held=ImGui::IsMouseDown(0);
            if(ImGui::IsMouseReleased(0)){p.clicked=over;owner_=nullptr;}
        }
        return p;
    }
    void onBlockPointer(const lgx::Box&) override {blocked_=true;}
    void onClearPointerBlock() override {blocked_=false;if(!ImGui::IsMouseDown(0)&&!ImGui::IsMouseReleased(0))owner_=nullptr;}
};
static RainCanvas canvas_backend;
static lgx::TextSize measure_text(const char* text,float size){
    if(!text)return {};
    ImVec2 v=ImGui::GetFont()->CalcTextSizeA(size,1e6f,0,text);
    lgx::TextSize r;r.width=v.x;r.height=v.y;return r;
}

static rain::material::State mac;
static ImVec2 normalSize(-1,-1),normalPos(-1,-1),resizeStart,resizeSize,resizePos;
static int resizeEdges=0;
static float brightnessView=.72f,nightView=0.f;
static GLuint thumbnailTex=0,thumbnailFbo=0;
static int thumbW=0,thumbH=0;
static bool thumbnailReady=false,captureThumbnail=false;
// 1 close, 2 minimize, 3 restore. Zoom uses live window geometry instead.
static int windowMotion=0;
static float windowTime=0,zoomTime=1,dockTime=1;
static ImVec2 motionPos,motionSize,zoomFromPos,zoomFromSize;
static bool zoomMoving=false;
static float captureX=0,captureY=0,captureW=0,captureH=0;
static bool previous_dark=false;
EM_JS(void, publish_scroll_status,(float scroll,float maximum,int page),{
    Module.canvas.dataset.rainScroll=String(scroll);
    Module.canvas.dataset.rainScrollMax=String(maximum);
    Module.canvas.dataset.rainPage=String(page);
});
extern "C" EMSCRIPTEN_KEEPALIVE void rain_music_search(){if(mac.search[0])mac.musicAction=1;}
extern "C" EMSCRIPTEN_KEEPALIVE void rain_search_reset(){mac.search[0]=0;mac.selectY=-1;}
extern "C" EMSCRIPTEN_KEEPALIVE void rain_search_append(unsigned int cp){
    char buf[4];int n=0;
    if(cp<0x80)buf[n++]=char(cp);
    else if(cp<0x800){buf[n++]=char(0xc0|(cp>>6));buf[n++]=char(0x80|(cp&63));}
    else if(cp<0x10000){buf[n++]=char(0xe0|(cp>>12));buf[n++]=char(0x80|((cp>>6)&63));buf[n++]=char(0x80|(cp&63));}
    else if(cp<=0x10ffff){buf[n++]=char(0xf0|(cp>>18));buf[n++]=char(0x80|((cp>>12)&63));buf[n++]=char(0x80|((cp>>6)&63));buf[n++]=char(0x80|(cp&63));}
    size_t len=std::strlen(mac.search);if(len+n<sizeof(mac.search)){std::memcpy(mac.search+len,buf,n);mac.search[len+n]=0;}
}
EM_JS(void, publish_window_state,(float x,float y,float w,float h,int state,float sx,float sy,float sw,float sh,const char* search,int detail,int thumb),{
    const c=Module.canvas;
    c.dataset.rainWindow=[x,y,w,h].join(',');
    c.dataset.rainWindowState=String(state);
    c.dataset.rainSearchRect=[sx,sy,sw,sh].join(',');
    c.dataset.rainSearch=UTF8ToString(search);c.dataset.rainDetail=String(detail);c.dataset.rainThumbnail=String(thumb);
    const k=document.getElementById("rain-search-input");if(k){
        if(sw>20&&sh>0&&state!==1&&state!==2){const r=c.getBoundingClientRect();k.style.display="block";k.style.left=(r.left+sx+18)+"px";k.style.top=(r.top+sy)+"px";k.style.width=(sw-18)+"px";k.style.height=sh+"px";if(document.activeElement!==k&&k.value!==c.dataset.rainSearch)k.value=c.dataset.rainSearch;}
        else{k.blur();k.style.display="none";}
    }
});
EM_JS(void, ready_ui, (), {const l=document.getElementById('rain-loading');if(l)l.hidden=true;});
EM_JS(int, browser_dark, (), {return window.matchMedia('(prefers-color-scheme: dark)').matches?1:0;});
static GLuint settings_icon_texture=0;
static bool init_settings_icons(){
    constexpr int w=768,h=96;
    std::vector<unsigned char> pixels(w*h*4);
    FILE* file=std::fopen("/icons/atlas.rgba","rb");
    if(!file)return false;
    const size_t n=std::fread(pixels.data(),1,pixels.size(),file);
    std::fclose(file);if(n!=pixels.size())return false;
    glGenTextures(1,&settings_icon_texture);glBindTexture(GL_TEXTURE_2D,settings_icon_texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,0);
    rain::material::setIconAtlas((ImTextureID)(intptr_t)settings_icon_texture);
    return settings_icon_texture!=0&&check_gl("settings icon atlas");
}
static bool init_components(){
    lgx::attachCanvasBackend(&canvas_backend);lgx::setScale(1.f);lgx::setBackdropEnabled(true);lgx::setTextMeasurer(measure_text);
    if(!lgx::startup())return false;
    lgx::GlassColors c;c.primary=lgx::Rgba(.98f,.98f,.99f,1);c.secondary=lgx::Rgba(.90f,.92f,.96f,1);lgx::setGlassColors(c,false);
    return true;
}
// Copy the last visible settings window directly from the RGBA8 scene to
// a small GPU texture. No readback, browser screenshot, or extra render pass.
static void capture_window_thumbnail(float x,float y,float w,float h){
    if(!scene_ok||w<1||h<1)return;
    thumbW=std::max(1,int(960.f*std::min(1.f,w/h)));
    thumbH=std::max(1,int(960.f*std::min(1.f,h/w)));
    if(!thumbnailTex)glGenTextures(1,&thumbnailTex);
    if(!thumbnailFbo)glGenFramebuffers(1,&thumbnailFbo);
    GLint active=0,texture=0,read=0,draw=0;
    glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
    GLboolean scissor=glIsEnabled(GL_SCISSOR_TEST);glDisable(GL_SCISSOR_TEST);
    glBindTexture(GL_TEXTURE_2D,thumbnailTex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,thumbW,thumbH,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,thumbnailFbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,thumbnailTex,0);
    bool complete=glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    if(complete){
        glBindFramebuffer(GL_READ_FRAMEBUFFER,scene_fbo);
        float sx=float(pixel_w)/logical_w,sy=float(pixel_h)/logical_h;
        int x0=std::clamp(int(x*sx),0,pixel_w),x1=std::clamp(int((x+w)*sx),0,pixel_w);
        int y0=std::clamp(pixel_h-int((y+h)*sy),0,pixel_h),y1=std::clamp(pixel_h-int(y*sy),0,pixel_h);
        if(x1>x0&&y1>y0)glBlitFramebuffer(x0,y0,x1,y1,0,0,thumbW,thumbH,GL_COLOR_BUFFER_BIT,GL_LINEAR);else complete=false;
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    glBindTexture(GL_TEXTURE_2D,texture);glActiveTexture(active);
    if(scissor)glEnable(GL_SCISSOR_TEST);
    thumbnailReady=complete&&check_gl("Dock thumbnail");
}
EM_JS(void, publish_motion,(int kind,float time,float zoom,float page,float theme,float scrollbar),{
    const d=Module.canvas.dataset;
    d.rainMotion=String(kind);d.rainMotionTime=String(time);d.rainZoomMotion=String(zoom);d.rainPageFade=String(page);d.rainThemeMotion=String(theme);d.rainScrollbarAlpha=String(scrollbar);
});
EM_JS(void, display_preview,(float brightness,float warmth),{
    const c=Module.canvas;
    const v='brightness('+brightness.toFixed(3)+') sepia('+warmth.toFixed(3)+')';
    if(c.style.filter!==v)c.style.filter=v;
});
static void draw_window_motion(float dt){
    if(!windowMotion||!thumbnailReady)return;
    using namespace rain::material;
    const bool restore=windowMotion==3,mini=windowMotion==2||restore;
    float duration=mini?.52f:.29f;
    windowTime=std::min(duration,windowTime+dt);
    float u=rain::motion::unit(windowTime/duration);
    float p=rain::motion::ease(restore?1.f-u:u);
    float endW=mini?std::min(64.f,43.f*motionSize.x/std::max(1.f,motionSize.y)):motionSize.x*.86f;
    float endH=mini?endW*motionSize.y/std::max(1.f,motionSize.x):motionSize.y*.86f;
    float endX=mini?(logical_w-endW)*.5f:motionPos.x+(motionSize.x-endW)*.5f;
    float endY=mini?logical_h-15.f-58.f+(50.f-endH)*.5f:motionPos.y+(motionSize.y-endH)*.5f;
    float x=rain::motion::lerp(motionPos.x,endX,p),y=rain::motion::lerp(motionPos.y,endY,p);
    float width=rain::motion::lerp(motionSize.x,endW,p),height=rain::motion::lerp(motionSize.y,endH,p);
    float opacity=mini?1.f-.15f*p:1.f-p;
    auto* d=ImGui::GetForegroundDrawList();
    // Curved narrowing toward the Dock gives a restrained genie-like effect.
    // Each strip samples the corresponding part of the actual window texture.
    if(mini){
        float bend=std::sin(p*3.14159265f)*.24f;
        constexpr int strips=24;
        auto edge=[&](float v,float sign){
            float squeeze=1.f-bend*v*v;
            float cx=x+width*.5f+(logical_w*.5f-(x+width*.5f))*bend*v;
            return pt(cx+sign*width*.5f*squeeze,y+height*v);
        };
        for(int i=0;i<strips;i++){
            float v0=float(i)/strips,v1=float(i+1)/strips;
            d->AddImageQuad((ImTextureID)(intptr_t)thumbnailTex,edge(v0,-1),edge(v0,1),edge(v1,1),edge(v1,-1),
                pt(0,1-v0),pt(1,1-v0),pt(1,1-v1),pt(0,1-v1),IM_COL32(255,255,255,int(255*opacity)));
        }
    }else d->AddImageRounded((ImTextureID)(intptr_t)thumbnailTex,pt(x,y),pt(x+width,y+height),pt(0,1),pt(1,0),IM_COL32(255,255,255,int(255*opacity)),9);
    if(u>=1.f){if(restore){closed=false;mac.minimized=false;}windowMotion=0;windowTime=0;}
}
EM_JS(void, quit_web_preview, (), {
    const c=Module.canvas;
    const k=document.getElementById('rain-search-input');if(k){k.blur();k.style.display='none';}
    c.blur();c.style.display='none';
    const layer=document.createElement('div');layer.id='rain-ended';
    layer.style.cssText='position:fixed;inset:0;background:#22262e;color:#eee;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:14px;font:14px system-ui';
    const title=document.createElement('div');title.textContent='程序已结束';layer.appendChild(title);
    const restart=document.createElement('button');restart.textContent='重新启动';restart.style.cssText='border:0;border-radius:8px;padding:9px 20px;color:#fff;background:#457fc6;font:inherit;cursor:pointer';
    restart.onclick=()=>location.reload();layer.appendChild(restart);document.body.appendChild(layer);
});

 // Web 音乐桥接：仅接受用户配置的服务地址，不公开无鉴权地址。
EM_JS(void, music_command,(int cmd,const char* keyword,int index),{
    let m=Module.rainMusic;
    if(!m){
        m=Module.rainMusic={rows:[],audio:new Audio(),index:0,lines:[],status:'请先在设置配置服务地址',title:'',artist:'',cover:'',version:0,request:0};
        m.audio.preload='metadata';
    }
    if(!cmd)return;
    const input=UTF8ToString(keyword);
    const base=()=>{try{return localStorage.getItem('rainMusicApi')||'';}catch(e){return '';}};
    const fail=e=>{m.status=String(e.message||e).slice(0,100);};
    const get=async path=>{
        const b=base();if(!b)throw Error('请先配置服务地址');
        if(location.protocol==='https:'&&!b.startsWith('https:'))throw Error('HTTPS 页面需要 HTTPS 音乐接口');
        const r=await fetch(b.replace(/\/$/,'')+path,{signal:AbortSignal.timeout(12000),credentials:'omit'});
        if(!r.ok)throw Error('HTTP '+r.status);const j=await r.json();if(j.code!==0)throw Error(j.msg||'接口错误');return j.data;
    };
    const walk=(obj,fn,depth=0)=>{if(!obj||depth>12)return;if(typeof obj==='object'){fn(obj);for(const v of Object.values(obj))walk(v,fn,depth+1);}};
    const toText=v=>typeof v==='string'?v:'';
    const findString=(obj,pred)=>{let result='';if(typeof obj==='string'&&pred(obj))return obj;walk(obj,o=>{for(const v of Object.values(o))if(!result&&typeof v==='string'&&pred(v))result=v;});return result;};
    const parseLyrics=v=>{
        let raw=typeof v==='string'?v:findString(v,s=>/\[\d{1,3}:\d{2}/.test(s));
        if(!raw&&v&&typeof v.lyric==='string'){try{raw=new TextDecoder().decode(Uint8Array.from(atob(v.lyric),c=>c.charCodeAt(0)));}catch(e){raw=v.lyric;}}
        const out=[];for(const row of raw.split(/\r?\n/)){const re=/\[(\d{1,3}):(\d{2})(?:[.:](\d+))?\]/g;const txt=row.replace(re,'').trim();if(!txt)continue;for(const t of row.matchAll(re))out.push({t:+t[1]*60+ +t[2]+Number('0.'+(t[3]||0)),text:txt});}
        return out.sort((a,b)=>a.t-b.t);
    };
    const play=async i=>{
        if(i<0||i>=m.rows.length){m.status='请先搜索歌曲';return;}
        const r=m.rows[i],gen=++m.version;m.index=i;m.audio.pause();m.audio.removeAttribute('src');m.audio.load();
        m.title=r.title;m.artist=r.artist;m.lines=[];m.cover='';m.status='正在获取播放链接';
        try{
            const payload=await get('/song/'+encodeURIComponent(r.mid)+'/url');
            if(gen!==m.version)return;
            const url=findString(payload,v=>/^https?:\/\//.test(v));if(!url)throw Error('未返回播放链接');
            if(location.protocol==='https:'&&!url.startsWith('https:'))throw Error('音频链接不是 HTTPS');
            m.audio.src=url;m.status='已获取播放链接';
            try{await m.audio.play();if(gen===m.version)m.status='正在播放';}catch(e){if(gen===m.version)m.status='点击播放继续';}
            Promise.allSettled([get('/song/'+encodeURIComponent(r.mid)+'/lyric').then(v=>{if(gen===m.version)m.lines=parseLyrics(v);}),
              get('/song/'+encodeURIComponent(r.mid)+'/detail').then(v=>{if(gen===m.version)m.cover=findString(v,s=>/^https:\/\//.test(s)&&/\.(jpg|jpeg|png|webp)(\?|$)/i.test(s));})]);
        }catch(e){if(gen===m.version)fail(e);}
    };
    m.audio.onended=()=>{if(m.index+1<m.rows.length)play(m.index+1);};
    m.audio.onerror=()=>{if(m.audio.getAttribute('src'))m.status='音频加载失败';};
    if(cmd===6){
        const s=prompt('音乐 API 基础地址（HTTPS 页面需要 HTTPS）',base());if(s===null)return;
        try{const u=new URL(s.trim());if(!['https:','http:'].includes(u.protocol)||u.username||u.password||u.search||u.hash)throw Error('无效服务地址');localStorage.setItem('rainMusicApi',u.href.replace(/\/$/,''));m.status='服务地址已保存';}catch(e){fail(e);}return;
    }
    if(cmd===1){
        const gen=++m.request;m.status='正在搜索';
        get('/search/quick_search?keyword='+encodeURIComponent(input)).then(data=>{
            if(gen!==m.request)return;const out=[],seen=new Set();
            walk(data,o=>{const mid=o.mid||o.songmid||o.songMid||o.song_mid;const title=o.title||o.name||o.songname||o.songName;const singers=o.singer||o.singers||o.singername||o.artist;
                if(typeof mid!=='string'||!mid||typeof title!=='string'||!singers||seen.has(mid))return;
                seen.add(mid);const artist=Array.isArray(singers)?singers.map(v=>v.name||v.title||v).filter(v=>typeof v==='string').join(' / '):typeof singers==='string'?singers:toText(singers.name);
                out.push({mid,title,artist});});
            m.rows=out.slice(0,5);m.index=0;m.status=m.rows.length?'请选择歌曲':'没有找到歌曲';
        }).catch(e=>{if(gen===m.request)fail(e);});
    }else if(cmd===5)play(index);
    else if(cmd===3)play((m.index+m.rows.length-1)%m.rows.length);
    else if(cmd===4)play((m.index+1)%m.rows.length);
    else if(cmd===2){if(!m.audio.getAttribute('src'))play(m.index);else if(m.audio.paused)m.audio.play().then(()=>m.status='正在播放').catch(fail);else{m.audio.pause();m.status='已暂停';}}
});
EM_JS(int, music_poll,(char* title,char* artist,char* status,char* l0,char* l1,char* l2,char* time,float* values),{
    const m=Module.rainMusic;if(!m)return 0;
    stringToUTF8(m.title,title,192);stringToUTF8(m.artist,artist,128);stringToUTF8(m.status,status,192);
    const t=m.audio.currentTime||0,d=Number.isFinite(m.audio.duration)?m.audio.duration:0;
    let i=-1;for(let j=0;j<m.lines.length;j++){if(m.lines[j].t<=t)i=j;else break;}
    for(const [off,p] of [[-1,l0],[0,l1],[1,l2]])stringToUTF8(m.lines[i+off]?.text||'',p,256);
    const fmt=n=>Math.floor(n/60)+':'+String(Math.floor(n%60)).padStart(2,'0');
    stringToUTF8(fmt(t)+' / '+fmt(d),time,40);
    HEAPF32[values>>2]=d>0?t/d:0;HEAPF32[(values>>2)+1]=m.audio.paused?0:1;
    return m.rows.length;
});
EM_JS(void, music_row,(int i,char* title,char* artist),{
    const r=Module.rainMusic?.rows[i];stringToUTF8(r?.title||'',title,192);stringToUTF8(r?.artist||'',artist,128);
});
EM_JS(int, music_cover,(int tex),{
    const m=Module.rainMusic;if(!m)return 0;
    if(m.cover!==m.loadedCover){m.loadedCover=m.cover;m.coverReady=false;if(m.cover){const im=new Image();im.crossOrigin='anonymous';const u=m.cover;
        im.onload=()=>{if(m.cover!==u||!GL.textures[tex])return;const gl=GLctx,prev=gl.getParameter(gl.TEXTURE_BINDING_2D);
            try{gl.bindTexture(gl.TEXTURE_2D,GL.textures[tex]);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,im);m.coverReady=true;}catch(e){}finally{gl.bindTexture(gl.TEXTURE_2D,prev);}};
        im.src=u;}}
    return m.coverReady?1:0;
});
static GLuint musicTexture=0;
static void music_tick(){
    if(!musicTexture){glGenTextures(1,&musicTexture);glBindTexture(GL_TEXTURE_2D,musicTexture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glBindTexture(GL_TEXTURE_2D,0);}
    music_command(mac.musicAction,mac.search,mac.musicIndex);mac.musicAction=0;
    float vals[2]={};mac.songCount=music_poll(mac.title,mac.artist,mac.musicStatus,mac.lyric[0],mac.lyric[1],mac.lyric[2],mac.timeLabel,vals);
    mac.progress=vals[0];mac.playing=vals[1]>0.5f;
    for(int i=0;i<mac.songCount&&i<5;i++)music_row(i,mac.songs[i].title,mac.songs[i].artist);
    mac.cover=(ImTextureID)(intptr_t)musicTexture;mac.coverReady=music_cover(musicTexture)!=0;
}

static void frame(){
    sync_canvas();ImGuiIO& io=ImGui::GetIO();
    double now=emscripten_get_now();io.DeltaTime=last_frame>0?std::clamp(float((now-last_frame)/1000),.001f,.1f):1.f/60.f;last_frame=now;
    lgx::beginFrame(io.DeltaTime);
    ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();
    lgx::Surface surf;surf.width=logical_w;surf.height=logical_h;surf.pixelScaleX=io.DisplayFramebufferScale.x;surf.pixelScaleY=io.DisplayFramebufferScale.y;lgx::setSurface(surf);
    lgx::PointerState pointer;pointer.x=io.MousePos.x;pointer.y=io.MousePos.y;pointer.down=ImGui::IsMouseDown(0);pointer.pressed=ImGui::IsMouseClicked(0);pointer.released=ImGui::IsMouseReleased(0);lgx::setPointer(pointer);
    mac.systemDark=browser_dark()!=0;
    if(normalSize.x<0){normalSize.x=std::min(760.f,std::max(1.f,logical_w-24.f));normalSize.y=std::min(std::max(normalSize.x*.75f,logical_w<500.f?410.f:300.f),std::max(1.f,logical_h-24.f));}
    float width=mac.zoom?logical_w:std::min(normalSize.x,logical_w);
    float height=mac.zoom?logical_h:std::min(normalSize.y,logical_h);
    if(mac.zoom)panel_pos=ImVec2(0,0);
    else if(panel_pos.x<0)panel_pos=ImVec2((logical_w-width)*.5f,(logical_h-height)*.5f);
    if(zoomMoving){
        zoomTime=std::min(.38f,zoomTime+io.DeltaTime);float p=rain::motion::ease(zoomTime/.38f);
        ImVec2 target=mac.zoom?ImVec2(0,0):normalPos;
        width=rain::motion::lerp(zoomFromSize.x,width,p);height=rain::motion::lerp(zoomFromSize.y,height,p);
        panel_pos=ImVec2(rain::motion::lerp(zoomFromPos.x,target.x,p),rain::motion::lerp(zoomFromPos.y,target.y,p));
        if(zoomTime>=.38f)zoomMoving=false;
    }
    ImVec2 mouse=io.MousePos;
    if(!closed&&!mac.zoom&&!zoomMoving&&pointer.pressed){
        float rx=mouse.x-panel_pos.x,ry=mouse.y-panel_pos.y;
        resizeEdges=0;
        if(rx>=-4&&rx<=width+4&&ry>=-4&&ry<=height+4){
            if(rx<5)resizeEdges|=1;else if(rx>width-5)resizeEdges|=2;
            if(ry<4)resizeEdges|=4;else if(ry>height-5)resizeEdges|=8;
        }
        if(resizeEdges){resizeStart=mouse;resizeSize=ImVec2(width,height);resizePos=panel_pos;dragging=false;}
        else if(rx>72&&rx<width-42&&ry>0&&ry<38&&!mac.detail){dragging=true;drag_offset=ImVec2(rx,ry);}
    }
    if(!pointer.down){dragging=false;resizeEdges=0;}
    if(!mac.zoom&&resizeEdges){
        float minW=std::min(300.f,logical_w),minH=std::min(265.f,logical_h);
        float dx=mouse.x-resizeStart.x,dy=mouse.y-resizeStart.y;
        if(resizeEdges&1){float right=resizePos.x+resizeSize.x;panel_pos.x=std::clamp(resizePos.x+dx,0.f,std::max(0.f,right-minW));width=right-panel_pos.x;}
        if(resizeEdges&2)width=std::clamp(resizeSize.x+dx,minW,std::max(minW,logical_w-panel_pos.x));
        if(resizeEdges&4){float bottom=resizePos.y+resizeSize.y;panel_pos.y=std::clamp(resizePos.y+dy,0.f,std::max(0.f,bottom-minH));height=bottom-panel_pos.y;}
        if(resizeEdges&8)height=std::clamp(resizeSize.y+dy,minH,std::max(minH,logical_h-panel_pos.y));
        normalSize=ImVec2(width,height);
    }else if(dragging&&!mac.zoom)panel_pos=ImVec2(mouse.x-drag_offset.x,mouse.y-drag_offset.y);
    width=std::clamp(width,1.f,logical_w);height=std::clamp(height,1.f,logical_h);
    panel_pos.x=std::clamp(panel_pos.x,0.f,std::max(0.f,logical_w-width));panel_pos.y=std::clamp(panel_pos.y,0.f,std::max(0.f,logical_h-height));
    if(!mac.zoom&&!closed&&io.MouseSource!=ImGuiMouseSource_TouchScreen){
        float rx=mouse.x-panel_pos.x,ry=mouse.y-panel_pos.y;
        if(rx>=-4&&rx<=width+4&&ry>=-4&&ry<=height+4){
            bool horiz=rx<5||rx>width-5,vert=ry<4||ry>height-5;
            if(horiz&&vert)ImGui::SetMouseCursor((rx<5)==(ry<4)?ImGuiMouseCursor_ResizeNWSE:ImGuiMouseCursor_ResizeNESW);
            else if(horiz)ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
            else if(vert)ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
        }
    }
    if(image_ready)rain::material::setAvatarTexture((ImTextureID)(intptr_t)wallpaper,image_w/image_h);
    if(mac.isDark()!=previous_dark){
        previous_dark=mac.isDark();lgx::GlassColors c;
        c.primary=previous_dark?lgx::Rgba(.07f,.08f,.10f,1):lgx::Rgba(.98f,.98f,.99f,1);
        c.secondary=previous_dark?lgx::Rgba(.11f,.12f,.16f,1):lgx::Rgba(.90f,.92f,.96f,1);
        lgx::setGlassColors(c,true);
    }
    if(!closed){
        if(!mac.zoom){
            auto* shadow=ImGui::GetBackgroundDrawList();
            for(int i=20;i>=1;--i){float r=float(i);shadow->AddRect(ImVec2(panel_pos.x-r,panel_pos.y-r+3),ImVec2(panel_pos.x+width+r,panel_pos.y+height+r+3),IM_COL32(0,0,0,i<8?10:4),20+r,0,2.f);}
        }
        ImGui::SetNextWindowPos(panel_pos,ImGuiCond_Always);ImGui::SetNextWindowSize(ImVec2(width,height),ImGuiCond_Always);ImGui::SetNextWindowBgAlpha(0);
        ImGui::Begin("###RainMaterialSettings",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar);
        panel_pos=ImGui::GetWindowPos();
        auto* dl=ImGui::GetWindowDrawList();
        lgx::Box area(panel_pos.x,panel_pos.y,panel_pos.x+width,panel_pos.y+height);
        lgx::setHostBounds(area);
        // Material 3 owns the complete opaque surface.
        int action=rain::material::draw(mac,area.left,area.top,width,height);
        if(action==4){ImGui::End();ImGui::EndFrame();emscripten_cancel_main_loop();quit_web_preview();return;}
        if((action==1||action==2)&&!zoomMoving){
            captureThumbnail=true;thumbnailReady=false;
            captureX=panel_pos.x;captureY=panel_pos.y;captureW=width;captureH=height;
            motionPos=panel_pos;motionSize=ImVec2(width,height);windowMotion=action;windowTime=0;dockTime=0;
            closed=true;mac.minimized=action==2;dragging=false;resizeEdges=0;mac.searchX=mac.searchY=mac.searchW=mac.searchH=0;
            if(action==1){mac.detail=0;rain::material::selectWorkspace(mac,0);mac.bodyScroll=0;mac.search[0]=0;mac.selectY=-1;if(mac.zoom)panel_pos=normalPos;mac.zoom=false;}
        }
        if(action==3&&!zoomMoving){
            zoomFromPos=panel_pos;zoomFromSize=ImVec2(width,height);zoomMoving=true;zoomTime=0;
            if(!mac.zoom){normalPos=panel_pos;mac.zoom=true;}else{mac.zoom=false;panel_pos=normalPos;}
            dragging=false;resizeEdges=0;
        }
        ImGui::End();
    }else{
        mac.searchW=mac.searchH=0;
        const float dockW=mac.minimized?78.f:55.f,dockH=58.f;
        dockTime=std::min(.42f,dockTime+io.DeltaTime);
        float dockBounce=std::sin(dockTime/.42f*3.14159265f)*10.f;
        ImGui::SetNextWindowPos(ImVec2(logical_w*.5f,logical_h-15-dockBounce),ImGuiCond_Always,ImVec2(.5f,1));
        ImGui::SetNextWindowSize(ImVec2(dockW,dockH),ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0);
        ImGui::Begin("###dock",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings);
        ImVec2 o=ImGui::GetWindowPos();auto* d=ImGui::GetWindowDrawList();using namespace rain::material;
        d->PushClipRectFullScreen();d->AddRectFilled(pt(o.x,o.y+2),pt(o.x+dockW,o.y+dockH+2),color(0,0,0,38),14);
        d->AddRectFilled(o,pt(o.x+dockW,o.y+dockH),palette(mac).primaryContainer,18);
        if(mac.minimized&&thumbnailReady){
            float scale=std::min(64.f/thumbW,43.f/thumbH);
            float w=thumbW*scale,h=thumbH*scale;
            float x=o.x+(dockW-w)*.5f,y=o.y+(50-h)*.5f;
            d->AddImageRounded((ImTextureID)(intptr_t)thumbnailTex,pt(x,y),pt(x+w,y+h),pt(0,1),pt(1,0),IM_COL32_WHITE,3);
            d->AddRect(pt(x,y),pt(x+w,y+h),color(0,0,0,38),3);
            icon(d,4,o.x+dockW-22,o.y+29,18);
        }else icon(d,4,o.x+(dockW-40)*.5f,o.y+7,40);
        d->AddCircleFilled(pt(o.x+dockW*.5f,o.y+dockH-4),1.5f,palette(mac).blue);d->PopClipRect();
        if(hit("##dock-launch",o.x,o.y,dockW,dockH)&&windowMotion==0){
            if(thumbnailReady){motionPos=panel_pos;motionSize=ImVec2(width,height);windowMotion=3;windowTime=0;dockTime=0;}
            else{closed=false;mac.minimized=false;}
        }
        ImGui::End();
    }
    music_tick();
    if(closed)draw_window_motion(io.DeltaTime);
    brightnessView=rain::material::approach(brightnessView,mac.brightness,io.DeltaTime,12);
    nightView=rain::material::approach(nightView,mac.night?1.f:0.f,io.DeltaTime,10);
    // A canvas-wide post-composition filter reliably affects every pixel,
    // including wallpaper, glass, controls, and text, without changing device settings.
    display_preview(.25f+brightnessView*.95f,nightView*.52f);
    publish_window_state(panel_pos.x,panel_pos.y,width,height,closed?(mac.minimized?2:1):(mac.zoom?3:0),mac.searchX,mac.searchY,mac.searchW,mac.searchH,mac.search,mac.detail,thumbnailReady?1:0);
    publish_motion(windowMotion,windowTime,zoomMoving?zoomTime:1.f,mac.fade,mac.shade,mac.scrollbarAlpha);
    publish_scroll_status(mac.bodyScroll,mac.bodyMax,rain::material::visiblePage(mac));
    EM_ASM({Module.canvas.dataset.rainPreset=String($0);},mac.selected[mac.workspacePage]);
    ImGui::Render();
    if(!ensure_scene()){publish_render_status(0,render_errors,capture_count,paint_count);return;}
    draw_material_background(rain::material::palette(mac).card);check_gl("material background");
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());check_gl("imgui");
    if(captureThumbnail){capture_window_thumbnail(captureX,captureY,captureW,captureH);captureThumbnail=false;if(!thumbnailReady){windowMotion=0;windowTime=0;}}
    present_scene();
    static int frame_count=0;
    if(++frame_count%15==0){publish_render_status(image_ready&&scene_ok,render_errors,capture_count,paint_count);if(image_ready&&scene_ok)ready_ui();}
}

int main(){
    EmscriptenWebGLContextAttributes attrs;emscripten_webgl_init_context_attributes(&attrs);
    attrs.majorVersion=2;attrs.minorVersion=0;attrs.alpha=EM_TRUE;attrs.premultipliedAlpha=EM_FALSE;attrs.depth=EM_FALSE;attrs.stencil=EM_FALSE;attrs.antialias=EM_FALSE;
    context=emscripten_webgl_create_context("#canvas",&attrs);
    if(context<=0||emscripten_webgl_make_context_current(context)!=EMSCRIPTEN_RESULT_SUCCESS)return 1;
    IMGUI_CHECKVERSION();ImGui::CreateContext();ImGuiIO& io=ImGui::GetIO();io.IniFilename=nullptr;io.BackendPlatformName="rain_web_pointer";
    sync_canvas();if(!load_font(density))return 2;
    ImGui::StyleColorsDark();auto& st=ImGui::GetStyle();st.WindowPadding=ImVec2(0,0);st.WindowBorderSize=0;st.WindowRounding=20;st.FrameRounding=12;st.PopupRounding=16;st.GrabRounding=12;st.WindowMinSize=ImVec2(1,1);
    if(!ImGui_ImplOpenGL3_Init("#version 300 es"))return 3;
    if(!init_wallpaper()||!init_components()||!init_settings_icons())return 4;
    check_gl("startup");
    install_input();emscripten_set_main_loop(frame,0,true);return 0;
}
