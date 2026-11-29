module;
#include "pch.hpp"
export module Input;

import Common;


namespace Input {
    export enum class Key : std::uint16_t {
        Space = 0,
        Apostrophe, /* ' */
        Comma,      /* , */
        Minus,      /* - */
        Period,     /* . */
        Slash,      /* / */
        Zero,
        One,
        Two,
        Three,
        Four,
        Five,
        Six,
        Seven,
        Eight,
        Nine,
        Semicolon, /* ; */
        Equal,     /* = */
        A,
        B,
        C,
        D,
        E,
        F,
        G,
        H,
        I,
        J,
        K,
        L,
        M,
        N,
        O,
        P,
        Q,
        R,
        S,
        T,
        U,
        V,
        W,
        X,
        Y,
        Z,
        LeftBracket,  /* [ */
        Backslash,    /* \ */
        RightBracket, /* ] */
        GraveAccent,  /* ` */
        WorldOne,     /* non-US #1 */
        WorldTwo,     /* non-US #2 */
        //Function keys
        Escape,
        Enter,
        Tab,
        Backspace,
        Insert,
        Delete,
        Right,
        Left,
        Down,
        Up,
        PageUp,
        PageDown,
        Home,
        End,
        CapsLock,
        ScrollLock,
        NumLock,
        PrintScreen,
        Pause,
        F1,
        F2,
        F3,
        F4,
        F5,
        F6,
        F7,
        F8,
        F9,
        F10,
        F11,
        F12,
        F13,
        F14,
        F15,
        F16,
        F17,
        F18,
        F19,
        F20,
        F21,
        F22,
        F23,
        F24,
        F25,
        KP0,
        KP1,
        KP2,
        KP3,
        KP4,
        KP5,
        KP6,
        KP7,
        KP8,
        KP9,
        KPDecimal,
        KPDivide,
        KPMultiply,
        KPSubtract,
        KPAdd,
        KPEnter,
        KPEqual,
        LeftShift,
        LeftControl,
        LeftAlt,
        LeftSuper,
        RightShift,
        RightControl,
        RightAlt,
        RightSuper,
        Menu,
        Last = Menu,
        // media keys, some non-US keys. Deliberately past Last, so it falls
        //   outside anything sized by KeyCount.
        Unknown
    };

    export enum class MouseButton : std::uint16_t {
        One = 0,
        Two,
        Three,
        Four,
        Five,
        Six,
        Seven,
        Eight,
        Last   = Eight,
        Left   = One,
        Right  = Two,
        Middle = Three,
        // Deliberately past Last, like Key::Unknown.
        Unknown
    };

    export constexpr std::size_t KeyCount{static_cast<std::size_t>(Key::Last) + 1};
    export constexpr std::size_t MouseButtonCount{static_cast<std::size_t>(MouseButton::Last) + 1};

    export enum class Action : std::uint8_t {
        Press, Release, Repeat
    };

    export enum class Mod : std::uint8_t {
        None     = 0,
        Shift    = 1 << 0,
        Control  = 1 << 1,
        Alt      = 1 << 2,
        Super    = 1 << 3,
        CapsLock = 1 << 4,
        NumLock  = 1 << 5,
    };

    export constexpr Mod operator|(const Mod lhs, const Mod rhs) {
        return static_cast<Mod>(std::to_underlying(lhs) | std::to_underlying(rhs));
    }

    export constexpr Mod operator&(const Mod lhs, const Mod rhs) {
        return static_cast<Mod>(std::to_underlying(lhs) & std::to_underlying(rhs));
    }

    export constexpr bool has(const Mod mods, const Mod flags) { return (mods & flags) == flags; }

    export struct CursorEvent {
        glm::dvec2 cursor;
    };

    export struct KeyEvent {
        glm::dvec2 cursor;
        int        scancode; // Physical key as a USB HID usage code, the same on every OS.
        Key        key;
        Action     action;
        Mod        mods;
    };

    export struct MouseButtonEvent {
        glm::dvec2  cursor;
        MouseButton button;
        Action      action;
        Mod         mods;
    };

    export struct ScrollEvent {
        glm::dvec2 cursor;
        glm::dvec2 offset;
    };

    export struct TextEvent {
        glm::dvec2 cursor;
        char32_t   codepoint;
    };

    export using Event = std::variant<CursorEvent, KeyEvent, MouseButtonEvent, ScrollEvent, TextEvent>;

    export struct Bus {
        std::vector<Event> events;
        glm::dvec2         cursor{0.0, 0.0}; // Cached cursor position for events.

        void clear() { events.clear(); }

        Bus() = default;

        Bus(const Bus &) = delete;
        Bus(Bus &&) = delete;

        Bus& operator=(const Bus &) = delete;
        Bus& operator=(Bus &&) = delete;
    };
} // namespace Input
