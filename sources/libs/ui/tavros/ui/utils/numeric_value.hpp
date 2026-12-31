#pragma once

#include <tavros/core/types.hpp>
#include <tavros/core/string.hpp>

namespace tavros::ui
{

    /// @brief A double with a range, a step and a precision.
    class numeric_value
    {
    public:
        bool set_value(double val) noexcept;

        /// @brief Returns the current value.
        double value() const noexcept;

        /// @brief Sets the range and corrects the value. NaN is ignored.
        void set_range(double min, double max) noexcept;

        /// @brief Returns the lower bound.
        double min() const noexcept;

        /// @brief Returns the upper bound.
        double max() const noexcept;

        /// @brief Sets the step, non-positive values are ignored.
        void set_step(double step) noexcept;

        /// @brief Returns the step.
        double step() const noexcept;

        /// @brief Sets the digits after the point, negative means the shortest form.
        void set_precision(int32 digits) noexcept;

        /// @brief Returns the precision, negative means the shortest form.
        int32 precision() const noexcept;

        /// @brief Moves the value by count steps. Returns true if it changed.
        bool step_by(int64 count) noexcept;

        /// @brief Parses the text without changing the value.
        bool parse(core::string_view text, double& out) const;

        /// @brief Returns the value as a text.
        core::string format() const;

    private:
        double m_value = 0.0;
        double m_min = std::numeric_limits<double>::lowest();
        double m_max = std::numeric_limits<double>::max();
        double m_step = 1.0;
        int32  m_precision = -1;
    };

} // namespace tavros::ui
