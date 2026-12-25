#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <algorithm>
#include <cmath>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"
#include "GlassUI.h"
#include <vector>
#include <cstdint>

static int theme = 0;
static bool options[6] = {true,false,true,false,false,true};
static float refresh = 60.0f;
static bool demo = false;
static int counter = 0;
static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context;
static int pixel_w = 0, pixel_h = 0;
static float logical_w = 0, logical_h = 0, density = 1;
static double last_frame = 0;
static const char* title = "###RainGlass";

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
    builder.AddText("液态玻璃原版组件演示开关滑块按钮点击次数首页发现消息我的深色模式恢复窗口外观设置确认取消预览折射壁纸正在加载");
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

// 壁纸只在尺寸、图片或模糊参数改变时重新生成高斯模糊纹理。
// 拖动时直接采样缓存，避免每帧重复执行整屏模糊。
static GLuint blur_program=0, blur_fbo=0, blur_tex[2]={0,0};
static int blur_w=0,blur_h=0;
static float cached_blur=-1,cached_w=0,cached_h=0;
static bool cached_ready=false;
static const char* fullscreen_vert=R"GLSL(#version 300 es
out vec2 uv;
void main(){
    vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));
    uv=vec2(p.x,1.0-p.y);
    gl_Position=vec4(p*2.0-1.0,0,1);
})GLSL";

static GLuint make_program(const char* frag){
    GLuint v=compile_stage(GL_VERTEX_SHADER,fullscreen_vert),f=compile_stage(GL_FRAGMENT_SHADER,frag);
    if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return 0;}
    GLuint p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);
    glDeleteShader(v);glDeleteShader(f);
    GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){char log[2048]={};glGetProgramInfoLog(p,sizeof(log),nullptr,log);emscripten_log(EM_LOG_ERROR,"%s",log);glDeleteProgram(p);return 0;}
    return p;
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

