#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace tavros::ui
{

    /// Number with range, precision and step. Knows nothing about rendering and input.
    class numeric_value
    {
    public:
        double get() const noexcept
        {
            return m_value;
        }

        double step() const noexcept
        {
            return m_step;
        }

        void set_range(double min, double max) noexcept
        {
            m_min = std::min(min, max);
            m_max = std::max(min, max);
            m_value = clamp(m_value);
        }

        /// Digits after the decimal point, 0 for integers
        void set_precision(int digits) noexcept
        {
            m_precision = std::clamp(digits, 0, 10);
        }

        void set_step(double step) noexcept
        {
            m_step = std::abs(step);
        }

        double clamp(double v) const noexcept
        {
            return std::clamp(v, m_min, m_max);
        }

        /// Keeps the exact value (only clamped). @return true if the value has changed
        bool set(double v) noexcept
        {
            if (!std::isfinite(v)) {
                return false;
            }

            v = clamp(v);
            if (v == 0.0) {
                v = 0.0; // drops the sign of -0.0
            }

            const bool changed = v != m_value;
            m_value = v;
            return changed;
        }

        /// Rounds to the precision, used for changes made by the user
        bool set_rounded(double v) noexcept
        {
            const double scale = std::pow(10.0, m_precision);
            const double scaled = v * scale;
            return set(std::isfinite(scaled) ? std::round(scaled) / scale : v);
        }

        /// Rounds to a multiple of the step
        bool set_snapped(double v) noexcept
        {
            return set_rounded(m_step > 0.0 ? std::round(v / m_step) * m_step : v);
        }

        std::string format() const
        {
            char       buffer[384];
            const auto result = std::to_chars(buffer, buffer + sizeof(buffer), m_value, std::chars_format::fixed, m_precision);

            std::string text(buffer, result.ptr);

            // "-0.00" -> "0.00"
            if (!text.empty() && text.front() == '-' && text.find_first_not_of("-0.") == std::string::npos) {
                text.erase(0, 1);
            }

            return text;
        }

        /// Accepts both '.' and ',' as the decimal separator
        static std::optional<double> parse(std::string_view str)
        {
            const auto first = str.find_first_not_of(' ');
            if (first == std::string_view::npos) {
                return std::nullopt;
            }

            std::string text(str.substr(first, str.find_last_not_of(' ') - first + 1));
            std::replace(text.begin(), text.end(), ',', '.');

            const char* begin = text.data();
            const char* end = begin + text.size();

            if (text.size() > 1 && text[0] == '+' && text[1] != '-') {
                ++begin; // from_chars does not accept '+'
            }

            double     value = 0.0;
            const auto result = std::from_chars(begin, end, value);

            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(value)) {
                return std::nullopt;
            }

            return value;
        }

    private:
        double m_value = 0.0;
        double m_min = std::numeric_limits<double>::lowest();
        double m_max = std::numeric_limits<double>::max();
        double m_step = 0.1;
        int    m_precision = 2;
    };

} // namespace tavros::ui
