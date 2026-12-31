#include <tavros/ui/utils/numeric_value.hpp>

#include <tavros/core/debug/assert.hpp>
#include <tavros/core/fixed_string.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>

namespace tavros::ui
{

    namespace
    {
        constexpr size_t k_buffer_size = 512;
        constexpr int32  k_step_digits = 15;
        constexpr int32  k_max_precision = 20;

        /// Rounds to the precision (negative means no rounding) and clamps to the range. value is not NaN
        double corrected(double value, double min, double max, int32 precision) noexcept
        {
            if (precision >= 0 && std::isfinite(value)) {
                core::fixed_string<k_buffer_size> buf;
                const auto              res = std::to_chars(buf.begin(), buf.end(), value, std::chars_format::fixed, precision);
                //TAV_ASSERT(res.ec == std::errc{});
                std::from_chars(buf.begin(), res.ptr, value);
            }
            value = std::clamp(value, min, max);
            return value == 0.0 ? 0.0 : value;
        }

        /// The number is out of the double range because it is too close to zero
        bool is_underflow(core::string_view str) noexcept
        {
            if (str.find("e-") != core::string_view::npos || str.find("E-") != core::string_view::npos) {
                return true;
            }
            const auto digit = str.find_first_not_of("-0");
            return digit != core::string_view::npos && str[digit] == '.';
        }
    } // namespace

    bool numeric_value::set_value(double val) noexcept
    {
        if (std::isnan(val)) {
            return false;
        }
        val = corrected(val, m_min, m_max, m_precision);
        if (val == m_value) {
            return false;
        }
        m_value = val;
        return true;
    }

    double numeric_value::value() const noexcept
    {
        return m_value;
    }

    void numeric_value::set_range(double min, double max) noexcept
    {
        if (std::isnan(min) || std::isnan(max)) {
            return;
        }
        m_min = std::min(min, max);
        m_max = std::max(min, max);
        set_value(m_value);
    }

    double numeric_value::min() const noexcept
    {
        return m_min;
    }

    double numeric_value::max() const noexcept
    {
        return m_max;
    }

    void numeric_value::set_step(double step) noexcept
    {
        if (step > 0.0) {
            m_step = step;
        }
    }

    double numeric_value::step() const noexcept
    {
        return m_step;
    }

    void numeric_value::set_precision(int32 digits) noexcept
    {
        m_precision = std::clamp(digits, -1, k_max_precision);
        set_value(m_value);
    }

    int32 numeric_value::precision() const noexcept
    {
        return m_precision;
    }

    bool numeric_value::step_by(int64 count) noexcept
    {
        double next = m_value + m_step * static_cast<double>(count);
        return set_value(corrected(next, m_min, m_max, m_precision));
    }

    bool numeric_value::parse(core::string_view text, double& out) const
    {
        const auto first = text.find_first_not_of(" \t");
        if (first == core::string_view::npos) {
            return false;
        }
        text = text.substr(first, text.find_last_not_of(" \t") - first + 1);

        if (text.front() == '+') { // from_chars does not accept it
            text.remove_prefix(1);
            if (text.empty() || text.front() == '-' || text.front() == '+') {
                return false;
            }
        }

        core::string str(text.data(), text.size());
        std::replace(str.begin(), str.end(), ',', '.');

        double     value = 0.0;
        const auto end = str.data() + str.size();
        const auto res = std::from_chars(str.data(), end, value);

        if (res.ec == std::errc::invalid_argument || res.ptr != end) {
            return false;
        }

        if (res.ec == std::errc::result_out_of_range) {
            if (is_underflow({str.data(), str.size()})) {
                value = 0.0;
            } else {
                value = str.front() == '-' ? m_min : m_max;
            }
        } else if (!std::isfinite(value)) {
            return false; // "inf", "nan"
        }

        out = corrected(value, m_min, m_max, m_precision);
        return true;
    }

    core::string numeric_value::format() const
    {
        core::fixed_string<k_buffer_size> buf;
        if (m_precision < 0) {
            const auto res = std::to_chars(buf.begin(), buf.end(), m_value);
            TAV_ASSERT(res.ec == std::errc{});
            return core::string(buf.begin(), static_cast<size_t>(res.ptr - buf.begin()));
        } else {
            const auto res = std::to_chars(buf.begin(), buf.end(), m_value, std::chars_format::fixed, m_precision);
            TAV_ASSERT(res.ec == std::errc{});
            return core::string(buf.begin(), static_cast<size_t>(res.ptr - buf.begin()));
        }
        
    }

} // namespace tavros::ui
