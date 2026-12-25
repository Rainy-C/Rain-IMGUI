#pragma once
// Rain macOS Settings. Platform independent; all widgets are authored with Dear ImGui.
#include "imgui.h"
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
    int page=5, appearance=0, accent=0, sizeChoice=1, iconStyle=0, highlight=0, folder=0, scrollMode=0, scrollClick=0;
    int history[64]={5}, historyAt=0, historyCount=1;
    char search[96]={};
    bool vpn=false, batterySaver=false, reduceMotion=false, menuBar=true, dockHide=false, spotlight=true, lockScreen=true, ethernet=false;
    bool systemDark=false, zoom=false, minimized=false;
    float shade=0, selectY=-1, fade=1;
    bool changedPage=false;
    bool wifi=true, bluetooth=true, notify=true, preview=true, focus=false, sound=true, startup=false;
    bool updates=true, handoff=true, tint=true, transparency=true, night=false, autoBrightness=true;
    bool location=false, analytics=false, microphone=false;
    float brightness=.72f, volume=.54f, alert=.35f;
    float switchMotion[32]={}; bool switchInit[32]={};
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
        mix(color(0,0,0,17),color(255,255,255,25),t),mix(color(243,243,245),color(45,45,48),t),
        mix(color(255,255,255,253),color(31,31,33,253),t),mix(color(244,249,253,165),color(27,27,30,192),t),
        mix(color(0,0,0,12),color(255,255,255,18),t),mix(color(120,120,128,65),color(120,120,128,125),t),accents[s.accent]};
}
inline constexpr const char* names[]={"无线局域网","蓝牙","通知","声音","通用","外观","显示器","隐私与安全性","网络","VPN","电池","辅助功能","菜单栏","桌面与程序坞","聚焦","墙纸","锁定屏幕"};
inline constexpr int navOrder[]={0,1,8,9,10,4,11,5,12,13,6,14,15,2,3,16,7};
inline constexpr int navIcons[]={0,1,2,3,4,5,6,7,0,7,6,4,6,6,0,5,7};
inline constexpr const char* descriptions[]={"管理无线网络连接","管理附近设备","选择通知显示方式","调整系统声音","管理系统通用选项","自定义系统的外观与颜色","调整亮度与显示效果","管理隐私和安全权限","管理网络服务","管理虚拟专用网络","管理电池与电源","调整辅助功能","自定义菜单栏","自定义桌面与程序坞","管理搜索结果","个性化桌面背景","管理锁定屏幕"};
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
inline void setPage(State& s,int i){if(s.page!=i){s.page=i;s.fade=0;s.bodyScroll=0;s.changedPage=true;}}
inline void choosePage(State& s,int i){
    if(s.page==i)return;
    if(s.historyAt==63){for(int j=1;j<64;j++)s.history[j-1]=s.history[j];s.historyAt=62;}
    s.history[++s.historyAt]=i;s.historyCount=s.historyAt+1;setPage(s,i);
}
inline void historyMove(State& s,int dir){int i=s.historyAt+dir;if(i>=0&&i<s.historyCount){s.historyAt=i;setPage(s,s.history[i]);}}
inline bool matches(const State& s,int i){
    if(!s.search[0])return true;
    if(std::strstr(names[i],s.search)||std::strstr(descriptions[i],s.search))return true;
    const char* english[]={"wifi wi-fi wireless","bluetooth","notifications","sound","general","appearance theme glass","display brightness","privacy security","network","vpn","battery","accessibility","menu bar","desktop dock","spotlight","wallpaper","lock screen"};
    char q[96];int j=0;for(;s.search[j]&&j<95;++j){char c=s.search[j];q[j]=(c>='A'&&c<='Z')?c+32:c;}q[j]=0;
    return std::strstr(english[i],q)!=nullptr;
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
inline void sidebar(State& s,const Palette& p,float x,float y,float w,float h){
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##mac-sidebar",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar);
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float ox=o.x+7,oy=o.y,ww=w-14;
    ImGui::SetCursorScreenPos(pt(ox,oy+2));ImGui::SetNextItemWidth(ww);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,p.track);ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,p.hover);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,p.track);ImGui::PushStyleColor(ImGuiCol_Text,p.text);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,p.muted);ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,12.f);ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,pt(20,5));
    if(ImGui::InputTextWithHint("##search","搜索",s.search,sizeof(s.search)))s.selectY=-1;
    ImGui::PopStyleVar(2);ImGui::PopStyleColor(5);
    d->AddCircle(pt(ox+9,oy+14),4,p.muted,16,1.2f);d->AddLine(pt(ox+12,oy+17),pt(ox+15,oy+20),p.muted,1.2f);
    float yy=oy+37;
    if(!s.search[0]){
        d->AddCircleFilled(pt(ox+15,yy+17),15,color(126,153,185));d->AddCircleFilled(pt(ox+15,yy+12),5,color(239,244,252));
        d->AddRectFilled(pt(ox+7,yy+19),pt(ox+23,yy+27),color(239,244,252),6);
        text(d,ox+36,yy+3,"Rain",p.text,13);text(d,ox+36,yy+19,"本地账户",p.muted,10);yy+=48;
    }
    float first=yy,step=28,positions[17]={};
    bool visible[17]={};float target=-1;
    for(int j=0;j<17;j++){
        int i=navOrder[j];if(!matches(s,i))continue;
        if(!s.search[0]&&(j==5||j==13))yy+=10;
        visible[i]=true;positions[i]=yy-first;if(i==s.page)target=positions[i];yy+=step;
    }
    if(target>=0){if(s.selectY<0)s.selectY=target;s.selectY=approach(s.selectY,target,ImGui::GetIO().DeltaTime,25);
        d->AddRectFilled(pt(ox,first+s.selectY),pt(ox+ww,first+s.selectY+26),p.blue,6);}
    for(int j=0;j<17;j++){
        int i=navOrder[j];if(!visible[i])continue;float y0=first+positions[i];ImGui::PushID(i);
        if(hit("##nav",ox,y0,ww,26))choosePage(s,i);
        if(ImGui::IsItemHovered()&&s.page!=i)d->AddRectFilled(pt(ox,y0),pt(ox+ww,y0+26),p.hover,6);
        icon(d,navIcons[i],ox+5,y0+4,18);
        d->PushClipRect(pt(ox+28,y0),pt(ox+ww-1,y0+26),true);
        text(d,ox+28,y0+6,names[i],s.page==i?color(255,255,255):p.text,w<145?11:13);
        d->PopClipRect();ImGui::PopID();
    }
    if(yy==first)text(d,ox+4,yy+8,"无搜索结果",p.muted,11);
    finishChild(o.x,o.y,yy-o.y+18,s.sideScroll);
}
inline void card(ImDrawList* d,const Palette& p,float x,float y,float w,float h){
    d->AddRectFilled(pt(x,y),pt(x+w,y+h),p.card,10);
    // Tahoe setting groups use subtle filled backgrounds rather than outlined cards.
}
inline void divider(ImDrawList* d,const Palette& p,float x,float y,float w){d->AddLine(pt(x+12,y),pt(x+w-12,y),p.line,1);}
inline void label(ImDrawList* d,const Palette& p,float x,float y,const char* s){text(d,x+10,y+13,s,p.text,12); }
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
inline void section(ImDrawList* d,const Palette& p,float x,float y,const char* label){text(d,x+2,y,label,p.text,13);}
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
    const bool wide=w>=360;float base=wide?x+w-237:x+8;
    float gap=7,cell=wide?67:(w-16-2*gap)/3,yy=y+(wide?11:32);
    text(d,x+11,y+12,"外观",p.text,12);
    for(int i=0;i<3;i++){float xx=base+i*(cell+gap);ImGui::PushID(i);
        if(hit("##appearance",xx,yy,cell,62))s.appearance=modes[i];
        miniature(d,xx,yy,cell,43,modes[i]);
        if(s.appearance==modes[i])d->AddRect(pt(xx-1.5f,yy-1.5f),pt(xx+cell+1.5f,yy+44.5f),p.blue,7,0,2);
        centered(d,xx,yy+48,cell,titles[i],p.muted,10);ImGui::PopID();
    }
}
inline void glassChoices(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    text(d,x+11,y+9,"液态玻璃",p.text,12);text(d,x+11,y+26,"选择玻璃的显示效果",p.muted,10);
    float cell=std::min(66.f,(w-28)*.5f),start=x+w-10-cell*2-8,yy=y+(w>=360?12:44);
    for(int i=0;i<2;++i){float xx=start+i*(cell+8);ImGui::PushID(i);
        if(hit("##glass",xx,yy,cell,55))s.transparency=i==0;
        d->AddRectFilled(pt(xx,yy),pt(xx+cell,yy+36),color(83,136,209),6);
        d->AddTriangleFilled(pt(xx,yy+29),pt(xx+cell*.68f,yy),pt(xx+cell,yy+36),color(159,199,238));
        d->AddRectFilled(pt(xx+6,yy+6),pt(xx+cell-6,yy+30),color(255,255,255,i==0?65:170),6);
        d->AddRect(pt(xx+6,yy+6),pt(xx+cell-6,yy+30),color(255,255,255,200),6);
        if(s.transparency==(i==0))d->AddRect(pt(xx-1,yy-1),pt(xx+cell+1,yy+37),p.blue,7,0,2);
        centered(d,xx,yy+41,cell,i==0?"透明":"色调",p.muted,10);ImGui::PopID();
    }
}
inline void accents(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    const ImU32 colors[]={color(0,122,255),color(153,89,220),color(255,59,48),color(255,149,0),color(52,199,89),color(100,110,120)};
    text(d,x+11,y+12,"颜色",p.text,12);
    bool wide=w>=280;float step=std::min(26.f,(w-20)/6.f),start=wide?x+w-12-step*6:x+(w-step*6)*.5f;
    for(int i=0;i<6;++i){float cx=start+(i+.5f)*step,cy=y+(wide?21:40);ImGui::PushID(i);
        if(hit("##accent",cx-step*.5f,cy-13,step,26))s.accent=i;
        if(s.accent==i)d->AddCircle(pt(cx,cy),10,p.blue,28,1.5f);
        d->AddCircleFilled(pt(cx,cy),7,colors[i],24);ImGui::PopID();
    }
}
inline void popupRow(const Palette& p,ImDrawList* d,const char* label,int& val,const char* const* options,int n,float x,float y,float w){
    text(d,x+10,y+13,label,p.text,12);
    float ww=std::min(w*.48f,110.f),xx=x+w-9-ww;
    ImGui::PushID(label);
    if(hit("##popup",xx,y+8,ww,25))ImGui::OpenPopup("##menu");
    d->AddRectFilled(pt(xx,y+10),pt(xx+ww,y+31),p.hover,5);
    d->PushClipRect(pt(xx+4,y+9),pt(xx+ww-13,y+31),true);text(d,xx+5,y+14,options[val],p.text,10);d->PopClipRect();
    d->AddLine(pt(xx+ww-10,y+17),pt(xx+ww-7,y+14),p.muted,1);d->AddLine(pt(xx+ww-7,y+14),pt(xx+ww-4,y+17),p.muted,1);
    d->AddLine(pt(xx+ww-10,y+22),pt(xx+ww-7,y+25),p.muted,1);d->AddLine(pt(xx+ww-7,y+25),pt(xx+ww-4,y+22),p.muted,1);
    ImGui::PushStyleColor(ImGuiCol_PopupBg,p.content);ImGui::PushStyleColor(ImGuiCol_Text,p.text);ImGui::PushStyleColor(ImGuiCol_HeaderHovered,p.hover);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,8);ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,pt(8,6));
    if(ImGui::BeginPopup("##menu")){for(int i=0;i<n;i++)if(ImGui::Selectable(options[i],val==i))val=i;ImGui::EndPopup();}
    ImGui::PopStyleVar(2);ImGui::PopStyleColor(3);ImGui::PopID();
}
inline void iconChoices(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    const char* labels[]={"默认","深色","透明","色调"};bool wide=w>=320;float step=std::min(49.f,(w-16)/4),start=wide?x+w-10-4*step:x+(w-4*step)*.5f;
    text(d,x+10,y+12,"图标与小组件样式",p.text,12);
    for(int i=0;i<4;i++){float xx=start+i*step+(step-26)*.5f,yy=y+(wide?10:33);ImGui::PushID(i);
        if(hit("##icons",start+i*step,yy,step,44))s.iconStyle=i;
        d->AddRectFilled(pt(xx,yy),pt(xx+26,yy+26),i==1?color(48,48,54):i==2?color(171,176,186):i==3?p.blue:color(62,152,250),7);
        d->AddCircleFilled(pt(xx+17,yy+9),5,color(255,210,85));
        d->AddCircleFilled(pt(xx+9,yy+16),5,color(255,255,255,220));d->AddCircleFilled(pt(xx+15,yy+16),6,color(255,255,255,220));
        if(s.iconStyle==i)d->AddRect(pt(xx-2,yy-2),pt(xx+28,yy+28),p.blue,8,0,2);
        centered(d,start+i*step,yy+31,step,labels[i],p.muted,10);ImGui::PopID();
    }
}
inline void content(State& s,const Palette& p,float x,float y,float w,float h){
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##mac-content",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar);
    if(s.changedPage){ImGui::SetScrollY(0);s.changedPage=false;}
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float dt=ImGui::GetIO().DeltaTime;s.fade=s.reduceMotion?1.f:approach(s.fade,1.f,dt,18);
    float xx=o.x+12+(1-s.fade)*5, yy=o.y+12, ww=w-24-(1-s.fade)*5;
    if(s.page!=5){text(d,xx,yy,names[s.page],alpha(p.text,.65f+.35f*s.fade),w<250?18:22);text(d,xx,yy+28,descriptions[s.page],p.muted,11);yy+=52;}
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
    case 5:{
        const char* autoColors[]={"自动","蓝色","紫色","红色","橙色","绿色","石墨色"};
        const char* sizes[]={"小","中","大"};
        const char* scrolls[]={"自动","滚动时","始终"};
        const char* clicks[]={"跳到下一页","跳到点按位置"};
        float ah=ww>=360?78:98,gh=ww>=360?72:106;
        card(d,p,xx,yy,ww,ah+gh);appearanceTiles(s,p,d,xx,yy,ww);divider(d,p,xx,yy+ah,ww);glassChoices(s,p,d,xx,yy+ah,ww);yy+=ah+gh+18;
        section(d,p,xx,yy,"主题");yy+=21;
        float ch=ww>=280?42:65,ih=ww>=320?58:83;
        card(d,p,xx,yy,ww,ch+40+ih+40);accents(s,p,d,xx,yy,ww);yy+=ch;divider(d,p,xx,yy,ww);
        popupRow(p,d,"文本高亮颜色",s.highlight,autoColors,7,xx,yy,ww);yy+=40;divider(d,p,xx,yy,ww);
        iconChoices(s,p,d,xx,yy,ww);yy+=ih;divider(d,p,xx,yy,ww);
        popupRow(p,d,"文件夹颜色",s.folder,autoColors,7,xx,yy,ww);yy+=58;
        section(d,p,xx,yy,"窗口");yy+=21;
        card(d,p,xx,yy,ww,160);popupRow(p,d,"侧边栏图标大小",s.sizeChoice,sizes,3,xx,yy,ww);divider(d,p,xx,yy+40,ww);
        toggle(s,p,d,8,"墙纸色调",s.tint,xx,yy+40,ww);divider(d,p,xx,yy+80,ww);
        popupRow(p,d,"显示滚动条",s.scrollMode,scrolls,3,xx,yy+80,ww);divider(d,p,xx,yy+120,ww);
        popupRow(p,d,"点按滚动条",s.scrollClick,clicks,2,xx,yy+120,ww);yy+=160;break;
    }
    case 6:
        card(d,p,xx,yy,ww,147);slider(p,d,"亮度",s.brightness,xx,yy,ww);divider(d,p,xx,yy+67,ww);toggle(s,p,d,10,"自动调节亮度",s.autoBrightness,xx,yy+67,ww);divider(d,p,xx,yy+107,ww);toggle(s,p,d,11,"夜览",s.night,xx,yy+107,ww);yy+=147;break;
    case 7:
        card(d,p,xx,yy,ww,120);toggle(s,p,d,12,"定位服务",s.location,xx,yy,ww);divider(d,p,xx,yy+40,ww);toggle(s,p,d,13,"麦克风",s.microphone,xx,yy+40,ww);divider(d,p,xx,yy+80,ww);toggle(s,p,d,14,"分析与改进",s.analytics,xx,yy+80,ww);yy+=120;break;
    case 8:card(d,p,xx,yy,ww,80);info(d,p,xx,yy,ww,"无线局域网",s.wifi?"已开启":"已关闭");divider(d,p,xx,yy+40,ww);toggle(s,p,d,15,"以太网",s.ethernet,xx,yy+40,ww);yy+=80;break;
    case 9:card(d,p,xx,yy,ww,40);toggle(s,p,d,16,"VPN",s.vpn,xx,yy,ww);yy+=40;break;
    case 10:card(d,p,xx,yy,ww,80);info(d,p,xx,yy,ww,"电池电量","82%");divider(d,p,xx,yy+40,ww);toggle(s,p,d,17,"低电量模式",s.batterySaver,xx,yy+40,ww);yy+=80;break;
    case 11:card(d,p,xx,yy,ww,40);toggle(s,p,d,18,"减弱动态效果",s.reduceMotion,xx,yy,ww);yy+=40;break;
    case 12:card(d,p,xx,yy,ww,40);toggle(s,p,d,19,"显示菜单栏",s.menuBar,xx,yy,ww);yy+=40;break;
    case 13:card(d,p,xx,yy,ww,40);toggle(s,p,d,20,"自动隐藏程序坞",s.dockHide,xx,yy,ww);yy+=40;break;
    case 14:card(d,p,xx,yy,ww,40);toggle(s,p,d,21,"显示搜索建议",s.spotlight,xx,yy,ww);yy+=40;break;
    case 15:card(d,p,xx,yy,ww,80);info(d,p,xx,yy,ww,"当前墙纸","Rain");divider(d,p,xx,yy+40,ww);toggle(s,p,d,8,"墙纸色调",s.tint,xx,yy+40,ww);yy+=80;break;
    case 16:card(d,p,xx,yy,ww,40);toggle(s,p,d,22,"自动锁定屏幕",s.lockScreen,xx,yy,ww);yy+=40;break;
    }
    ImGui::PopID();
    text(d,xx+2,yy+17,"Rain UI · 本地演示",p.muted,10);
    finishChild(o.x,o.y,yy-o.y+44,s.bodyScroll);
}
// Returns 1=close, 2=minimize, 3=zoom. The host owns window placement and GL.
inline int draw(State& s,float x,float y,float w,float h){
    s.shade=approach(s.shade,s.isDark()?1.f:0.f,ImGui::GetIO().DeltaTime,12);
    Palette p=palette(s);ImDrawList* d=ImGui::GetWindowDrawList();
    float side=w>=620?205.f:w>=460?162.f:w>=340?128.f:105.f;
    side=std::min(side,w*.38f);float top=45.f;
    // Opaque content, tinted translucent sidebar. The actual optical glass is rendered by the host.
    d->PushClipRectFullScreen();
    d->AddRectFilled(pt(x+side-2,y),pt(x+w,y+h),p.content,20,ImDrawFlags_RoundCornersRight);
    d->AddRectFilled(pt(x+5,y+5),pt(x+side-5,y+h-5),p.sidebar,15);
    d->AddRect(pt(x+5,y+5),pt(x+side-5,y+h-5),p.line,15,0,1);
    d->AddRect(pt(x+.5f,y+.5f),pt(x+w-.5f,y+h-.5f),mix(color(255,255,255,155),color(255,255,255,50),s.shade),20,0,1);
    d->AddRectFilled(pt(x+side+9,y+9),pt(x+side+60,y+35),p.hover,13);
    text(d,x+side+68,y+14,names[s.page],p.text,14);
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
    for(int i=0;i<2;i++){ImGui::PushID(i+40);float xx=x+side+9+i*25;
        if(hit("##history",xx,y+9,25,26))historyMove(s,i?1:-1);
        ImU32 c=(i?s.historyAt+1<s.historyCount:s.historyAt>0)?p.text:p.muted;
        float cx=xx+12,cy=y+22,dir=i?1.f:-1.f;d->AddLine(pt(cx-dir*2,cy-5),pt(cx+dir*3,cy),c,1.5f);d->AddLine(pt(cx+dir*3,cy),pt(cx-dir*2,cy+5),c,1.5f);ImGui::PopID();}
    sidebar(s,p,x+5,y+top,side-10,std::max(1.f,h-top-9));
    content(s,p,x+side+1,y+top+1,w-side-2,std::max(1.f,h-top-7));
    return action;
}
}
