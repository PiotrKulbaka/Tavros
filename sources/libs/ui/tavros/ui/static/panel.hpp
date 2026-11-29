#pragma once

#include <tavros/renderer/text/rich_text.hpp>
#include <tavros/ui/view.hpp>
#include <tavros/ui/visual/layer.hpp>

namespace tavros::ui
{

    class panel_view : public view
    {
    public:
        panel_view(core::string_view name);
        ~panel_view() noexcept;

        void resolve(ui_context& ctx) override;

        math::vec2 measure(math::vec2 available_border_box_size) noexcept override;

        void update(float dt) override;

        void draw(ui_context& ctx) override;

    private:
        layer_t m_layer;
    };

} // namespace tavros::ui
