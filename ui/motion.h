#pragma once
#include <algorithm>
#include <cmath>

namespace rain::motion {
inline float unit(float t){return std::clamp(t,0.f,1.f);}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float ease(float t){t=unit(t);return t*t*(3.f-2.f*t);}
inline float out(float t){t=1.f-unit(t);return 1.f-t*t*t;}
inline float spring(float t){t=unit(t);if(t>=1.f)return 1.f;return 1.f-std::exp(-7.f*t)*std::cos(11.f*t);}
struct Tween{
    float value=0,start=0,target=0,elapsed=0,duration=.2f;
    bool ready=false;
    float step(float to,float dt,float seconds,bool elastic=false){
        if(!ready){value=start=target=to;ready=true;elapsed=duration;return value;}
        if(std::abs(target-to)>.001f){start=value;target=to;elapsed=0;duration=seconds;}
        elapsed=std::min(duration,elapsed+dt);
        float p=duration>0?elapsed/duration:1;
        value=lerp(start,target,elastic?spring(p):ease(p));
        if(p>=1)value=target;
        return value;
    }
};
}
