#pragma once
#include <cstddef>
#include <functional>
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>
namespace Ez::PhiEdit::Core
{
class History
{
public:
 struct Entry{std::string label;std::function<void()> undo,redo;};
 explicit History(std::size_t capacity=500):capacity_(capacity){}
 void Push(Entry e){if(!e.undo||!e.redo)throw std::invalid_argument("History entry requires undo and redo");if(cursor_<entries_.size())entries_.erase(entries_.begin()+static_cast<std::ptrdiff_t>(cursor_),entries_.end());entries_.push_back(std::move(e));if(entries_.size()>capacity_)entries_.erase(entries_.begin());cursor_=entries_.size();}
 bool CanUndo()const noexcept{return cursor_>0;} bool CanRedo()const noexcept{return cursor_<entries_.size();}
 bool Undo(){if(!CanUndo())return false;entries_[--cursor_].undo();return true;}
 bool Redo(){if(!CanRedo())return false;entries_[cursor_++].redo();return true;}
 void Clear(){entries_.clear();cursor_=0;} std::size_t Size()const noexcept{return entries_.size();}
 std::size_t Cursor()const noexcept{return cursor_;}
 const std::string& UndoLabel()const{if(!CanUndo())throw std::out_of_range("No undo entry");return entries_[cursor_-1].label;}
 const std::string& RedoLabel()const{if(!CanRedo())throw std::out_of_range("No redo entry");return entries_[cursor_].label;}
private:std::vector<Entry> entries_;std::size_t cursor_{0},capacity_;
};
}
