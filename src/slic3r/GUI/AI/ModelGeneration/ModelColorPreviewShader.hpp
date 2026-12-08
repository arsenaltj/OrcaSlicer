#pragma once

#include "slic3r/GUI/GLShader.hpp"
#include "slic3r/GUI/OpenGLManager.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Slic3r::GUI {

// RGB8 packs exactly into a 24-bit integer representable by float. Reusing the
// native P3N3T2 layout avoids changing GLModel or quantizing a model to a small
// palette. Colors are decoded per vertex, then interpolated across the face.
inline uint32_t preview_rgb8(float r, float g, float b)
{
    const auto channel = [](float value) { return uint32_t(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f)); };
    return (channel(r) << 16) | (channel(g) << 8) | channel(b);
}

inline bool initialize_workbench_backdrop_shader(GLShaderProgram& shader)
{
    const bool modern = OpenGLManager::get_gl_info().is_glsl_version_greater_or_equal_to(1, 40);
    const std::string version = modern ? "#version 140\n" : "#version 110\n";
    GLShaderProgram::ShaderSources sources;
    sources[size_t(GLShaderProgram::EShaderType::Vertex)] = version +
        (modern ? "in vec2 v_position; out vec2 position;\n"
                : "attribute vec2 v_position; varying vec2 position;\n") + R"(
void main() {
    position = v_position * 0.5 + 0.5;
    gl_Position = vec4(v_position, 0.0, 1.0);
})";
    sources[size_t(GLShaderProgram::EShaderType::Fragment)] = version +
        (modern ? "in vec2 position; out vec4 out_color;\n#define surface_color out_color\n"
                : "varying vec2 position;\n#define surface_color gl_FragColor\n") + R"(
uniform bool history_open;
vec3 backdrop(float radius) {
    vec3 center = vec3(100.0, 101.0, 106.0);
    vec3 edge = vec3(32.0, 32.0, 36.0);
    if (!history_open) return mix(center, edge, clamp(radius, 0.0, 1.0));
    if (radius < 0.28846) return mix(center, vec3(72.0, 72.0, 77.0), radius / 0.28846);
    if (radius < 0.69143)
        return mix(vec3(72.0, 72.0, 77.0), edge, (radius - 0.28846) / (0.69143 - 0.28846));
    return mix(edge, vec3(22.0, 22.0, 24.0), clamp((radius - 0.69143) / (0.99038 - 0.69143), 0.0, 1.0));
}
void main() {
    vec2 origin = history_open ? vec2(328.5 / 700.0, 0.5) : vec2(0.5);
    vec2 radii = history_open ? vec2(665.2 / 700.0, 559.74 / 828.0) : vec2(0.5263);
    float radius = length((position - origin) / radii);
    surface_color = vec4(backdrop(radius) / 255.0, 1.0);
})";
    return shader.init_from_texts("ai_workbench_backdrop", sources);
}