static void draw_wallpaper(){
    glBindFramebuffer(GL_FRAMEBUFFER,scene_fbo);glViewport(0,0,pixel_w,pixel_h);
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
    glUseProgram(glass_program);glBindVertexArray(glass_vao);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,wallpaper);
    glUniform1i(glGetUniformLocation(glass_program,"wallpaper"),0);
    glUniform2f(glGetUniformLocation(glass_program,"screen"),logical_w,logical_h);
    glUniform2f(glGetUniformLocation(glass_program,"imageSize"),image_w,image_h);
    glUniform1f(glGetUniformLocation(glass_program,"ready"),image_ready?1:0);
    glDrawArrays(GL_TRIANGLES,0,3);glBindVertexArray(0);glUseProgram(0);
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
static lgx::PillButton pill;
static lgx::Toggle glass_toggle;
static lgx::Slider glass_slider;
static lgx::TabStrip glass_tabs;
static int clicks=0;
static bool previous_dark=false;
static bool init_components(){
    lgx::attachCanvasBackend(&canvas_backend);lgx::setScale(1.f);lgx::setBackdropEnabled(true);lgx::setTextMeasurer(measure_text);
    if(!lgx::startup())return false;
    lgx::GlassColors colors;colors.primary=lgx::Rgba(.98f,.98f,.99f,1);colors.secondary=lgx::Rgba(.90f,.92f,.96f,1);lgx::setGlassColors(colors,false);
    pill.label="液态玻璃按钮";pill.icon=lgx::iconStar;
    glass_tabs.titles[0]="首页";glass_tabs.titles[1]="发现";glass_tabs.titles[2]="消息";glass_tabs.titles[3]="我的";
    glass_tabs.painters[0]=lgx::iconHome;glass_tabs.painters[1]=lgx::iconSearch;glass_tabs.painters[2]=lgx::iconMessage;glass_tabs.painters[3]=lgx::iconProfile;
    return true;
}
static void frame(){
    sync_canvas();ImGuiIO& io=ImGui::GetIO();
    double now=emscripten_get_now();io.DeltaTime=last_frame>0?std::clamp(float((now-last_frame)/1000),.001f,.1f):1.f/60.f;last_frame=now;
    lgx::beginFrame(io.DeltaTime);
    ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();
    lgx::Surface surf;surf.width=logical_w;surf.height=logical_h;surf.pixelScaleX=io.DisplayFramebufferScale.x;surf.pixelScaleY=io.DisplayFramebufferScale.y;lgx::setSurface(surf);
    lgx::PointerState pointer;pointer.x=io.MousePos.x;pointer.y=io.MousePos.y;pointer.down=ImGui::IsMouseDown(0);pointer.pressed=ImGui::IsMouseClicked(0);pointer.released=ImGui::IsMouseReleased(0);lgx::setPointer(pointer);
    const float width=std::max(1.f,std::min(390.f,logical_w*.86f)),height=std::max(1.f,std::min(320.f,logical_h-16.f));
    if(panel_pos.x<0)panel_pos=ImVec2((logical_w-width)*.5f,(logical_h-height)*.5f);
    ImVec2 m=io.MousePos;
    if(!closed&&pointer.pressed&&m.x>panel_pos.x+70&&m.x<panel_pos.x+width&&m.y>panel_pos.y&&m.y<panel_pos.y+42){dragging=true;drag_offset=ImVec2(m.x-panel_pos.x,m.y-panel_pos.y);}
    if(!pointer.down)dragging=false;
    if(dragging)panel_pos=ImVec2(m.x-drag_offset.x,m.y-drag_offset.y);
    panel_pos.x=std::clamp(panel_pos.x,0.f,std::max(0.f,logical_w-width));panel_pos.y=std::clamp(panel_pos.y,0.f,std::max(0.f,logical_h-height));
    if(glass_toggle.on!=previous_dark){
        previous_dark=glass_toggle.on;lgx::GlassColors c;
        c.primary=previous_dark?lgx::Rgba(.07f,.08f,.10f,1):lgx::Rgba(.98f,.98f,.99f,1);
        c.secondary=previous_dark?lgx::Rgba(.11f,.12f,.16f,1):lgx::Rgba(.90f,.92f,.96f,1);
        lgx::setGlassColors(c,true);
    }
    if(!closed){
        ImGui::SetNextWindowPos(panel_pos,ImGuiCond_Always);ImGui::SetNextWindowSize(ImVec2(width,height),ImGuiCond_Always);ImGui::SetNextWindowBgAlpha(0);
        ImGui::Begin("###OriginalGlass",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings);
        auto* dl=ImGui::GetWindowDrawList();
        lgx::Box area(panel_pos.x,panel_pos.y,panel_pos.x+width,panel_pos.y+height);
        lgx::setHostBounds(area);
        lgx::PanelStyle panel;panel.corners=lgx::Corners::rounded(24);
        panel.optics.lensHeightPx=30;panel.optics.lensAmountPx=48;panel.optics.blurPx=2;panel.optics.spectral=.18f;
        panel.optics.colorBoost=true;panel.optics.saturation=1.1f;
        panel.surfaceMode=lgx::SurfaceMode::Overlay;
        panel.surface=previous_dark?lgx::Rgba(.03f,.05f,.09f,.10f):lgx::Rgba(1,1,1,.035f);
        panel.edge=lgx::EdgeLight::gradient();panel.edge.widthDp=1.f;panel.shadowOn=true;panel.shadow.radiusDp=16;
        dl->PushClipRectFullScreen();lgx::drawPanel(panel,area);dl->PopClipRect();
        const ImU32 text=previous_dark?IM_COL32(250,250,255,255):IM_COL32(18,29,43,255);
        const ImU32 dots[]={IM_COL32(255,95,87,255),IM_COL32(255,189,46,255),IM_COL32(39,201,63,255)};
        for(int i=0;i<3;i++){
            ImGui::PushID(i);ImGui::SetCursorScreenPos(ImVec2(panel_pos.x+9+i*19,panel_pos.y+9));
            bool hit=ImGui::InvisibleButton("traffic",ImVec2(18,24));
            dl->AddCircleFilled(ImVec2(panel_pos.x+18+i*19,panel_pos.y+21),6,dots[i],24);
            if(hit&&i==0)closed=true;
            if(hit&&i==2)panel_pos=ImVec2((logical_w-width)*.5f,(logical_h-height)*.5f);
            ImGui::PopID();
        }
        // Keep all layout coordinates tied to the actual ImGui window for this frame.
        float x=area.left+15,y=area.top,w=area.width()-30;
        dl->AddText(ImVec2(area.left+74,y+13),text,"LiquidGlass-Cpp 0.8");
        dl->AddText(ImVec2(x,y+49),text,"原版组件演示");
        pill.draw(lgx::Box(x,y+78,x+w,y+124));
        dl->AddText(ImVec2(x,y+137),text,"深色模式");
        glass_toggle.draw(lgx::Box(x+w-62,y+132,x+w,y+160));
        dl->AddText(ImVec2(x,y+177),text,"滑块");
        glass_slider.draw(lgx::Box(x+3,y+198,x+w-3,y+224));
        glass_tabs.draw(lgx::Box(x,y+244,x+w,y+302));
        ImGui::End();
    }else{
        ImGui::SetNextWindowPos(ImVec2(logical_w*.5f,logical_h-30),ImGuiCond_Always,ImVec2(.5f,1));
        ImGui::Begin("###restore",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize);
        if(ImGui::Button("恢复窗口"))closed=false;ImGui::End();
    }
    ImGui::Render();
    if(!ensure_scene()){publish_render_status(0,render_errors,capture_count,paint_count);return;}
    draw_wallpaper();check_gl("wallpaper");
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());check_gl("imgui");
    present_scene();
    static int frame_count=0;
    if(++frame_count%15==0)publish_render_status(image_ready&&scene_ok,render_errors,capture_count,paint_count);
}

int main(){
    EmscriptenWebGLContextAttributes attrs;emscripten_webgl_init_context_attributes(&attrs);
    attrs.majorVersion=2;attrs.minorVersion=0;attrs.alpha=EM_TRUE;attrs.premultipliedAlpha=EM_FALSE;attrs.depth=EM_FALSE;attrs.stencil=EM_FALSE;attrs.antialias=EM_FALSE;
    context=emscripten_webgl_create_context("#canvas",&attrs);
    if(context<=0||emscripten_webgl_make_context_current(context)!=EMSCRIPTEN_RESULT_SUCCESS)return 1;
    IMGUI_CHECKVERSION();ImGui::CreateContext();ImGuiIO& io=ImGui::GetIO();io.IniFilename=nullptr;io.BackendPlatformName="rain_web_pointer";
    sync_canvas();if(!load_font(density))return 2;
    ImGui::StyleColorsDark();auto& st=ImGui::GetStyle();st.WindowPadding=ImVec2(0,0);st.WindowBorderSize=0;st.WindowRounding=24;st.WindowMinSize=ImVec2(1,1);
    if(!ImGui_ImplOpenGL3_Init("#version 300 es"))return 3;
    if(!init_wallpaper()||!init_components())return 4;
    check_gl("startup");
    install_input();emscripten_set_main_loop(frame,0,true);return 0;
}
