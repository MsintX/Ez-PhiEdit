#pragma once
#include <cmath>
#include <array>
#include <utility>
#include <cstdint>
#include <string>
#include <vector>
namespace Ez::PhiEdit::Core
{
struct ValidationResult{bool valid{true};std::vector<std::string> errors;void Add(std::string e){valid=false;errors.push_back(std::move(e));}};
inline bool IsFinite(double v){return std::isfinite(v);}
inline bool IsSafeInteger(double v){return std::isfinite(v)&&std::floor(v)==v&&v>=-9007199254740991.0&&v<=9007199254740991.0;}
inline bool IsValidBpm(double v){return IsFinite(v)&&v>0.0;}
inline bool IsValidCoordinate(const std::array<double,2>& p){return IsFinite(p[0])&&IsFinite(p[1]);}
}
