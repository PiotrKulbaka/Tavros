#pragma once

#include <tavros/core/containers/map.hpp>
#include <tavros/core/containers/vector.hpp>
#include <tavros/core/memory/memory.hpp>
#include <tavros/core/string.hpp>
#include <tavros/core/string_view.hpp>
#include <tavros/core/utils/string_hash.hpp>
#include <tavros/assets/font/font.hpp>
#include <tavros/assets/font/font_data_provider.hpp>

namespace tavros::assets
{

    /**
     * @brief Centralized font storage and atlas management.
     *
     * The font_library is responsible for:
     * - Loading fonts via a font_data_provider
     * - Owning font instances and providing name-based access
     * - Tracking atlas invalidation state
     * - Rebuilding the font atlas when required
     *
     * The class is non-copyable and owns all loaded font resources.
     */
    class font_library : core::noncopyable
    {
    public:
        /**
         * @brief Non-owning view of a loaded font.
         *
         * The referenced font and name are owned by font_library.
         */
        struct font_view
        {
            core::string_view name;
            const font*       fnt;
        };

    public:
        /**
         * @brief Constructs a font library.
         *
         * @param dp Unique ownership of the font data provider. Must not be null.
         */
        font_library(core::unique_ptr<font_data_provider> dp) noexcept;

        /**
         * @brief Destroys the font library and all owned fonts.
         */
        ~font_library() noexcept = default;

        /**
         * @brief Loads and registers a font under the given name.
         *
         * Throws if a font with the same name is already loaded.
         *
         * @param path Path to the font source.
         * @param name Logical font identifier.
         * @return Pointer to the loaded font.
         */
        const font* load(core::string_view path, core::string_view name);

        /**
         * @brief Attempts to retrieve a font by name.
         *
         * @return Pointer to the font if found, nullptr otherwise.
         */
        [[nodiscard]] const font* try_get(core::string_view name) const noexcept;

        /**
         * @brief Checks whether a font is loaded.
         */
        [[nodiscard]] bool contains(core::string_view name) const noexcept;

        /**
         * @brief Returns the number of loaded fonts.
         */
        [[nodiscard]] size_t size() const noexcept;

        /**
         * @brief Returns a view of all loaded fonts.
         *
         * The returned buffer is valid until the font set is structurally modified.
         */
        [[nodiscard]] core::buffer_view<const font_view> fonts() const noexcept;

        /**
         * @brief Removes a font by name.
         *
         * @return true if the font was removed, false if it was not found.
         */
        bool unload(core::string_view name);

        /**
         * @brief Removes all loaded fonts.
         */
        void clear();

    private:
        using data_provider_type = core::unique_ptr<font_data_provider>;
        using fonts_map_type = core::map<core::string, core::unique_ptr<font>, core::string_less>;
        using font_vector_type = core::vector<font_view>;

        data_provider_type      m_data_provider;
        fonts_map_type          m_fonts;
        core::vector<font_view> m_views;
    };

} // namespace tavros::assets
