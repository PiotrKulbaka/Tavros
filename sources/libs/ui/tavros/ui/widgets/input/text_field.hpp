#include <tavros/ui/widgets/input/text_input.hpp>

namespace tavros::ui
{

    class text_field : public text_input
    {
    public:
        explicit text_field();
        ~text_field() noexcept = default;

    protected:
        bool is_char_allowed(char32 c) const noexcept override;

    private:
        using text_input::set_rows;
    };

} // namespace tavros::ui
