#ifndef _TAV_SHAPE_GLSL_
#define _TAV_SHAPE_GLSL_

#include <tavros/scene/sprite.glsl>

#define TAV_SHAPE_TYPE_NONE          0
#define TAV_SHAPE_TYPE_FILL          1
#define TAV_SHAPE_TYPE_LINE          2
#define TAV_SHAPE_TYPE_LAME_ELLIPSE  3
#define TAV_SHAPE_TYPE_ROUND_RECT    4
#define TAV_SHAPE_TYPE_SDF           5
#define TAV_SHAPE_TYPE_MSDF          6 // RGB
#define TAV_SHAPE_TYPE_MTSDF         7 // RGB - msdf, A - true sdf
#define TAV_SHAPE_TYPE_MASK          0xFF
#define TAV_SHAPE_SDF_SIZE_MASK      0xFFFF
#define TAV_SHAPE_SDF_SIZE_SHIFT     16
#define TAV_SHAPE_SDF_SIZE_DIVISOR   64.0

// Improved horizontal filtering for SDF, MSDF and MTSDF
#define TAV_SHAPE_FLAG_SDF_HQ        0x100u
// Contrast curve of the averaged coverage: below LO -> 0, above HI -> 1. LO 0.0 and HI 1.0 is a soft curve
#define TAV_SHAPE_SDF_HQ_LO          0.1
#define TAV_SHAPE_SDF_HQ_HI          0.75
// Vertical offset of the side samples, in pixels. Keep <= 1/8, 0.0 disables the zigzag
#define TAV_SHAPE_SDF_HQ_ZIGZAG      0.125

struct shape_t // 48 bytes
{
    uint flags;      // shape type; bits: AAAAAAAA AAAAAAAA 0000000F BBBBBBBB 
                     // (A (for SDF/MSDF/MTSDF) - sdf size in pixels (scaled), F - HQ filtering, B - shape type)
    uint offset_softness;
    vec2 center; 
    vec2 x_axis; // half-extent along local X
    vec2 y_axis; // half-extent along local Y
    vec2 arg0;   // LINE: x - thickness; RECT: x - radius tl, y - radius tr; SDF: atlas XY
    vec2 arg1;   // LINE: x - dash, y - gap; RECT: x - radius br, y - radius bl; SDF: atlas WH
};

// r: corner radius - tl, tr, br, bl
float sd_round_box(vec2 p, vec2 half_size, vec4 r)
{
    r.xy = (p.x > 0.0) ? r.yz : r.xw;
    r.x  = (p.y > 0.0) ? r.y  : r.x;

    vec2 q = abs(p) - half_size + r.x;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r.x;
}

float sd_squash(vec2 p, float k)
{
    float n = pow(2.0, k);
    p = abs(p);
    p = max(p, vec2(1e-5));
    float f = pow(p.x, n) + pow(p.y, n) - 1.0;
    vec2 grad = n * pow(p, vec2(n - 1.0));
    return f / max(length(grad), 1e-6);
}

uint tav_shape_type(const in shape_t s)
{
    return s.flags & TAV_SHAPE_TYPE_MASK;
}

// Mask - is a textured shape (SDF or MSDF)
bool tav_has_mask(const in shape_t s)
{
    uint t = tav_shape_type(s);
    return TAV_SHAPE_TYPE_SDF == t || TAV_SHAPE_TYPE_MSDF == t || TAV_SHAPE_TYPE_MTSDF == t;
}

float tav_shape_sdf_size(const in shape_t s)
{
    return float((s.flags >> TAV_SHAPE_SDF_SIZE_SHIFT) & TAV_SHAPE_SDF_SIZE_MASK) / TAV_SHAPE_SDF_SIZE_DIVISOR;
}

vec2 tav_shape_to_local(const in shape_t s, const in vec2 world_pos)
{
    return inverse(mat2(s.x_axis, s.y_axis)) * (world_pos - s.center);
}

vec2 tav_shape_to_local_rotated(const in shape_t s, const in vec2 world_pos)
{
    vec2 d = world_pos - s.center;
    return vec2(dot(d, normalize(s.x_axis)), dot(d, normalize(s.y_axis)));
}

// Offset of sample i (0..4) in pixels, the center sample [2] is not moved
vec2 tav_sample_offset(int i)
{
    // Pattern + - 0 - + : zero mean, and the pairs (0, 4), (1, 3) stay on the same row
    float side = (i == 2) ? 0.0 : ((i == 0 || i == 4) ? 1.0 : -1.0);
    return vec2(float(i - 2) / 5.0, side * TAV_SHAPE_SDF_HQ_ZIGZAG);
}

float tav_median(const in vec3 v)
{
    return max(min(v.r, v.g), min(max(v.r, v.g), v.b));
}

// offset moves the edge (> 0 expands the shape), softness is the width of the fade outside of it
float tav_sd_coverage(float sd, float offset, float softness, float aa)
{
    return 1.0 - smoothstep(-aa, softness + aa, sd - offset);
}

