#include <tavros/renderer/text/font_desc.hpp>

#include <tavros/core/logger/logger.hpp>
#include <tavros/core/logger/diagnostics.hpp>
#include <tavros/core/debug/unreachable.hpp>

#include <tavros/tef/helpers.hpp>

namespace
{

    std::optional<tavros::renderer::font_desc> parse_font_desc(const tavros::tef::node* n, tavros::core::string_view name, tavros::core::diagnostics& ds) noexcept
    {
        TAV_ASSERT(n);

        bool valid = true;

        tavros::core::string_view path = "";
        tavros::core::string_view family = "";

        if (const auto* p = n->resolve_path("path")) {
            if (!p->is_string()) {
                ds.error("'path' at '{}' must be a string path.", p->path());
                valid = false;
            } else {
                path = p->value_or<tavros::core::string_view>("");
                if (path.empty()) {
                    ds.error("'path' at '{}' must not be empty.", p->path());
                    valid = false;
                }
            }
        } else {
            ds.error("Missing required field 'path' at '{}'.", n->path());
            valid = false;
        }

        if (const auto* p = n->resolve_path("family")) {
            if (!p->is_string()) {
                ds.error("'family' at '{}' must be a string.", p->path());
                valid = false;
            } else {
                family = p->value_or<tavros::core::string_view>("");
                if (family.empty()) {
                    ds.error("'family' at '{}' must not be empty.", p->path());
                    valid = false;
                }
            }
        } else {
            ds.error("Missing required field 'family' at '{}'.", n->path());
            valid = false;
        }

        if (valid) {
            tavros::renderer::font_desc desc;
            desc.path = path;
            desc.family = family;
            return desc;
        }
        return std::nullopt;
    }
} // namespace

namespace tavros::tef
{

    void schema<tavros::renderer::font_desc>::serialize(node* n, const tavros::renderer::font_desc& in, core::diagnostics& ds) noexcept
    {
        TAV_ASSERT(false);
        // TODO: Implement serialization
    }

    void schema<tavros::renderer::font_desc>::deserialize(const node* n, tavros::renderer::font_desc& out, core::diagnostics& ds) noexcept
    {
        // TAV_ASSERT(n);
        if (!n) {
            ds.error("Null node provided for deserializing font config.");
            return;
        }

        if (auto result = parse_font_desc(n, n->path(), ds)) {
            out = *result;
        } else {
            ds.error("Failed to parse material configuration at '{}'.", n->path());
        }
    }

} // namespace tavros::tef
