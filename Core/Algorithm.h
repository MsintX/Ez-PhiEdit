#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>
namespace Ez::PhiEdit::Core
{
template<class Container,class T,class Compare>
auto InsertSorted(Container& c,T&& value,Compare compare){auto it=std::lower_bound(c.begin(),c.end(),value,compare);return c.insert(it,std::forward<T>(value));}
template<class Container,class T,class Compare>
auto BinarySearch(const Container& c,const T& value,Compare compare){return std::lower_bound(c.begin(),c.end(),value,compare);}
template<class T,class Compare>
std::size_t FindLastIndex(const std::vector<T>& c,double value,Compare key){
 std::size_t lo=0,hi=c.size();while(lo<hi){auto mid=lo+(hi-lo)/2;if(key(c[mid])<=value)lo=mid+1;else hi=mid;}return lo==0?static_cast<std::size_t>(-1):lo-1;
}
template<class T> void MoveRange(std::vector<T>& values,std::size_t from,std::size_t to){
 if(from>=values.size()||to>=values.size())throw std::out_of_range("MoveRange index");if(from==to)return;
 T v=std::move(values[from]);values.erase(values.begin()+static_cast<std::ptrdiff_t>(from));values.insert(values.begin()+static_cast<std::ptrdiff_t>(to),std::move(v));
}
template<class T> void RemoveAt(std::vector<T>& values,std::size_t index){if(index>=values.size())throw std::out_of_range("RemoveAt index");values.erase(values.begin()+static_cast<std::ptrdiff_t>(index));}
}
