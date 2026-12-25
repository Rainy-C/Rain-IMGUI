#pragma once
#include <linux/input.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include "imgui.h"

// 只读触屏输入，在渲染线程处理，不注入、转发或记录输入事件。
class RainTouch{
    int fd=-1,slot=0,slotBase=0,primary=-1;
    struct Finger{bool down=false,haveX=false,haveY=false;int x=0,y=0;};
    Finger fingers[32]{};
    input_absinfo ax{},ay{};
    bool pressed=false;
    void report(float w,float h,int orientation){
        if(primary>=0&&!fingers[primary].down)primary=-1;
        if(primary<0)for(int i=0;i<32;i++)if(fingers[i].down&&fingers[i].haveX&&fingers[i].haveY){primary=i;break;}
        auto& io=ImGui::GetIO();
        if(primary>=0){auto& f=fingers[primary];
            float u=std::clamp(float(f.x-ax.minimum)/std::max(1,ax.maximum-ax.minimum),0.f,1.f);
            float v=std::clamp(float(f.y-ay.minimum)/std::max(1,ay.maximum-ay.minimum),0.f,1.f);
            float x=u,y=v;switch(orientation){case 1:x=v;y=1-u;break;case 2:x=1-u;y=1-v;break;case 3:x=1-v;y=u;break;default:break;}
            io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);io.AddMousePosEvent(x*w,y*h);
            if(!pressed){io.AddMouseButtonEvent(0,true);pressed=true;}
        }else if(pressed){io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);io.AddMouseButtonEvent(0,false);pressed=false;}
    }
public:
    bool openDevice(){
        DIR* dir=opendir("/dev/input");if(!dir)return false;
        while(auto* item=readdir(dir)){
            if(std::strncmp(item->d_name,"event",5))continue;
            char path[256];std::snprintf(path,sizeof(path),"/dev/input/%s",item->d_name);
            int candidate=open(path,O_RDONLY|O_NONBLOCK|O_CLOEXEC);if(candidate<0)continue;
            input_absinfo sx{},sy{},sl{};unsigned char props[8]={};
            bool direct=ioctl(candidate,EVIOCGPROP(sizeof(props)),props)>=0&&(props[INPUT_PROP_DIRECT/8]&(1u<<(INPUT_PROP_DIRECT%8)));
            if(direct&&ioctl(candidate,EVIOCGABS(ABS_MT_POSITION_X),&sx)==0&&ioctl(candidate,EVIOCGABS(ABS_MT_POSITION_Y),&sy)==0&&ioctl(candidate,EVIOCGABS(ABS_MT_SLOT),&sl)==0){fd=candidate;ax=sx;ay=sy;slotBase=sl.minimum;break;}
            close(candidate);
        }
        closedir(dir);return fd>=0;
    }
    void poll(float w,float h,int orientation){
        if(fd<0)return;input_event events[128];ssize_t count;
        while((count=read(fd,events,sizeof(events)))>0){
            for(size_t i=0;i<size_t(count)/sizeof(input_event);++i){const auto& e=events[i];
                if(e.type==EV_ABS&&e.code==ABS_MT_SLOT){slot=e.value-slotBase;continue;}
                if(e.type==EV_ABS&&slot>=0&&slot<32){auto& f=fingers[slot];
                    if(e.code==ABS_MT_TRACKING_ID){f.down=e.value>=0;if(!f.down){f.haveX=f.haveY=false;}}
                    else if(e.code==ABS_MT_POSITION_X){f.x=e.value;f.haveX=true;}
                    else if(e.code==ABS_MT_POSITION_Y){f.y=e.value;f.haveY=true;}
                }
                if(e.type==EV_SYN&&e.code==SYN_REPORT)report(w,h,orientation);
                if(e.type==EV_SYN&&e.code==SYN_DROPPED){for(auto& f:fingers)f=Finger{};primary=-1;report(w,h,orientation);}
            }
        }
    }
    void closeDevice(){if(fd>=0){close(fd);fd=-1;}}
};
