#include <tavros/ui/widgets/input/text_field.hpp>

#include <tavros/core/utf.hpp>

namespace tavros::ui
{

    text_field::text_field()
    {
        set_rows(1);
        set_max_length(4096);
    }

    bool text_field::is_char_allowed(char32 c) const noexcept
    {
        return !core::is_unicode_whitespace(c);
    }

} // namespace tavros::ui
