#pragma once
/**
 * @license MIT
 * Ported from Phiedit-2573/src/tools/blockAreaGeometry.ts
 * Copyright © 2025 程序小袁_2573. All rights reserved.
 * RPE chart-space geometry (Y axis points upward).
 */
#include "Math.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <utility>
#include <vector>

namespace Ez::PhiEdit::Core
{
    struct Polygon final { std::vector<Math::Point> points; };

    struct BlockAreaGeometryEvent final
    {
        double cachedStartSeconds{}, start{}, end{};
        Math::Point anchor{};
        bool hasAnchor{ false }, isDisabled{ false };
        double transformStart{ std::numeric_limits<double>::quiet_NaN() };
        double transformEnd{ std::numeric_limits<double>::quiet_NaN() };
        std::function<double(double)> sampler;
    };

    enum class BlockAreaChannel { ScaleX, ScaleY, Rotate };

    inline double SignedPolygonArea(Polygon const& p)
    {
        double a = 0;
        for (std::size_t i = 0; i < p.points.size(); ++i) {
            auto const& x = p.points[i]; auto const& y = p.points[(i + 1) % p.points.size()];
            a += x.x * y.y - y.x * x.y;
        }
        return a * .5;
    }
    inline double PolygonArea(Polygon const& p) { return std::abs(SignedPolygonArea(p)); }

    inline Math::Point RotateAround(Math::Point p, Math::Point anchor, double degrees)
    {
        const double r = degrees * Math::DegToRad, c = std::cos(r), s = std::sin(r);
        const double x = p.x - anchor.x, y = p.y - anchor.y;
        return { anchor.x + x*c - y*s, anchor.y + x*s + y*c };
    }

    inline std::pair<double,double> BlockAreaEventSegment(BlockAreaGeometryEvent const& e)
    {
        return { std::isfinite(e.transformStart) ? e.transformStart : e.start,
                 std::isfinite(e.transformEnd) ? e.transformEnd : e.end };
    }

    inline void ApplyBlockAreaChannelStep(Math::Point& p, BlockAreaChannel channel,
        double from, double to, Math::Point anchor)
    {
        if (channel == BlockAreaChannel::Rotate) { p = RotateAround(p, anchor, to-from); return; }
        double ratio = from == 0 ? 1 : to/from;
        if (!std::isfinite(ratio)) ratio = 1;
        if (channel == BlockAreaChannel::ScaleX) p.x = anchor.x + (p.x-anchor.x)*ratio;
        else p.y = anchor.y + (p.y-anchor.y)*ratio;
    }

    inline void AccumulateBlockAreaChannel(Math::Point& p, BlockAreaChannel channel,
        std::vector<BlockAreaGeometryEvent> const& events, double seconds, Math::Point fallbackAnchor)
    {
        int current = -1;
        for (std::size_t i=0; i<events.size(); ++i)
            if (!events[i].isDisabled && events[i].cachedStartSeconds <= seconds) current = static_cast<int>(i);
        if (current < 0) return;
        BlockAreaGeometryEvent const* previous = nullptr;
        std::pair<double,double> prev{};
        for (int i=0; i<=current; ++i) {
            auto const& e = events[static_cast<std::size_t>(i)];
            if (e.isDisabled) continue;
            auto segment = BlockAreaEventSegment(e);
            if (previous) {
                Math::Point anchor = previous->hasAnchor ? previous->anchor : fallbackAnchor;
                ApplyBlockAreaChannelStep(p, channel, prev.first, prev.second, anchor);
                ApplyBlockAreaChannelStep(p, channel, prev.second, segment.first, anchor);
            }
            previous = &e; prev = segment;
        }
        if (previous) {
            Math::Point anchor = previous->hasAnchor ? previous->anchor : fallbackAnchor;
            double value = previous->sampler ? previous->sampler(seconds) : previous->end;
            ApplyBlockAreaChannelStep(p, channel, prev.first, value, anchor);
        }
    }

