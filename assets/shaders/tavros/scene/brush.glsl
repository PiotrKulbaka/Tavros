#ifndef _TAV_BRUSH_GLSL_
#define _TAV_BRUSH_GLSL_

#define BRUSH_TYPE_WHITE_COLOR          0
#define BRUSH_TYPE_LINEAR_GRADIENT      1
#define BRUSH_TYPE_RADIAL_GRADIENT      2
#define BRUSH_TYPE_CONIC_GRADIENT       3
#define BRUSH_TYPE_MASK                 0x0F
#define BRUSH_TYPE_SHIFT                0u

#define BRUSH_REPEAT_CLAMP              0
#define BRUSH_REPEAT_REPEAT             1
#define BRUSH_REPEAT_MIRROR             2
#define BRUSH_REPEATING_MASK            0xF00
#define BRUSH_REPEATING_SHIFT           8u


struct color_stop_t
{
    float stop;         // Normalized stop index
    uint  packed_color; // Packed color
};

struct brush_t
{
    uint flags; // bits: 00000000 00000000 0000AAAA 0000BBBB
                // A - brush repeating; B - brush type
    uint first; // first color index
    uint num;   // number of colors
    uint color; // Only if num == 1 (solid brush)
    vec2 arg0;  // start point (linear) / center (radial)
    vec2 arg1;  // end point (linear) / arg1.x - radius (radial)
};

layout(std430, binding = 1) buffer PaintBuffer
{
    color_stop_t paints[];
} paint_buffer;



color_stop_t fetch_stop(const in brush_t b, uint i)
{
    return paint_buffer.paints[b.first + i];
}

vec4 mix_stops(color_stop_t a, color_stop_t b, float t)
{
    float denom = max(b.stop - a.stop, 1e-6);
    float local_t = clamp((t - a.stop) / denom, 0.0, 1.0);

    vec4 c0 = unpackUnorm4x8(a.packed_color);
    vec4 c1 = unpackUnorm4x8(b.packed_color);

    return mix(c0, c1, local_t);
}

float apply_repeating(float t, uint mode)
{
    if (mode == BRUSH_REPEAT_REPEAT) {
        return fract(t);
    } else if (mode == BRUSH_REPEAT_MIRROR) {
        float tt = mod(t, 2.0);
        return 1.0 - abs(tt - 1.0);
    }

    return clamp(t, 0.0, 1.0); // BRUSH_REPEAT_CLAMP
}

vec4 sample_brush(const in brush_t b, const in vec2 p)
{
    uint brush_type = (b.flags >> BRUSH_TYPE_SHIFT) & BRUSH_TYPE_MASK;
    if (BRUSH_TYPE_WHITE_COLOR == brush_type || 0 == b.num) {
        return vec4(1.0f);
    }

    if (1u == b.num) {
        return unpackUnorm4x8(b.color);
    }

    vec2 local_pos = p - b.arg0;

    float t;
    if (brush_type == BRUSH_TYPE_LINEAR_GRADIENT) {
        vec2  axis    = b.arg1 - b.arg0; // Vector start to end
        float axis_sq = dot(axis, axis);
        t = dot(local_pos, axis) / max(axis_sq, 1e-6); // proj in [0,1]
    } else if (brush_type == BRUSH_TYPE_RADIAL_GRADIENT) {
        float radius = max(b.arg1.x, 1e-6);
        t = length(local_pos) / radius; // proj in [0,1]
    } else { // BRUSH_TYPE_CONIC_GRADIENT
        const float TWO_PI = 6.28318530717958647692;
        float start_angle = b.arg1.x;
        float sweep_rad   = b.arg1.y;
        float raw_angle = atan(local_pos.y, local_pos.x);
        float angle = mod(raw_angle - start_angle, TWO_PI);
        t = angle / sweep_rad;
    }

    uint repeat_mode = (b.flags & BRUSH_REPEATING_MASK) >> BRUSH_REPEATING_SHIFT;
    t = apply_repeating(t, repeat_mode);
    
    color_stop_t first = fetch_stop(b, 0u);
    color_stop_t last  = fetch_stop(b, b.num - 1u);

    // REPEAT:
    // Interpolate between the last and first stops across the cycle boundary.
    if (repeat_mode == BRUSH_REPEAT_REPEAT) {
        if (t < first.stop) {
            last.stop -= 1.0;
            return mix_stops(last, first, t);
        }
        if (t > last.stop) {
            first.stop += 1.0;
            return mix_stops(last, first, t);
        }
    } else {
        // CLAMP / MIRROR:
        // Extend edge colors instead of extrapolating them.
        if (t <= first.stop) {
            return unpackUnorm4x8(first.packed_color);
        }
        if (t >= last.stop) {
            return unpackUnorm4x8(last.packed_color);
        }
    }

    // Find neighboring stops.
    uint lo = 0u;
    uint hi = b.num - 1u;

    while (hi - lo > 1u) {
        uint mid = (lo + hi) >> 1u;

        if (fetch_stop(b, mid).stop <= t) {
            lo = mid;
        } else {
            hi = mid;
        }
    }

    color_stop_t s0 = fetch_stop(b, lo);
    color_stop_t s1 = fetch_stop(b, hi);

    return mix_stops(s0, s1, t);
}

#endif // _TAV_BRUSH_GLSL_
