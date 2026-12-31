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

        void show_background(bool show) noexcept;

        void show_border(bool show) noexcept;

        void set_round_background(bool round) noexcept;

        void set_surface_role(ui::surface_role role) noexcept;

        ui::surface_role surface_role() const noexcept;

        void on_draw(draw_context& ctx, visual_state state) const override;

    private:
        ui::surface_role m_role;
        bool             m_show_bg;
        bool             m_show_br;
        bool             m_round_bg;
    };

} // namespace tavros::ui
