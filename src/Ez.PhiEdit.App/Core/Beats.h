#pragma once

#include <cstdint>
#include <stdexcept>

namespace Ez::PhiEdit::Core
{
    // RPE uses [integer part, numerator, denominator] to represent beat positions.
    // Keep this representation intact instead of converting chart positions to seconds.
    struct Beats final
    {
        std::int64_t integer{ 0 };
        std::int64_t numerator{ 0 };
        std::int64_t denominator{ 1 };

        constexpr Beats() noexcept = default;

        constexpr Beats(
            std::int64_t integerPart,
            std::int64_t numeratorPart,
            std::int64_t denominatorPart) noexcept
            : integer(integerPart),
              numerator(numeratorPart),
              denominator(denominatorPart)
        {
        }

        [[nodiscard]] constexpr bool IsValid() const noexcept
        {
            return denominator != 0;
        }

        [[nodiscard]] double ToDouble() const
        {
            if (!IsValid())
            {
                throw std::domain_error("A beat denominator cannot be zero.");
            }

            return static_cast<double>(integer)
                + static_cast<double>(numerator) / static_cast<double>(denominator);
        }
    };
}
