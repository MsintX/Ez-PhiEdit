#pragma once
#include <cstdint>
#include <algorithm>
#include <utility>
#include <functional>
#include <unordered_map>
#include <vector>
namespace Ez::PhiEdit::Core
{
template<class... Args> class EventEmitter
{
 using Handler=std::function<void(Args...)>;
 struct Slot{std::uint64_t id;Handler handler;};
 std::unordered_map<std::uint64_t,std::vector<Slot>> slots_;std::uint64_t next_{1};
public:
 std::uint64_t On(std::uint64_t event,Handler h){auto id=next_++;slots_[event].push_back({id,std::move(h)});return id;}
 bool Off(std::uint64_t event,std::uint64_t id){auto it=slots_.find(event);if(it==slots_.end())return false;auto& v=it->second;auto old=v.size();v.erase(std::remove_if(v.begin(),v.end(),[&](const Slot&s){return s.id==id;}),v.end());return old!=v.size();}
 void Emit(std::uint64_t event,Args... args){auto it=slots_.find(event);if(it==slots_.end())return;auto copy=it->second;for(auto& s:copy)s.handler(args...);}
 void Clear(){slots_.clear();}
};
}
