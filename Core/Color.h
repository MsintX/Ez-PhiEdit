#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <sstream>
#include <iomanip>
namespace Ez::PhiEdit::Core
{
using RGBColor=std::array<double,3>; using RGBAColor=std::array<double,4>;
inline std::string ColorToString(const RGBColor& c){return "rgb("+std::to_string(c[0])+","+std::to_string(c[1])+","+std::to_string(c[2])+")";}
inline std::string ColorToString(const RGBAColor& c){return "rgba("+std::to_string(c[0])+","+std::to_string(c[1])+","+std::to_string(c[2])+","+std::to_string(c[3])+")";}
inline std::optional<RGBColor> ParseRGBColor(const std::string& s){
 try{if(!s.empty()&&s[0]=='#'){if(s.size()!=7)return std::nullopt;return RGBColor{static_cast<double>(std::stoul(s.substr(1,2),nullptr,16)),static_cast<double>(std::stoul(s.substr(3,2),nullptr,16)),static_cast<double>(std::stoul(s.substr(5,2),nullptr,16))};}
 std::istringstream in(s);RGBColor c{};char a,b;if(!(in>>c[0]>>a>>c[1]>>b>>c[2])||a!=','||b!=',')return std::nullopt;return c;}catch(...){return std::nullopt;}
}
inline std::string ColorToHex(const RGBColor& c){std::ostringstream s;s<<'#'<<std::hex<<std::setfill('0')<<std::setw(2)<<static_cast<int>(c[0])<<std::setw(2)<<static_cast<int>(c[1])<<std::setw(2)<<static_cast<int>(c[2]);return s.str();}
inline RGBColor InvertColor(const RGBColor& c){return {255-c[0],255-c[1],255-c[2]};}
inline bool EqualColor(const RGBColor& a,const RGBColor& b){return a==b;}
inline RGBAColor RGBToRGBA(const RGBColor& c,double alpha){return {c[0],c[1],c[2],alpha};}
inline RGBColor RGBFromRGBA(const RGBAColor& c){return {c[0],c[1],c[2]};}
}
