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
    int page=4, appearance=0, accent=0, sizeChoice=1;
    bool systemDark=false, zoom=false, minimized=false;
    float shade=0, selectY=-1, fade=1;
    bool changedPage=false;
    bool wifi=true, bluetooth=true, notify=true, preview=true, focus=false, sound=true, startup=false;
    bool updates=true, handoff=true, tint=true, transparency=true, night=false, autoBrightness=true;
    bool location=false, analytics=false, microphone=false;
    float brightness=.72f, volume=.54f, alert=.35f;
    float switchMotion[18]={}; bool switchInit[18]={};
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
    return {mix(color(37,37,40),color(235,235,238),t),mix(color(127,127,132),color(163,163,169),t),
        mix(color(0,0,0,22),color(255,255,255,20),t),mix(color(244,244,245),color(46,46,48),t),
        mix(color(247,247,248,255),color(32,32,34,255),t),mix(color(234,235,237,226),color(43,44,47,229),t),
        mix(color(0,0,0,9),color(255,255,255,16),t),mix(color(120,120,128,52),color(120,120,128,100),t),accents[s.accent]};
}
inline constexpr const char* names[]={"无线局域网","蓝牙","通知","声音","通用","外观","显示器","隐私与安全性"};
inline constexpr const char* descriptions[]={"管理无线网络连接","管理附近设备","选择通知显示方式","调整系统声音","管理系统通用选项","自定义系统的外观与颜色","调整亮度与显示效果","管理隐私和安全权限"};
// Original vector drawings, aligned to one common square and optical stroke weight.
inline void icon(ImDrawList* d,int k,float x,float y,float s){
    static const ImU32 bg[]={IM_COL32(50,133,222,255),IM_COL32(66,125,211,255),IM_COL32(221,66,63,255),IM_COL32(228,91,77,255),IM_COL32(135,140,147,255),IM_COL32(78,80,88,255),IM_COL32(60,137,210,255),IM_COL32(66,125,191,255)};
    const ImU32 w=color(255,255,255,245);
    d->AddRectFilled(pt(x,y),pt(x+s,y+s),bg[k],s*.24f);
    d->AddRectFilled(pt(x+.6f,y+.6f),pt(x+s-.6f,y+s*.48f),color(255,255,255,20),s*.20f,ImDrawFlags_RoundCornersTop);
    auto p=[&](float a,float b){return pt(x+a*s,y+b*s);};
    float t=s*.069f;
    auto line=[&](float a,float b,float c,float e){d->AddLine(p(a,b),p(c,e),w,t);};
    auto arc=[&](float cx,float cy,float r,float a,float b){d->PathArcTo(p(cx,cy),s*r,a,b,16);d->PathStroke(w,0,t);};
    if(k==0){
        arc(.5f,.73f,.40f,-2.30f,-.84f);arc(.5f,.73f,.27f,-2.30f,-.84f);arc(.5f,.73f,.14f,-2.30f,-.84f);
        d->AddCircleFilled(p(.5f,.73f),s*.045f,w,12);
    }else if(k==1){
        line(.48,.16,.48,.84);line(.48,.16,.69,.35);line(.69,.35,.28,.70);
        line(.28,.30,.69,.65);line(.69,.65,.48,.84);
    }else if(k==2){
        // Bell with a flared lip and a separate clapper.
        d->PathLineTo(p(.22,.69));d->PathBezierCubicCurveTo(p(.34,.57),p(.29,.43),p(.34,.34));
        d->PathBezierCubicCurveTo(p(.40,.20),p(.60,.20),p(.66,.34));
        d->PathBezierCubicCurveTo(p(.71,.43),p(.66,.57),p(.78,.69));
        d->PathFillConvex(w);d->AddCircleFilled(p(.5,.77),s*.058f,w,12);
    }else if(k==3){
        const ImVec2 poly[]={p(.18,.39),p(.33,.39),p(.56,.21),p(.56,.79),p(.33,.61),p(.18,.61)};
        d->AddConvexPolyFilled(poly,6,w);arc(.56,.5,.16,-.83,.83);arc(.56,.5,.27,-.83,.83);
    }else if(k==4){
        // Toothed ring with a real open centre, rather than a sun-shaped icon.
        ImVec2 gear[48];for(int j=0;j<48;++j){float a=6.2831853f*j/48.f;float r=(j%6==1||j%6==2||j%6==3)?.32f:.25f;gear[j]=p(.5f+r*std::cos(a),.5f+r*std::sin(a));}
        d->AddConcavePolyFilled(gear,48,w);d->AddCircleFilled(p(.5,.5),s*.135f,bg[k],24);
    }else if(k==5){
        d->AddCircle(p(.5,.5),s*.30f,w,32,t);
        d->PathArcTo(p(.5,.5),s*.265f,-1.5707963f,1.5707963f,20);d->PathFillConvex(w);
    }else if(k==6){
        d->AddRect(p(.16,.24),p(.84,.66),w,s*.045f,0,t);
        line(.5,.66,.5,.77);line(.34,.77,.66,.77);
    }else{
        arc(.5,.43,.15,3.1415927f,6.2831853f);
        d->AddRectFilled(p(.29,.42),p(.71,.78),w,s*.07f);
        d->AddCircleFilled(p(.5,.56),s*.038f,bg[k],12);d->AddRectFilled(p(.478,.56),p(.522,.66),bg[k],1);
    }
}
inline void choosePage(State& s,int i){if(s.page!=i){s.page=i;s.fade=0;s.bodyScroll=0;s.touchArmed=false;s.touchDragging=false;s.touchVelocity=0;s.changedPage=true;}}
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
    float avatar=26.f,cy=oy+avatar*.5f+2;
    d->AddCircleFilled(pt(ox+avatar*.5f+3,cy),avatar*.5f,color(169,181,198));
    d->AddCircleFilled(pt(ox+avatar*.5f+3,cy-avatar*.17f),avatar*.16f,color(245,248,252));
    d->AddEllipseFilled(pt(ox+avatar*.5f+3,cy+avatar*.17f),pt(avatar*.28f,avatar*.17f),color(245,248,252));
    text(d,ox+avatar+9,oy+1,"Rain",p.text,12);
    text(d,ox+avatar+9,oy+15,"账户",p.muted,10.5f);
    float first=oy+avatar+13,step=27;
    const int order[]={0,1,4,5,6,2,3,7};
    float offsets[8]={};float off=0;
    for(int j=0;j<8;j++){if(j==2||j==5)off+=5;offsets[order[j]]=off;off+=step;}
    float target=offsets[s.page];
    if(s.selectY<0)s.selectY=target;
    s.selectY=approach(s.selectY,target,ImGui::GetIO().DeltaTime,26);
    d->AddRectFilled(pt(ox,first+s.selectY),pt(ox+ww,first+s.selectY+step-2),mix(color(82,119,167,43),color(138,157,185,68),s.shade),5);
    for(int j=0;j<8;j++){
        int i=order[j];float yy=first+offsets[i];ImGui::PushID(i);
        if(hit("##nav",ox,yy,ww,step-2))choosePage(s,i);
        if(ImGui::IsItemHovered()&&s.page!=i)d->AddRectFilled(pt(ox,yy),pt(ox+ww,yy+step-2),p.hover,6);
        icon(d,i,ox+4,yy+(step-2-18)*.5f,18);
        d->PushClipRect(pt(ox+25,yy),pt(ox+ww-1,yy+step-2),true);
        text(d,ox+25,yy+(step-2-12)*.5f,names[i],p.text,w<150?11.f:12.f);
        d->PopClipRect();ImGui::PopID();
    }
    finishChild(o.x,o.y,first-oy+off+12,s.sideScroll);
}
inline void card(ImDrawList* d,const Palette& p,float x,float y,float w,float h){
    // Flat macOS list: grouping comes from separators, not rounded cards.
    (void)d;(void)p;(void)x;(void)y;(void)w;(void)h;
}
inline void divider(ImDrawList* d,const Palette& p,float x,float y,float w){d->AddLine(pt(x+2,y+.5f),pt(x+w-2,y+.5f),p.line,.65f);}
inline void label(ImDrawList* d,const Palette& p,float x,float y,const char* s){text(d,x+3,y+10,s,p.text,12);}
inline void toggle(State& s,const Palette& p,ImDrawList* d,int id,const char* title,bool& value,float x,float y,float w){
    label(d,p,x,y,title);float sx=x+w-31,sy=y+10;
    ImGui::PushID(id);
    if(hit("##switch",sx-5,y+1,35,30))value=!value;
    if(!s.switchInit[id]){s.switchInit[id]=true;s.switchMotion[id]=value?1.f:0.f;}
    float& a=s.switchMotion[id];a=approach(a,value?1.f:0.f,ImGui::GetIO().DeltaTime,25);
    d->AddRectFilled(pt(sx,sy),pt(sx+26,sy+14),mix(p.track,p.blue,a),7);
    d->AddRect(pt(sx+.5f,sy+.5f),pt(sx+25.5f,sy+13.5f),color(0,0,0,18),7,0,.5f);
    d->AddCircleFilled(pt(sx+7+12*a,sy+7.6f),5.9f,color(0,0,0,35),24);
    d->AddCircleFilled(pt(sx+7+12*a,sy+7),5.8f,color(255,255,255),24);
    ImGui::PopID();
}
inline void info(ImDrawList* d,const Palette& p,float x,float y,float w,const char* left,const char* right){
    label(d,p,x,y,left);text(d,x+w-3-tw(right,12),y+10,right,p.muted,12);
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
        if(s.accent==i)d->AddCircle(pt(cx,cy),10.5f,p.blue,32,1.8f);
        d->AddCircleFilled(pt(cx,cy),7.8f,colors[i],28);
        d->AddCircle(pt(cx,cy),7.8f,color(0,0,0,15),28,.5f);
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
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##mac-content",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground);
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float dt=ImGui::GetIO().DeltaTime;s.fade=approach(s.fade,1.f,dt,18);
    float pad=w>=400?24.f:12.f;
    float xx=o.x+pad+(1-s.fade)*3, yy=o.y+3, ww=w-2*pad-(1-s.fade)*3-(s.page==4?8.f:0.f);
    ImGui::PushID(s.page);
    switch(s.page){
    case 0:
        card(d,p,xx,yy,ww,68);toggle(s,p,d,0,"无线局域网",s.wifi,xx,yy,ww);divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"连接状态",s.wifi?"已开启":"已关闭");yy+=80;
        text(d,xx+2,yy,"网络",p.muted,12);yy+=18;
        card(d,p,xx,yy,ww,68);info(d,p,xx,yy,ww,"网络名称",s.wifi?"Rain Wi-Fi":"未连接");divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"连接方式","模拟数据");yy+=68;break;
    case 1:
        card(d,p,xx,yy,ww,68);toggle(s,p,d,1,"蓝牙",s.bluetooth,xx,yy,ww);divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"状态",s.bluetooth?"已开启":"已关闭");yy+=80;
        text(d,xx+2,yy,"我的设备",p.muted,12);yy+=18;
        card(d,p,xx,yy,ww,68);info(d,p,xx,yy,ww,"Rain Keyboard",s.bluetooth?"已连接":"未连接");divider(d,p,xx,yy+34,ww);info(d,p,xx,yy+34,ww,"Rain Mouse",s.bluetooth?"已连接":"未连接");yy+=68;break;
    case 2:
        card(d,p,xx,yy,ww,102);toggle(s,p,d,2,"允许通知",s.notify,xx,yy,ww);divider(d,p,xx,yy+34,ww);toggle(s,p,d,3,"显示预览",s.preview,xx,yy+34,ww);divider(d,p,xx,yy+68,ww);toggle(s,p,d,4,"专注模式",s.focus,xx,yy+68,ww);yy+=102;break;
    case 3:
        card(d,p,xx,yy,ww,154);slider(p,d,"输出音量",s.volume,xx,yy,ww);divider(d,p,xx,yy+60,ww);slider(p,d,"提醒音量",s.alert,xx,yy+60,ww);divider(d,p,xx,yy+120,ww);toggle(s,p,d,5,"界面音效",s.sound,xx,yy+120,ww);yy+=154;break;
    case 4:
        card(d,p,xx,yy,ww,102);info(d,p,xx,yy,ww,"关于本机","Rain UI");divider(d,p,xx,yy+34,ww);toggle(s,p,d,6,"自动更新",s.updates,xx,yy+34,ww);divider(d,p,xx,yy+68,ww);toggle(s,p,d,7,"接力",s.handoff,xx,yy+68,ww);yy+=116;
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
    case 5:{
        float ah=ww>=345?83:106;card(d,p,xx,yy,ww,ah);appearanceTiles(s,p,d,xx,yy,ww);yy+=ah+11;
        text(d,xx+10,yy,"主题",p.text,13);yy+=17;
        float ch=ww>=310?42:65;card(d,p,xx,yy,ww,ch);accents(s,p,d,xx,yy,ww);yy+=ch+11;
        text(d,xx+10,yy,"窗口",p.text,13);yy+=17;
        card(d,p,xx,yy,ww,68);toggle(s,p,d,8,"壁纸色调",s.tint,xx,yy,ww);divider(d,p,xx,yy+34,ww);toggle(s,p,d,9,"液态玻璃",s.transparency,xx,yy+34,ww);yy+=68;break;
    }
    case 6:
        card(d,p,xx,yy,ww,128);slider(p,d,"亮度",s.brightness,xx,yy,ww);divider(d,p,xx,yy+60,ww);toggle(s,p,d,10,"自动调节亮度",s.autoBrightness,xx,yy+60,ww);divider(d,p,xx,yy+94,ww);toggle(s,p,d,11,"夜览",s.night,xx,yy+94,ww);yy+=128;break;
    case 7:
        card(d,p,xx,yy,ww,102);toggle(s,p,d,12,"定位服务",s.location,xx,yy,ww);divider(d,p,xx,yy+34,ww);toggle(s,p,d,13,"麦克风",s.microphone,xx,yy+34,ww);divider(d,p,xx,yy+68,ww);toggle(s,p,d,14,"分析与改进",s.analytics,xx,yy+68,ww);yy+=102;break;
    }
    ImGui::PopID();
    // Explicit content extent: only visible rows are painted, but all rows scroll.
    ImGui::SetCursorScreenPos(pt(o.x+1,yy+18));ImGui::Dummy(pt(1,1));
    ImGuiIO& io=ImGui::GetIO();
    const bool touch=io.MouseSource==ImGuiMouseSource_TouchScreen;
    float scroll=ImGui::GetScrollY(),limit=ImGui::GetScrollMaxY();
    if(touch&&ImGui::IsMouseClicked(0)){
        s.touchArmed=ImGui::IsWindowHovered()&&!ImGui::IsAnyItemActive();
        s.touchDragging=false;s.touchOrigin=s.touchLast=io.MousePos.y;s.touchVelocity=0;
    }
    if(s.touchArmed&&io.MouseDown[0]){
        float delta=io.MousePos.y-s.touchLast;
        if(!s.touchDragging&&std::abs(io.MousePos.y-s.touchOrigin)>4){s.touchDragging=true;delta=io.MousePos.y-s.touchOrigin;}
        if(s.touchDragging&&std::abs(delta)>.001f){
            float next=std::clamp(scroll-delta,0.f,limit);
            ImGui::SetScrollY(next);
            s.touchVelocity=std::clamp((next-scroll)/std::max(dt,.008f),-3200.f,3200.f);
        }else if(s.touchDragging)s.touchVelocity=approach(s.touchVelocity,0.f,dt,16.f);
        s.touchLast=io.MousePos.y;
    }else if(!io.MouseDown[0]){
        s.touchArmed=false;s.touchDragging=false;
        if(std::abs(io.MouseWheel)>.001f)s.touchVelocity=0;
        if(std::abs(s.touchVelocity)>10.f){
            float next=std::clamp(scroll+s.touchVelocity*dt,0.f,limit);
            ImGui::SetScrollY(next);
            s.touchVelocity=(next<=0||next>=limit)?0.f:s.touchVelocity*std::exp(-8.f*dt);
        }else s.touchVelocity=0;
    }
    s.bodyScroll=scroll;s.bodyMax=limit;
    ImGui::EndChild();
    ImGui::PopStyleColor(4);ImGui::PopStyleVar(2);
}
// Returns 1=close, 2=minimize, 3=zoom. The host owns window placement and GL.
inline int draw(State& s,float x,float y,float w,float h){
    s.shade=approach(s.shade,s.isDark()?1.f:0.f,ImGui::GetIO().DeltaTime,12);
    Palette p=palette(s);ImDrawList* d=ImGui::GetWindowDrawList();
    float side=w>=620?190.f:w>=460?148.f:w>=340?120.f:106.f;
    side=std::min(side,w*.37f);float top=36.f;
    // A single restrained desktop window: straight central seam, no luminous rim.
    d->PushClipRectFullScreen();
    d->AddRectFilled(pt(x,y),pt(x+side,y+h),p.sidebar,11,ImDrawFlags_RoundCornersLeft);
    d->AddRectFilled(pt(x+side,y),pt(x+w,y+h),p.content,11,ImDrawFlags_RoundCornersRight);
    d->AddLine(pt(x+side,y+.5f),pt(x+side,y+h-.5f),p.line,.7f);
    d->AddLine(pt(x+side+1,y+top-.5f),pt(x+w-1,y+top-.5f),p.line,.65f);
    d->AddRect(pt(x+.5f,y+.5f),pt(x+w-.5f,y+h-.5f),mix(color(0,0,0,31),color(255,255,255,34),s.shade),11,0,.8f);
    text(d,x+side+15,y+11,names[s.page],p.text,13);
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
    sidebar(s,p,x+4,y+top,side-8,std::max(1.f,h-top-5));
    content(s,p,x+side+1,y+top+5,w-side-2,std::max(1.f,h-top-9));
    return action;
}
}
