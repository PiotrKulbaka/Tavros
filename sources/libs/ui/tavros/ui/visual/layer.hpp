#pragma once

#include <tavros/core/math.hpp>
#include <tavros/renderer/resource_manager.hpp>
#include <tavros/renderer/renderer/ui_renderer.hpp>

namespace tavros::ui
{

    enum class unit_type : uint8
    {
        abs = 0, // фиксированная величина (логические единицы UI)
        margin,  // доля margin box элемента
        border,  // доля border box элемента
        padding, // доля padding box элемента
        content, // доля content box элемента
    };

    struct dim_t
    {
        float     v = 0.0f;
        unit_type u = unit_type::abs;
    };

    struct unit_refs_t
    {
        float margin = 0.0f;
        float border = 0.0f;
        float padding = 0.0f;
        float content = 0.0f;
    };

    inline float resolve_dim(dim_t dim, unit_refs_t refs) noexcept
    {
        switch (dim.u) {
        case unit_type::abs:
            return dim.v;
        case unit_type::margin:
            return dim.v * refs.margin;
        case unit_type::border:
            return dim.v * refs.border;
        case unit_type::padding:
            return dim.v * refs.padding;
        case unit_type::content:
            return dim.v * refs.content;
        default:
            return 0.0f;
        }
    }


    struct dim2_t
    {
        dim_t x;
        dim_t y;
    };

    struct unit_refs2_t
    {
        unit_refs_t x;
        unit_refs_t y;
    };

    inline math::vec2 resolve_dim2(dim2_t dim, const unit_refs2_t& refs) noexcept
    {
        return math::vec2(resolve_dim(dim.x, refs.x), resolve_dim(dim.y, refs.y));
    }


    enum class shape_type : uint8
    {
        none,
        line,
        circle,
        rect,
        superellipse,
        sdf
    };

    struct shape_t
    {
        shape_type type = shape_type::none;

        float       sdf_pad_size = 1.0f; // only when type == shape_type::sdf
        math::angle rotation;
        math::vec4  atlas_rect;          // only when type == shape_type::sdf

        /**
         * @brief Параметры фигуры, зависящие от type.
         * line:
         *      args[0]:   from
         *      args[1]:   to
         *      args[2].x: thickness
         *      args[3].x: dash
         *      args[3].y: gap
         *
         * circle:
         *      args[0]:   center
         *      args[1].x: radius
         *
         * rect:
         *      args[0]:   left top
         *      args[1]:   width height
         *      args[2].x: radius top left
         *      args[2].y: radius top right
         *      args[3].x: radius bottom right
         *      args[3].y: radius bottom left
         *
         * superellipse:
         *      args[0]:   left top
         *      args[1]:   width height
         *
         * sdf:
         *      args[0]:   left top
         *      args[1]:   width height
         */

        dim2_t args[4];
    };


    using color_stop_t = renderer::color_stop_t;

    using gradient_repeat_type = renderer::gradient_repeat_type;

    enum class brush_type : uint8
    {
        none,
        solid,
        linear,
        radial,
        conic,
    };

    struct brush_t
    {
        brush_type           type = brush_type::none;
        gradient_repeat_type repeat = gradient_repeat_type::clamp;
        uint8                stop_count = 0;
        color_stop_t         stops[8];

        // none:
        //      none
        //
        // solid:
        //      none
        //
        // linear:
        //      args[0]:    from
        //      args[1]:    to
        //
        // radial:
        //      args[0]:    center
        //      args[1].x:  radius
        //
        // conic:
        //      args[0]:    center
        //      args[1].x:  start angle
        //      args[1].y:  sweep angle
        dim2_t args[2];
    };


    struct sprite_t
    {
        renderer::texture_ref tex;
        math::angle           rotation;
        math::vec4            atlas_rect;
        dim2_t                args[2];
    };


    struct layer_t
    {
        int32    z = 0;
        float    opacity = 1.0f;
        shape_t  shape;
        shape_t  cut_shape;
        sprite_t sprite;
        brush_t  brush;
    };


} // namespace tavros::ui