inline bool initialize_model_color_shader(GLShaderProgram& shader)
{
    const bool modern = OpenGLManager::get_gl_info().is_glsl_version_greater_or_equal_to(1, 40);
    const std::string version = modern ? "#version 140\n" : "#version 110\n";
    GLShaderProgram::ShaderSources sources;
    sources[size_t(GLShaderProgram::EShaderType::Vertex)] = version +
        (modern ? "in vec3 v_position; in vec3 v_normal; in vec2 v_tex_coord; in vec4 v_texture_multiplier; out vec2 texture_uv; out vec4 texture_multiplier; out vec4 shaded_color; out vec3 source_rgb; out vec3 surface_normal; out float light_intensity; out float local_color_lock; out float stroke_side;\n"
                : "attribute vec3 v_position; attribute vec3 v_normal; attribute vec2 v_tex_coord; attribute vec4 v_texture_multiplier; varying vec2 texture_uv; varying vec4 texture_multiplier; varying vec4 shaded_color; varying vec3 source_rgb; varying vec3 surface_normal; varying float light_intensity; varying float local_color_lock; varying float stroke_side;\n") + R"(
uniform mat4 view_model_matrix;
uniform mat4 projection_matrix;
uniform mat3 view_normal_matrix;
uniform vec4 uniform_color;
uniform bool use_uniform_color;
uniform bool preview_texture_enabled;
uniform bool preview_texture_color_lock;
uniform bool preview_boundary_stroke;
uniform vec2 preview_viewport;
uniform float preview_stroke_width;
void main() {
    texture_uv = v_tex_coord; texture_multiplier = v_texture_multiplier;
    float encoded_rgb = floor(v_tex_coord.x);
    vec3 rgb = vec3(floor(encoded_rgb / 65536.0), mod(floor(encoded_rgb / 256.0), 256.0), mod(encoded_rgb, 256.0)) / 255.0;
    local_color_lock = (preview_texture_enabled ? preview_texture_color_lock
        : !use_uniform_color && v_tex_coord.y < 0.0) ? 1.0 : 0.0;
    vec4 color = use_uniform_color ? uniform_color : vec4(rgb, abs(v_tex_coord.y));
    vec3 normal = normalize(view_normal_matrix * v_normal);
    surface_normal = normal;
    float intensity = 0.42 + 0.48 * max(dot(normal, vec3(-0.4574957, 0.4574957, 0.7624929)), 0.0)
        + 0.18 * max(dot(normal, vec3(0.6985074, 0.1397015, 0.6985074)), 0.0);
    shaded_color = vec4(color.rgb * intensity, color.a);
    source_rgb = color.rgb;
    light_intensity = intensity;
    gl_Position = projection_matrix * view_model_matrix * vec4(v_position, 1.0);
    // The opposite endpoint reverses the tangent; preserve a common signed
    // side across both triangles so coverage has no diagonal seams.
    stroke_side = v_tex_coord.x * v_tex_coord.y;
    if (preview_boundary_stroke) {
        vec4 other = projection_matrix * view_model_matrix * vec4(v_normal, 1.0);
        vec2 delta = (other.xy / other.w - gl_Position.xy / gl_Position.w) * preview_viewport;
        vec2 tangent = delta / max(length(delta), 0.00001);
        vec2 offset = vec2(-tangent.y, tangent.x) * v_tex_coord.x * preview_stroke_width * 0.5 - tangent * 0.5;
        gl_Position.xy += 2.0 * offset / preview_viewport * gl_Position.w;
        gl_Position.z -= 0.00015 * gl_Position.w;
    }
})";
    sources[size_t(GLShaderProgram::EShaderType::Fragment)] = version +
        (modern ? "in vec2 texture_uv; in vec4 texture_multiplier; in vec4 shaded_color; in vec3 source_rgb; in vec3 surface_normal; in float light_intensity; in float local_color_lock; in float stroke_side; out vec4 out_color;\n#define sample_preview_texture texture\n"
                : "varying vec2 texture_uv; varying vec4 texture_multiplier; varying vec4 shaded_color; varying vec3 source_rgb; varying vec3 surface_normal; varying float light_intensity; varying float local_color_lock; varying float stroke_side;\n#define sample_preview_texture texture2D\n") + R"(
