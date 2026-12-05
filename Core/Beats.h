#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Core
{
    // RPE beat representation: [integer part, numerator, denominator].
    struct Beats final
    {
        std::int64_t integer{0};
        std::int64_t numerator{0};
        std::int64_t denominator{1};

        constexpr Beats() noexcept = default;
        constexpr Beats(std::int64_t whole, std::int64_t num, std::int64_t den) noexcept
            : integer(whole), numerator(num), denominator(den) {}

        [[nodiscard]] constexpr bool IsValid() const noexcept { return denominator != 0; }
        [[nodiscard]] double ToDouble() const
        {
            if (!IsValid()) throw std::domain_error("RPE beat denominator cannot be zero.");
            return static_cast<double>(integer) + static_cast<double>(numerator) / static_cast<double>(denominator);
        }
    };

    inline constexpr Beats ZeroBeats{0, 0, 1};
    inline constexpr double DefaultBpm = 120.0;
    inline constexpr double MinutesToSeconds = 60.0;

    inline Beats NormalizeBeats(Beats value)
    {
        if (value.denominator == 0) value.denominator = 1;
        const auto decimal = static_cast<double>(value.integer) +
            static_cast<double>(value.numerator) / static_cast<double>(value.denominator);
        if (!std::isfinite(decimal)) return value;
        const auto whole = static_cast<std::int64_t>(std::floor(decimal));
        const auto fraction = decimal - static_cast<double>(whole);
        constexpr std::int64_t scale = 1000000;
        auto num = static_cast<std::int64_t>(std::llround(fraction * scale));
        auto den = scale;
        const auto gcd = std::gcd(std::abs(num), den);
        if (gcd != 0) { num /= gcd; den /= gcd; }
        if (num == den) return {whole + 1, 0, 1};
        return {whole, num, den};
    }

    inline double GetBeatsValue(const Beats& beats) { return beats.ToDouble(); }
    inline Beats ToBeats(double value)
    {
        if (!std::isfinite(value)) throw std::invalid_argument("Beat value must be finite.");
        const auto whole = static_cast<std::int64_t>(std::floor(value));
        constexpr std::int64_t scale = 1000000;
        auto num = static_cast<std::int64_t>(std::llround((value - whole) * scale));
        auto den = scale;
        const auto gcd = std::gcd(std::abs(num), den);
        if (gcd != 0) { num /= gcd; den /= gcd; }
        if (num == den) return {whole + 1, 0, 1};
        return {whole, num, den};
    }
    inline std::string FormatBeats(const Beats& value)
    {
        return std::to_string(value.integer) + ":" + std::to_string(value.numerator) + "/" + std::to_string(value.denominator);
    }
    inline Beats ParseBeats(const std::string& text)
    {
        try
        {
            const bool negative = !text.empty() && text.front() == '-';
            const std::string body = negative ? text.substr(1) : text;
            const auto first = body.find(':');
            const auto slash = body.find('/', first == std::string::npos ? 0 : first + 1);
            if (first == std::string::npos) return ToBeats(std::stod(text));
            auto whole = std::stoll(body.substr(0, first));
            auto num = std::stoll(body.substr(first + 1, slash - first - 1));
            const auto den = slash == std::string::npos ? 1 : std::stoll(body.substr(slash + 1));
            // Match the upstream parser: a leading minus applies to the whole mixed beat value.
            if (negative) { whole = -whole; num = -num; }
            return NormalizeBeats({whole, num, den});
        }
        catch (...) { return ZeroBeats; }
    }
    inline std::string DescribeBeats(const Beats& value)
    {
        if (value.numerator == 0) return std::to_string(value.integer) + "拍";
        return std::to_string(value.integer) + "又" + std::to_string(value.denominator) +
            "分之" + std::to_string(value.numerator) + "拍";
    }
    inline Beats AddBeats(const Beats& a, const Beats& b) { return ToBeats(a.ToDouble() + b.ToDouble()); }
    inline Beats SubBeats(const Beats& a, const Beats& b) { return ToBeats(a.ToDouble() - b.ToDouble()); }
    inline Beats MultiplyBeats(const Beats& a, double ratio) { return ToBeats(a.ToDouble() * ratio); }
    inline Beats DivideBeats(const Beats& a, double ratio)
    {
        if (ratio == 0.0) throw std::domain_error("Cannot divide beats by zero.");
        return ToBeats(a.ToDouble() / ratio);
    }
    inline double Divide2Beats(const Beats& a, const Beats& b)
    {
        if (b.ToDouble() == 0.0) throw std::domain_error("Cannot divide by zero beats.");
        return a.ToDouble() / b.ToDouble();
    }
    inline int CompareBeats(const Beats& a, const Beats& b) noexcept
    {
        const auto av = static_cast<long double>(a.integer) + static_cast<long double>(a.numerator) / (a.denominator == 0 ? 1 : a.denominator);
        const auto bv = static_cast<long double>(b.integer) + static_cast<long double>(b.numerator) / (b.denominator == 0 ? 1 : b.denominator);
        return av < bv ? -1 : av > bv ? 1 : 0;
    }

    struct BPM final
    {
        double bpm{DefaultBpm};
        Beats startTime{ZeroBeats};
        [[nodiscard]] Beats Time() const noexcept { return startTime; }
    };

    inline std::vector<BPM> NormalizeBpmList(std::vector<BPM> list)
    {
        std::stable_sort(list.begin(), list.end(), [](const BPM& a, const BPM& b) {
            return CompareBeats(a.startTime, b.startTime) < 0;
        });
        if (list.empty()) list.push_back({DefaultBpm, ZeroBeats});
        for (auto& item : list)
            if (!std::isfinite(item.bpm) || item.bpm <= 0.0) item.bpm = DefaultBpm;
        return list;
    }

    inline double BeatsToSeconds(const std::vector<BPM>& source, const Beats& beats)
    {
        const auto list = NormalizeBpmList(source);
        const double target = beats.ToDouble();
        double seconds = 0.0;
        for (std::size_t i = 0; i < list.size(); ++i)
        {
            const double begin = list[i].startTime.ToDouble();
            if (target <= begin) break;
            const double end = i + 1 < list.size()
                ? std::min(target, list[i + 1].startTime.ToDouble()) : target;
            if (end > begin) seconds += (end - begin) * MinutesToSeconds / list[i].bpm;
            if (target <= end) break;
        }
        return seconds;
    }

    // Mirrors the upstream API: the result is a numeric beat position, not a Beats tuple.
    inline double SecondsToBeats(const std::vector<BPM>& source, double seconds)
    {
        if (seconds <= 0.0) return 0.0;
        const auto list = NormalizeBpmList(source);
        double result = 0.0;
        double elapsed = 0.0;
        for (std::size_t i = 0; i < list.size(); ++i)
        {
            const double segmentBeats = i + 1 < list.size()
                ? std::max(0.0, list[i + 1].startTime.ToDouble() - list[i].startTime.ToDouble())
                : std::numeric_limits<double>::infinity();
            const double segmentSeconds = segmentBeats * MinutesToSeconds / list[i].bpm;
            const double remaining = seconds - elapsed;
            if (remaining <= segmentSeconds)
                return list[i].startTime.ToDouble() + remaining * list[i].bpm / MinutesToSeconds;
            if (std::isfinite(segmentBeats)) result = list[i + 1].startTime.ToDouble();
            elapsed += segmentSeconds;
        }
        return result;
    }
}
