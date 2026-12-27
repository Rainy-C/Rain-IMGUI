#pragma once
// Rain Material 3：跨平台 Dear ImGui 设置界面。
#include "imgui.h"
#include "motion.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace rain::material {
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
struct MusicRow {char title[192]={},artist[128]={};};
struct State {
    int appearance=2,accent=0,workspacePage=0,lastWorkspace[3]={0,1,7},selected[10]={};
    int detail=0; // 0 主页面，1 账户弹层，2 设置弹层
    bool systemDark=false,zoom=false,minimized=false,tint=true,transparency=true,night=false;
    float brightness=.79f,shade=0,fade=1,workspaceFade=1,scrollbarAlpha=0,bodyScroll=0,bodyMax=0,selectY=-1;
    float accentWeights[6]={1,0,0,0,0,0};
    motion::Tween themeMotion,accentMotion[6],groupMotion[3],tabMotion[10],presetMotion[10][8];
    char search[96]={};
    float searchX=0,searchY=0,searchW=0,searchH=0;
    MusicRow songs[5];int songCount=0,musicAction=0,musicIndex=0;
    bool playing=false,searchPending=false;float progress=0,discAngle=0;
    char title[192]="",artist[128]="",lyric[3][256]={},musicStatus[192]="",timeLabel[40]="00:00 / 00:00";
    ImTextureID cover=0;bool coverReady=false;
    bool isDark() const{return appearance==1||(appearance==2&&systemDark);}
};
// Material 3 语义色：色调表面、主色、容器与对应内容色。
struct Palette {
    ImU32 text,muted,line,card,content,sidebar,hover,track,blue,onPrimary,primaryContainer,onContainer,outline;
};
inline Palette palette(const State& s){
    float t=s.shade;
    const ImU32 light[]={color(103,80,164),color(0,100,150),color(161,61,72),color(137,77,0),color(44,105,72),color(91,95,108)};
    const ImU32 dark[]={color(208,188,255),color(151,204,255),color(255,179,184),color(255,184,112),color(150,216,171),color(195,198,214)};
    ImU32 accent=mix(light[0],dark[0],t);float weight=0;
    for(int i=0;i<6;i++){float a=std::max(0.f,s.accentWeights[i]);if(a>.0001f){accent=mix(accent,mix(light[i],dark[i],t),a/(weight+a));weight+=a;}}
    ImU32 surface=mix(color(255,251,254),color(20,18,24),t);
    ImU32 container=mix(color(243,237,247),color(33,31,38),t);
    ImU32 high=mix(color(236,230,240),color(43,41,48),t);
    ImU32 on=mix(color(29,27,32),color(230,225,229),t);
    ImU32 onVariant=mix(color(73,69,79),color(202,196,208),t);
    ImU32 primaryContainer=mix(mix(color(255,251,254),accent,.24f),mix(color(20,18,24),accent,.31f),t);
    if(s.accent==0&&weight>.99f)primaryContainer=mix(color(232,222,248),color(74,64,99),t);
    ImU32 onContainer=mix(color(33,0,93),color(235,221,255),t);
    if(s.accent!=0)onContainer=on;
    if(s.tint){container=mix(container,accent,.045f);high=mix(high,accent,.045f);}
    return {on,onVariant,mix(color(202,196,208),color(73,69,79),t),
        s.transparency?container:surface,surface,high,alpha(on,.10f),
        mix(color(231,224,236),color(73,69,79),t),accent,
        mix(color(255,255,255),color(45,26,82),t),primaryContainer,onContainer,
        mix(color(121,116,126),color(147,143,153),t)};
}
inline void setAvatarTexture(ImTextureID,float){}
inline void setIconAtlas(ImTextureID){}
// 单色矢量符号，无需字体图标或彩色图集。
inline void icon(ImDrawList* d,int k,float x,float y,float s,float opacity=1.f,ImU32 ink=IM_COL32(90,84,100,255)){
    ImU32 c=alpha(ink,opacity);float u=s/24.f,th=std::max(1.f,1.65f*u);
    auto P=[&](float a,float b){return pt(x+a*u,y+b*u);};
    auto L=[&](float a,float b,float e,float f){d->AddLine(P(a,b),P(e,f),c,th);};
    auto R=[&](float a,float b,float e,float f,float r){d->AddRect(P(a,b),P(e,f),c,r*u,0,th);};
    auto C=[&](float a,float b,float r){d->AddCircle(P(a,b),r*u,c,20,th);};
    auto A=[&](float a,float b,float r,float start,float end){d->PathArcTo(P(a,b),r*u,start,end,20);d->PathStroke(c,0,th);};
    switch(k){
    case 0: A(12,17,11,-2.35f,-.79f);A(12,17,7,-2.35f,-.79f);A(12,17,3,-2.35f,-.79f);d->AddCircleFilled(P(12,17),1.3f*u,c);break;
    case 1: L(12,3,12,21);L(12,3,17,8);L(17,8,7,17);L(7,7,17,16);L(17,16,12,21);break;
    case 2: A(12,9,5,3.14f,6.28f);L(7,9,7,14);L(17,9,17,14);L(7,14,5,17);L(17,14,19,17);L(5,17,19,17);A(12,18,2,0,3.14f);break;
    case 3: L(4,9,8,9);L(8,9,13,5);L(13,5,13,19);L(13,19,8,15);L(8,15,4,15);L(4,15,4,9);A(13,12,5,-.9f,.9f);A(13,12,8,-.85f,.85f);break;
    case 4: C(12,12,7);C(12,12,2.8f);for(int i=0;i<8;i++){float a=i*.785398f;L(12+7*std::cos(a),12+7*std::sin(a),12+9*std::cos(a),12+9*std::sin(a));}break;
    case 5: C(12,12,7.5f);d->PathArcTo(P(12,12),6*u,-1.5708f,1.5708f,20);d->PathFillConvex(c);break;
    case 6: R(3,5,21,17,2);L(12,17,12,21);L(8,21,16,21);break;
    case 7: L(12,3,20,6);L(20,6,19,15);L(19,15,12,21);L(12,21,5,15);L(5,15,4,6);L(4,6,12,3);L(8,12,11,15);L(11,15,16,9);break;
    case 8: L(10,4,10,17);L(10,4,20,2);L(20,2,20,14);d->AddEllipseFilled(P(7,18),pt(3*u,2.4f*u),c,0,20);d->AddEllipseFilled(P(17,15),pt(3*u,2.4f*u),c,0,20);break;
    case 9: L(8,4,3,7);L(3,7,5,12);L(5,12,8,11);L(8,11,8,20);L(8,20,16,20);L(16,20,16,11);L(16,11,19,12);L(19,12,21,7);L(21,7,16,4);A(12,4,4,0,3.14f);break;
    case 10: R(4,7,20,21,3);R(8,3,16,8,2);L(4,12,20,12);L(10,12,10,15);L(14,12,14,15);break;
    case 11: C(12,8,3.5f);A(12,21,7,3.14f,6.28f);break;
    default: C(12,12,8);break;
    }
}

