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
    builder.AddText("·液态玻璃外观深色材质背景模糊折射强度边缘高光窗口效果帧率壁纸正在加载恢复窗口浅色拖动设置预览：（）");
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


static GLuint glass_program=0, glass_vao=0, wallpaper=0;
static float image_w=1, image_h=1;
static bool image_ready=false;
static float refraction=0.95f, blur=0.63f, highlight=0.66f;
static ImVec2 panel_pos(-1,-1), drag_offset(0,0), motion(0,0);
static bool dragging=false, dark_glass=false;
static bool minimized=false, closed=false;
static float panel_height=0;
static float toggle_anim=0;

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
static bool init_glass(){
    const char* gaussian=R"GLSL(#version 300 es
precision highp float;
in vec2 uv;out vec4 color;
uniform sampler2D source;
uniform vec2 screen,imageSize,axis;
uniform float sourceLod,ready;
uniform int mode;
vec2 cover(vec2 p){
    float a=(screen.x/screen.y)/(imageSize.x/imageSize.y);
    return (p-0.5)*vec2(min(a,1.0),min(1.0/a,1.0))+0.5;
}
void main(){
    if(mode==0){
        vec3 c=ready>0.5?textureLod(source,cover(uv),sourceLod).rgb:
            mix(vec3(.045,.09,.18),vec3(.19,.39,.56),uv.y);
        color=vec4(c,1.0);return;
    }
    // FBO 纹理以底部为原点；屏幕坐标以顶部为原点。
    vec2 p=vec2(uv.x,1.0-uv.y);
    // 9-tap Gaussian，线性采样将相邻权重合并为 5 次采样。
    vec3 c=texture(source,p).rgb*0.2270270270;
    c+=(texture(source,p+axis*1.3846153846).rgb+texture(source,p-axis*1.3846153846).rgb)*0.3162162162;
    c+=(texture(source,p+axis*3.2307692308).rgb+texture(source,p-axis*3.2307692308).rgb)*0.0702702703;
    color=vec4(c,1.0);
})GLSL";
    const char* frag=R"GLSL(#version 300 es
precision highp float;
in vec2 uv;out vec4 color;
uniform sampler2D wallpaper,gaussian;
uniform vec2 screen,imageSize,velocity;
uniform vec4 panel,material;
uniform float ready,darkMode;
vec2 cover(vec2 p){
    float a=(screen.x/screen.y)/(imageSize.x/imageSize.y);
    return (p/screen-0.5)*vec2(min(a,1.0),min(1.0/a,1.0))+0.5;
}
vec3 wall(vec2 p){
    if(ready<0.5)return mix(vec3(.045,.09,.18),vec3(.19,.39,.56),clamp(p.y/screen.y,0.0,1.0));
    return texture(wallpaper,clamp(cover(p),0.0,1.0)).rgb;
}
vec3 soft(vec2 p){
    if(material.y<0.015)return wall(p);
    vec2 t=clamp(p/screen,0.0,1.0);
    return texture(gaussian,vec2(t.x,1.0-t.y)).rgb;
}
float sdRound(vec2 p,vec2 halfSize,float r){
    vec2 q=abs(p)-halfSize+r;
    return length(max(q,0.0))+min(max(q.x,q.y),0.0)-r;
}
void main(){
    vec2 p=uv*screen;
    vec3 base=wall(p);
    if(panel.z<=0.0){color=vec4(base,1);return;}
    vec2 h=panel.zw*0.5,q=p-panel.xy-h;
    float r=min(25.0,min(h.x,h.y));
    float d=sdRound(q,h,r);
    float aa=max(0.35,fwidth(d)*0.8);
    float shadowDist=sdRound(q-vec2(0,7),h,r);
    float shadow=0.27*exp(-pow(max(shadowDist,0.0)/19.0,1.35));
    base*=1.0-shadow;
    if(d>aa){color=vec4(base,1);return;}
    float mask=1.0-smoothstep(-aa,aa,d);
    // 从圆角矩形的有符号距离场求真实边缘法线，而非中心径向拉伸。
    vec2 g=vec2(sdRound(q+vec2(.5,0),h,r)-sdRound(q-vec2(.5,0),h,r),
                sdRound(q+vec2(0,.5),h,r)-sdRound(q-vec2(0,.5),h,r));
    vec2 n=g/max(length(g),.0001);
    float bevel=min(32.0,max(1.0,min(h.x,h.y)*.7));
    float t=clamp(-d/bevel,0.0,1.0);
    // 圆弧玻璃倒角：中心平整，靠近边缘产生连续的透镜偏折。
    float slope=(1.0-t)/sqrt(max(.035,1.0-(1.0-t)*(1.0-t)));
    float bend=material.x*min(34.0,slope*10.5)*smoothstep(0.0,0.10,t);
    vec2 sampleP=p-n*bend;
    sampleP+=clamp(velocity*.008,vec2(-3),vec2(3))*sin(t*3.14159)*(1.0-t);
    vec3 c=soft(sampleP);
    // 极窄的透镜边缘保留清晰细节；强模糊时不混入原图重影。
    float clearLens=(1.0-smoothstep(0.05,0.72,t))*(1.0-material.y)*material.x*.72;
    c=mix(c,wall(sampleP),clearLens);
    float luminance=dot(c,vec3(.2126,.7152,.0722));
    c=mix(vec3(luminance),c,1.08);
    vec3 tint=mix(vec3(.94,.97,1.0),vec3(.065,.095,.15),darkMode);
    c=mix(c,tint,mix(.14,.30,darkMode));
    float light=dot(n,normalize(vec2(-.56,-.83)));
    float spec=max(light,0.0);
    float rim=exp(-abs(d+0.65)/.85);
    float inner=exp(-pow((d+3.2)/2.0,2.0));
    // 方向性高光和相对的暗边；不使用整圈发光白线或彩色马赛克。
    c+=material.z*(rim*(.15+.64*pow(spec,1.8))+inner*.12*spec);
    c-=material.z*.12*inner*max(-light,0.0);
    color=vec4(mix(base,clamp(c,0.0,1.0),mask),1.0);
})GLSL";
    blur_program=make_program(gaussian);glass_program=make_program(frag);
    if(!blur_program||!glass_program)return false;
    glGenVertexArrays(1,&glass_vao);glGenFramebuffers(1,&blur_fbo);glGenTextures(2,blur_tex);
    glGenTextures(1,&wallpaper);glBindTexture(GL_TEXTURE_2D,wallpaper);
    unsigned char px[]={16,32,54,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,px);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);load_wallpaper(wallpaper);return true;
}

