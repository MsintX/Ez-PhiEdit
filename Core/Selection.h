#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
namespace Ez::PhiEdit::Core
{
template<class T> class Selection
{
 std::vector<T*> selected_;
public:
 bool Contains(const T* p)const{return std::find(selected_.begin(),selected_.end(),p)!=selected_.end();}
 void Add(T* p){if(p&&!Contains(p))selected_.push_back(p);}
 void Remove(T* p){selected_.erase(std::remove(selected_.begin(),selected_.end(),p),selected_.end());}
 void Toggle(T* p){if(Contains(p))Remove(p);else Add(p);}
 void Clear(){selected_.clear();}
 std::size_t Size()const noexcept{return selected_.size();}
 const std::vector<T*>& Items()const noexcept{return selected_;}
};
}
