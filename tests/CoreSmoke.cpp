#include "Core/Easing.h"
#include <cassert>
#include <cmath>
#include <vector>

using namespace Ez::PhiEdit::Core;

int main()
{
    const Beats half{4, 1, 2};
    assert(std::abs(half.ToDouble() - 4.5) < 1e-9);
    assert(std::abs(NormalizeBeats({4, 2, 4}).ToDouble() - 4.5) < 1e-9);
    assert(std::abs(AddBeats({2, 1, 2}, {1, 1, 2}).ToDouble() - 4.0) < 1e-9);
    assert(CompareBeats({3, 0, 1}, {2, 2, 2}) == 0);
    assert(std::abs(ParseBeats("4:1/2").ToDouble() - 4.5) < 1e-9);
    assert(std::abs(ParseBeats("-1:1/2").ToDouble() + 1.5) < 1e-9);

    const std::vector<BPM> bpms{{120.0, {0, 0, 1}}, {60.0, {4, 0, 1}}};
    assert(std::abs(BeatsToSeconds(bpms, {4, 1, 2}) - 2.5) < 1e-9);
    assert(std::abs(SecondsToBeats(bpms, 2.5) - 4.5) < 1e-9);

    assert(std::abs(EvaluateEasing(EasingType::Linear, 0.0)) < 1e-9);
    assert(std::abs(EvaluateEasing(EasingType::Linear, 1.0) - 1.0) < 1e-9);
    assert(std::abs(CubicBezierEase({0.0, 0.0, 1.0, 1.0}, 0.5) - 0.5) < 1e-4);

    Note note;
    note.cachedStartSeconds = 10.0;
    assert(note.Hit(10.0) == "SUCCESS");
    assert(note.GetJudgement() == "perfect");
    note.Unhit();
    note.isFake = NoteFake::Fake;
    assert(note.Hit(10.0) == "FAKE");

    Chart chart;
    chart.BPMList = bpms;
    chart.judgeLineList.emplace_back();
    chart.judgeLineList.front().notes.push_back(note);
    chart.CalculateSeconds();
    assert(std::abs(chart.judgeLineList.front().notes.front().cachedStartSeconds) < 1e-9);
    return 0;
}
