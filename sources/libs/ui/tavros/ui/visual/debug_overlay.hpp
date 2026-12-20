#pragma once

#include <tavros/core/string_view.hpp>
#include <tavros/core/flags.hpp>
#include <tavros/renderer/text/rich_text.hpp>
#include <tavros/ui/base.hpp>

#include <optional>
#include <type_traits>

namespace tavros::ui
{

    class ui_context;

    class debug_overlay
    {
    public:
        static constexpr float k_default_font_size_pt = 10.0f;
        static constexpr int32 k_default_precision = 1;
        static constexpr int32 k_default_max_width = 2000; // In pixels
        static constexpr int32 k_max_precision = 16;

        enum class write_flags : uint8
        {
            none = 0,
            int_prefix = 1 << 0, // for integer numbers: write in binary 0b, octal 0o, decimal 0d, hexadecimal 0x
            alt_bool = 1 << 1,   // for boolean values: write as "yes"/"no" instead of "true"/"false"
        };

        using write_flags_t = core::flags<write_flags>;

        struct write_style
        {
            float         size = 0.0f;                         // 0: auto, >0: font size
            math::color32 color = math::colors::k_transparent; // transparent: auto, else: font color
            int32         max_width = 0;                       // 0: auto, >0: max width in symbols (for single field)
            int8          align = -1;                          // -1: left, 0: center, 1: right, only if max_width is specified
            int8          precision = -1;                      // -1: auto, >=0: number of digits after decimal point, only for floating point numbers
            int8          base = 10;                           // 2: binary, 8: octal, 10: decimal, 16: hexadecimal, only for integer numbers
            write_flags_t flags = write_flags::none;
            uint8         leading_spaces = 0;
        };

        static constexpr auto k_header_style = write_style{k_default_font_size_pt, math::colors::k_vermilion, 0, -1, -1, 10, write_flags::none, 6};
        static constexpr auto k_label_style = write_style{k_default_font_size_pt, math::colors::k_gray, 16, -1, -1, 10, write_flags::none, 0};
        static constexpr auto k_text_style = write_style{k_default_font_size_pt, math::colors::k_dark_gray, 0, -1, -1, 10, write_flags::none, 0};
        static constexpr auto k_val_str_style = write_style{k_default_font_size_pt, math::colors::k_green, 0, -1, -1, 10, write_flags::none, 0};
        static constexpr auto k_val_flag_style = write_style{k_default_font_size_pt, math::colors::k_teal, 0, -1, -1, 10, write_flags::none, 0};
        static constexpr auto k_val_enum_style = write_style{k_default_font_size_pt, math::colors::k_teal, 0, -1, -1, 10, write_flags::none, 0};
        static constexpr auto k_val_text_style = write_style{k_default_font_size_pt, math::colors::k_dark_gray, 0, -1, -1, 10, write_flags::none, 0};
        static constexpr auto k_val_dec_num_style = write_style{k_default_font_size_pt, math::colors::k_fuchsia, 0, -1, 2, 10, write_flags::none, 0};
        static constexpr auto k_val_hex_num_style = write_style{k_default_font_size_pt, math::colors::k_fuchsia, 0, -1, 2, 10, write_flags::int_prefix, 0};
        static constexpr auto k_bad_val_style = write_style{k_default_font_size_pt, math::colors::k_red, 0, -1, 2, 10, core::flags<write_flags>(write_flags::int_prefix) | write_flags::alt_bool, 0};
        static constexpr auto k_good_val_style = write_style{k_default_font_size_pt, math::colors::k_green, 0, -1, 2, 10, core::flags<write_flags>(write_flags::int_prefix) | write_flags::alt_bool, 0};

    public:
        explicit debug_overlay(ui_context* ctx) noexcept;
        ~debug_overlay() noexcept = default;

        void set_position(math::vec2 pos) noexcept;
        void set_max_width(float w) noexcept;

        debug_overlay& font_family(core::string_view family) noexcept;
        debug_overlay& font_size(float size) noexcept;
        debug_overlay& font_color(math::color32 color) noexcept;
        debug_overlay& real_precision(int32 p) noexcept;

        debug_overlay& ln(uint8 count = 1);