float sample_shape_alpha(const in shape_t s, const in vec2 p, const in float aa_scale, sampler2D sdf_tex, vec2 sdf_uv, vec4 sdf_rect)
{
    uint shape_type = tav_shape_type(s);
    if (TAV_SHAPE_TYPE_NONE == shape_type) {
        return 0.0;
    }

    vec2 offset_softness = unpackHalf2x16(s.offset_softness);
    float edge_offset = offset_softness.x;
    float edge_softness = offset_softness.y;

    float sd = 0.0;

    bool textured = tav_has_mask(s);
    bool hq = textured && (s.flags & TAV_SHAPE_FLAG_SDF_HQ) != 0u;

    // Raw texture distances of 5 samples, a fifth of a pixel apart. [2] is the center
    float raw[5] = float[5](0.0, 0.0, 0.0, 0.0, 0.0);
    vec2 uv_pixel = vec2(fwidth(sdf_uv.x), fwidth(sdf_uv.y));

    // Without HQ only the center sample is taken
    int first = hq ? 0 : 2;
    int last  = hq ? 4 : 2;

    switch (shape_type) {
        case TAV_SHAPE_TYPE_FILL:
        {
            vec2 half_extents = vec2(length(s.x_axis), length(s.y_axis));
            vec2 local_p = tav_shape_to_local_rotated(s, p);

            vec2 q = abs(local_p) - half_extents;
            sd = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0);
            break;
        }

        case TAV_SHAPE_TYPE_LINE:
        {
            vec2 a = s.center - s.x_axis;
            vec2 b = s.center + s.x_axis;

            float thickness = s.arg0.x;
            float dash_size = s.arg1.x;
            float gap_size = s.arg1.y;

            vec2  ab = b - a;
            vec2  ap = p - a;
            float dot_ap_ab = dot(ap, ab);
            float t_d  = clamp(dot_ap_ab / max(dot(ab, ab), 1e-6), 0.0, 1.0);
            float dist = length(ap - ab * t_d);

            float half_w = thickness * 0.5;
            sd = dist - half_w;

            if (dash_size > 0.0) {
                float len = length(ab);
                if (len > 0.0) {
                    float t = dot_ap_ab / len;
                    float period = dash_size + gap_size;
                    float phase = mod(t, period);

                    float dash_dist = abs(phase - dash_size * 0.5) - dash_size * 0.5;
                    if (dash_dist > 0.0) {
                        sd = max(sd, dash_dist);
                    }
                }
            }
            break;
        }

        case TAV_SHAPE_TYPE_LAME_ELLIPSE:
        {
            vec2 half_extents = vec2(length(s.x_axis), length(s.y_axis));
            vec2 local_p = tav_shape_to_local(s, p);
            float squash_k = s.arg0.x;
            sd = sd_squash(local_p, squash_k) * min(half_extents.x, half_extents.y);
            break;
        }

        case TAV_SHAPE_TYPE_ROUND_RECT:
        {
            vec2 half_extents = vec2(length(s.x_axis), length(s.y_axis));
            vec2 local_p = tav_shape_to_local_rotated(s, p);
            vec4 radii = vec4(s.arg0, s.arg1);
            sd = sd_round_box(local_p, half_extents, radii);
            break;
        }

        case TAV_SHAPE_TYPE_SDF:
        {
            for (int i = first; i <= last; ++i) {
                vec2 uv = sample_repeat(sdf_uv + uv_pixel * tav_sample_offset(i), sdf_rect.xy, sdf_rect.zw);
                raw[i] = texture(sdf_tex, uv).r;
            }
            break;
        }

        case TAV_SHAPE_TYPE_MSDF:
        {
            for (int i = first; i <= last; ++i) {
                vec2 uv = sample_repeat(sdf_uv + uv_pixel * tav_sample_offset(i), sdf_rect.xy, sdf_rect.zw);
                raw[i] = tav_median(texture(sdf_tex, uv).rgb);
            }
            break;
        }

        case TAV_SHAPE_TYPE_MTSDF:
        {
            // Soft effects (softness > 0) need the true distance, median breaks far from the edge
            bool soft = edge_softness > 0.0;

            for (int i = first; i <= last; ++i) {
                vec2 uv = sample_repeat(sdf_uv + uv_pixel * tav_sample_offset(i), sdf_rect.xy, sdf_rect.zw);
                vec4 t = texture(sdf_tex, uv);
                raw[i] = soft ? t.a : tav_median(t.rgb);
            }
            break;
        }

        default:
            return 0.5; // FOR DEBUG
    }

    float scale = 0.0;

    if (textured) {
        scale = tav_shape_sdf_size(s);
        edge_offset = clamp(edge_offset, -scale, scale);
        float max_softness = scale - abs(edge_offset);
        edge_softness = clamp(edge_softness, 0.0, max_softness);

        sd = raw[2] * scale;
    }

    float aa_width = fwidth(sd);

    if (hq) {
        // Each sample covers a fifth of the pixel horizontally, but the whole pixel vertically
        // Only samples of the same row are compared, so the zigzag does not look like a horizontal slope
        float slope_x = max(abs(raw[3] - raw[1]) * 2.5, abs(raw[4] - raw[0]) * 1.25) * scale;
        aa_width -= min(slope_x, aa_width) * (4.0 / 5.0);
    }

    float aa = max(aa_width * aa_scale * 0.5, 1e-5);

    if (!hq) {
        return tav_sd_coverage(sd, edge_offset, edge_softness, aa);
    }

    float alpha = 0.0;
    for (int i = 0; i < 5; ++i) {
        alpha += tav_sd_coverage(raw[i] * scale, edge_offset, edge_softness, aa);
    }
    alpha /= 5.0;

    // Only for sharp edges, soft shadows keep their gradient
    if (edge_softness == 0.0) {
        alpha = smoothstep(TAV_SHAPE_SDF_HQ_LO, TAV_SHAPE_SDF_HQ_HI, alpha);
    }

    return alpha;
}

#endif // _TAV_SHAPE_GLSL_