static bool refresh_blur(){
    if(cached_w==logical_w&&cached_h==logical_h&&cached_blur==blur&&cached_ready==image_ready)return true;
    // 低分辨率只用于背景模糊，最终窗口、壁纸和文字仍使用高 DPI。
    const float down=blur<.18f?1.f:blur<.4f?2.f:3.5f;
    int w=std::max(1,int(std::ceil(logical_w/down))),h=std::max(1,int(std::ceil(logical_h/down)));
    glBindFramebuffer(GL_FRAMEBUFFER,blur_fbo);
    if(w!=blur_w||h!=blur_h){
        for(GLuint t:blur_tex){
            glBindTexture(GL_TEXTURE_2D,t);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        }
        blur_w=w;blur_h=h;
    }
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,blur_tex[0],0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){glBindFramebuffer(GL_FRAMEBUFFER,0);return false;}
    glViewport(0,0,w,h);glUseProgram(blur_program);glBindVertexArray(glass_vao);
    auto loc=[](const char* n){return glGetUniformLocation(blur_program,n);};
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,wallpaper);
    glUniform1i(loc("source"),0);glUniform1i(loc("mode"),0);
    glUniform2f(loc("screen"),logical_w,logical_h);glUniform2f(loc("imageSize"),image_w,image_h);
    float coverScale=std::max(logical_w/image_w,logical_h/image_h);
    glUniform1f(loc("sourceLod"),std::max(0.f,std::log2(down/std::max(.0001f,coverScale))));
    glUniform1f(loc("ready"),image_ready?1:0);
    glDrawArrays(GL_TRIANGLES,0,3);
    // 标准高斯方差可相加，重复水平和垂直 pass 得到连续宽核。
    float sigma=blur*23.f;
    float kernelSigma=1.65f*down;
    int passes=std::clamp(int(std::ceil((sigma*sigma)/(kernelSigma*kernelSigma))),1,16);
    float step=std::min(1.f,sigma/(kernelSigma*std::sqrt(float(passes))));
    glUniform1i(loc("mode"),1);
    for(int i=0;i<passes;i++){
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,blur_tex[1],0);
        glBindTexture(GL_TEXTURE_2D,blur_tex[0]);glUniform2f(loc("axis"),step/w,0);glDrawArrays(GL_TRIANGLES,0,3);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,blur_tex[0],0);
        glBindTexture(GL_TEXTURE_2D,blur_tex[1]);glUniform2f(loc("axis"),0,step/h);glDrawArrays(GL_TRIANGLES,0,3);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    cached_w=logical_w;cached_h=logical_h;cached_blur=blur;cached_ready=image_ready;
    return true;
}
static void draw_glass(ImVec2 pos,ImVec2 size,float time){
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0);
    bool ok=refresh_blur();
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,pixel_w,pixel_h);
    glUseProgram(glass_program);glBindVertexArray(glass_vao);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,wallpaper);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,blur_tex[0]);
    auto loc=[](const char* n){return glGetUniformLocation(glass_program,n);};
    glUniform1i(loc("wallpaper"),0);glUniform1i(loc("gaussian"),1);
    glUniform2f(loc("screen"),logical_w,logical_h);glUniform2f(loc("imageSize"),image_w,image_h);
    glUniform4f(loc("panel"),pos.x,pos.y,size.x,size.y);
    glUniform4f(loc("material"),refraction,ok?blur:0.f,highlight,0);
    glUniform2f(loc("velocity"),motion.x,motion.y);glUniform1f(loc("ready"),image_ready?1:0);glUniform1f(loc("darkMode"),dark_glass?1:0);
    glDrawArrays(GL_TRIANGLES,0,3);glActiveTexture(GL_TEXTURE0);glBindVertexArray(0);glUseProgram(0);
}
static bool mac_switch(const char* label,bool* value,float& anim){
    ImGui::PushID(label);
    const float avail=ImGui::GetContentRegionAvail().x;
    ImVec2 p=ImGui::GetCursorScreenPos();
    bool hit=ImGui::InvisibleButton("switch",ImVec2(avail,30));
    if(hit)*value=!*value;
    anim+=((*value?1.f:0.f)-anim)*(1.f-std::exp(-ImGui::GetIO().DeltaTime*18.f));
    ImDrawList* dl=ImGui::GetWindowDrawList();
    dl->AddText(ImVec2(p.x,p.y+6),ImGui::GetColorU32(ImGuiCol_Text),label);
    ImVec2 a(p.x+avail-43,p.y+4),b(a.x+43,a.y+23);
    ImU32 off=dark_glass?IM_COL32(255,255,255,50):IM_COL32(0,0,0,45);
    dl->AddRectFilled(a,b,off,12);
    if(anim>0.01f)dl->AddRectFilled(a,b,IM_COL32(55,150,255,int(anim*255)),12);
    dl->AddCircleFilled(ImVec2(a.x+11+anim*21,a.y+11.5f),9,IM_COL32(255,255,255,255),32);
    ImGui::PopID();return hit;
}