        template<class T>
        debug_overlay& write(const T& v, write_style st = {})
        {
            using U = std::decay_t<T>;

            if constexpr (std::is_same_v<U, bool>) {
                return write_bool(v, st);
            } else if constexpr (std::is_enum_v<U>) {
                return write(static_cast<std::underlying_type_t<U>>(v), st);
            } else if constexpr (std::is_integral_v<U>) {
                if constexpr (std::is_signed_v<U>) {
                    return write_int(static_cast<int64>(v), st);
                } else {
                    return write_uint(static_cast<uint64>(v), st);
                }
            } else if constexpr (std::is_floating_point_v<U>) {
                if (v == std::numeric_limits<U>::max()) {
                    return emit("+MAX", st);
                }

                if (v == std::numeric_limits<U>::lowest()) {
                    return emit("-MAX", st);
                }

                if (std::isinf(v)) {
                    return emit(std::signbit(v) ? "-INF" : "+INF", st);
                }

                if (std::isnan(v)) {
                    return emit("NaN", st);
                }

                return write_real(static_cast<double>(v), st);
            } else if constexpr (std::is_convertible_v<const U&, core::string_view>) {
                return write_str(core::string_view(v), st);
            } else if constexpr (std::is_convertible_v<const U&, math::vec2>) {
                return write_vec2(static_cast<math::vec2>(v), st);
            } else if constexpr (std::is_convertible_v<const U&, math::vec3>) {
                return write_vec3(static_cast<math::vec3>(v), st);
            } else if constexpr (std::is_convertible_v<const U&, math::vec4>) {
                return write_vec4(static_cast<math::vec4>(v), st);
            } else if constexpr (std::is_convertible_v<const U&, thickness4>) {
                return write_thickness4(static_cast<thickness4>(v), st);
            } else if constexpr (std::is_convertible_v<const U&, radius4>) {
                return write_radius4(static_cast<radius4>(v), st);
            } else if constexpr (std::is_convertible_v<const U&, aabb2>) {
                return write_aabb2(static_cast<aabb2>(v), st);
            } else {
                static_assert(sizeof(U) == 0, "debug_overlay::write: unsupported type");
            }
        }

        template<class T>
        debug_overlay& header(const T& v)
        {
            return write(v, k_header_style);
        }

        template<class T>
        debug_overlay& label(const T& v)
        {
            return write(v, k_label_style);
        }

        template<class T>
        debug_overlay& text(const T& v)
        {
            return write(v, k_text_style);
        }

        template<class T>
        debug_overlay& val(const T& v)
        {
            using U = std::decay_t<T>;

            if constexpr (std::is_same_v<U, bool>) {
                return write_bool_styled(v, k_good_val_style, k_bad_val_style);
            } else if constexpr (std::is_integral_v<U>) {
                return write(v, k_val_dec_num_style);
            } else if constexpr (std::is_floating_point_v<U>) {
                return write(v, k_val_dec_num_style);
            } else if constexpr (std::is_convertible_v<const U&, core::string_view>) {
                return write_str(core::string_view(v), k_val_text_style);
            } else if constexpr (std::is_convertible_v<const U&, math::vec2>) {
                return write_vec2(static_cast<math::vec2>(v), k_val_dec_num_style);
            } else if constexpr (std::is_convertible_v<const U&, math::vec3>) {
                return write_vec3(static_cast<math::vec3>(v), k_val_dec_num_style);
            } else if constexpr (std::is_convertible_v<const U&, math::vec4>) {
                return write_vec4(static_cast<math::vec4>(v), k_val_dec_num_style);
            } else if constexpr (std::is_convertible_v<const U&, thickness4>) {
                return write_thickness4(static_cast<thickness4>(v), k_val_dec_num_style);
            } else if constexpr (std::is_convertible_v<const U&, radius4>) {
                return write_radius4(static_cast<radius4>(v), k_val_dec_num_style);
            } else if constexpr (std::is_convertible_v<const U&, aabb2>) {
                return write_aabb2(static_cast<aabb2>(v), k_val_dec_num_style);
            } else {
                static_assert(sizeof(U) == 0, "debug_overlay::val: unsupported type");
            }

            return write(v, k_text_style);
        }

        debug_overlay& val_pos(math::vec2 v);
        debug_overlay& val_size(math::vec2 v);
        debug_overlay& val_str(core::string_view v);
        debug_overlay& val_flag(core::string_view v);
        debug_overlay& val_enum(core::string_view v);

        template<class T>
        debug_overlay& hex(const T& v)
        {
            using U = std::decay_t<T>;

            if constexpr (std::is_integral_v<U>) {
                return write(v, k_val_hex_num_style);
            } else {
                static_assert(sizeof(U) == 0, "debug_overlay::hex: unsupported type");
            }

            return write(v, k_text_style);
        }

        void draw_and_reset();

    private:
        /// Writes the text with the style: resolves "auto" fields, cuts to max_width, pads by align.
        debug_overlay& emit(core::string_view text, const write_style& st);

        /// Appends one piece to the rich text, no styling logic.
        void append_raw(core::string_view str, float size, math::color32 color);

        debug_overlay& write_str(core::string_view str, write_style st = {});
        debug_overlay& write_int(int64 v, write_style st = {});
        debug_overlay& write_uint(uint64 v, write_style st = {});
        debug_overlay& write_real(double v, write_style st = {});
        debug_overlay& write_bool(bool v, write_style st = {});
        debug_overlay& write_bool_styled(bool v, write_style true_style, write_style false_style);
        debug_overlay& write_vec2(math::vec2 v, write_style st = {});
        debug_overlay& write_vec3(math::vec3 v, write_style st = {});
        debug_overlay& write_vec4(math::vec4 v, write_style st = {});
        debug_overlay& write_thickness4(thickness4 v, write_style st = {});
        debug_overlay& write_radius4(radius4 v, write_style st = {});
        debug_overlay& write_aabb2(aabb2 v, write_style st = {});

    private:
        ui_context*         m_ctx;
        renderer::rich_text m_text;
        const assets::font* m_font;
        float               m_font_size;
        math::color32       m_font_color;
        float               m_max_width;
        int32               m_precision;
        math::vec2          m_position;
    };

} // namespace tavros::ui
