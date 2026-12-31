#pragma once

#include <tavros/ui/widgets/structural/panel.hpp>
#include <tavros/ui/widgets/display/label.hpp>
#include <tavros/ui/widgets/display/icon_view.hpp>

namespace tavros::ui
{

    /// @brief Panel with an icon and a label. Purely visual, the icon is hidden by default.
    class labeled_icon : public panel
    {
    public:
        labeled_icon();
        ~labeled_icon() noexcept override = default;

        void set_text(core::string_view text);

        [[nodiscard]] core::string_view text() const noexcept;

        [[nodiscard]] icon_view& icon() noexcept;

        [[nodiscard]] const icon_view& icon() const noexcept;

        [[nodiscard]] ui::label& label() noexcept;

        [[nodiscard]] const ui::label& label() const noexcept;

        void set_content_flow(content_flow flow) noexcept;

        [[nodiscard]] content_flow flow() const noexcept;

    private:
        icon_view m_icon;
        ui::label m_label;
    };

} // namespace tavros::ui
