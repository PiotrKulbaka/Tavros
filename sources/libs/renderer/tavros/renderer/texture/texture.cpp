#include <tavros/renderer/texture/texture.hpp>

#include <tavros/renderer/texture/mipmap_generator.hpp>
#include <tavros/renderer/texture/texture_uploader.hpp>
#include <tavros/renderer/rhi/string_utils.hpp>
#include <tavros/core/logger/logger.hpp>

namespace
{
    tavros::core::logger logger("texture");

    tavros::renderer::rhi::pixel_format to_rhi_format(tavros::assets::image::pixel_format fmt) noexcept
    {
        using ipf = tavros::assets::image::pixel_format;
        using rpf = tavros::renderer::rhi::pixel_format;
        switch (fmt) {
        case ipf::r8:
            return rpf::r8un;
        case ipf::rg8:
            return rpf::rg8un;
        case ipf::rgb8:
            return rpf::rgb8un;
        case ipf::rgba8:
            return rpf::rgba8un;
        default:
            TAV_UNREACHABLE();
        }
    }

    tavros::assets::image::pixel_format to_im_format(tavros::renderer::rhi::pixel_format fmt) noexcept
    {
        using ipf = tavros::assets::image::pixel_format;
        using rpf = tavros::renderer::rhi::pixel_format;
        switch (fmt) {
        case rpf::r8un:
            return ipf::r8;
        case rpf::rg8un:
            return ipf::rg8;
        case rpf::rgb8un:
            return ipf::rgb8;
        case rpf::rgba8un:
            return ipf::rgba8;
        case rpf::none:
            return ipf::none;
        default:
            return ipf::none;
        }
    }

    // TODO: Decide where pixel conversion belongs: it may fit better in the assets module,
    //       or at least in a separate file. Ideally, offload the conversion to the GPU.
    using pixel_converter_t = void (*)(uint8* data, size_t size) noexcept;

    // SDF: unorm (edge = 128, inside > 128) -> snorm (edge = 0, inside < 0)
    void convert_sdf_r8un_to_r8sn(uint8* data, size_t size) noexcept
    {
        for (size_t i = 0; i < size; ++i) {
            const int32 s = tavros::math::clamp(128 - static_cast<int32>(data[i]), -127, 127);
            data[i] = static_cast<uint8>(static_cast<int8>(s));
        }
    }

    pixel_converter_t find_converter(tavros::renderer::rhi::pixel_format from, tavros::renderer::rhi::pixel_format to) noexcept
    {
        using rpf = tavros::renderer::rhi::pixel_format;
        if (from == rpf::r8un && to == rpf::r8sn) {
            return &convert_sdf_r8un_to_r8sn;
        }
        return nullptr;
    }

    // Tightly packed copy of a view (the view may be a sub-rect). Only 1 byte per pixel for now
    tavros::assets::image copy_pixels(tavros::assets::image_view src)
    {
        tavros::assets::image out(src.width(), src.height(), src.format());
        for (uint32 y = 0; y < src.height(); ++y) {
            std::memcpy(out.row(y), src.row(y), src.width());
        }
        return out;
    }
} // namespace

namespace tavros::renderer
{