    inline std::array<Math::Point,4> GetBlockAreaCorners(double seconds, Math::Point baseCenter,
        Math::Point halfSize, Math::Point position, double radians, Math::Point scale,
        std::vector<BlockAreaGeometryEvent> const& scaleX,
        std::vector<BlockAreaGeometryEvent> const& scaleY,
        std::vector<BlockAreaGeometryEvent> const& rotate)
    {
        Math::Point trajectory = baseCenter;
        AccumulateBlockAreaChannel(trajectory, BlockAreaChannel::ScaleX, scaleX, seconds, baseCenter);
        AccumulateBlockAreaChannel(trajectory, BlockAreaChannel::ScaleY, scaleY, seconds, baseCenter);
        AccumulateBlockAreaChannel(trajectory, BlockAreaChannel::Rotate, rotate, seconds, baseCenter);
        const double c=std::cos(radians), s=std::sin(radians);
        const double ox=position.x-baseCenter.x, oy=position.y-baseCenter.y;
        const std::array<Math::Point,4> local{{{-halfSize.x,halfSize.y},{halfSize.x,halfSize.y},
            {halfSize.x,-halfSize.y},{-halfSize.x,-halfSize.y}}};
        std::array<Math::Point,4> out{};
        for(std::size_t i=0;i<4;++i) {
            auto p=local[i];
            out[i]={trajectory.x+ox+p.x*scale.x*c+p.y*scale.y*s,
                    trajectory.y+oy-p.x*scale.x*s+p.y*scale.y*c};
        }
        return out;
    }

    inline Polygon TransformBlockAreaRectangle(Math::Point bl, Math::Point tr, Math::Point center, Math::Point scale, double rotation)
    {
        Polygon p{{bl,{tr.x,bl.y},tr,{bl.x,tr.y}}};
        for(auto& v:p.points) {
            v={center.x+(v.x-center.x)*scale.x,center.y+(v.y-center.y)*scale.y};
            v=RotateAround(v,center,rotation);
        }
        return p;
    }

    inline bool PointOnSegment(Math::Point p, Math::Point a, Math::Point b, double eps=1e-9)
    {
        const double cross=(b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
        return std::abs(cross)<=eps && p.x>=std::min(a.x,b.x)-eps && p.x<=std::max(a.x,b.x)+eps &&
            p.y>=std::min(a.y,b.y)-eps && p.y<=std::max(a.y,b.y)+eps;
    }
    inline bool PointInPolygon(Polygon const& poly, Math::Point p)
    {
        auto const& v=poly.points; if(v.size()<3 || PolygonArea(poly)<=1e-9)return false;
        bool inside=false;
        for(std::size_t i=0,j=v.size()-1;i<v.size();j=i++) {
            auto const& a=v[j]; auto const& b=v[i];
            if(PointOnSegment(p,a,b))return true;
            if((a.y>p.y)!=(b.y>p.y) && p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x)inside=!inside;
        }
        return inside;
    }
    inline Polygon IntersectConvexPolygons(Polygon const& subject, Polygon const& clip)
    {
        Polygon out=subject; if(subject.points.size()<3||clip.points.size()<3)return{};
        const double sign=SignedPolygonArea(clip)>=0?1.0:-1.0;
        constexpr double eps=1e-10;
        for(std::size_t edge=0;edge<clip.points.size()&&!out.points.empty();++edge) {
            Math::Point a=clip.points[edge],b=clip.points[(edge+1)%clip.points.size()];
            auto side=[&](Math::Point p){return sign*((b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x));};
            auto input=std::move(out.points);out.points.clear();Math::Point prev=input.back();double ps=side(prev);
            for(Math::Point cur:input) {
                double cs=side(cur);bool pi=ps>=-eps,ci=cs>=-eps;
                if(pi!=ci) {double d=ps-cs;if(std::abs(d)>eps){double t=ps/d;out.points.push_back({prev.x+(cur.x-prev.x)*t,prev.y+(cur.y-prev.y)*t});}}
                if(ci)out.points.push_back(cur);prev=cur;ps=cs;
            }
        }
        if(PolygonArea(out)<=1e-9)return{};return out;
    }
    inline bool PolygonsIntersect(Polygon const& a, Polygon const& b)
    { return !IntersectConvexPolygons(a,b).points.empty(); }
    inline bool IsPointInConvexQuad(Math::Point p, std::array<Math::Point,4> const& q)
    {
        int sign=0;
        for(std::size_t i=0;i<4;++i) {
            auto a=q[i],b=q[(i+1)%4];double cross=(b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
            if(std::abs(cross)<=1e-12)continue;int s=cross>0?1:-1;
            if(sign&&sign!=s)return false;sign=s;
        }
        return sign!=0;
    }
}