uniform bool preview_texture_enabled;
uniform bool preview_texture_has_image;
uniform int preview_alpha_mode;
uniform float preview_alpha_cutoff;
uniform sampler2D preview_texture;
uniform int preview_color_count;
uniform bool preview_lighting;
uniform float preview_lightness_weight;
uniform bool gray_view;
uniform bool exact_surface_colors;
uniform bool preview_unlit_overlay;
uniform bool beauty_unlit;
uniform bool preview_normals;
uniform bool preview_material;
uniform bool preview_boundary_stroke;
uniform float preview_stroke_width;
uniform vec3 preview_rgb[32];
uniform vec3 preview_lab[32];
vec3 shade_print_material(vec3 rgb, vec3 normal) {
    // A dielectric filament preview with a constant roughness of 0.55.
    const vec3 light = vec3(-0.4574957, 0.4574957, 0.7624929);
    const vec3 view = vec3(0.0, 0.0, 1.0);
    const float roughness_squared = 0.09150625;
    const float geometry_k = 0.3003125;
    const float pi = 3.14159265;
    vec3 half_angle = normalize(light + view);
    float n_l = max(dot(normal, light), 0.0);
    float n_v = max(dot(normal, view), 0.0);
    float n_h = max(dot(normal, half_angle), 0.0);
    float denominator = n_h * n_h * (roughness_squared - 1.0) + 1.0;
    float distribution = roughness_squared / (pi * denominator * denominator);
    float geometry = n_l * n_v / ((n_l * (1.0 - geometry_k) + geometry_k) *
                                   (n_v * (1.0 - geometry_k) + geometry_k));
    float fresnel = 0.04 + 0.96 * pow(1.0 - dot(view, half_angle), 5.0);
    float specular = distribution * geometry * fresnel / max(4.0 * n_l * n_v, 0.001);
    vec3 base = mix(rgb / 12.92, pow((rgb + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), rgb));
    vec3 shaded = clamp(base * 0.32 + (base * ((1.0 - fresnel) / pi) + specular) * (2.4 * n_l), 0.0, 1.0);
    return mix(12.92 * shaded, 1.055 * pow(shaded, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), shaded));
}
vec3 to_oklab(vec3 rgb) {
    vec3 linear_rgb = mix(rgb / 12.92, pow((rgb + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), rgb));
    vec3 lms = vec3(dot(linear_rgb, vec3(0.4122214708,0.5363325363,0.0514459929)),
                    dot(linear_rgb, vec3(0.2119034982,0.6806995451,0.1073969566)),
                    dot(linear_rgb, vec3(0.0883024619,0.2817188376,0.6299787005)));
    lms = pow(max(lms, vec3(0.0)), vec3(1.0/3.0));
    return vec3(dot(lms, vec3(0.2104542553,0.793617785,-0.0040720468)),
                dot(lms, vec3(1.9779984951,-2.428592205,0.4505937099)),
                dot(lms, vec3(0.0259040371,0.7827717662,-0.808675766)));
}
void main() {
    vec4 result = shaded_color;
    vec3 rgb_source = source_rgb;
    float material_alpha = 1.0;
    if (preview_texture_enabled) {
        vec4 texel = preview_texture_has_image ? sample_preview_texture(preview_texture, texture_uv) : vec4(1.0);
        vec3 linear_rgb = mix(texel.rgb/12.92, pow((texel.rgb+0.055)/1.055, vec3(2.4)), step(vec3(0.04045),texel.rgb));
        linear_rgb = clamp(linear_rgb*texture_multiplier.rgb,0.0,1.0);
        rgb_source = mix(12.92*linear_rgb,1.055*pow(linear_rgb,vec3(1.0/2.4))-0.055,step(vec3(0.0031308),linear_rgb));
        material_alpha = texel.a * texture_multiplier.a;
        if (preview_alpha_mode == 1 && material_alpha < preview_alpha_cutoff) discard;
        if (preview_alpha_mode != 2) material_alpha = 1.0;
        result = vec4(rgb_source * light_intensity, material_alpha);
    }
    if (gray_view) result = vec4(vec3(0.78) * (beauty_unlit ? 1.0 : light_intensity), result.a);
    else if (preview_unlit_overlay || beauty_unlit || preview_material) result = vec4(rgb_source, result.a);
    if (!gray_view && exact_surface_colors && local_color_lock > 0.5) result = vec4(rgb_source, 1.0);
    else if (preview_color_count > 0) {
        vec3 lab = to_oklab(rgb_source);
        vec3 selected = rgb_source;
        float best = 100.0;
        for (int i = 0; i < 32; ++i) {
            if (local_color_lock > 0.5) break;
            if (i >= preview_color_count) break;
            vec3 difference = lab - preview_lab[i];
            difference.x *= preview_lightness_weight;
            float d = dot(difference, difference);
            if (d < best) { best = d; selected = preview_rgb[i]; }
        }
        // Quantize after source interpolation. The unlit view outputs only
        // palette entries, never an interpolated or shaded target color.
        result = vec4(preview_lighting && !preview_material ? selected * light_intensity : selected, 1.0);
    }
    if (preview_normals) result.rgb = normalize(surface_normal) * 0.5 + 0.5;
    if (preview_material && preview_lighting)
        result.rgb = shade_print_material(result.rgb, normalize(surface_normal));
    if (preview_texture_enabled) result.a = material_alpha;
    if (preview_boundary_stroke) result.a *= clamp((1.0 - abs(stroke_side)) * preview_stroke_width * 0.5, 0.0, 1.0);
)" + (modern ? "out_color = result; }" : "gl_FragColor = result; }");
    return shader.init_from_texts("ai_model_vertex_color", sources);
}
} // namespace Slic3r::GUI
