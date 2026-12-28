#include <tavros/scene/scene.glsl>

// ----------------------------------------------------------------
// Inputs
// ----------------------------------------------------------------

layout(PUSH_CONSTANT) uniform PushConstants
{
    mat4  transform;
    uint  minor_color;
    uint  major_color;
    uint  axis_u_color;      // color of the first axis  (X for XY/ZX, Y for YZ)
    uint  axis_v_color;      // color of the second axis (Y for XY, Z for YZ/ZX)
    float minor_line_width;  // pixels
    float major_line_width;  // pixels
    float axis_line_width;   // pixels
    float minor_grid_step;   // local units
    float major_grid_step;   // local units
} pc;

// ----------------------------------------------------------------
// Outputs
// ----------------------------------------------------------------
out vec2  v_uv;
out vec3  v_cam_pos;
out vec3  v_plane_normal;   // world-space normal of the grid plane
out vec3  v_world_pos;
out float v_view_space_depth;

// ----------------------------------------------------------------

const vec2 k_quad_verts[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2(-1.0,  1.0),

    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

void main()
{
    float view_space_depth = scene.far_plane - scene.near_plane;
    float plane_scale      = view_space_depth * 2.0;

    vec3 u      = pc.transform[0].xyz;
    vec3 v      = pc.transform[1].xyz;
    vec3 origin = pc.transform[3].xyz;

    v_cam_pos          = (scene.inverse_view * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
    v_view_space_depth = view_space_depth;
    v_plane_normal     = normalize(cross(u, v));

    // Camera in local grid space
    vec3 to_cam    = v_cam_pos - origin;
    vec2 cam_local = vec2(dot(to_cam, u) / dot(u, u), dot(to_cam, v) / dot(v, v));

    // Square is centred under camera
    vec2 half_size = plane_scale / vec2(length(u), length(v));
    v_uv           = cam_local + k_quad_verts[gl_VertexID] * half_size;
    v_world_pos    = origin + u * v_uv.x + v * v_uv.y;

    gl_Position = world_to_clip(v_world_pos);
}