static void frame() {
    sync_canvas();
    ImGuiIO& io=ImGui::GetIO();
    double now=emscripten_get_now();
    io.DeltaTime=last_frame>0?std::clamp(float((now-last_frame)/1000.0),0.001f,0.1f):1.0f/60.0f;
    last_frame=now;
    ImGui_ImplOpenGL3_NewFrame(); ImGui::NewFrame();
    const ImVec2 screen=io.DisplaySize;
    float width=std::max(1.f,std::min(390.f,screen.x*0.82f));
    float full=std::max(1.f,std::min(320.f,screen.y-16.f));
    float target=minimized?46.f:full;
    if(panel_height<=0)panel_height=target;
    panel_height+=(target-panel_height)*(1.f-std::exp(-io.DeltaTime*16.f));
    float height=std::min(panel_height,std::max(1.f,screen.y-8.f));
    if(panel_pos.x<0)panel_pos=ImVec2((screen.x-width)*.5f,(screen.y-height)*.5f);
    ImVec2 old=panel_pos;
    ImVec2 mouse=io.MousePos;
    if(!closed && ImGui::IsMouseClicked(0) && mouse.x>=panel_pos.x+82 && mouse.x<=panel_pos.x+width && mouse.y>=panel_pos.y && mouse.y<=panel_pos.y+46){
        dragging=true;drag_offset=ImVec2(mouse.x-panel_pos.x,mouse.y-panel_pos.y);
    }
    if(!ImGui::IsMouseDown(0))dragging=false;
    if(dragging)panel_pos=ImVec2(mouse.x-drag_offset.x,mouse.y-drag_offset.y);
    panel_pos.x=std::clamp(panel_pos.x,0.f,std::max(0.f,screen.x-width));
    panel_pos.y=std::clamp(panel_pos.y,0.f,std::max(0.f,screen.y-height));
    float a=1.f-std::exp(-io.DeltaTime*12.f);
    motion.x+=(std::clamp((panel_pos.x-old.x)/io.DeltaTime,-600.f,600.f)-motion.x)*a;
    motion.y+=(std::clamp((panel_pos.y-old.y)/io.DeltaTime,-600.f,600.f)-motion.y)*a;
    ImGuiStyle& st=ImGui::GetStyle();
    st.Colors[ImGuiCol_Text]=dark_glass?ImVec4(.98f,.99f,1,1):ImVec4(.08f,.12f,.19f,1);
    st.Colors[ImGuiCol_FrameBg]=dark_glass?ImVec4(1,1,1,.14f):ImVec4(0,0,0,.10f);
    st.Colors[ImGuiCol_FrameBgHovered]=dark_glass?ImVec4(1,1,1,.22f):ImVec4(0,0,0,.17f);
    st.Colors[ImGuiCol_FrameBgActive]=st.Colors[ImGuiCol_FrameBgHovered];
    const ImVec2 drawn_pos=panel_pos;
    if(!closed) {
        ImGui::SetNextWindowPos(panel_pos,ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(width,height),ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(13,8));
        ImGui::Begin(title,nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar);
        ImDrawList* dl=ImGui::GetWindowDrawList();
        const ImU32 dots[]={IM_COL32(255,95,87,255),IM_COL32(255,189,46,255),IM_COL32(39,201,63,255)};
        for(int i=0;i<3;i++){
            ImGui::PushID(i);
            ImGui::SetCursorScreenPos(ImVec2(panel_pos.x+10+i*21,panel_pos.y+11));
            bool clicked=ImGui::InvisibleButton("traffic",ImVec2(20,24));
            ImVec2 center(panel_pos.x+20+i*21,panel_pos.y+23);
            dl->AddCircleFilled(center,6.3f,dots[i],24);
            if(clicked){if(i==0)closed=true;else if(i==1)minimized=!minimized;else{minimized=false;panel_pos=ImVec2((screen.x-width)*.5f,(screen.y-full)*.5f);}}
            ImGui::PopID();
        }
        const char* name="Rain · Glass v0.6";
        ImVec2 ts=ImGui::CalcTextSize(name);
        dl->AddText(ImVec2(panel_pos.x+std::max(82.f,(width-ts.x)*.5f),panel_pos.y+15),ImGui::GetColorU32(ImGuiCol_Text),name);
        dl->AddLine(ImVec2(panel_pos.x+12,panel_pos.y+44),ImVec2(panel_pos.x+width-12,panel_pos.y+44),dark_glass?IM_COL32(255,255,255,35):IM_COL32(0,0,0,30));
        if(height>90 && !minimized){
            ImGui::SetCursorScreenPos(ImVec2(panel_pos.x+13,panel_pos.y+54));
            ImGui::TextUnformatted("外观设置");
            ImGui::Spacing();
            mac_switch("深色材质",&dark_glass,toggle_anim);
            ImGui::Spacing();
            const char* labels[]={"背景模糊","折射强度","边缘高光"};
            float* values[]={&blur,&refraction,&highlight};
            for(int i=0;i<3;i++){
                ImGui::PushID(i+10);
                ImGui::TextUnformatted(labels[i]);
                ImGui::SetNextItemWidth(-1);
                ImGui::SliderFloat("##value",values[i],0,1,"%.2f");
                ImGui::PopID();
            }
            ImGui::Spacing();
            ImGui::TextDisabled("WebGL 2 · %.0f FPS",io.Framerate);
            if(!image_ready)ImGui::TextUnformatted("壁纸正在加载");
        }
        ImGui::End();ImGui::PopStyleVar();
    } else {
        ImGui::SetNextWindowPos(ImVec2(screen.x*.5f,screen.y-45),ImGuiCond_Always,ImVec2(.5f,1));
        ImGui::SetNextWindowBgAlpha(.75f);
        ImGui::Begin("###restore",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove);
        if(ImGui::Button("恢复窗口")){closed=false;minimized=false;}
        ImGui::End();
    }
    ImGui::Render();
    draw_glass(drawn_pos,closed?ImVec2(0,0):ImVec2(width,height),float(now/1000.0));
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
    ImGui::StyleColorsDark();
    ImGuiStyle& style=ImGui::GetStyle();
    style.FramePadding=ImVec2(7,5);
    style.FrameRounding=10; style.GrabRounding=10; style.WindowRounding=24; style.WindowBorderSize=0; style.GrabMinSize=16;
    style.Colors[ImGuiCol_SliderGrab]=ImVec4(.90f,.95f,1,1);
    style.Colors[ImGuiCol_SliderGrabActive]=ImVec4(.45f,.72f,1,1);
    style.ItemSpacing=ImVec2(7,5);
    style.TouchExtraPadding=ImVec2(2,2);
    style.WindowMinSize=ImVec2(1,1);
    if(!ImGui_ImplOpenGL3_Init("#version 300 es")) return 3;
    if(!init_glass()) return 4;
    install_input();
    emscripten_set_main_loop(frame,0,true);
    return 0;
}
