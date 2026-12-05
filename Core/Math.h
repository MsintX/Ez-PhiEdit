#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
#include <random>
#include <sstream>
#include <iomanip>
namespace Ez::PhiEdit::Core::Math
{
inline constexpr double DegToRad=3.14159265358979323846/180.0;
inline constexpr double RadToDeg=180.0/3.14159265358979323846;
struct Point { double x{},y{}; };
inline Point MoveAndRotate(double x1,double y1,double dir,double x2,double y2) {
 const double dx=std::cos(dir*DegToRad),dy=-std::sin(dir*DegToRad);
 return {x1+x2*dx+y2*(-dy),y1+x2*dy+y2*dx};
}
inline Point InverseMoveAndRotate(double x1,double y1,double dir,double xf,double yf) {
 const double dx=xf-x1,dy=yf-y1,c=std::cos(dir*DegToRad),s=std::sin(dir*DegToRad);
 return {dx*c-dy*s,dx*s+dy*c};
}
inline Point Pole(double x,double y,double theta,double r){return MoveAndRotate(x,y,theta,r,0);}
inline double Mod(double x,double y){if(y==0)throw std::domain_error("modulo by zero");return std::fmod(std::fmod(x,y)+y,y);}
inline double Average(const std::vector<double>& a){if(a.empty())throw std::invalid_argument("average of empty array");double s=0;for(auto x:a)s+=x;return s/a.size();}
inline double Distance(double x1,double y1,double x2,double y2){return std::hypot(x2-x1,y2-y1);}
inline std::int64_t Gcd(std::int64_t a,std::int64_t b){return std::gcd(a,b);}
inline std::int64_t Lcm(std::int64_t a,std::int64_t b){return std::lcm(a,b);}
inline double Round(double v,int digits=0){const double p=std::pow(10.0,digits);return std::round(v*p)/p;}
inline bool Between(double n,double a,double b){return n>=std::min(a,b)&&n<=std::max(a,b);}
inline std::string FormatDecimal(double n,int precision){if(n==0)return "0";std::ostringstream s;s<<std::fixed<<std::setprecision(precision)<<n;auto v=s.str();while(!v.empty()&&v.back()=='0')v.pop_back();if(!v.empty()&&v.back()=='.')v.pop_back();return v;}
inline std::uint32_t HashCode(const std::string& s){std::uint32_t h=0;for(unsigned char c:s)h=(h<<5)-h+c;return h;}
inline std::vector<double> RandomNumbers(std::size_t count,std::uint32_t seed,double min=0,double max=1){
 constexpr std::uint64_t mul=9301,inc=49297,mod=233280;std::vector<double> r;r.reserve(count);
 for(std::size_t i=0;i<count;++i){seed=static_cast<std::uint32_t>((static_cast<std::uint64_t>(seed)*mul+inc)%mod);r.push_back(min+static_cast<double>(seed)/mod*(max-min));}return r;
}
inline std::string FormatTime(double sec){
 if(sec<60)return FormatDecimal(sec,1)+"秒";
 auto s=static_cast<std::uint64_t>(std::max(0.0,sec));const auto d=s/86400,h=s/3600%24,m=s/60%60,ss=s%60;
 std::string r;if(d)r+=std::to_string(d)+"天";if(h||d)r+=std::to_string(h)+"小时";if(m||h||d)r+=std::to_string(m)+"分钟";r+=std::to_string(ss)+"秒";return r;
}
}
