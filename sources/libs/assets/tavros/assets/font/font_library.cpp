#include <tavros/assets/font/font_library.hpp>

#include <tavros/core/exception.hpp>
#include <tavros/assets/font/truetype_font.hpp>

namespace tavros::assets
{

    font_library::font_library(core::unique_ptr<font_data_provider> dp) noexcept
        : m_data_provider(std::move(dp))
    {
        TAV_ASSERT(m_data_provider);
    }

    const font* font_library::load(core::string_view path, core::string_view name)
    {
        const core::string key(name);

        auto [it, inserted] = m_fonts.try_emplace(key, nullptr);
        if (!inserted) {
            throw std::runtime_error("Font '" + key + "' already loaded");
        }

        try {
            auto data = m_data_provider->load(path);
            auto fnt = core::make_unique<truetype_font>(std::move(data));

            font* raw = fnt.get();
            it->second = std::move(fnt);
            m_views.push_back(font_view{it->first, raw});

            return raw;
        } catch (...) {
            m_fonts.erase(it);
            throw;
        }
    }

    const font* font_library::try_get(core::string_view name) const noexcept
    {
        if (auto it = m_fonts.find(name); it != m_fonts.end()) {
            return it->second.get();
        }
        return nullptr;
    }

    bool font_library::contains(core::string_view name) const noexcept
    {
        return m_fonts.contains(name);
    }

    size_t font_library::size() const noexcept
    {
        return m_fonts.size();
    }

    core::buffer_view<const font_library::font_view> font_library::fonts() const noexcept
    {
        return m_views;
    }

    bool font_library::unload(core::string_view name)
    {
        auto it = m_fonts.find(name);
        if (it == m_fonts.end()) {
            return false;
        }

        // O(n): fine for small font sets; revisit if many fonts are expected.
        for (auto v = m_views.begin(); v != m_views.end(); ++v) {
            if (v->name == name) {
                m_views.erase(v);
                break;
            }
        }

        m_fonts.erase(it);
        return true;
    }

    void font_library::clear()
    {
        m_views.clear();
        m_fonts.clear();
    }

} // namespace tavros::assets
