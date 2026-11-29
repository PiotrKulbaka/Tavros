#pragma once


namespace tavros::ui
{

    struct key_modifiers
    {
        bool shift = false;
        bool ctrl = false;
        bool alt = false;
    };

    struct pointer_event
    {
        math::vec2    pos;
        mouse_button  button{};        // для move не используется
        key_modifiers modifiers;
        uint8         click_count = 0; // 1: клик, 2: двойной
    };

    struct wheel_event
    {
        math::vec2    pos;
        math::vec2    delta;
        key_modifiers modifiers;
    }; // delta в щелчках
    struct key_event
    {
        keyboard_key  key{};
        key_modifiers modifiers;
        bool          repeat = false;
    };
    struct text_event
    {
        char32_t codepoint = 0;
    };

    class input_router
    {
    public:
        void mouse_down(view& root, const pointer_event& e);
        void mouse_move(view& root, const pointer_event& e);
        void mouse_up(view& root, const pointer_event& e);
        void mouse_leave();                        // курсор ушёл из окна
        void cancel();                             // захват отобрала система
        void forget(const view& subtree) noexcept; // перед удалением или скрытием view

        bool key_down(const key_event& e);         // false: в UI получателя нет
        bool key_up(const key_event& e);
        bool text(const text_event& e);

        void set_focus(view* v); // можно звать и из кода
        void window_focus_lost();

    private:
        void update_hover(view& root, math::vec2 pos);
        void set_hovered(view* v);

        view*  m_hovered = nullptr;
        view*  m_captured = nullptr;
        uint32 m_pressed = 0; // биты зажатых кнопок
    };

} // namespace tavros::ui
