#pragma once
// Rain macOS Settings. Platform independent; all widgets are authored with Dear ImGui.
#include "imgui.h"
#include "motion.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace rain::mac {
inline ImVec2 pt(float x,float y){return ImVec2(x,y);}
inline float approach(float a,float b,float dt,float speed=18.f){return a+(b-a)*(1.f-std::exp(-dt*speed));}
inline ImU32 color(int r,int g,int b,int a=255){return IM_COL32(r,g,b,a);}
inline ImU32 mix(ImU32 a,ImU32 b,float t){
    ImVec4 x=ImGui::ColorConvertU32ToFloat4(a),y=ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(x.x+(y.x-x.x)*t,x.y+(y.y-x.y)*t,x.z+(y.z-x.z)*t,x.w+(y.w-x.w)*t));
}
inline ImU32 alpha(ImU32 c,float a){ImVec4 v=ImGui::ColorConvertU32ToFloat4(c);v.w*=a;return ImGui::ColorConvertFloat4ToU32(v);}
inline float tw(const char* s,float size){return ImGui::GetFont()->CalcTextSizeA(size,100000.f,0,s).x;}
inline void text(ImDrawList* d,float x,float y,const char* s,ImU32 c,float size=12.f){
    d->AddText(ImGui::GetFont(),size,pt(x,y),c,s);
}
inline void centered(ImDrawList* d,float x,float y,float w,const char* s,ImU32 c,float size=13.f){
    text(d,x+(w-tw(s,size))*.5f,y,s,c,size);
}
inline bool hit(const char* id,float x,float y,float w,float h){
    ImGui::SetCursorScreenPos(pt(x,y));return ImGui::InvisibleButton(id,pt(std::max(1.f,w),std::max(1.f,h)));
}
struct State {
    int detail=0, page=4, appearance=0, accent=0, sizeChoice=1;
    bool systemDark=false, zoom=false, minimized=false;
    float shade=0, selectY=-1, fade=1;
    bool changedPage=false;
    bool quitConfirm=false,quitRequested=false;
    char search[96]={}; float searchX=0,searchY=0,searchW=0,searchH=0;
    bool wifi=true, bluetooth=true, notify=true, preview=true, focus=false, sound=true, startup=false;
    bool updates=true, handoff=true, tint=true, transparency=true, night=false, autoBrightness=true;
    bool location=false, analytics=false, microphone=false;
    float brightness=.72f, volume=.54f, alert=.35f;
    motion::Tween switches[18],presses[18],switchHover[18],navHover[8],navOpacity[8],navOffset[8],accentHover[6],themeMotion,accentMotion[6];
    motion::Tween selectionMotion,accountMotion,accountHover,aboutHover,emptyMotion,quitHover;
    float rowY[8]={}; bool rowSeen[8]={};
    float accentWeights[6]={1,0,0,0,0,0};
    float wheelGoal=0,wheelIdle=10,scrollbarAlpha=0,overscroll=0;
    bool wheelActive=false, scrollbarDragging=false;
    float fadeElapsed=1.f;
    float sideScroll=0, bodyScroll=0, bodyMax=0;
    bool touchArmed=false, touchDragging=false;
    float touchOrigin=0, touchLast=0, touchVelocity=0;
    bool isDark() const{return appearance==1||(appearance==2&&systemDark);}
};
struct Palette {
    ImU32 text,muted,line,card,content,sidebar,hover,track,blue;
};
inline Palette palette(const State& s){
    float t=s.shade;
    const ImU32 accents[]={color(69,129,198),color(145,101,189),color(214,92,83),color(218,145,69),color(75,166,111),color(112,119,130)};
    ImVec4 accent(0,0,0,0);float sum=0;
    for(int i=0;i<6;i++){float a=std::max(0.f,s.accentWeights[i]);ImVec4 c=ImGui::ColorConvertU32ToFloat4(accents[i]);accent.x+=c.x*a;accent.y+=c.y*a;accent.z+=c.z*a;sum+=a;}
    if(sum>.001f){accent.x/=sum;accent.y/=sum;accent.z/=sum;}accent.w=1;
    return {mix(color(37,37,40),color(235,235,238),t),mix(color(127,127,132),color(163,163,169),t),
        mix(color(0,0,0,16),color(255,255,255,22),t),mix(color(234,235,237,244),color(63,64,67,247),t),
        mix(color(249,249,250,s.transparency?235:255),color(44,45,48,s.transparency?239:255),t),mix(color(240,241,244,s.transparency?(s.tint?191:227):255),color(48,49,53,s.transparency?(s.tint?188:226):255),t),
        mix(color(0,0,0,9),color(255,255,255,16),t),mix(color(120,120,128,52),color(120,120,128,100),t),ImGui::ColorConvertFloat4ToU32(accent)};
}
inline constexpr const char* names[]={"无线局域网","蓝牙","通知","声音","通用","外观","显示器","隐私与安全性"};
inline constexpr const char* descriptions[]={"管理无线网络连接","管理附近设备","选择通知显示方式","调整系统声音","管理系统通用选项","自定义系统的外观与颜色","调整亮度与显示效果","管理隐私和安全权限"};
// Host supplies the same RGBA atlas on WebGL and Android.
inline ImTextureID settingsIcons=0,avatarTexture=0;
inline float avatarAspect=1.f;
inline void setAvatarTexture(ImTextureID tex,float aspect){avatarTexture=tex;avatarAspect=std::max(.1f,aspect);}
inline bool matches(const State& s,int i){
    if(!s.search[0])return true;
    if(std::strstr(names[i],s.search)||std::strstr(descriptions[i],s.search))return true;
    const char* en[]={"wifi wi-fi wireless","bluetooth","notification","sound audio","general","appearance theme glass","display brightness","privacy security"};
    char q[96]={};for(int j=0;s.search[j]&&j<95;++j){char c=s.search[j];q[j]=c>='A'&&c<='Z'?c+32:c;}return std::strstr(en[i],q)!=nullptr;
}
inline void setIconAtlas(ImTextureID texture){settingsIcons=texture;}
inline void icon(ImDrawList* d,int k,float x,float y,float s,float opacity=1.f){
    if(!settingsIcons||k<0||k>=8)return;
    constexpr float cell=96.f,width=768.f;
    d->AddImage(settingsIcons,pt(x,y),pt(x+s,y+s),
        pt((k*cell+.5f)/width,.5f/cell),
        pt(((k+1)*cell-.5f)/width,1.f-.5f/cell),IM_COL32(255,255,255,int(255*motion::unit(opacity))));
}
inline void resetContent(State& s){s.quitConfirm=false;s.fade=0;s.fadeElapsed=0;s.bodyScroll=0;s.touchArmed=false;s.touchDragging=false;s.touchVelocity=0;s.wheelActive=false;s.overscroll=0;s.changedPage=true;}
inline void choosePage(State& s,int i){if(s.page!=i||s.detail){s.page=i;s.detail=0;resetContent(s);}}
inline void openDetail(State& s,int detail){s.detail=detail;resetContent(s);}
inline const char* pageTitle(const State& s){return s.detail==1?"账户信息":s.detail==2?"关于本机":names[s.page];}
inline void chevron(ImDrawList* d,float x,float y,ImU32 c,bool back=false){
    float sign=back?-1.f:1.f;d->AddLine(pt(x-2*sign,y-4),pt(x+2*sign,y),c,1.3f);d->AddLine(pt(x+2*sign,y),pt(x-2*sign,y+4),c,1.3f);
}
inline void finishChild(float x,float y,float extent,float& scroll){
    ImGui::SetCursorScreenPos(pt(x+1,y+extent));ImGui::Dummy(pt(1,1));
    ImGuiIO& io=ImGui::GetIO();
    // Touch scrolling in the empty areas; active sliders/switches retain ownership.
    if(ImGui::IsWindowHovered()&&io.MouseDown[0]&&!ImGui::IsAnyItemActive()&&ImGui::IsMouseDragging(0,5))
        ImGui::SetScrollY(ImGui::GetScrollY()-io.MouseDelta.y);
    scroll=ImGui::GetScrollY();
    ImGui::EndChild();
}
// The original eight pages only. Visual grouping is not a new settings feature.
inline void sidebar(State& s,const Palette& p,float x,float y,float w,float h){
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##mac-sidebar",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar);
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float ox=o.x+5,oy=o.y,ww=w-10;
    s.searchX=ox;s.searchY=oy+2;s.searchW=ww;s.searchH=25;
    // Browser uses a real positioned input for IME, paste, and selection.
    // The field background, glyph, and unfocused text remain native ImGui.
    d->AddRectFilled(pt(ox,oy+2),pt(ox+ww,oy+27),p.track,6);
    d->PushClipRect(pt(ox+19,oy+2),pt(ox+ww-3,oy+27),true);
    text(d,ox+20,oy+8,s.search[0]?s.search:"搜索",s.search[0]?p.text:p.muted,11);d->PopClipRect();
    d->AddCircle(pt(ox+8,oy+13),3.5f,p.muted,16,1.15f);d->AddLine(pt(ox+10.5f,oy+15.5f),pt(ox+14,oy+19),p.muted,1.15f);
#ifdef RAIN_NATIVE
    // ELF 没有 Activity 输入法；使用 ImGui 内置触屏键盘。
    if(hit("##native-search-field",ox,oy+2,ww,25))ImGui::OpenPopup("##native-search");
    ImGui::SetNextWindowSize(pt(std::min(300.f,ImGui::GetIO().DisplaySize.x-20.f),0),ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,pt(9,9));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,9.f);
    if(ImGui::BeginPopup("##native-search")){
        ImGui::TextUnformatted(s.search[0]?s.search:"搜索");
        if(ImGui::Button("清除")){s.search[0]=0;s.selectY=-1;}ImGui::SameLine();
        if(ImGui::Button("完成"))ImGui::CloseCurrentPopup();
        const char* rows[]={"QWERTYUIOP","ASDFGHJKL","ZXCVBNM"};
        float keyW=std::max(14.f,(ImGui::GetContentRegionAvail().x-27.f)/10.f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,pt(3,4));
        for(auto row:rows)for(int j=0;row[j];j++){
            if(j)ImGui::SameLine();char key[]={row[j],0};
            if(ImGui::Button(key,pt(keyW,24))){size_t n=std::strlen(s.search);if(n+1<sizeof(s.search)){s.search[n]=row[j]-'A'+'a';s.search[n+1]=0;}s.selectY=-1;}
        }
        if(ImGui::Button("Backspace")){size_t n=std::strlen(s.search);if(n){do{--n;}while(n&&(static_cast<unsigned char>(s.search[n])&0xc0)==0x80);s.search[n]=0;}s.selectY=-1;}
        ImGui::PopStyleVar();ImGui::Separator();
        float bw=(ImGui::GetContentRegionAvail().x-5.f)*.5f;
        for(int j=0;j<8;j++){if(j%2)ImGui::SameLine();if(ImGui::Button(names[j],pt(bw,26))){std::snprintf(s.search,sizeof(s.search),"%s",names[j]);s.selectY=-1;ImGui::CloseCurrentPopup();}}
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
#endif
    float dt=ImGui::GetIO().DeltaTime;
    float accountFade=s.accountMotion.step(s.search[0]?0.f:1.f,dt,.20f);
    float first=oy+35;
    if(accountFade>.005f){
        bool active=!s.search[0]&&accountFade>.9f;
        bool click=active&&hit("##account",ox,first-2,ww,36);if(click)openDetail(s,1);
        float hover=s.accountHover.step(active&&(ImGui::IsItemHovered()||s.detail==1)?1.f:0.f,dt,.16f);
        d->AddRectFilled(pt(ox,first-2),pt(ox+ww,first+34),alpha(p.hover,hover*accountFade),5);
        float avatar=28.f,cy=first+avatar*.5f+1,cx=ox+avatar*.5f+2;
        if(avatarTexture){
            float u=std::min(1.f,1.f/avatarAspect)*.5f,v=std::min(1.f,avatarAspect)*.5f;
            d->AddImageRounded(avatarTexture,pt(cx-avatar*.5f,cy-avatar*.5f),pt(cx+avatar*.5f,cy+avatar*.5f),pt(.5f-u,.5f-v),pt(.5f+u,.5f+v),IM_COL32(255,255,255,int(255*accountFade)),avatar*.5f);
        }else d->AddCircleFilled(pt(cx,cy),avatar*.5f,alpha(color(104,141,186),accountFade));
        text(d,ox+avatar+7,first+1,"Rain",alpha(p.text,accountFade),12);text(d,ox+avatar+7,first+16,"本地账户",alpha(p.muted,accountFade),10);
        chevron(d,ox+ww-5,first+15,alpha(p.muted,accountFade));
        first+=(avatar+10)*accountFade;
    }
    float step=28;const int order[]={0,1,4,5,6,2,3,7};
    bool visible[8]={};float off=0,opacity[8]={},positions[8]={};
    for(int j=0;j<8;j++){
        int i=order[j];visible[i]=matches(s,i);
        opacity[i]=s.navOpacity[i].step(visible[i]?1.f:0.f,dt,.20f);
        if(j==2||j==5)off+=5*accountFade;
        positions[i]=s.navOffset[i].step(off,dt,.22f);
        off+=step*opacity[i];
    }
    if(!s.detail&&visible[s.page]){
        float target=positions[s.page];
        if(s.selectY<0)s.selectY=target;
        s.selectY=motion::lerp(s.selectY,target,std::min(1.f,dt*10.f));
        d->AddRectFilled(pt(ox,first+s.selectY),pt(ox+ww,first+s.selectY+step-2),alpha(mix(color(82,119,167,48),color(138,157,185,73),s.shade),opacity[s.page]),5);
    }
    for(int j=0;j<8;j++){
        int i=order[j];float f=opacity[i];if(f<.005f)continue;
        float yy=first+positions[i];ImGui::PushID(i);
        bool active=visible[i]&&f>.85f;
        if(active&&hit("##nav",ox,yy,ww,step-2))choosePage(s,i);
        float hover=s.navHover[i].step(active&&ImGui::IsItemHovered()&&(s.page!=i||s.detail)?1.f:0.f,dt,.16f);
        d->AddRectFilled(pt(ox,yy),pt(ox+ww,yy+step-2),alpha(p.hover,hover*f),6);
        icon(d,i,ox+3,yy+(step-2-22)*.5f,22,f);
        d->PushClipRect(pt(ox+28,yy),pt(ox+ww-1,yy+step-2),true);
        text(d,ox+28,yy+(step-2-12)*.5f,names[i],alpha(p.text,f),w<150?11.f:12.f);
        d->PopClipRect();ImGui::PopID();
    }
    bool any=false;for(bool v:visible)any|=v;
    float empty=s.emptyMotion.step(any?0.f:1.f,dt,.20f);
    if(empty>.005f)text(d,ox+3,first+6,"无搜索结果",alpha(p.muted,empty),11);
    finishChild(o.x,o.y,first-oy+off+8,s.sideScroll);
}
inline void card(ImDrawList* d,const Palette& p,float x,float y,float w,float h){
    d->AddRectFilled(pt(x,y),pt(x+w,y+h),p.card,7);
}
inline void divider(ImDrawList* d,const Palette& p,float x,float y,float w){d->AddLine(pt(x+9,y+.5f),pt(x+w-9,y+.5f),p.line,.65f);}
inline void label(ImDrawList* d,const Palette& p,float x,float y,const char* s){text(d,x+9,y+10,s,p.text,12);}
inline void toggle(State& s,const Palette& p,ImDrawList* d,int id,const char* title,bool& value,float x,float y,float w,bool enabled=true){
    text(d,x+9,y+10,title,enabled?p.text:alpha(p.text,.40f),12);float sx=x+w-35,sy=y+10;
    ImGui::PushID(id);
    if(enabled&&hit("##switch",sx-5,y+1,35,30))value=!value;
    float dt=ImGui::GetIO().DeltaTime;
    bool held=enabled&&ImGui::IsItemActive();
    bool over=enabled&&ImGui::IsItemHovered();
    float a=s.switches[id].step(value?1.f:0.f,dt,.32f,true);
    float press=s.presses[id].step(held?1.f:0.f,dt,.18f);
    float hover=s.switchHover[id].step(over?1.f:0.f,dt,.16f);
    float rail=motion::unit(a);
    d->AddRectFilled(pt(x+2,y+2),pt(x+w-2,y+32),alpha(p.hover,.5f*hover),5);
    d->AddRectFilled(pt(sx,sy),pt(sx+26,sy+14),alpha(mix(p.track,p.blue,rail),enabled?1.f:.40f),7);
    d->AddRect(pt(sx+.5f,sy+.5f),pt(sx+25.5f,sy+13.5f),color(0,0,0,18),7,0,.5f);
    float cx=std::clamp(sx+7+12*a,sx+6.f,sx+20.f),rx=5.8f+1.6f*press,ry=5.8f-.45f*press;
    d->AddEllipseFilled(pt(cx,sy+7.6f),pt(rx+.1f,ry+.1f),color(0,0,0,35),0,24);
    d->AddEllipseFilled(pt(cx,sy+7),pt(rx,ry),color(255,255,255,enabled?255:130),0,24);
    ImGui::PopID();
}
inline void info(ImDrawList* d,const Palette& p,float x,float y,float w,const char* left,const char* right){
    label(d,p,x,y,left);float avail=std::max(12.f,w-18-tw(left,12)-8);float size=std::min(12.f,12.f*avail/std::max(1.f,tw(right,12)));size=std::max(9.5f,size);
    d->PushClipRect(pt(x+9+tw(left,12)+5,y),pt(x+w-9,y+34),true);text(d,x+w-9-tw(right,size),y+10,right,p.muted,size);d->PopClipRect();
}
inline void slider(const Palette& p,ImDrawList* d,const char* title,float& value,float x,float y,float w){
    text(d,x+11,y+10,title,p.text,13);
    char buf[16];std::snprintf(buf,sizeof(buf),"%d%%",int(value*100+.5f));text(d,x+w-11-tw(buf,11),y+11,buf,p.muted,11);
    float a=x+15,b=x+w-15,yy=y+43;
    ImGui::PushID(title);hit("##slider",a,y+27,b-a,28);
    if(ImGui::IsItemActive())value=std::clamp((ImGui::GetIO().MousePos.x-a)/(b-a),0.f,1.f);
    d->AddRectFilled(pt(a,yy-2),pt(b,yy+2),p.track,2);
    d->AddRectFilled(pt(a,yy-2),pt(a+(b-a)*value,yy+2),p.blue,2);
    d->AddCircleFilled(pt(a+(b-a)*value,yy+1),8,color(0,0,0,22),24);
    d->AddCircleFilled(pt(a+(b-a)*value,yy),7.5f,color(255,255,255),24);
    ImGui::PopID();
}
inline void miniature(ImDrawList* d,float x,float y,float w,float h,int mode){
    d->AddRectFilled(pt(x,y),pt(x+w,y+h),color(51,107,194),6);
    d->AddRectFilled(pt(x+w*.52f,y),pt(x+w,y+h),color(39,49,108),6,ImDrawFlags_RoundCornersRight);
    d->AddTriangleFilled(pt(x,y+h*.60f),pt(x+w*.68f,y+h*.12f),pt(x+w,y+h*.70f),color(107,167,230));
    for(int j=0;j<(mode==2?2:1);j++){
        bool dark=mode==1||(mode==2&&j==1);float xx=x+w*.10f+j*w*.34f,yy=y+h*.14f+j*h*.15f,ww=w*(mode==2?.48f:.74f),hh=h*.62f;
        d->AddRectFilled(pt(xx+1,yy+2),pt(xx+ww+1,yy+hh+2),color(0,0,0,48),4);
        d->AddRectFilled(pt(xx,yy),pt(xx+ww,yy+hh),dark?color(38,39,46):color(253,253,254),4);
        d->AddRectFilled(pt(xx,yy),pt(xx+ww*.29f,yy+hh),dark?color(65,66,77):color(224,230,238),4,ImDrawFlags_RoundCornersLeft);
        for(int k=0;k<3;k++)d->AddCircleFilled(pt(xx+3+k*3,yy+4),1.1f,k==0?color(255,95,87):k==1?color(255,189,46):color(39,201,63));
        d->AddRectFilled(pt(xx+ww*.39f,yy+hh*.28f),pt(xx+ww*.84f,yy+hh*.39f),color(52,144,248),1);
        d->AddRectFilled(pt(xx+ww*.39f,yy+hh*.55f),pt(xx+ww*.75f,yy+hh*.62f),dark?color(125,129,142):color(188,193,202),1);
    }
    d->AddRectFilled(pt(x+w*.27f,y+h*.77f),pt(x+w*.73f,y+h*.94f),mode==1?color(35,36,43):color(245,246,250),4);
    for(int k=0;k<3;k++)d->AddCircleFilled(pt(x+w*(.38f+.12f*k),y+h*.855f),h*.047f,k==0?color(255,89,83):k==1?color(255,194,50):color(70,184,99));
}
inline void appearanceTiles(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    const char* titles[]={"自动","浅色","深色"};const int modes[]={2,0,1};
    bool wide=w>=345;float gap=8,cell=wide?72.f:std::min(76.f,(w-22-2*gap)/3.f);
    float start=wide?x+w-12-(cell*3+gap*2):x+(w-(cell*3+gap*2))*.5f;
    float yy=y+(wide?12:35);
    text(d,x+12,y+13,"外观",p.text,13);
    for(int i=0;i<3;i++){float xx=start+i*(cell+gap);ImGui::PushID(i);
        if(hit("##appearance",xx,yy,cell,65))s.appearance=modes[i];
        miniature(d,xx,yy,cell,46,modes[i]);
        if(s.appearance==modes[i])d->AddRect(pt(xx-1.5f,yy-1.5f),pt(xx+cell+1.5f,yy+47.5f),p.blue,7,0,2);
        centered(d,xx,yy+51,cell,titles[i],s.appearance==modes[i]?p.text:p.muted,11);
        ImGui::PopID();
    }
}
inline void accents(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    const ImU32 colors[]={color(0,122,255),color(153,89,220),color(255,59,48),color(255,149,0),color(52,199,89),color(100,110,120)};
    bool wide=w>=310;float step=std::min(28.f,(w-22)/6.f);
    float start=wide?x+w-11-step*6:x+(w-step*6)*.5f;
    text(d,x+12,y+13,"强调色",p.text,13);
    for(int i=0;i<6;i++){float cx=start+(i+.5f)*step,cy=y+(wide?21:40);ImGui::PushID(i);
        if(hit("##accent",cx-step*.5f,cy-13,step,26))s.accent=i;
        float hover=s.accentHover[i].step(ImGui::IsItemHovered()?1.f:0.f,ImGui::GetIO().DeltaTime,.16f);
        float weight=s.accentWeights[i];if(weight>.01f)d->AddCircle(pt(cx,cy),10.5f,alpha(p.blue,weight),32,1.8f);
        d->AddCircleFilled(pt(cx,cy),7.8f+hover*.8f,colors[i],28);
        d->AddCircle(pt(cx,cy),7.8f+hover*.8f,color(0,0,0,15),28,.5f);
        ImGui::PopID();
    }
}
inline void content(State& s,const Palette& p,float x,float y,float w,float h){
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,7.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding,5.f);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg,0);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab,alpha(p.muted,.32f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered,alpha(p.muted,.50f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive,alpha(p.muted,.65f));
    if(s.changedPage){ImGui::SetNextWindowScroll(pt(0,0));s.changedPage=false;}
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##mac-content",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoScrollbar);
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float dt=ImGui::GetIO().DeltaTime;s.fadeElapsed=std::min(.22f,s.fadeElapsed+dt);s.fade=motion::out(s.fadeElapsed/.22f);
    int firstVertex=d->VtxBuffer.Size;
    float pad=w>=400?24.f:12.f;
    float ww=std::max(1.f,std::min(520.f,w-2*pad-8.f));
    float xx=o.x+(w-8.f-ww)*.5f+(1-s.fade)*12;
    // Keep short pages visually centered in large windows without adding fake settings.
    float topGap=(s.page==4&&!s.detail)?3.f:std::clamp((h-300.f)*.12f,3.f,42.f);
    float yy=o.y+topGap+s.overscroll;
    ImGui::PushID(s.page);
    if(s.detail){
        float boxH=88;
        card(d,p,xx,yy,ww,boxH);
        if(s.detail==1&&avatarTexture){
            float u=std::min(1.f,1.f/avatarAspect)*.5f,v=std::min(1.f,avatarAspect)*.5f;
            d->AddImageRounded(avatarTexture,pt(xx+(ww-42)*.5f,yy+8),pt(xx+(ww+42)*.5f,yy+50),pt(.5f-u,.5f-v),pt(.5f+u,.5f+v),IM_COL32_WHITE,21);
        }else icon(d,4,xx+(ww-42)*.5f,yy+8,42);
        centered(d,xx,yy+55,ww,s.detail==1?"Rain":"Rain UI",p.text,15);yy+=boxH+15;
        card(d,p,xx,yy,ww,102);
        if(s.detail==1){info(d,p,xx,yy,ww,"账户名称","Rain");info(d,p,xx,yy+34,ww,"账户类型","本地演示");info(d,p,xx,yy+68,ww,"登录状态","无需登录");}
        else{info(d,p,xx,yy,ww,"本机名称","Rain UI");info(d,p,xx,yy+34,ww,"运行环境","ImGui");info(d,p,xx,yy+68,ww,"版本","1.8.3");}
        divider(d,p,xx,yy+34,ww);divider(d,p,xx,yy+68,ww);yy+=102;
    }else switch(s.page){
    case 0:
        card(d,p,xx,yy,ww,68);toggle(s,p,d,0,"无线局域网",s.wifi,xx,yy,ww);divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"连接状态",s.wifi?"已开启":"已关闭");yy+=80;
        text(d,xx+2,yy,"网络",p.muted,12);yy+=18;
        card(d,p,xx,yy,ww,68);info(d,p,xx,yy,ww,"网络名称",s.wifi?"Rain Wi-Fi":"未连接");divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"连接方式","模拟数据");yy+=68;break;
    case 1:
        card(d,p,xx,yy,ww,68);toggle(s,p,d,1,"蓝牙",s.bluetooth,xx,yy,ww);divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"状态",s.bluetooth?"已开启":"已关闭");yy+=80;
        text(d,xx+2,yy,"我的设备",p.muted,12);yy+=18;
        card(d,p,xx,yy,ww,68);info(d,p,xx,yy,ww,"Rain Keyboard",s.bluetooth?"已连接":"未连接");divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"Rain Mouse",s.bluetooth?"已连接":"未连接");yy+=68;break;
    case 2:
        card(d,p,xx,yy,ww,102);toggle(s,p,d,2,"允许通知",s.notify,xx,yy,ww);divider(d,p,xx,yy+34,ww);toggle(s,p,d,3,"显示预览",s.preview,xx,yy+34,ww,s.notify);divider(d,p,xx,yy+68,ww);toggle(s,p,d,4,"专注模式",s.focus,xx,yy+68,ww,s.notify);yy+=102;break;
    case 3:
        card(d,p,xx,yy,ww,154);slider(p,d,"输出音量",s.volume,xx,yy,ww);divider(d,p,xx,yy+60,ww);slider(p,d,"提醒音量",s.alert,xx,yy+60,ww);divider(d,p,xx,yy+120,ww);toggle(s,p,d,5,"界面音效",s.sound,xx,yy+120,ww);yy+=154;break;
    case 4:{
        card(d,p,xx,yy,ww,102);if(hit("##about",xx,yy,ww,34))openDetail(s,2);
        float ah=s.aboutHover.step(ImGui::IsItemHovered()?1.f:0.f,dt,.16f);d->AddRectFilled(pt(xx,yy),pt(xx+ww,yy+34),alpha(p.hover,ah),7,ImDrawFlags_RoundCornersTop);
        info(d,p,xx,yy,ww-13,"本机名称","Rain UI");chevron(d,xx+ww-11,yy+17,p.muted);divider(d,p,xx,yy+34,ww);toggle(s,p,d,6,"自动更新",s.updates,xx,yy+34,ww);divider(d,p,xx,yy+68,ww);toggle(s,p,d,7,"接力",s.handoff,xx,yy+68,ww);yy+=116;
        // 退出独立进程，与红色关闭窗口按钮分离。
        card(d,p,xx,yy,ww,s.quitConfirm?76.f:34.f);
        ImU32 danger=mix(color(190,52,51),color(255,113,106),s.shade);
        if(!s.quitConfirm){
            if(hit("##quit-program",xx,yy,ww,34))s.quitConfirm=true;
            float qh=s.quitHover.step(ImGui::IsItemHovered()?1.f:0.f,dt,.16f);
            d->AddRectFilled(pt(xx,yy),pt(xx+ww,yy+34),alpha(danger,.09f*qh),7);
            float cx=xx+17,cy=yy+17;
            d->PathArcTo(pt(cx,cy),5.f,-.8f,3.95f,18);d->PathStroke(danger,0,1.25f);
            d->AddLine(pt(cx,cy-7),pt(cx,cy-1),danger,1.4f);
            text(d,xx+29,yy+10,"结束程序",danger,12);chevron(d,xx+ww-12,yy+17,danger);
            yy+=46;
        }else{
            text(d,xx+9,yy+8,"确认结束程序？",p.text,12);
            float bw=(ww-26)*.5f,bx=xx+9,by=yy+37;
            if(hit("##cancel-quit",bx,by,bw,28))s.quitConfirm=false;
            d->AddRectFilled(pt(bx,by),pt(bx+bw,by+28),p.track,6);
            centered(d,bx,by+7,bw,"取消",p.text,12);
            bx+=bw+8;
            if(hit("##confirm-quit",bx,by,bw,28)){s.quitRequested=true;s.quitConfirm=false;}
            d->AddRectFilled(pt(bx,by),pt(bx+bw,by+28),danger,6);
            centered(d,bx,by+7,bw,"结束程序",color(255,255,255),12);
            yy+=88;
        }
        text(d,xx+3,yy,"滚动测试",p.muted,12);yy+=22;
        for(int i=0;i<60;++i){
            // Read-only test rows, not additional system features.
            if(yy+34>=y && yy<=y+h){
                char labelText[48],value[16];std::snprintf(labelText,sizeof(labelText),"列表项目 %02d",i+1);
                std::snprintf(value,sizeof(value),"%02d / 60",i+1);
                info(d,p,xx,yy,ww,labelText,value);
                if(i<59)divider(d,p,xx,yy+34,ww);
            }
            yy+=34;
        }
        text(d,xx+3,yy+10,"已到列表底部",p.muted,11);yy+=28;break;
    }
    case 5:{
        float ah=ww>=345?83:103;card(d,p,xx,yy,ww,ah);appearanceTiles(s,p,d,xx,yy,ww);yy+=ah+11;
        text(d,xx+10,yy,"主题",p.text,13);yy+=17;
        float ch=ww>=310?42:62;card(d,p,xx,yy,ww,ch);accents(s,p,d,xx,yy,ww);yy+=ch+11;
        text(d,xx+10,yy,"窗口",p.text,13);yy+=17;
        card(d,p,xx,yy,ww,68);toggle(s,p,d,8,"壁纸色调",s.tint,xx,yy,ww);divider(d,p,xx,yy+34,ww);toggle(s,p,d,9,"液态玻璃",s.transparency,xx,yy+34,ww);yy+=68;break;
    }
    case 6:
        card(d,p,xx,yy,ww,128);slider(p,d,"亮度",s.brightness,xx,yy,ww);divider(d,p,xx,yy+60,ww);toggle(s,p,d,10,"自动调节亮度",s.autoBrightness,xx,yy+60,ww);divider(d,p,xx,yy+94,ww);toggle(s,p,d,11,"夜览",s.night,xx,yy+94,ww);yy+=128;break;
    case 7:
        card(d,p,xx,yy,ww,102);toggle(s,p,d,12,"定位服务",s.location,xx,yy,ww);divider(d,p,xx,yy+34,ww);toggle(s,p,d,13,"麦克风",s.microphone,xx,yy+34,ww);divider(d,p,xx,yy+68,ww);toggle(s,p,d,14,"分析与改进",s.analytics,xx,yy+68,ww);yy+=102;break;
    }
    // Additional read-only simulated details, without adding pages or system permissions.
    if(!s.detail&&s.page!=4&&s.page!=5){
        yy+=14;
        const char* group="详细信息";
        if(s.page==0)group="网络详情";else if(s.page==1)group="设备详情";
        else if(s.page==2)group="通知样式";else if(s.page==3)group="输出设备";
        else if(s.page==6)group="显示信息";else if(s.page==7)group="权限详情";
        text(d,xx+3,yy,group,p.muted,12);yy+=19;
        card(d,p,xx,yy,ww,102);
        switch(s.page){
        case 0:info(d,p,xx,yy,ww,"自动加入",s.wifi?"开启":"不可用");info(d,p,xx,yy+34,ww,"配置 IP","自动");info(d,p,xx,yy+68,ww,"安全性","WPA2");break;
        case 1:info(d,p,xx,yy,ww,"设备数量",s.bluetooth?"2":"0");info(d,p,xx,yy+34,ww,"可被发现",s.bluetooth?"开启":"关闭");info(d,p,xx,yy+68,ww,"连接类型","模拟设备");break;
        case 2:info(d,p,xx,yy,ww,"提醒样式",s.notify?"横幅":"关闭");info(d,p,xx,yy+34,ww,"通知预览",s.notify&&s.preview?"显示":"隐藏");info(d,p,xx,yy+68,ww,"通知来源","本地演示");break;
        case 3:info(d,p,xx,yy,ww,"输出","内置扬声器");info(d,p,xx,yy+34,ww,"声道","立体声");info(d,p,xx,yy+68,ww,"输入","默认设备");break;
        case 6:info(d,p,xx,yy,ww,"分辨率","自适应");info(d,p,xx,yy+34,ww,"颜色模式",s.night?"暖色":"标准");info(d,p,xx,yy+68,ww,"显示设备","当前画布");break;
        case 7:info(d,p,xx,yy,ww,"位置权限",s.location?"允许":"拒绝");info(d,p,xx,yy+34,ww,"音频权限",s.microphone?"允许":"拒绝");info(d,p,xx,yy+68,ww,"数据来源","本地演示");break;
        }
        divider(d,p,xx,yy+34,ww);divider(d,p,xx,yy+68,ww);yy+=102;
    }
    ImGui::PopID();
    // Custom ImGui primitives bypass Style.Alpha; fade their actual vertices.
    if(s.fade<.999f){
        for(int i=firstVertex;i<d->VtxBuffer.Size;i++){
            ImU32& c=d->VtxBuffer[i].col;
            c=(c&0x00ffffffu)|(ImU32(float((c>>24)&255u)*s.fade)<<24);
        }
    }
    // Explicit content extent: only visible rows are painted, but all rows scroll.
    ImGui::SetCursorScreenPos(pt(o.x+1,yy-s.overscroll+7));ImGui::Dummy(pt(1,1));
    ImGuiIO& io=ImGui::GetIO();
    const bool touch=io.MouseSource==ImGuiMouseSource_TouchScreen;
    float scroll=ImGui::GetScrollY(),limit=ImGui::GetScrollMaxY();
    bool hovered=ImGui::IsWindowHovered();
    s.wheelIdle+=dt;
    if(hovered&&std::abs(io.MouseWheel)>.001f){
        if(!s.wheelActive)s.wheelGoal=scroll;
        s.wheelGoal=std::clamp(s.wheelGoal-io.MouseWheel*54.f,0.f,limit);
        s.wheelActive=true;s.wheelIdle=0;s.touchVelocity=0;
    }
    if(s.wheelActive&&!io.MouseDown[0]){float next=approach(scroll,s.wheelGoal,dt,11.f);if(std::abs(next-s.wheelGoal)<.5f){next=s.wheelGoal;s.wheelActive=false;}ImGui::SetScrollY(next);}
    if(touch&&ImGui::IsMouseClicked(0)){
        s.touchArmed=hovered&&!ImGui::IsAnyItemActive();s.wheelActive=false;
        s.touchDragging=false;s.touchOrigin=s.touchLast=io.MousePos.y;s.touchVelocity=0;
    }
    if(s.touchArmed&&io.MouseDown[0]){
        float delta=io.MousePos.y-s.touchLast;
        if(!s.touchDragging&&std::abs(io.MousePos.y-s.touchOrigin)>4){s.touchDragging=true;delta=io.MousePos.y-s.touchOrigin;}
        if(s.touchDragging&&std::abs(delta)>.001f){
            float next=std::clamp(scroll-delta,0.f,limit);
            ImGui::SetScrollY(next);
            float spill=scroll-delta-next;s.overscroll=std::clamp(s.overscroll-spill*.28f,-32.f,32.f);s.wheelIdle=0;
            s.touchVelocity=std::clamp((next-scroll)/std::max(dt,.008f),-3200.f,3200.f);
        }else if(s.touchDragging)s.touchVelocity=approach(s.touchVelocity,0.f,dt,16.f);
        s.touchLast=io.MousePos.y;
    }else if(!io.MouseDown[0]){
        s.touchArmed=false;s.touchDragging=false;
        if(std::abs(io.MouseWheel)>.001f)s.touchVelocity=0;
        if(std::abs(s.touchVelocity)>10.f){
            float next=std::clamp(scroll+s.touchVelocity*dt,0.f,limit);
            ImGui::SetScrollY(next);s.wheelIdle=0;
            s.touchVelocity=(next<=0||next>=limit)?0.f:s.touchVelocity*std::exp(-8.f*dt);
        }else s.touchVelocity=0;
    }
    if(!s.touchDragging)s.overscroll=approach(s.overscroll,0.f,dt,12.f);
    s.scrollbarAlpha=approach(s.scrollbarAlpha,(s.wheelIdle<.85f||s.touchDragging||s.wheelActive)?1.f:0.f,dt,7.f);
    if(limit>0&&s.scrollbarAlpha>.005f){
        float track=std::max(1.f,h-12),thumb=std::max(23.f,track*h/(h+limit));
        float yy=y+6+(track-thumb)*std::clamp(scroll/limit,0.f,1.f);
        d->AddRectFilled(pt(x+w-6,yy),pt(x+w-3,yy+thumb),alpha(p.muted,s.scrollbarAlpha*.52f),2);
    }
    s.bodyScroll=scroll;s.bodyMax=limit;
    ImGui::EndChild();
    ImGui::PopStyleColor(4);ImGui::PopStyleVar(2);
}
// Returns 1=close, 2=minimize, 3=zoom, 4=quit. The host owns window placement and GL.
inline int draw(State& s,float x,float y,float w,float h){
    float dt=ImGui::GetIO().DeltaTime;
    s.shade=s.themeMotion.step(s.isDark()?1.f:0.f,dt,.38f);
    for(int i=0;i<6;i++)s.accentWeights[i]=s.accentMotion[i].step(s.accent==i?1.f:0.f,dt,.30f);
    Palette p=palette(s);ImDrawList* d=ImGui::GetWindowDrawList();
    float side=w>=620?190.f:w>=460?148.f:w>=340?120.f:106.f;
    side=std::min(side,w*.37f);float top=38.f;
    // A single restrained desktop window: straight central seam, no luminous rim.
    d->PushClipRectFullScreen();
    d->AddRectFilled(pt(x,y),pt(x+side,y+h),p.sidebar,10,ImDrawFlags_RoundCornersLeft);
    d->AddRectFilled(pt(x+side,y),pt(x+w,y+h),p.content,10,ImDrawFlags_RoundCornersRight);
    d->AddLine(pt(x+side,y+.5f),pt(x+side,y+h-.5f),p.line,.7f);
    d->AddLine(pt(x+side+1,y+top-.5f),pt(x+w-1,y+top-.5f),p.line,.65f);
    d->AddRect(pt(x+.5f,y+.5f),pt(x+w-.5f,y+h-.5f),mix(color(0,0,0,31),color(255,255,255,34),s.shade),10,0,.8f);
    float titleX=x+side+(s.detail?39.f:15.f);
    text(d,titleX,y+9,pageTitle(s),p.text,16);
    text(d,titleX+.35f,y+9,pageTitle(s),alpha(p.text,.6f),16);
    d->PopClipRect();
    int action=0;const ImU32 dots[]={color(255,95,87),color(255,189,46),color(39,201,63)};
    for(int i=0;i<3;++i){ImGui::PushID(i);
        float xx=x+7+i*16;
        if(hit("##traffic",xx,y+6,16,20))action=i+1;
        bool hover=ImGui::IsItemHovered();float cx=xx+8,cy=y+16;
        d->AddCircleFilled(pt(cx,cy),5.5f,dots[i],24);
        d->AddCircle(pt(cx,cy),5.5f,color(0,0,0,24),24,.5f);
        if(hover){ImU32 c=color(70,55,40,180);d->AddLine(pt(cx-2.5f,cy),pt(cx+2.5f,cy),c,1);
            if(i==0){d->AddLine(pt(cx-2,cy-2),pt(cx+2,cy+2),c,1);d->AddLine(pt(cx-2,cy+2),pt(cx+2,cy-2),c,1);}
            if(i==2)d->AddLine(pt(cx,cy-2.5f),pt(cx,cy+2.5f),c,1);}
        ImGui::PopID();
    }
    if(s.detail){
        if(hit("##back",x+side+5,y+4,28,29))openDetail(s,0);
        if(ImGui::IsItemHovered())d->AddRectFilled(pt(x+side+5,y+4),pt(x+side+33,y+33),p.hover,6);
        chevron(d,x+side+19,y+18,p.text,true);
    }
    sidebar(s,p,x+4,y+top,side-8,std::max(1.f,h-top-5));
    content(s,p,x+side+1,y+top+5,w-side-2,std::max(1.f,h-top-9));
    if(s.quitRequested){s.quitRequested=false;return 4;}
    return action;
}
}
