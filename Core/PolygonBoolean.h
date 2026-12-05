#pragma once
#include "BlockAreaGeometry.h"
#include "../ThirdParty/Clipper2/clipper2/clipper.engine.h"
#include <cmath>
#include <cstdint>
#include <vector>

namespace Ez::PhiEdit::Core::PolygonBoolean
{
    using namespace Clipper2Lib;
    inline constexpr double CoordinateScale=1000000.0;
    inline Paths64 ToPaths(std::vector<Polygon> const&polygons){
        Paths64 result;result.reserve(polygons.size());
        for(auto const&polygon:polygons){if(polygon.points.size()<3)continue;Path64 path;path.reserve(polygon.points.size());
            for(auto const&p:polygon.points)path.emplace_back(static_cast<std::int64_t>(std::llround(p.x*CoordinateScale)),static_cast<std::int64_t>(std::llround(p.y*CoordinateScale)));
            result.push_back(std::move(path));}
        return result;
    }
    inline std::vector<Polygon> FromPaths(Paths64 const&paths){
        std::vector<Polygon> result;result.reserve(paths.size());
        for(auto const&path:paths){if(path.size()<3)continue;Polygon polygon;polygon.points.reserve(path.size());
            for(auto const&p:path)polygon.points.push_back({static_cast<double>(p.x)/CoordinateScale,static_cast<double>(p.y)/CoordinateScale});
            result.push_back(std::move(polygon));}
        return result;
    }
    inline std::vector<Polygon> Execute(ClipType operation,std::vector<Polygon> const&subjects,std::vector<Polygon> const&clips={},FillRule rule=FillRule::NonZero){
        Clipper64 engine;auto s=ToPaths(subjects),c=ToPaths(clips);if(!s.empty())engine.AddSubject(s);if(!c.empty())engine.AddClip(c);
        Paths64 output;if(!engine.Execute(operation,rule,output))return{};return FromPaths(output);
    }
    inline std::vector<Polygon> Union(std::vector<Polygon> const&polygons,FillRule rule=FillRule::NonZero){return Execute(ClipType::Union,polygons,{},rule);}
    inline std::vector<Polygon> Intersect(std::vector<Polygon> const&subjects,std::vector<Polygon> const&clips,FillRule rule=FillRule::NonZero){return Execute(ClipType::Intersection,subjects,clips,rule);}
    inline std::vector<Polygon> Difference(std::vector<Polygon> const&subjects,std::vector<Polygon> const&clips,FillRule rule=FillRule::NonZero){return Execute(ClipType::Difference,subjects,clips,rule);}
    inline std::vector<Polygon> Xor(std::vector<Polygon> const&subjects,std::vector<Polygon> const&clips,FillRule rule=FillRule::NonZero){return Execute(ClipType::Xor,subjects,clips,rule);}
}
