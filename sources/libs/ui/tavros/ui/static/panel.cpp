#include <tavros/ui/static/panel.hpp>

namespace tavros::ui
{

    namespace
    {
        // ------------------------------------------------------------ dim helpers

        constexpr dim_t u_abs(float v) noexcept
        {
            return {v, unit_type::abs};
        }
        constexpr dim_t u_border(float v) noexcept
        {
            return {v, unit_type::border};
        }
        constexpr dim_t u_margin(float v) noexcept
        {
            return {v, unit_type::margin};
        }

        // ------------------------------------------------------------ space
        // Всё, что нужно, чтобы превратить dim_t в числа: боксы элемента (абсолютные,
        // в UI-пространстве) и размеры по осям в виде unit_refs.

        struct space_t
        {
            geometry::aabb2 margin;
            geometry::aabb2 border;
            geometry::aabb2 padding;
            geometry::aabb2 content;

            unit_refs2_t refs;     // x: ширины боксов, y: высоты боксов
            unit_refs_t  refs_min; // min(ширина, высота), для радиусов и толщин
        };

        space_t make_space(const view& v) noexcept
        {
            space_t s;
            s.margin = v.margin_box();
            s.border = v.border_box();
            s.padding = v.padding_box();
            s.content = v.content_box();

            s.refs.x = {s.margin.width(), s.border.width(), s.padding.width(), s.content.width()};
            s.refs.y = {s.margin.height(), s.border.height(), s.padding.height(), s.content.height()};

            s.refs_min = {
                std::min(s.refs.x.margin, s.refs.y.margin),
                std::min(s.refs.x.border, s.refs.y.border),
                std::min(s.refs.x.padding, s.refs.y.padding),
                std::min(s.refs.x.content, s.refs.y.content)
            };
            return s;
        }

        /// Начало координат для единицы. abs отсчитывается от левого верхнего угла border box.
        float origin(const space_t& s, unit_type u, bool is_x) noexcept
        {
            switch (u) {
            case unit_type::abs:
            case unit_type::border:
                return is_x ? s.border.left : s.border.top;
            case unit_type::margin:
                return is_x ? s.margin.left : s.margin.top;
            case unit_type::padding:
                return is_x ? s.padding.left : s.padding.top;
            case unit_type::content:
                return is_x ? s.content.left : s.content.top;
            }
            return 0.0f;
        }

        /// Позиция: начало бокса + величина.
        math::vec2 resolve_pos(dim2_t d, const space_t& s) noexcept
        {
            return math::vec2(
                origin(s, d.x.u, true) + resolve_dim(d.x, s.refs.x),
                origin(s, d.y.u, false) + resolve_dim(d.y, s.refs.y)
            );
        }

        /// Протяжённость: только величина.
        math::vec2 resolve_size(dim2_t d, const space_t& s) noexcept
        {
            return resolve_dim2(d, s.refs);
        }

        // ------------------------------------------------------------ shape

        /// Фигура в абсолютных числах, готовая для вызова рендерера.
        struct shape_geo_t
        {
            shape_type        type = shape_type::none;
            math::vec2        center;
            math::vec2        half_x;
            math::vec2        half_y;
            geometry::radius4 radius;
            math::vec2        from;
            math::vec2        to;
            float             thickness = 0.0f;
            float             dash = 0.0f;
            float             gap = 0.0f;
        };

        math::vec2 rotated(math::vec2 v, math::angle a) noexcept
        {
            const float c = std::cos(a.radians());
            const float s = std::sin(a.radians());
            return math::vec2(v.x * c - v.y * s, v.x * s + v.y * c);
        }

        void set_oriented(shape_geo_t& g, math::vec2 center, math::vec2 half, math::angle rot) noexcept
        {
            g.center = center;
            g.half_x = rotated(math::vec2(half.x, 0.0f), rot);
            g.half_y = rotated(math::vec2(0.0f, half.y), rot);
        }

        shape_geo_t resolve_shape(const shape_t& s, const space_t& sp) noexcept
        {
            shape_geo_t g;
            g.type = s.type;

            switch (s.type) {
            case shape_type::line:
                g.from = resolve_pos(s.args[0], sp);
                g.to = resolve_pos(s.args[1], sp);
                g.thickness = resolve_dim(s.args[2].x, sp.refs_min);
                g.dash = resolve_dim(s.args[3].x, sp.refs_min);
                g.gap = resolve_dim(s.args[3].y, sp.refs_min);
                break;

            case shape_type::circle: {
                const auto  c = resolve_pos(s.args[0], sp);
                const float r = std::max(resolve_dim(s.args[1].x, sp.refs_min), 0.0f);
                set_oriented(g, c, math::vec2(r, r), s.rotation);
                g.radius = geometry::radius4{r, r, r, r};
                break;
            }

            case shape_type::rect: {
                const auto lt = resolve_pos(s.args[0], sp);
                const auto size = resolve_size(s.args[1], sp);
                const auto half = size * 0.5f;
                set_oriented(g, lt + half, half, s.rotation);

                // радиусы не больше половины меньшей стороны
                const float max_r = std::min(half.x, half.y);
                const auto  rad = [&](dim_t d) { return std::clamp(resolve_dim(d, sp.refs_min), 0.0f, max_r); };
                g.radius = geometry::radius4{rad(s.args[2].x), rad(s.args[2].y), rad(s.args[3].x), rad(s.args[3].y)};
                break;
            }

            case shape_type::none:
            case shape_type::superellipse: // пока не поддержано (в shape_t нет squash)
            case shape_type::sdf:          // пока не поддержано (нужна текстура из вызова)
            default:
                g.type = shape_type::none;
                break;
            }
            return g;
        }

