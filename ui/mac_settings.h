#pragma once
// Rain macOS Settings. Platform independent; all widgets are authored with Dear ImGui.
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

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
inline void text(ImDrawList* d,float x,float y,const char* s,ImU32 c,float size=13.f){
    d->AddText(ImGui::GetFont(),size,pt(x,y),c,s);
}
inline void centered(ImDrawList* d,float x,float y,float w,const char* s,ImU32 c,float size=13.f){
    text(d,x+(w-tw(s,size))*.5f,y,s,c,size);
}
inline bool hit(const char* id,float x,float y,float w,float h){
    ImGui::SetCursorScreenPos(pt(x,y));return ImGui::InvisibleButton(id,pt(std::max(1.f,w),std::max(1.f,h)));
}
struct State {
    int page=5, appearance=0, accent=0, sizeChoice=1;
    bool systemDark=false, zoom=false, minimized=false;
    float shade=0, selectY=-1, fade=1;
    bool changedPage=false;
    bool wifi=true, bluetooth=true, notify=true, preview=true, focus=false, sound=true, startup=false;
    bool updates=true, handoff=true, tint=true, transparency=true, night=false, autoBrightness=true;
    bool location=false, analytics=false, microphone=false;
    float brightness=.72f, volume=.54f, alert=.35f;
    float switchMotion[18]={}; bool switchInit[18]={};
    float sideScroll=0, bodyScroll=0;
    bool isDark() const{return appearance==1||(appearance==2&&systemDark);}
};
struct Palette {
    ImU32 text,muted,line,card,content,sidebar,hover,track,blue;
};
inline Palette palette(const State& s){
    float t=s.shade;
    const ImU32 accents[]={color(0,122,255),color(153,89,220),color(255,59,48),color(255,149,0),color(52,199,89),color(100,110,120)};
    return {mix(color(32,33,36),color(244,245,249),t),mix(color(111,114,122),color(161,164,175),t),
        mix(color(0,0,0,17),color(255,255,255,25),t),mix(color(255,255,255,242),color(48,49,54,247),t),
        mix(color(246,246,249,248),color(32,33,38,249),t),mix(color(247,248,253,181),color(27,30,38,177),t),
        mix(color(0,0,0,12),color(255,255,255,18),t),mix(color(120,120,128,65),color(120,120,128,125),t),accents[s.accent]};
}
inline constexpr const char* names[]={"无线局域网","蓝牙","通知","声音","通用","外观","显示器","隐私与安全性"};
inline constexpr const char* descriptions[]={"管理无线网络连接","管理附近设备","选择通知显示方式","调整系统声音","管理系统通用选项","自定义系统的外观与颜色","调整亮度与显示效果","管理隐私和安全权限"};
inline void icon(ImDrawList* d,int k,float x,float y,float s){
    static const ImU32 bg[]={IM_COL32(0,122,255,255),IM_COL32(0,122,255,255),IM_COL32(255,59,48,255),IM_COL32(255,92,70,255),IM_COL32(142,142,147,255),IM_COL32(55,57,66,255),IM_COL32(47,137,244,255),IM_COL32(0,122,255,255)};
    d->AddRectFilled(pt(x,y),pt(x+s,y+s),bg[k],s*.24f);
    auto p=[&](float a,float b){return pt(x+a*s,y+b*s);};const ImU32 w=color(255,255,255);float t=std::max(1.f,s*.075f);
    auto line=[&](float a,float b,float c,float e){d->AddLine(p(a,b),p(c,e),w,t);};
    if(k==0){
        for(int i=0;i<3;++i){float r=s*(.17f+.12f*i);d->PathArcTo(p(.5f,.75f),r,-2.35f,-.79f,12);d->PathStroke(w,0,t);}
        d->AddCircleFilled(p(.5f,.76f),s*.055f,w);
    }else if(k==1){line(.48,.17,.48,.83);line(.48,.17,.72,.37);line(.72,.37,.28,.69);line(.28,.31,.72,.65);line(.72,.65,.48,.83);}
    else if(k==2){d->AddRectFilled(p(.30,.33),p(.70,.68),w,s*.17f);d->AddCircleFilled(p(.5,.33),s*.15f,w);line(.24,.69,.76,.69);d->AddCircleFilled(p(.5,.78),s*.055f,w);}
    else if(k==3){d->AddRectFilled(p(.18,.41),p(.35,.61),w,1);d->AddTriangleFilled(p(.34,.41),p(.57,.25),p(.57,.75),w);d->AddTriangleFilled(p(.34,.61),p(.57,.75),p(.57,.25),w);for(int i=0;i<2;++i){d->PathArcTo(p(.54,.5),s*(.17f+i*.11f),-.85f,.85f,10);d->PathStroke(w,0,t);}}
    else if(k==4){d->AddCircle(p(.5,.5),s*.23f,w,20,t*1.6f);d->AddCircleFilled(p(.5,.5),s*.09f,w);for(int i=0;i<8;++i){float a=i*6.2831853f/8.f;line(.5f+.22f*std::cos(a),.5f+.22f*std::sin(a),.5f+.32f*std::cos(a),.5f+.32f*std::sin(a));}}
    else if(k==5){d->AddCircleFilled(p(.5,.5),s*.30f,w);d->PathArcTo(p(.5,.5),s*.30f,-1.5708f,1.5708f,20);d->PathFillConvex(bg[k]);d->AddCircle(p(.5,.5),s*.30f,w,28,t);}
    else if(k==6){d->AddRect(p(.17,.25),p(.83,.66),w,s*.05f,0,t);line(.50,.66,.50,.76);line(.34,.76,.66,.76);}
    else {d->AddRectFilled(p(.30,.47),p(.70,.79),w,s*.07f);d->PathArcTo(p(.50,.47),s*.14f,3.14159f,6.28318f,16);d->PathStroke(w,0,t);d->AddCircleFilled(p(.5,.61),s*.04f,bg[k]);}
}
inline void choosePage(State& s,int i){if(s.page!=i){s.page=i;s.fade=0;s.bodyScroll=0;s.changedPage=true;}}
inline void finishChild(float x,float y,float extent,float& scroll){
    ImGui::SetCursorScreenPos(pt(x+1,y+extent));ImGui::Dummy(pt(1,1));
    ImGuiIO& io=ImGui::GetIO();
    // Touch scrolling in the empty areas; active sliders/switches retain ownership.
    if(ImGui::IsWindowHovered()&&io.MouseDown[0]&&!ImGui::IsAnyItemActive()&&ImGui::IsMouseDragging(0,5))
        ImGui::SetScrollY(ImGui::GetScrollY()-io.MouseDelta.y);
    scroll=ImGui::GetScrollY();
    ImGui::EndChild();
}
inline void sidebar(State& s,const Palette& p,float x,float y,float w,float h){
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##mac-sidebar",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar);
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float ox=o.x+8,oy=o.y;float ww=w-16;
    d->AddCircleFilled(pt(ox+16,oy+22),15,color(95,136,193));centered(d,ox+1,oy+14,30,"R",color(255,255,255),15);
    text(d,ox+36,oy+8,"Rain",p.text,14);text(d,ox+36,oy+25,"本地预览",p.muted,10);
    float first=oy+50, step=32;
    float target=s.page*step;
    if(s.selectY<0)s.selectY=target;
    s.selectY=approach(s.selectY,target,ImGui::GetIO().DeltaTime,23);
    d->AddRectFilled(pt(ox,first+s.selectY),pt(ox+ww,first+s.selectY+29),p.blue,7);
    for(int i=0;i<8;++i){
        float yy=first+i*step;
        ImGui::PushID(i);
        if(hit("##nav",ox,yy,ww,29))choosePage(s,i);
        if(ImGui::IsItemHovered()&&s.page!=i)d->AddRectFilled(pt(ox,yy),pt(ox+ww,yy+29),p.hover,7);
        icon(d,i,ox+5,yy+5,19);
        d->PushClipRect(pt(ox+30,yy),pt(ox+ww-2,yy+29),true);
        text(d,ox+30,yy+8,names[i],s.page==i?color(255,255,255):p.text,w<130?11:13);
        d->PopClipRect();ImGui::PopID();
    }
    text(d,ox+5,first+8*step+10,"Rain UI",p.muted,10);
    finishChild(o.x,o.y,50+8*step+33,s.sideScroll);
}
inline void card(ImDrawList* d,const Palette& p,float x,float y,float w,float h){
    d->AddRectFilled(pt(x,y),pt(x+w,y+h),p.card,10);
    d->AddRect(pt(x,y),pt(x+w,y+h),p.line,10,0,1);
}
inline void divider(ImDrawList* d,const Palette& p,float x,float y,float w){d->AddLine(pt(x+12,y),pt(x+w-12,y),p.line,1);}
inline void label(ImDrawList* d,const Palette& p,float x,float y,const char* s){text(d,x+11,y+13,s,p.text,13);}
inline void toggle(State& s,const Palette& p,ImDrawList* d,int id,const char* title,bool& value,float x,float y,float w){
    label(d,p,x,y,title);float sx=x+w-46,sy=y+12;
    ImGui::PushID(id);
    if(hit("##switch",sx-6,y+3,44,33))value=!value;
    if(!s.switchInit[id]){s.switchInit[id]=true;s.switchMotion[id]=value?1.f:0.f;}
    float& a=s.switchMotion[id];a=approach(a,value?1.f:0.f,ImGui::GetIO().DeltaTime,25);
    d->AddRectFilled(pt(sx,sy),pt(sx+35,sy+20),mix(p.track,p.blue,a),10);
    d->AddCircleFilled(pt(sx+10+15*a,sy+10),8,color(255,255,255),24);
    ImGui::PopID();
}
inline void info(ImDrawList* d,const Palette& p,float x,float y,float w,const char* left,const char* right){
    label(d,p,x,y,left);text(d,x+w-11-tw(right,11),y+14,right,p.muted,11);
}
inline void slider(const Palette& p,ImDrawList* d,const char* title,float& value,float x,float y,float w){
    text(d,x+11,y+10,title,p.text,13);
    char buf[16];std::snprintf(buf,sizeof(buf),"%d%%",int(value*100+.5f));text(d,x+w-11-tw(buf,11),y+11,buf,p.muted,11);
    float a=x+15,b=x+w-15,yy=y+43;
    ImGui::PushID(title);hit("##slider",a,y+27,b-a,28);
    if(ImGui::IsItemActive())value=std::clamp((ImGui::GetIO().MousePos.x-a)/(b-a),0.f,1.f);
    d->AddRectFilled(pt(a,yy-3),pt(b,yy+3),p.track,3);
    d->AddRectFilled(pt(a,yy-3),pt(a+(b-a)*value,yy+3),p.blue,3);
    d->AddCircleFilled(pt(a+(b-a)*value,yy+1),8,color(0,0,0,22),24);
    d->AddCircleFilled(pt(a+(b-a)*value,yy),7.5f,color(255,255,255),24);
    ImGui::PopID();
}
inline void appearanceTiles(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    const char* titles[]={"浅色","深色","自动"};
    float gap=6, cell=(w-20-gap*2)/3;
    for(int i=0;i<3;i++){
        float xx=x+10+i*(cell+gap),yy=y+13;ImGui::PushID(i);
        if(hit("##appearance",xx,yy,cell,70))s.appearance=i;
        d->AddRectFilled(pt(xx,yy),pt(xx+cell,yy+46),i==1?color(54,62,82):color(178,202,233),6);
        if(i==2)d->AddRectFilled(pt(xx+cell*.5f,yy),pt(xx+cell,yy+46),color(54,62,82),6,ImDrawFlags_RoundCornersRight);
        float ix=xx+cell*.13f,iw=cell*.74f;
        d->AddRectFilled(pt(ix,yy+9),pt(ix+iw,yy+36),i==1?color(39,40,45):color(250,250,252),4);
        if(i==2)d->AddRectFilled(pt(ix+iw*.5f,yy+9),pt(ix+iw,yy+36),color(39,40,45),4,ImDrawFlags_RoundCornersRight);
        d->AddRectFilled(pt(ix,yy+9),pt(ix+iw*.29f,yy+36),i==1?color(77,78,86):color(224,226,231),4,ImDrawFlags_RoundCornersLeft);
        for(int j=0;j<3;++j)d->AddCircleFilled(pt(ix+4+j*4,yy+13),1.2f,j==0?color(255,95,87):j==1?color(255,189,46):color(39,201,63));
        if(s.appearance==i)d->AddRect(pt(xx-1,yy-1),pt(xx+cell+1,yy+47),p.blue,7,0,2);
        centered(d,xx,yy+53,cell,titles[i],p.text,12);ImGui::PopID();
    }
}
inline void accents(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    text(d,x+11,y+11,"强调色",p.text,13);
    const ImU32 colors[]={color(0,122,255),color(153,89,220),color(255,59,48),color(255,149,0),color(52,199,89),color(100,110,120)};
    float step=std::min(26.f,(w-20)/6.f),start=x+(w-step*6)*.5f;
    for(int i=0;i<6;++i){float cx=start+(i+.5f)*step,cy=y+40;ImGui::PushID(i);
        if(hit("##accent",cx-step*.5f,cy-13,step,26))s.accent=i;
        if(s.accent==i)d->AddCircle(pt(cx,cy),10,p.blue,28,1.5f);
        d->AddCircleFilled(pt(cx,cy),7,colors[i],24);ImGui::PopID();
    }
}
inline void content(State& s,const Palette& p,float x,float y,float w,float h){
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##mac-content",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar);
    if(s.changedPage){ImGui::SetScrollY(0);s.changedPage=false;}
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float dt=ImGui::GetIO().DeltaTime;s.fade=approach(s.fade,1.f,dt,18);
    float xx=o.x+12+(1-s.fade)*5, yy=o.y+12, ww=w-24-(1-s.fade)*5;
    text(d,xx,yy,names[s.page],alpha(p.text,.65f+.35f*s.fade),w<250?19:23);
    text(d,xx,yy+30,descriptions[s.page],p.muted,11);yy+=57;
    ImGui::PushID(s.page);
    switch(s.page){
    case 0:
        card(d,p,xx,yy,ww,80);toggle(s,p,d,0,"无线局域网",s.wifi,xx,yy,ww);divider(d,p,xx,yy+40,ww);info(d,p,xx,yy+40,ww,"连接状态",s.wifi?"已开启":"已关闭");yy+=96;
        text(d,xx+2,yy,"网络",p.muted,12);yy+=22;
        card(d,p,xx,yy,ww,80);info(d,p,xx,yy,ww,"网络名称",s.wifi?"Rain Wi-Fi":"未连接");divider(d,p,xx,yy+40,ww);info(d,p,xx,yy+40,ww,"连接方式","模拟数据");yy+=80;break;
    case 1:
        card(d,p,xx,yy,ww,80);toggle(s,p,d,1,"蓝牙",s.bluetooth,xx,yy,ww);divider(d,p,xx,yy+40,ww);info(d,p,xx,yy+40,ww,"状态",s.bluetooth?"已开启":"已关闭");yy+=96;
        text(d,xx+2,yy,"我的设备",p.muted,12);yy+=22;
        card(d,p,xx,yy,ww,80);info(d,p,xx,yy,ww,"Rain Keyboard",s.bluetooth?"已连接":"未连接");divider(d,p,xx,yy+40,ww);info(d,p,xx,yy+40,ww,"Rain Mouse",s.bluetooth?"已连接":"未连接");yy+=80;break;
    case 2:
        card(d,p,xx,yy,ww,120);toggle(s,p,d,2,"允许通知",s.notify,xx,yy,ww);divider(d,p,xx,yy+40,ww);toggle(s,p,d,3,"显示预览",s.preview,xx,yy+40,ww);divider(d,p,xx,yy+80,ww);toggle(s,p,d,4,"专注模式",s.focus,xx,yy+80,ww);yy+=120;break;
    case 3:
        card(d,p,xx,yy,ww,174);slider(p,d,"输出音量",s.volume,xx,yy,ww);divider(d,p,xx,yy+67,ww);slider(p,d,"提醒音量",s.alert,xx,yy+67,ww);divider(d,p,xx,yy+134,ww);toggle(s,p,d,5,"界面音效",s.sound,xx,yy+134,ww);yy+=174;break;
    case 4:
        card(d,p,xx,yy,ww,120);info(d,p,xx,yy,ww,"关于本机","Rain UI");divider(d,p,xx,yy+40,ww);toggle(s,p,d,6,"自动更新",s.updates,xx,yy+40,ww);divider(d,p,xx,yy+80,ww);toggle(s,p,d,7,"接力",s.handoff,xx,yy+80,ww);yy+=120;break;
    case 5:
        card(d,p,xx,yy,ww,94);appearanceTiles(s,p,d,xx,yy,ww);yy+=104;
        card(d,p,xx,yy,ww,66);accents(s,p,d,xx,yy,ww);yy+=76;
        card(d,p,xx,yy,ww,80);toggle(s,p,d,8,"壁纸色调",s.tint,xx,yy,ww);divider(d,p,xx,yy+40,ww);toggle(s,p,d,9,"液态玻璃",s.transparency,xx,yy+40,ww);yy+=80;break;
    case 6:
        card(d,p,xx,yy,ww,147);slider(p,d,"亮度",s.brightness,xx,yy,ww);divider(d,p,xx,yy+67,ww);toggle(s,p,d,10,"自动调节亮度",s.autoBrightness,xx,yy+67,ww);divider(d,p,xx,yy+107,ww);toggle(s,p,d,11,"夜览",s.night,xx,yy+107,ww);yy+=147;break;
    case 7:
        card(d,p,xx,yy,ww,120);toggle(s,p,d,12,"定位服务",s.location,xx,yy,ww);divider(d,p,xx,yy+40,ww);toggle(s,p,d,13,"麦克风",s.microphone,xx,yy+40,ww);divider(d,p,xx,yy+80,ww);toggle(s,p,d,14,"分析与改进",s.analytics,xx,yy+80,ww);yy+=120;break;
    }
    ImGui::PopID();
    text(d,xx+2,yy+17,"仅界面演示 · 不修改系统",p.muted,10);
    finishChild(o.x,o.y,yy-o.y+44,s.bodyScroll);
}
// Returns 1=close, 2=minimize, 3=zoom. The host owns window placement and GL.
inline int draw(State& s,float x,float y,float w,float h){
    s.shade=approach(s.shade,s.isDark()?1.f:0.f,ImGui::GetIO().DeltaTime,12);
    Palette p=palette(s);ImDrawList* d=ImGui::GetWindowDrawList();
    float side=w>=620?190.f:w>=460?150.f:w>=340?115.f:100.f;
    side=std::min(side,w*.40f);float top=44.f;
    // Opaque content, tinted translucent sidebar. The actual optical glass is rendered by the host.
    d->PushClipRectFullScreen();
    d->AddRectFilled(pt(x,y),pt(x+side,y+h),p.sidebar,20,ImDrawFlags_RoundCornersLeft);
    d->AddRectFilled(pt(x+side,y),pt(x+w,y+h),p.content,20,ImDrawFlags_RoundCornersRight);
    d->AddRect(pt(x+.5f,y+.5f),pt(x+w-.5f,y+h-.5f),mix(color(255,255,255,155),color(255,255,255,50),s.shade),20,0,1);
    d->AddLine(pt(x+side,y+1),pt(x+side,y+h-1),p.line,1);
    d->AddLine(pt(x+side,y+top),pt(x+w-1,y+top),p.line,1);
    centered(d,x+side,y+15,w-side,"系统设置",p.text,14);
    d->PopClipRect();
    int action=0;const ImU32 dots[]={color(255,95,87),color(255,189,46),color(39,201,63)};
    for(int i=0;i<3;++i){ImGui::PushID(i);
        float xx=x+10+i*19;
        if(hit("##traffic",xx,y+10,18,24))action=i+1;
        bool hover=ImGui::IsItemHovered();float cx=xx+9,cy=y+22;
        d->AddCircleFilled(pt(cx,cy),6,dots[i],24);
        if(hover){ImU32 c=color(70,55,40,180);d->AddLine(pt(cx-2.5f,cy),pt(cx+2.5f,cy),c,1);
            if(i==0){d->AddLine(pt(cx-2,cy-2),pt(cx+2,cy+2),c,1);d->AddLine(pt(cx-2,cy+2),pt(cx+2,cy-2),c,1);}
            if(i==2)d->AddLine(pt(cx,cy-2.5f),pt(cx,cy+2.5f),c,1);}
        ImGui::PopID();
    }
    sidebar(s,p,x+2,y+top,side-3,std::max(1.f,h-top-8));
    content(s,p,x+side+1,y+top+1,w-side-2,std::max(1.f,h-top-7));
    return action;
}
}
