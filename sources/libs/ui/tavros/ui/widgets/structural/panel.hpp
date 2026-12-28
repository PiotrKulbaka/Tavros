#pragma once

#include <tavros/ui/widgets/widget.hpp>

namespace tavros::ui
{

    /**
     * @brief Container with a background.
     */
    class panel : public widget
    {
    public:
        explicit panel() noexcept;
        ~panel() noexcept override = default;

        void set_surface_role(ui::surface_role role) noexcept;

        ui::surface_role surface_role() const noexcept;

        void on_draw(draw_context& ctx, visual_state state) const override;

    private:
        ui::surface_role m_role;
    };

} // namespace tavros::ui