// 独立工作区，无旧系统设置页面。
inline constexpr const char* workspaceNames[]={"音乐","服装","裤子","鞋子","头饰","面罩","手套","枪械","背包","头盔"};
inline constexpr const char* groupNames[]={"音乐","穿搭","装备"};
inline constexpr int groupStart[]={0,1,7},groupCount[]={1,6,3},groupIcon[]={8,9,10};
inline constexpr const char* presets[10][6]={
    {"","","","","",""},
    {"默认","万圣木乃伊","血鸦","雪地猎手","暗夜行者","星空漫游"},
    {"默认","万圣木乃伊","血鸦","黑色工装","白色长裤","都市机能"},
    {"默认","黑色战靴","白色球鞋","红色高帮","雪地战靴","都市短靴"},
    {"默认","血鸦头饰","万圣兜帽","黑色鸭舌帽","白色发饰","暗夜头饰"},
    {"默认","万圣面罩","血鸦面罩","黑色口罩","骷髅面罩","银色面具"},
    {"默认","黑色手套","血鸦手套","万圣绷带","白色手套","机能手套"},
    {"默认","冰河","暗夜","星空","黄金","烈焰"},
    {"默认","血鸦背包","万圣背包","雪地背包","黑色背包","星空背包"},
    {"默认","血鸦头盔","万圣头盔","黑色头盔","雪地头盔","星空头盔"}
};
inline int workspaceGroup(int page){return page==0?0:page<7?1:2;}
inline void selectWorkspace(State& s,int page){
    if(page<0||page>=10)return;
    if(s.workspacePage!=page){s.workspacePage=page;s.workspaceFade=0;}
    s.lastWorkspace[workspaceGroup(page)]=page;s.detail=0;
}
inline int visiblePage(const State& s){return s.workspacePage;}
inline bool pill(ImDrawList* d,const Palette& p,const char* id,const char* label,float x,float y,float w,float h,bool active=false){
    bool click=hit(id,x,y,w,h);
    d->AddRectFilled(pt(x,y),pt(x+w,y+h),active?p.primaryContainer:p.card,h*.5f);
    if(ImGui::IsItemHovered())d->AddRectFilled(pt(x,y),pt(x+w,y+h),p.hover,h*.5f);
    d->PushClipRect(pt(x+2,y),pt(x+w-2,y+h),true);
    centered(d,x,y+(h-12)*.5f,w,label,active?p.onContainer:p.text,12);
    d->PopClipRect();return click;
}
inline void chevron(ImDrawList* d,float x,float y,ImU32 c){
    d->AddLine(pt(x-2,y-4),pt(x+2,y),c,1.5f);d->AddLine(pt(x+2,y),pt(x-2,y+4),c,1.5f);
}
inline int toolbar(State& s,const Palette& p,ImDrawList* d,float x,float y,float w){
    text(d,x+16,y+11,"Rain",p.text,22);
    int action=0;float xx=x+w-44;
    if(hit("##window-menu",xx,y+5,32,32))ImGui::OpenPopup("##window-actions");
    if(ImGui::IsItemHovered())d->AddCircleFilled(pt(xx+16,y+21),15,p.hover,24);
    for(int i=0;i<3;i++)d->AddCircleFilled(pt(xx+16,y+15+i*6),1.7f,p.muted,12);
    ImGui::SetNextWindowPos(pt(x+w-158,y+39),ImGuiCond_Appearing);
    if(ImGui::BeginPopup("##window-actions")){
        if(ImGui::Selectable("最小化")){action=2;ImGui::CloseCurrentPopup();}
        if(ImGui::Selectable(s.zoom?"还原":"最大化")){action=3;ImGui::CloseCurrentPopup();}
        if(ImGui::Selectable("关闭窗口")){action=1;ImGui::CloseCurrentPopup();}
        ImGui::EndPopup();
    }
    return action;
}
inline void presetContent(State& s,const Palette& p,float x,float y,float w,float h){
    if(h<15)return;
    ImGui::SetCursorScreenPos(pt(x,y));
    ImGui::BeginChild("##presets",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar);
    ImDrawList* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    int page=s.workspacePage;float dt=ImGui::GetIO().DeltaTime;
    float gap=8;int cols=std::max(1,std::min(3,int((w+gap)/112.f)));
    float cell=(w-gap*(cols-1)-2)/cols,ht=48;
    text(d,o.x+2,o.y+2,"预设",p.muted,12);
    for(int i=0;i<6;i++){
        ImGui::PushID(i);
        float xx=o.x+(i%cols)*(cell+gap),yy=o.y+22+(i/cols)*(ht+gap);
        if(hit("##preset",xx,yy,cell,ht))s.selected[page]=i;
        float a=s.presetMotion[page][i].step(s.selected[page]==i?1.f:0.f,dt,.22f);
        d->AddRectFilled(pt(xx,yy),pt(xx+cell,yy+ht),mix(p.card,p.primaryContainer,a),14);
        if(ImGui::IsItemHovered())d->AddRectFilled(pt(xx,yy),pt(xx+cell,yy+ht),p.hover,14);
        d->PushClipRect(pt(xx+5,yy),pt(xx+cell-5,yy+ht),true);
        float fs=std::min(13.f,(cell-16)/std::max(1.f,tw(presets[page][i],13))*13);
        centered(d,xx,yy+17,cell,presets[page][i],mix(p.text,p.onContainer,a),fs);
        if(a>.05f){ImU32 c=alpha(p.blue,a);d->AddLine(pt(xx+cell-16,yy+8),pt(xx+cell-13,yy+11),c,1.5f);d->AddLine(pt(xx+cell-13,yy+11),pt(xx+cell-8,yy+5),c,1.5f);}
        d->PopClipRect();ImGui::PopID();
    }
    float end=22+((6+cols-1)/cols)*(ht+gap);
    text(d,o.x+2,o.y+end+3,"仅本地预设选择",p.muted,11);
    ImGui::SetCursorScreenPos(pt(o.x+1,o.y+end+23));ImGui::Dummy(pt(1,1));
    if(ImGui::IsWindowHovered()&&ImGui::IsMouseDragging(0,6)&&!ImGui::IsAnyItemActive())ImGui::SetScrollY(ImGui::GetScrollY()-ImGui::GetIO().MouseDelta.y);
    s.bodyScroll=ImGui::GetScrollY();s.bodyMax=ImGui::GetScrollMaxY();
    ImGui::EndChild();
}
inline void musicContent(State& s,const Palette& p,float x,float y,float w,float h){
    if(h<40)return;
    ImGui::SetCursorScreenPos(pt(x,y));ImGui::BeginChild("##music",pt(w,h),ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar);
    auto* d=ImGui::GetWindowDrawList();ImVec2 o=ImGui::GetCursorScreenPos();
    float xx=o.x,yy=o.y,ww=w-2;
    float button=56,field=std::max(40.f,ww-button-6);
    d->AddRectFilled(pt(xx,yy),pt(xx+field,yy+32),p.card,16);
    d->AddCircle(pt(xx+10,yy+14),4,p.muted,16,1.3f);d->AddLine(pt(xx+13,yy+17),pt(xx+17,yy+21),p.muted,1.3f);
    d->PushClipRect(pt(xx+20,yy),pt(xx+field-4,yy+32),true);
    text(d,xx+20,yy+9,s.search[0]?s.search:"搜索歌曲或歌手",s.search[0]?p.text:p.muted,12);d->PopClipRect();
#ifndef RAIN_NATIVE
    if(!s.detail&&yy>=y&&yy+32<=y+h){s.searchX=xx;s.searchY=yy;s.searchW=field;s.searchH=32;}
#else
    if(hit("##music-input",xx,yy,field,32))ImGui::OpenPopup("##music-keyboard");
    if(ImGui::BeginPopup("##music-keyboard")){
        ImGui::InputText("##keyword",s.search,sizeof(s.search));
        const char* keys[]={"QWERTYUIOP","ASDFGHJKL","ZXCVBNM"};
        for(auto row:keys)for(int j=0;row[j];j++){if(j)ImGui::SameLine();char k[]={row[j],0};if(ImGui::Button(k)){size_t n=std::strlen(s.search);if(n+1<sizeof(s.search)){s.search[n]=row[j];s.search[n+1]=0;}}}
        if(ImGui::Button("清空"))s.search[0]=0;ImGui::SameLine();if(ImGui::Button("完成"))ImGui::CloseCurrentPopup();ImGui::EndPopup();
    }
#endif
    if(pill(d,p,"##music-search","搜索",xx+field+6,yy,button,32,true)&&s.search[0])s.musicAction=1;
    yy+=42;
    float side=std::clamp(ww*.34f,58.f,136.f),cy=yy+side*.5f,cx=xx+side*.5f;
    if(s.playing)s.discAngle=std::fmod(s.discAngle+ImGui::GetIO().DeltaTime*.65f,6.2831853f);
    d->AddCircleFilled(pt(cx,cy),side*.49f,p.primaryContainer,64);
    d->AddCircle(pt(cx,cy),side*.43f,p.outline,64,1);
    if(s.coverReady&&s.cover){
        float r=side*.43f;
        constexpr int segments=64;
        d->PushTextureID(s.cover);d->PrimReserve(segments*3,segments*3);
        for(int i=0;i<segments;i++){
            float a=i*6.2831853f/segments,b=(i+1)*6.2831853f/segments;
            d->PrimVtx(pt(cx,cy),pt(.5f,.5f),IM_COL32_WHITE);
            d->PrimVtx(pt(cx+r*std::cos(a),cy+r*std::sin(a)),pt(.5f+.5f*std::cos(a-s.discAngle),.5f+.5f*std::sin(a-s.discAngle)),IM_COL32_WHITE);
            d->PrimVtx(pt(cx+r*std::cos(b),cy+r*std::sin(b)),pt(.5f+.5f*std::cos(b-s.discAngle),.5f+.5f*std::sin(b-s.discAngle)),IM_COL32_WHITE);
        }
        d->PopTextureID();
    }else icon(d,8,cx-17,cy-17,34,1.f,p.blue);
    d->AddLine(pt(cx+std::cos(s.discAngle)*side*.37f,cy+std::sin(s.discAngle)*side*.37f),pt(cx+std::cos(s.discAngle)*side*.47f,cy+std::sin(s.discAngle)*side*.47f),p.blue,2);
    float tx=xx+side+12,twid=std::max(1.f,ww-side-12);
    d->PushClipRect(pt(tx,yy),pt(tx+twid,yy+side),true);
    text(d,tx,yy+2,s.title[0]?s.title:"未播放",p.text,16);
    text(d,tx,yy+23,s.artist[0]?s.artist:"QQ 音乐",p.muted,11);
    for(int i=0;i<3;i++)if(s.lyric[i][0])text(d,tx,yy+42+i*16,s.lyric[i],i==1?p.blue:p.muted,i==1?13:11);
    d->PopClipRect();
    yy+=side+10;
    d->AddRectFilled(pt(xx+2,yy),pt(xx+ww-2,yy+5),p.track,2.5f);
    if(s.progress>0)d->AddRectFilled(pt(xx+2,yy),pt(xx+2+(ww-4)*std::clamp(s.progress,0.f,1.f),yy+5),p.blue,2.5f);
    text(d,xx+2,yy+9,s.timeLabel,p.muted,10);yy+=26;
    float cw=(ww-12)/3;
    if(pill(d,p,"##prev","上一首",xx,yy,cw,34))s.musicAction=3;
    if(pill(d,p,"##play",s.playing?"暂停":"播放",xx+cw+6,yy,cw,34,true))s.musicAction=2;
    if(pill(d,p,"##next","下一首",xx+2*(cw+6),yy,cw,34))s.musicAction=4;
    yy+=42;
    if(s.musicStatus[0]){d->PushClipRect(pt(xx,yy),pt(xx+ww,yy+21),true);text(d,xx+2,yy+1,s.musicStatus,p.muted,11);d->PopClipRect();yy+=24;}
    text(d,xx+2,yy,"搜索结果",p.muted,12);yy+=20;
    if(!s.songCount){text(d,xx+2,yy,"暂无结果",p.muted,12);yy+=25;}
    for(int i=0;i<s.songCount&&i<5;i++){
        ImGui::PushID(i);
        if(hit("##song",xx,yy,ww,40)){s.musicIndex=i;s.musicAction=5;}
        d->AddRectFilled(pt(xx,yy),pt(xx+ww,yy+38),i==s.musicIndex&&s.title[0]?p.primaryContainer:p.card,12);
        d->PushClipRect(pt(xx+8,yy),pt(xx+ww-18,yy+38),true);
        text(d,xx+10,yy+5,s.songs[i].title,p.text,12);text(d,xx+10,yy+21,s.songs[i].artist,p.muted,10);d->PopClipRect();
        chevron(d,xx+ww-10,yy+19,p.muted);yy+=44;ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(pt(xx+1,yy+4));ImGui::Dummy(pt(1,1));
    s.bodyScroll=ImGui::GetScrollY();s.bodyMax=ImGui::GetScrollMaxY();
    if(ImGui::IsWindowHovered()&&ImGui::IsMouseDragging(0,6)&&!ImGui::IsAnyItemActive())ImGui::SetScrollY(ImGui::GetScrollY()-ImGui::GetIO().MouseDelta.y);
    ImGui::EndChild();
}
inline void utilityPopup(State& s,const Palette& p,float x,float y,float w){
    if(s.detail==0)return;
    ImGui::SetNextWindowPos(pt(x+w*.5f,y+42),ImGuiCond_Appearing,pt(.5f,0));
    ImGui::SetNextWindowSize(pt(std::min(260.f,w-20),0),ImGuiCond_Always);
    if(s.detail==1){
        if(ImGui::BeginPopup("##account-new")){
            ImGui::TextUnformatted("Rain");ImGui::TextUnformatted("本地账户");ImGui::Spacing();
            ImGui::TextUnformatted("未接入账户验证");
            if(ImGui::Button("关闭",pt(-1,32)))ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }else s.detail=0;
    }else{
        if(ImGui::BeginPopup("##settings-new")){
            ImGui::TextUnformatted("设置");ImGui::Spacing();
            const char* themes[]={"浅色","深色","自动"};
            for(int i=0;i<3;i++){if(i)ImGui::SameLine();if(ImGui::Button(themes[i]))s.appearance=i;}
            ImGui::Spacing();ImGui::TextUnformatted("音乐接口");
            if(ImGui::Button("配置服务地址",pt(-1,32)))s.musicAction=6;
            if(ImGui::Button("完成",pt(-1,32)))ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }else s.detail=0;
    }
}
inline int draw(State& s,float x,float y,float w,float h){
    float dt=ImGui::GetIO().DeltaTime;
    s.shade=s.themeMotion.step(s.isDark()?1.f:0.f,dt,.30f);
    for(int i=0;i<6;i++)s.accentWeights[i]=s.accentMotion[i].step(s.accent==i?1.f:0.f,dt,.30f);
    s.workspaceFade=std::min(1.f,s.workspaceFade+dt/.22f);s.fade=motion::out(s.workspaceFade);
    s.searchW=s.searchH=0;s.bodyScroll=s.bodyMax=0;
    Palette p=palette(s);auto* d=ImGui::GetWindowDrawList();
    float top=44,rail=w>=620?88.f:68.f,navY=y+top+6,step=std::clamp((h-top-54.f)/3.f,38.f,52.f);
    ImGui::PushStyleColor(ImGuiCol_PopupBg,p.content);
    ImGui::PushStyleColor(ImGuiCol_Text,p.text);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,p.primaryContainer);
    ImGui::PushStyleColor(ImGuiCol_Button,p.card);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,p.primaryContainer);
    d->PushClipRectFullScreen();
    d->AddRectFilled(pt(x,y),pt(x+w,y+h),p.content,20);
    // 导航轨采用同一底色与内缩容器，避免旧界面的硬分割线。
    d->AddRectFilled(pt(x+7,y+top+3),pt(x+rail-3,y+h-8),p.card,18);
    d->PopClipRect();
    int action=toolbar(s,p,d,x,y,w);
    for(int i=0;i<3;i++){
        ImGui::PushID(i);float yy=navY+i*step;
        if(hit("##primary-nav",x+5,yy,rail-10,step-2))selectWorkspace(s,s.lastWorkspace[i]);
        float a=s.groupMotion[i].step(workspaceGroup(s.workspacePage)==i?1.f:0.f,dt,.22f);
        float iw=std::min(54.f,rail-18),ix=x+(rail-iw)*.5f;
        d->AddRectFilled(pt(ix,yy),pt(ix+iw,yy+28),alpha(p.primaryContainer,a),14);
        if(ImGui::IsItemHovered())d->AddRectFilled(pt(ix,yy),pt(ix+iw,yy+28),p.hover,14);
        icon(d,groupIcon[i],x+rail*.5f-10,yy+4,20,1.f,mix(p.muted,p.onContainer,a));
        centered(d,x,yy+29,rail,groupNames[i],mix(p.muted,p.onContainer,a),11);
        ImGui::PopID();
    }
    float auxY=y+h-39,auxW=(rail-12)*.5f;
    for(int i=0;i<2;i++){
        ImGui::PushID(i+10);float xx=x+6+i*auxW;
        bool clicked=hit("##utility",xx,auxY,auxW,34);
        if(ImGui::IsItemHovered())d->AddCircleFilled(pt(xx+auxW*.5f,auxY+14),13,p.hover,24);
        icon(d,i==0?4:11,xx+auxW*.5f-9,auxY+5,18,1.f,p.muted);
        ImGui::PopID();
        if(clicked){s.detail=i==0?2:1;ImGui::OpenPopup(i==0?"##settings-new":"##account-new");}
    }
    float bx=x+rail+16,bw=std::max(1.f,w-rail-32),by=y+top+7;
    int group=workspaceGroup(s.workspacePage);
    text(d,bx,by,groupNames[group],p.text,20);by+=30;
    if(group!=0){
        int count=groupCount[group],start=groupStart[group];float gap=6,th=30;
        // 六项分类在窄窗口固定为均衡两行，宽窗口才展开为一行。
        int cols=count==6?(bw>=426.f?6:3):3;
        if(bw<162.f)cols=count==6?2:1;
        float cell=(bw-gap*(cols-1))/cols;
        for(int i=0;i<count;i++){
            int page=start+i;float xx=bx+(i%cols)*(cell+gap),yy=by+(i/cols)*(th+gap);
            ImGui::PushID(page);
            if(hit("##secondary-nav",xx,yy,cell,th))selectWorkspace(s,page);
            float a=s.tabMotion[page].step(s.workspacePage==page?1.f:0.f,dt,.20f);
            d->AddRectFilled(pt(xx,yy),pt(xx+cell,yy+th),alpha(p.primaryContainer,a),15);
            d->AddRect(pt(xx+.5f,yy+.5f),pt(xx+cell-.5f,yy+th-.5f),alpha(p.line,1.f-a),14.5f,0,1.f);
            if(ImGui::IsItemHovered())d->AddRectFilled(pt(xx,yy),pt(xx+cell,yy+th),p.hover,15);
            centered(d,xx,yy+8,cell,workspaceNames[page],mix(p.muted,p.onContainer,a),12);
            ImGui::PopID();
        }
        by+=((count+cols-1)/cols)*(th+gap)+10;
        ImGui::PushID(s.workspacePage);presetContent(s,p,bx,by,bw,std::max(1.f,y+h-by-8));ImGui::PopID();
    }else musicContent(s,p,bx,by,bw,std::max(1.f,y+h-by-8));
    utilityPopup(s,p,x,y,w);
    ImGui::PopStyleColor(5);
    return action;
}
}
