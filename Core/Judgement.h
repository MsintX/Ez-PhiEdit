#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Core
{
    enum class JudgementGrade { None, Perfect, Good, Bad, Miss, Fake, AlreadyHit };
    struct JudgementNote final
    {
        std::int32_t type{1};
        double startSeconds{0.0}, endSeconds{0.0};
        bool fake{false}, judged{false}, holdCompleted{false};
    };
    struct JudgementStats final
    {
        std::uint32_t perfect{0}, good{0}, bad{0}, miss{0}, fake{0};
    };
    struct JudgementResult final
    {
        JudgementGrade grade{JudgementGrade::None};
        std::size_t noteIndex{static_cast<std::size_t>(-1)};
        double deltaSeconds{0.0};
    };

    inline JudgementGrade JudgeDelta(std::int32_t type,double targetSeconds,double hitSeconds)
    {
        const double delta=targetSeconds-hitSeconds;
        double perfect=.08,good=.16,bad=.18;
        if(type==2){perfect=.08;good=.16;bad=.16;}
        else if(type==3||type==4){perfect=.18;good=.18;bad=.18;}
        const double d=std::abs(delta);
        if(d<=perfect)return JudgementGrade::Perfect;
        if(d<=good)return JudgementGrade::Good;
        if(d<=bad)return JudgementGrade::Bad;
        return JudgementGrade::None;
    }

    class JudgementEngine final
    {
    public:
        void Reset(std::vector<JudgementNote> notes){m_notes=std::move(notes);m_stats={};}
        const JudgementStats& Stats() const noexcept{return m_stats;}
        const std::vector<JudgementNote>& Notes() const noexcept{return m_notes;}

        JudgementResult HitNearest(double seconds)
        {
            JudgementResult result;
            double best=std::numeric_limits<double>::max();
            for(std::size_t i=0;i<m_notes.size();++i){
                auto& note=m_notes[i];
                if(note.judged||note.fake)continue;
                const double delta=std::abs(note.startSeconds-seconds);
                if(delta<best&&JudgeDelta(note.type,note.startSeconds,seconds)!=JudgementGrade::None){
                    best=delta;result.noteIndex=i;result.deltaSeconds=note.startSeconds-seconds;
                    result.grade=JudgeDelta(note.type,note.startSeconds,seconds);
                }
            }
            if(result.noteIndex!=static_cast<std::size_t>(-1)){
                m_notes[result.noteIndex].judged=true;
                Count(result.grade);
                if(m_notes[result.noteIndex].type!=2)m_notes[result.noteIndex].holdCompleted=true;
            }
            return result;
        }

        void Tick(double seconds,bool autoplay)
        {
            for(auto& note:m_notes){
                if(note.judged)continue;
                if(autoplay&&seconds>=note.startSeconds){
                    note.judged=true;Count(JudgementGrade::Perfect);
                    if(note.type!=2||seconds>=note.endSeconds)note.holdCompleted=true;
                }else if(!autoplay&&seconds>note.startSeconds+.18){
                    note.judged=true;Count(JudgementGrade::Miss);
                }
                if(note.type==2&&note.judged&&seconds>=note.endSeconds)note.holdCompleted=true;
            }
        }
        void ResetJudgements(){for(auto& n:m_notes){n.judged=false;n.holdCompleted=false;}m_stats={};}
    private:
        std::vector<JudgementNote> m_notes;
        JudgementStats m_stats;
        void Count(JudgementGrade grade){
            switch(grade){case JudgementGrade::Perfect:++m_stats.perfect;break;case JudgementGrade::Good:++m_stats.good;break;
            case JudgementGrade::Bad:++m_stats.bad;break;case JudgementGrade::Miss:++m_stats.miss;break;case JudgementGrade::Fake:++m_stats.fake;break;default:break;}
        }
    };
}
