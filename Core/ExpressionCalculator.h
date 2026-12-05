#pragma once
#include <cmath>
#include <cctype>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <utility>
namespace Ez::PhiEdit::Core
{
class ExpressionCalculator
{
public:
 using Variables=std::unordered_map<std::string,double>;
 using Functions=std::unordered_map<std::string,std::function<double(const std::vector<double>&)>>;
 ExpressionCalculator(Variables variables={},Functions functions={}):variables_(std::move(variables)),functions_(std::move(functions)){
  functions_.try_emplace("abs",[](auto&a){arity(a,1);return std::abs(a[0]);});
  functions_.try_emplace("sqrt",[](auto&a){arity(a,1);return std::sqrt(a[0]);});
  functions_.try_emplace("sin",[](auto&a){arity(a,1);return std::sin(a[0]);});
  functions_.try_emplace("cos",[](auto&a){arity(a,1);return std::cos(a[0]);});
  functions_.try_emplace("tan",[](auto&a){arity(a,1);return std::tan(a[0]);});
  functions_.try_emplace("min",[](auto&a){if(a.empty())throw std::runtime_error("min requires arguments");double v=a[0];for(double x:a)v=std::min(v,x);return v;});
  functions_.try_emplace("max",[](auto&a){if(a.empty())throw std::runtime_error("max requires arguments");double v=a[0];for(double x:a)v=std::max(v,x);return v;});
 }
 double Calculate(std::string_view expression){source_=expression;pos_=0;const double v=ParseExpression(0);Skip();if(pos_!=source_.size())throw std::runtime_error("Unexpected token");return v;}
private:
 static void arity(const std::vector<double>&a,std::size_t n){if(a.size()!=n)throw std::runtime_error("Incorrect function argument count");}
 std::string_view source_;std::size_t pos_{};Variables variables_;Functions functions_;
 void Skip(){while(pos_<source_.size()&&std::isspace(static_cast<unsigned char>(source_[pos_])))++pos_;}
 bool Eat(char c){Skip();if(pos_<source_.size()&&source_[pos_]==c){++pos_;return true;}return false;}
 double ParseExpression(int minPrecedence){
  double left=ParseUnary();
  while(true){Skip();if(pos_>=source_.size())break;char op=source_[pos_];int p=(op=='+'||op=='-')?1:(op=='*'||op=='/'||op=='%')?2:op=='^'?3:-1;if(p<minPrecedence)break;++pos_;double right=ParseExpression(p+(op=='^'?0:1));
   switch(op){case '+':left+=right;break;case '-':left-=right;break;case '*':left*=right;break;case '/':if(right==0)throw std::domain_error("Division by zero");left/=right;break;case '%':if(right==0)throw std::domain_error("Modulo by zero");left=std::fmod(left,right);break;case '^':left=std::pow(left,right);break;}
  }return left;
 }
 double ParseUnary(){if(Eat('+'))return ParseUnary();if(Eat('-'))return -ParseUnary();return ParsePrimary();}
 double ParsePrimary(){
  Skip();if(Eat('(')){double v=ParseExpression(0);if(!Eat(')'))throw std::runtime_error("Missing closing parenthesis");return v;}
  if(pos_>=source_.size())throw std::runtime_error("Unexpected end of expression");
  if(std::isdigit(static_cast<unsigned char>(source_[pos_]))||source_[pos_]=='.'){
   std::string tail(source_.substr(pos_));std::size_t used=0;double v=std::stod(tail,&used);pos_+=used;return v;
  }
  if(std::isalpha(static_cast<unsigned char>(source_[pos_]))||source_[pos_]=='_'||source_[pos_]=='$'){
   auto start=pos_++;while(pos_<source_.size()&&(std::isalnum(static_cast<unsigned char>(source_[pos_]))||source_[pos_]=='_'||source_[pos_]=='$'))++pos_;
   std::string name(source_.substr(start,pos_-start));if(name=="pi"||name=="PI")return 3.14159265358979323846;if(name=="e")return 2.71828182845904523536;
   if(Eat('(')){std::vector<double> args;if(!Eat(')')){do{args.push_back(ParseExpression(0));}while(Eat(','));if(!Eat(')'))throw std::runtime_error("Missing function closing parenthesis");}auto f=functions_.find(name);if(f==functions_.end())throw std::runtime_error("Unknown function: "+name);return f->second(args);}
   auto it=variables_.find(name);if(it==variables_.end())throw std::runtime_error("Undefined variable: "+name);return it->second;
  }
  throw std::runtime_error("Invalid expression token");
 }
};
}
