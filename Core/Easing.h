#pragma once

#include "RpeModel.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Ez::PhiEdit::Core
{
    inline double EvaluateEasing(EasingType type, double t)
    {
        constexpr double pi = 3.14159265358979323846;
        switch (type)
        {
        case EasingType::Linear: return t;
        case EasingType::OutSine: return std::sin(t*pi/2);
        case EasingType::InSine: return 1-std::cos(t*pi/2);
        case EasingType::OutQuad: return 1-(t-1)*(t-1);
        case EasingType::InQuad: return t*t;
        case EasingType::IOSine: return (1-std::cos(pi*t))/2;
        case EasingType::IOQuad: { double x=t*2; return (x<1 ? x*x : -((x-2)*(x-2)-2))/2; }
        case EasingType::OutCubic: return 1+std::pow(t-1,3);
        case EasingType::InCubic: return t*t*t;
        case EasingType::OutQuart: return 1-std::pow(t-1,4);
        case EasingType::InQuart: return std::pow(t,4);
        case EasingType::IOCubic: { double x=t*2; return (x<1 ? x*x*x : std::pow(x-2,3)+2)/2; }
        case EasingType::IOQuart: { double x=t*2; return (x<1 ? std::pow(x,4) : -(std::pow(x-2,4)-2))/2; }
        case EasingType::OutQuint: return 1+std::pow(t-1,5);
        case EasingType::InQuint: return std::pow(t,5);
        case EasingType::OutExpo: return 1-std::pow(2.0,-10*t);
        case EasingType::InExpo: return std::pow(2.0,10*(t-1));
        case EasingType::OutCirc: return std::sqrt(std::max(0.0,1-(t-1)*(t-1)));
        case EasingType::InCirc: return 1-std::sqrt(std::max(0.0,1-t*t));
        case EasingType::OutBack: return (2.70158*t-1)*std::pow(t-1,2)+1;
        case EasingType::InBack: return (2.70158*t-1.70158)*t*t;
        case EasingType::IOCirc: { double x=t*2; return (x<1 ? 1-std::sqrt(std::max(0.0,1-x*x)) : std::sqrt(std::max(0.0,1-(x-2)*(x-2)))+1)/2; }
        case EasingType::IOBack: return t<.5 ? (14.379638*t-5.189819)*t*t : (14.379638*t-9.189819)*std::pow(t-1,2)+1;
        case EasingType::OutElastic: return 1-std::pow(2.0,-10*t)*std::cos(t*pi/.15);
        case EasingType::InElastic: return std::pow(2.0,10*(t-1))*std::cos((t-1)*pi/.15);
        case EasingType::OutBounce: { double x=t*11; return (x<4 ? x*x : x<8 ? (x-6)*(x-6)+12 : x<10 ? (x-9)*(x-9)+15 : (x-10.5)*(x-10.5)+15.75)/16; }
        case EasingType::InBounce: return 1-EvaluateEasing(EasingType::OutBounce,1-t);
        case EasingType::IOBounce: return t<.5 ? (1-EvaluateEasing(EasingType::OutBounce,1-2*t))/2 : (1+EvaluateEasing(EasingType::OutBounce,2*t-1))/2;
        case EasingType::IOElastic: return t<.5 ? std::pow(2.0,20*t-11)*std::sin((160*t+1)*pi/18) : 1-std::pow(2.0,9-20*t)*std::sin((160*t+1)*pi/18);
        default: throw std::invalid_argument("Unknown RPE easing type.");
        }
    }

    inline double GetEasingValue(EasingType type, double startT, double endT, double start, double end, double t)
    {
        if (endT == startT) return end;
        const double normalized = (t-startT)/(endT-startT);
        return start+(end-start)*EvaluateEasing(type,normalized);
    }

    inline double CubicBezierCoordinate(double t, double p1, double p2)
    {
        const double u=1-t;
        return 3*u*u*t*p1+3*u*t*t*p2+t*t*t;
    }

    inline double CubicBezierEase(const BezierPoints& points, double x)
    {
        x=std::clamp(x,0.0,1.0);
        double low=0.0, high=1.0, t=.5;
        for (int i=0;i<20;++i)
        {
            t=(low+high)/2;
            const double current=CubicBezierCoordinate(t,points[0],points[2]);
            if (std::abs(current-x)<1e-6) break;
            if (current<x) low=t; else high=t;
        }
        return CubicBezierCoordinate(t,points[1],points[3]);
    }
}