        renderer::ui_draw_builder begin_shape(renderer::ui_renderer& r, const shape_geo_t& g) noexcept
        {
            if (g.type == shape_type::line) {
                return r.line(g.from, g.to, g.thickness, g.dash, g.gap);
            }
            return r.rect(g.center, g.half_x, g.half_y, g.radius);
        }

        void apply_cut(renderer::ui_draw_builder& b, const shape_geo_t& g) noexcept
        {
            switch (g.type) {
            case shape_type::line:
                static_cast<void>(b.cut_line(g.from, g.to, g.thickness, g.dash, g.gap));
                break;
            case shape_type::circle:
            case shape_type::rect:
                static_cast<void>(b.cut_rect(g.center, g.half_x, g.half_y, g.radius));
                break;
            default:
                break;
            }
        }

        // ------------------------------------------------------------ brush

        void apply_brush(renderer::ui_draw_builder& b, const brush_t& br, const space_t& sp) noexcept
        {
            const core::buffer_view<const color_stop_t> stops(br.stops, br.stop_count);

            switch (br.type) {
            case brush_type::solid:
                static_cast<void>(b.fill_color(br.stops[0].color));
                break;
            case brush_type::linear:
                static_cast<void>(b.fill_linear(
                    stops, resolve_pos(br.args[0], sp), resolve_pos(br.args[1], sp), br.repeat
                ));
                break;
            case brush_type::radial:
                static_cast<void>(b.fill_radial(
                    stops, resolve_pos(br.args[0], sp), resolve_dim(br.args[1].x, sp.refs_min), br.repeat
                ));
                break;
            case brush_type::conic:
                static_cast<void>(b.fill_conic(
                    stops,
                    resolve_pos(br.args[0], sp),
                    math::angle(br.args[1].x.v),
                    math::angle(br.args[1].y.v),
                    br.repeat
                ));
                break;
            case brush_type::none:
            default:
                break;
            }
        }

        // ------------------------------------------------------------ layer

        void draw_layer(renderer::ui_renderer& r, const layer_t& l, const space_t& sp) noexcept
        {
            const auto geo = resolve_shape(l.shape, sp);
            if (geo.type == shape_type::none) {
                return;
            }

            auto b = begin_shape(r, geo);
            apply_brush(b, l.brush, sp);
            static_cast<void>(b.z_order(l.z));
            apply_cut(b, resolve_shape(l.cut_shape, sp));
            b.draw();
        }

    } // namespace

    panel_view::panel_view(core::string_view name)
        : view(name)
    {
        // Фон: скруглённый прямоугольник на весь border box с вертикальным градиентом.
        m_layer.shape.type = shape_type::rect;
        m_layer.shape.args[0] = {u_border(0.1f), u_border(0.0f)}; // left top
        m_layer.shape.args[1] = {u_border(0.8f), u_border(1.0f)}; // width height
        m_layer.shape.args[2] = {u_abs(40.0f), u_abs(30.0f)};     // radius: top left, top right
        m_layer.shape.args[3] = {u_abs(20.0f), u_border(0.2f)};   // radius: bottom right, bottom left

                                                                  // m_layer.shape.rotation = math::angle(math::k_pi<float> / 7.0f);

        m_layer.brush.type = brush_type::linear;
        m_layer.brush.repeat = gradient_repeat_type::clamp;
        m_layer.brush.stop_count = 3;
        m_layer.brush.stops[0] = {0.0f, math::colors::k_red};   // Red
        m_layer.brush.stops[1] = {0.5f, math::colors::k_green}; // Green
        m_layer.brush.stops[2] = {1.0f, math::colors::k_blue};  // Blue
        m_layer.brush.args[0] = {u_abs(0.0f), u_border(0.0f)};  // from: верх
        m_layer.brush.args[1] = {u_abs(0.0f), u_border(1.0f)};  // to: низ
    }

    panel_view::~panel_view() noexcept
    {
    }

    void panel_view::resolve(ui_context& ctx)
    {
    }

    math::vec2 panel_view::measure(math::vec2 available_border_box_size) noexcept
    {
        // content box size (auto/fixed by axes, border + padding already subtracted)
        const auto content_avail = resolve_content_avail(available_border_box_size);

        // Converting measured content to the final border-box of the desired size + clamp
        return resolve_desired_size(content_avail);
    }

    void panel_view::update(float dt)
    {
        TAV_UNUSED(dt);
    }

    void panel_view::draw(ui_context& ctx)
    {
        draw_layer(ctx.ui_renderer(), m_layer, make_space(*this));

        view::draw(ctx);

        auto&      r = ctx.ui_renderer();
        const auto cb = content_box();

        // r.push_scissor_rect(cb);

        // draw layer here

        // r.pop_scissor_rect();
    }

} // namespace tavros::ui
