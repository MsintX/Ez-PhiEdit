#pragma once
#include "Beats.h"
#include <cstdint>
#include <set>
#include <vector>
namespace Ez::PhiEdit::Core {
struct NoteAddress final{std::uint32_t line{0},note{0};friend bool operator==(NoteAddress const&,NoteAddress const&)=default;friend bool operator<(NoteAddress const&a,NoteAddress const&b){return a.line<b.line||(a.line==b.line&&a.note<b.note);}};
class MultiSelection final{
 std::set<NoteAddress> m_items;
public:void Clear(){m_items.clear();}bool Contains(NoteAddress a)const{return m_items.contains(a);}void Toggle(NoteAddress a){if(!m_items.erase(a))m_items.insert(a);}void Add(NoteAddress a){m_items.insert(a);}void Remove(NoteAddress a){m_items.erase(a);}const std::set<NoteAddress>& Items()const{return m_items;}std::size_t Size()const{return m_items.size();}
 void NormalizeAfterDelete(std::uint32_t line,std::uint32_t note){std::set<NoteAddress> n;for(auto a:m_items){if(a.line==line){if(a.note==note)continue;if(a.note>note)--a.note;}n.insert(a);}m_items.swap(n);}
 void RemoveLine(std::uint32_t line){std::set<NoteAddress> n;for(auto a:m_items){if(a.line==line)continue;if(a.line>line)--a.line;n.insert(a);}m_items.swap(n);}
};
struct ClipboardItem final{winrt::Windows::Data::Json::JsonObject value{nullptr};double startBeat{0},endBeat{0};};
class RelativeClipboard final{
 std::vector<ClipboardItem> m_items;double m_origin{0};
public:void Clear(){m_items.clear();m_origin=0;}bool Empty()const{return m_items.empty();}std::size_t Size()const{return m_items.size();}double Origin()const{return m_origin;}
 void Add(winrt::Windows::Data::Json::JsonObject const&v,double s,double e){if(m_items.empty()||s<m_origin)m_origin=s;m_items.push_back({v,s,e});}
 const std::vector<ClipboardItem>& Items()const{return m_items;}
 template<class F>void Paste(double target,F&&f)const{double d=target-m_origin;for(auto const&i:m_items)f(i.value,i.startBeat+d,i.endBeat+d);}
};
}