    texture::texture(rhi::graphics_device* gdevice, upload_context& upctx, assets::image_view im, const texture_desc& desc, bool y_flip)
        : m_gdevice(gdevice)
        , m_texture(0)
        , m_type(rhi::texture_type::texture_2d)
        , m_format(rhi::pixel_format::none)
        , m_width(0)
        , m_height(0)
        , m_depth(0)
        , m_array_layers(0)
    {
        const auto& params = desc.load_params();
        auto        key = desc.name();
        const auto  type = params.type;

        // Resolve source rect
        const uint32 src_x = params.left;
        const uint32 src_y = params.top;
        const uint32 src_w = params.width ? params.width : (im.width() > src_x ? im.width() - src_x : 0);
        const uint32 src_h = params.height ? params.height : (im.height() > src_y ? im.height() - src_y : 0);

        if (src_w == 0 || src_h == 0) {
            logger.error("Invalid source rect: {}x{} at ({}, {})", src_w, src_h, src_x, src_y);
            return;
        }

        // Per-type resolution
        uint32 tile_w = src_w;
        uint32 tile_h = src_h;
        uint32 array_layers = params.array_layers;
        uint32 array_cols = params.array_cols;
        uint32 array_rows = params.array_rows;

        if (type == rhi::texture_type::texture_2d) {
            if (array_layers > 1) {
                if (array_cols == 0 && array_rows == 0) {
                    // Auto-detect grid
                    array_cols = static_cast<uint32>(std::ceil(std::sqrt(static_cast<double>(array_layers))));
                    array_rows = static_cast<uint32>(std::ceil(static_cast<double>(array_layers) / array_cols));
                } else if (array_cols != 0 && array_rows == 0) {
                    // cols known, derive rows
                    array_rows = static_cast<uint32>(math::align_up(array_layers, array_cols) / array_cols);
                } else if (array_cols == 0 && array_rows != 0) {
                    logger.error("array_rows specified without array_cols - ambiguous layout");
                    return;
                }
                // else: both specified, use as-is

                tile_w = src_w / array_cols;
                tile_h = src_h / array_rows;

                if (tile_w == 0 || tile_h == 0) {
                    logger.error("Tile size is zero: src={}x{}, grid={}x{}", src_w, src_h, array_cols, array_rows);
                    return;
                }
                if (tile_w * array_cols > src_w) {
                    logger.error("Grid width ({}) exceeds source width ({})", tile_w * array_cols, src_w);
                    return;
                }
                if (tile_h * array_rows > src_h) {
                    logger.error("Grid height ({}) exceeds source height ({})", tile_h * array_rows, src_h);
                    return;
                }
            }
        } else if (type == rhi::texture_type::texture_cube) {
            if (src_w != src_h * 6) {
                logger.error("Invalid cubemap size {}x{}, expected width == height * 6", src_w, src_h);
                return;
            }
            tile_w = src_w / 6;
            tile_h = src_h;
            array_layers = 6;
            array_cols = 6;
            array_rows = 1;
        } else {
            logger.error("Unsupported texture type: {}", rhi::to_string(type));
            return;
        }

        const uint32 mip_count = params.gen_mipmaps ? math::mip_levels(tile_w, tile_h) : 1u;

        const auto src_format = to_rhi_format(im.format());
        const auto dst_format = params.pixel_format != rhi::pixel_format::none ? params.pixel_format : src_format;

        pixel_converter_t convert = nullptr;
        if (src_format != dst_format) {
            convert = find_converter(src_format, dst_format);
            if (!convert) {
                logger.error("Unsupported pixel conversion: {} -> {}", rhi::to_string(src_format), rhi::to_string(dst_format));
                return;
            }
        }

        // Build descriptors
        rhi::texture_create_info rhi_tex;
        rhi_tex.label = desc.name();
        rhi_tex.type = type;
        rhi_tex.format = dst_format;
        rhi_tex.width = tile_w;
        rhi_tex.height = tile_h;
        rhi_tex.depth = 1;
        rhi_tex.usage = rhi::k_default_texture_usage;
        rhi_tex.mip_levels = mip_count;
        rhi_tex.array_layers = array_layers;
        rhi_tex.sample_count = 1;

        auto gpu_tex = m_gdevice->create_texture(rhi_tex);
        if (!gpu_tex) {
            logger.error("Failed to create GPU texture");
            return;
        }

        // Upload layers
        auto upload_layer = [&](assets::image_view src, uint32 layer) {
            std::optional<assets::image> converted;
            if (convert) {
                converted.emplace(copy_pixels(src));
                convert(converted->data(), converted->size_bytes());
            }
            const assets::image_view level0 = converted ? assets::image_view(*converted) : src;

            if (params.gen_mipmaps) {
                // Mips are built from the source data, then converted
                auto mips = mipmap_generator::generate(src, 0, /*srgb=*/convert == nullptr);
                if (convert) {
                    for (auto& mip : mips) {
                        convert(mip.data(), mip.size_bytes());
                    }
                }
                texture_uploader::upload_2d(gpu_tex, level0, mips, layer, upctx, y_flip);
            } else {
                texture_uploader::upload_2d_level(gpu_tex, level0, 0, layer, upctx, y_flip);
            }
        };

        if (array_layers == 1) {
            upload_layer(assets::image_view(im, src_x, src_y, tile_w, tile_h), 0);
        } else {
            for (uint32 layer = 0; layer < array_layers; ++layer) {
                const uint32 col = layer % array_cols;
                const uint32 row = y_flip ? array_rows - (layer / array_cols) - 1 : (layer / array_cols);
                upload_layer(assets::image_view(im, src_x + col * tile_w, src_y + row * tile_h, tile_w, tile_h), layer);
            }
        }

        logger.debug(
            "Uploaded {}: '{}' (tile={}x{}, layers={}, grid={}x{}, mips={})",
            rhi::to_string(type),
            key,
            tile_w, tile_h,
            array_layers, array_cols, array_rows,
            mip_count
        );

        m_texture = gpu_tex;
        m_type = rhi_tex.type;
        m_format = rhi_tex.format;
        m_width = rhi_tex.width;
        m_height = rhi_tex.height;
        m_depth = rhi_tex.depth;
        m_array_layers = rhi_tex.array_layers;
    }

    texture::texture(texture&& other) noexcept
        : m_gdevice(other.m_gdevice)
        , m_texture(other.m_texture)
        , m_type(other.m_type)
        , m_format(other.m_format)
        , m_width(other.m_width)
        , m_height(other.m_height)
        , m_depth(other.m_depth)
        , m_array_layers(other.m_array_layers)
    {
        other.m_gdevice = nullptr;
        other.m_texture = {};
        other.m_type = rhi::texture_type::texture_2d;
        other.m_format = rhi::pixel_format::none;
        other.m_width = 0;
        other.m_height = 0;
        other.m_depth = 0;
        other.m_array_layers = 0;
    }

    texture::~texture() noexcept
    {
        if (m_texture) {
            m_gdevice->safe_destroy(m_texture);
        }
    }

} // namespace tavros::renderer
