#include <tavros/scene/scene.glsl>
#include <tavros/scene/brush.glsl>
#include <tavros/scene/shape.glsl>
#include <tavros/scene/spatial.glsl>
#include <tavros/scene/sprite.glsl>

struct draw_command_t
{
    brush_t     brush;      // 32 bytes
    partition_t pattern;    // 16 bytes
    shape_t     draw_shape; // 48 bytes
    shape_t     cut_shape;  // 48 bytes
    sprite_t    sprite;     // 48 bytes
    scissor_t   scissor;    // 16 bytes
    float       scale;      // 4 bytes
    uint        _pad0;      // 4 bytes
    uint        _pad1;      // 4 bytes
    uint        _pad2;      // 4 bytes
}; // 224 bytes

layout(std430, binding = 2) buffer DrawBuffer
{
    draw_command_t draws[];
} db;



layout(binding = 0) uniform sampler2D u_sprite;
layout(binding = 1) uniform sampler2D u_draw_shape;
layout(binding = 2) uniform sampler2D u_cut_shape;

in vec2 v_world_pos;

in vec2 v_sprite_uv;
in vec4 v_sprite_scaled_rect;

in vec2 v_draw_shape_uv;
in vec4 v_draw_shape_scaled_rect;

in vec2 v_cut_shape_uv;
in vec4 v_cut_shape_scaled_rect;

in flat uint v_instance_id;

out vec4 base_color;

void main()
{
    draw_command_t cmd = db.draws[v_instance_id];

    vec2 pos = v_world_pos;
    if (tav_has_scissor(cmd.sprite) && !tav_test_scissor(cmd.scissor, pos)) {
        discard;
    }

    float draw_alpha = sample_shape_alpha(cmd.draw_shape, pos, 1.0, u_draw_shape, v_draw_shape_uv, v_draw_shape_scaled_rect);
    float cut_alpha = sample_shape_alpha(cmd.cut_shape, pos, 1.0, u_cut_shape, v_cut_shape_uv, v_cut_shape_scaled_rect);

    float alpha = draw_alpha - cut_alpha;

    if (alpha <= 0.0) {
        discard;
    }

    vec2 tiled_pos = apply_tiling_pattern(cmd.pattern, pos);
    vec4 brush_smp = sample_brush(cmd.brush, tiled_pos);
    vec4 brush_color = vec4(brush_smp.rgb, brush_smp.a * alpha);

    vec2 sampled_uv = sample_repeat(v_sprite_uv, v_sprite_scaled_rect.xy, v_sprite_scaled_rect.zw);
    vec4 spr_color = sample_sprite(cmd.sprite, u_sprite, sampled_uv);

    base_color = brush_color * spr_color;
}
