#pragma once
#include "Easing.h"
#include "RpeModel.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Core
{
    inline double EvaluateEventProgress(const Event<double>& event, double seconds)
    {
        if (seconds <= event.cachedStartSeconds) return 0.0;
        if (seconds >= event.cachedEndSeconds) return 1.0;
        const double duration = event.cachedEndSeconds - event.cachedStartSeconds;
        if (duration <= 0.0) return 1.0;
        double t = (seconds - event.cachedStartSeconds) / duration;
        if (event.bezier == Bezier::On) return CubicBezierEase(event.bezierPoints, t);
        const double left = std::clamp(event.easingLeft, 0.0, 1.0);
        const double right = std::clamp(event.easingRight, left + 1e-9, 1.0);
        const double a = EvaluateEasing(event.easingType, left);
        const double b = EvaluateEasing(event.easingType, right);
        const double delta = b - a;
        if (std::abs(delta) < 1e-12) return t;
        return (EvaluateEasing(event.easingType, t * (right-left) + left) - a) / delta;
    }

    inline double InterpolateNumberEventValue(const Event<double>& event, double seconds)
    {
        if (seconds <= event.cachedStartSeconds) return event.start;
        if (seconds >= event.cachedEndSeconds) return event.end;
        return event.start + (event.end-event.start)*EvaluateEventProgress(event, seconds);
    }

    inline Color InterpolateColorEventValue(const Event<Color>& event, double seconds)
    {
        if (seconds <= event.cachedStartSeconds) return event.start;
        if (seconds >= event.cachedEndSeconds) return event.end;
        Event<double> channel = {};
        channel.bezier=event.bezier; channel.bezierPoints=event.bezierPoints;
        channel.easingLeft=event.easingLeft; channel.easingRight=event.easingRight;
        channel.easingType=event.easingType;
        channel.cachedStartSeconds=event.cachedStartSeconds; channel.cachedEndSeconds=event.cachedEndSeconds;
        Color result{};
        for(std::size_t i=0;i<3;++i){channel.start=event.start[i];channel.end=event.end[i];result[i]=InterpolateNumberEventValue(channel,seconds);}
        return result;
    }

    inline std::string InterpolateTextEventValue(const Event<std::string>& event, double seconds)
    {
        auto strip=[](std::string s){const auto p=s.find("%P%");if(p!=std::string::npos)s.erase(p,3);return s;};
        if(seconds<=event.cachedStartSeconds)return strip(event.start);
        if(seconds>=event.cachedEndSeconds)return strip(event.end);
        const auto& a=event.start; const auto& b=event.end;
        if(a.starts_with(b)||b.starts_with(a)){
            Event<double> length={}; length.bezier=event.bezier;length.bezierPoints=event.bezierPoints;
            length.easingLeft=event.easingLeft;length.easingRight=event.easingRight;length.easingType=event.easingType;
            length.cachedStartSeconds=event.cachedStartSeconds;length.cachedEndSeconds=event.cachedEndSeconds;
            length.start=static_cast<double>(a.size());length.end=static_cast<double>(b.size());
            const auto n=static_cast<std::size_t>(std::max(0.0,std::round(InterpolateNumberEventValue(length,seconds))));
            return a.size()>b.size()?a.substr(0,n):b.substr(0,n);
        }
        if(a.find("%P%")!=std::string::npos||b.find("%P%")!=std::string::npos){
            auto parse=[](const std::string& s){try{return std::stod(s);}catch(...){return 0.0;}};
            Event<double> number={};number.bezier=event.bezier;number.bezierPoints=event.bezierPoints;
            number.easingLeft=event.easingLeft;number.easingRight=event.easingRight;number.easingType=event.easingType;
            number.cachedStartSeconds=event.cachedStartSeconds;number.cachedEndSeconds=event.cachedEndSeconds;
            number.start=parse(a);number.end=parse(b);const double v=InterpolateNumberEventValue(number,seconds);
            return std::abs(v-std::round(v))<1e-9?std::to_string(static_cast<long long>(std::llround(v))):std::to_string(v);
        }
        return a;
    }

    template<class T>
    inline std::size_t FindLastEventIndex(const std::vector<Event<T>>& events,double seconds)
    {
        std::size_t lo=0,hi=events.size();
        while(lo<hi){const auto mid=lo+(hi-lo)/2;if(events[mid].cachedStartSeconds<=seconds)lo=mid+1;else hi=mid;}
        while(lo>0){--lo;if(!events[lo].isDisabled)return lo;}
        return static_cast<std::size_t>(-1);
    }
}
