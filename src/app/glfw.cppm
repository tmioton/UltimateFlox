// ReSharper disable CppMemberFunctionMayBeStatic
module;
#include "pch.hpp"
// Must follow Glad: GLFW includes the system GL header, and Glad errors out if that is already in.
#include <GLFW/glfw3.h>
export module glfw;

import Input;


namespace glfw {
    namespace {
        uint32_t positive_dimension(const int value) { return value > 0 ? static_cast<uint32_t>(value) : 0; }

        // Like GLFW's own hints, set by set_hints and consumed by the next Window, which enables sRGB conversion
        // once its context is current.
        bool srgb_requested{false};

        // ****** Input translation ******
        using Input::Key;

        constexpr std::pair<int, Key> KeyMap[]{
            {GLFW_KEY_SPACE, Key::Space},
            {GLFW_KEY_APOSTROPHE, Key::Apostrophe},
            {GLFW_KEY_COMMA, Key::Comma},
            {GLFW_KEY_MINUS, Key::Minus},
            {GLFW_KEY_PERIOD, Key::Period},
            {GLFW_KEY_SLASH, Key::Slash},
            {GLFW_KEY_0, Key::Zero},
            {GLFW_KEY_1, Key::One},
            {GLFW_KEY_2, Key::Two},
            {GLFW_KEY_3, Key::Three},
            {GLFW_KEY_4, Key::Four},
            {GLFW_KEY_5, Key::Five},
            {GLFW_KEY_6, Key::Six},
            {GLFW_KEY_7, Key::Seven},
            {GLFW_KEY_8, Key::Eight},
            {GLFW_KEY_9, Key::Nine},
            {GLFW_KEY_SEMICOLON, Key::Semicolon},
            {GLFW_KEY_EQUAL, Key::Equal},
            {GLFW_KEY_A, Key::A},
            {GLFW_KEY_B, Key::B},
            {GLFW_KEY_C, Key::C},
            {GLFW_KEY_D, Key::D},
            {GLFW_KEY_E, Key::E},
            {GLFW_KEY_F, Key::F},
            {GLFW_KEY_G, Key::G},
            {GLFW_KEY_H, Key::H},
            {GLFW_KEY_I, Key::I},
            {GLFW_KEY_J, Key::J},
            {GLFW_KEY_K, Key::K},
            {GLFW_KEY_L, Key::L},
            {GLFW_KEY_M, Key::M},
            {GLFW_KEY_N, Key::N},
            {GLFW_KEY_O, Key::O},
            {GLFW_KEY_P, Key::P},
            {GLFW_KEY_Q, Key::Q},
            {GLFW_KEY_R, Key::R},
            {GLFW_KEY_S, Key::S},
            {GLFW_KEY_T, Key::T},
            {GLFW_KEY_U, Key::U},
            {GLFW_KEY_V, Key::V},
            {GLFW_KEY_W, Key::W},
            {GLFW_KEY_X, Key::X},
            {GLFW_KEY_Y, Key::Y},
            {GLFW_KEY_Z, Key::Z},
            {GLFW_KEY_LEFT_BRACKET, Key::LeftBracket},
            {GLFW_KEY_BACKSLASH, Key::Backslash},
            {GLFW_KEY_RIGHT_BRACKET, Key::RightBracket},
            {GLFW_KEY_GRAVE_ACCENT, Key::GraveAccent},
            {GLFW_KEY_WORLD_1, Key::WorldOne},
            {GLFW_KEY_WORLD_2, Key::WorldTwo},
            {GLFW_KEY_ESCAPE, Key::Escape},
            {GLFW_KEY_ENTER, Key::Enter},
            {GLFW_KEY_TAB, Key::Tab},
            {GLFW_KEY_BACKSPACE, Key::Backspace},
            {GLFW_KEY_INSERT, Key::Insert},
            {GLFW_KEY_DELETE, Key::Delete},
            {GLFW_KEY_RIGHT, Key::Right},
            {GLFW_KEY_LEFT, Key::Left},
            {GLFW_KEY_DOWN, Key::Down},
            {GLFW_KEY_UP, Key::Up},
            {GLFW_KEY_PAGE_UP, Key::PageUp},
            {GLFW_KEY_PAGE_DOWN, Key::PageDown},
            {GLFW_KEY_HOME, Key::Home},
            {GLFW_KEY_END, Key::End},
            {GLFW_KEY_CAPS_LOCK, Key::CapsLock},
            {GLFW_KEY_SCROLL_LOCK, Key::ScrollLock},
            {GLFW_KEY_NUM_LOCK, Key::NumLock},
            {GLFW_KEY_PRINT_SCREEN, Key::PrintScreen},
            {GLFW_KEY_PAUSE, Key::Pause},
            {GLFW_KEY_F1, Key::F1},
            {GLFW_KEY_F2, Key::F2},
            {GLFW_KEY_F3, Key::F3},
            {GLFW_KEY_F4, Key::F4},
            {GLFW_KEY_F5, Key::F5},
            {GLFW_KEY_F6, Key::F6},
            {GLFW_KEY_F7, Key::F7},
            {GLFW_KEY_F8, Key::F8},
            {GLFW_KEY_F9, Key::F9},
            {GLFW_KEY_F10, Key::F10},
            {GLFW_KEY_F11, Key::F11},
            {GLFW_KEY_F12, Key::F12},
            {GLFW_KEY_F13, Key::F13},
            {GLFW_KEY_F14, Key::F14},
            {GLFW_KEY_F15, Key::F15},
            {GLFW_KEY_F16, Key::F16},
            {GLFW_KEY_F17, Key::F17},
            {GLFW_KEY_F18, Key::F18},
            {GLFW_KEY_F19, Key::F19},
            {GLFW_KEY_F20, Key::F20},
            {GLFW_KEY_F21, Key::F21},
            {GLFW_KEY_F22, Key::F22},
            {GLFW_KEY_F23, Key::F23},
            {GLFW_KEY_F24, Key::F24},
            {GLFW_KEY_F25, Key::F25},
            {GLFW_KEY_KP_0, Key::KP0},
            {GLFW_KEY_KP_1, Key::KP1},
            {GLFW_KEY_KP_2, Key::KP2},
            {GLFW_KEY_KP_3, Key::KP3},
            {GLFW_KEY_KP_4, Key::KP4},
            {GLFW_KEY_KP_5, Key::KP5},
            {GLFW_KEY_KP_6, Key::KP6},
            {GLFW_KEY_KP_7, Key::KP7},
            {GLFW_KEY_KP_8, Key::KP8},
            {GLFW_KEY_KP_9, Key::KP9},
            {GLFW_KEY_KP_DECIMAL, Key::KPDecimal},
            {GLFW_KEY_KP_DIVIDE, Key::KPDivide},
            {GLFW_KEY_KP_MULTIPLY, Key::KPMultiply},
            {GLFW_KEY_KP_SUBTRACT, Key::KPSubtract},
            {GLFW_KEY_KP_ADD, Key::KPAdd},
            {GLFW_KEY_KP_ENTER, Key::KPEnter},
            {GLFW_KEY_KP_EQUAL, Key::KPEqual},
            {GLFW_KEY_LEFT_SHIFT, Key::LeftShift},
            {GLFW_KEY_LEFT_CONTROL, Key::LeftControl},
            {GLFW_KEY_LEFT_ALT, Key::LeftAlt},
            {GLFW_KEY_LEFT_SUPER, Key::LeftSuper},
            {GLFW_KEY_RIGHT_SHIFT, Key::RightShift},
            {GLFW_KEY_RIGHT_CONTROL, Key::RightControl},
            {GLFW_KEY_RIGHT_ALT, Key::RightAlt},
            {GLFW_KEY_RIGHT_SUPER, Key::RightSuper},
            {GLFW_KEY_MENU, Key::Menu},
        };
        static_assert(std::size(KeyMap) == Input::KeyCount, "every Input::Key needs exactly one GLFW mapping");

        constexpr std::array<Key, GLFW_KEY_LAST + 1> make_key_lookup() {
            std::array<Key, GLFW_KEY_LAST + 1> table{};
            table.fill(Key::Unknown);
            std::array<bool, Input::KeyCount> seen{};
            for (const auto &[glfw_key, key] : KeyMap) {
                auto &mapped = seen[static_cast<std::size_t>(key)];
                if (mapped or table[static_cast<std::size_t>(glfw_key)] != Key::Unknown) {
                    throw "KeyMap maps a key twice";
                }
                mapped = true;
                table[static_cast<std::size_t>(glfw_key)] = key;
            }
            return table;
        }

        constexpr auto KeyLookup = make_key_lookup();

        Key to_key(const int key) {
            return key >= 0 and key <= GLFW_KEY_LAST ? KeyLookup[static_cast<std::size_t>(key)] : Key::Unknown;
        }

        static_assert(GLFW_MOUSE_BUTTON_LEFT == 0 and GLFW_MOUSE_BUTTON_RIGHT == 1 and GLFW_MOUSE_BUTTON_MIDDLE == 2);
        static_assert(GLFW_MOUSE_BUTTON_LAST + 1 == static_cast<int>(Input::MouseButtonCount));

        Input::MouseButton to_mouse_button(const int button) {
            return button >= 0 and button <= GLFW_MOUSE_BUTTON_LAST
                ? static_cast<Input::MouseButton>(button)
                : Input::MouseButton::Unknown;
        }

        Input::Action to_action(const int action) {
            switch (action) {
                case GLFW_PRESS: return Input::Action::Press;
                case GLFW_REPEAT: return Input::Action::Repeat;
                default: return Input::Action::Release;
            }
        }

        static_assert(
            GLFW_MOD_SHIFT == std::to_underlying(Input::Mod::Shift)
            and GLFW_MOD_CONTROL == std::to_underlying(Input::Mod::Control)
            and GLFW_MOD_ALT == std::to_underlying(Input::Mod::Alt)
            and GLFW_MOD_SUPER == std::to_underlying(Input::Mod::Super)
            and GLFW_MOD_CAPS_LOCK == std::to_underlying(Input::Mod::CapsLock)
            and GLFW_MOD_NUM_LOCK == std::to_underlying(Input::Mod::NumLock)
        );

        Input::Mod to_mods(const int mods) {
            constexpr int known = GLFW_MOD_SHIFT | GLFW_MOD_CONTROL | GLFW_MOD_ALT | GLFW_MOD_SUPER |
                GLFW_MOD_CAPS_LOCK | GLFW_MOD_NUM_LOCK;
            return static_cast<Input::Mod>(mods & known);
        }

        // ****** Input callbacks ******
        Input::Bus& bus_of(GLFWwindow *window) {
            return *static_cast<Input::Bus*>(glfwGetWindowUserPointer(window));
        }

        void on_cursor_pos(GLFWwindow *window, const double x, const double y) {
            Input::Bus &bus = bus_of(window);
            bus.cursor = glm::dvec2{x, y};
            bus.events.emplace_back(Input::CursorEvent{bus.cursor});
        }

        void on_key(GLFWwindow *window, const int key, const int scancode, const int action, const int mods) {
            Input::Bus &bus = bus_of(window);
            bus.events.emplace_back(
                Input::KeyEvent{
                    .cursor = bus.cursor, .scancode = scancode, .key = to_key(key), .action = to_action(action),
                    .mods = to_mods(mods)
                }
            );
        }

        void on_mouse_button(GLFWwindow *window, const int button, const int action, const int mods) {
            Input::Bus &bus = bus_of(window);
            bus.events.emplace_back(
                Input::MouseButtonEvent{
                    .cursor = bus.cursor, .button = to_mouse_button(button), .action = to_action(action),
                    .mods = to_mods(mods)
                }
            );
        }

        void on_scroll(GLFWwindow *window, const double x_offset, const double y_offset) {
            Input::Bus &bus = bus_of(window);
            bus.events.emplace_back(Input::ScrollEvent{.cursor = bus.cursor, .offset = glm::dvec2{x_offset, y_offset}});
        }

        void on_char(GLFWwindow *window, const unsigned int codepoint) {
            Input::Bus &bus = bus_of(window);
            bus.events.emplace_back(
                Input::TextEvent{.cursor = bus.cursor, .codepoint = static_cast<char32_t>(codepoint)}
            );
        }
    } // namespace

    export class Library {
    public:
        Library() {
            glfwSetErrorCallback(
                [](const int code, const char *message) {
                    std::cerr << "[GLFW] " << code << ": " << message << '\n';
                }
            );

            if (glfwInit() == GLFW_FALSE) {
                throw std::runtime_error("Failed to initialize GLFW");
            }
        }

        ~Library() { glfwTerminate(); }
    };


    export struct Hints {
        int  samples{0};
        int  red_bits{8};
        int  green_bits{8};
        int  blue_bits{8};
        int  refresh_rate{GLFW_DONT_CARE};
        bool visible{true};
        bool decorated{true};
        bool resizable{true};
        bool transparent_framebuffer{false};
        bool scale_to_monitor{false};
        bool srgb{false};
        bool debug_context{false};
        bool stereo{false};
    };


    export void set_hints(const Hints &hints) {
        // ****** Hard Constraints ******
        // Must match available capabilities exactly.
        glfwWindowHint(GLFW_STEREO, hints.stereo);

        // Rendering breaks when this is false; the cause hasn't been found.
        glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);

        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
        //glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
        //glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

        // Safe to switch to EGL/OSMesa because Window loads Glad through glfwGetProcAddress;
        // a loader that assumes the native API would break.
        glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_NATIVE_CONTEXT_API);
        //glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_OSMESA_CONTEXT_API);
        //glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);

        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        //glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
        //glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);

        // ****** Soft Constraints ******
        // **** OpenGL ****
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);

        //glfwWindowHint(GLFW_CONTEXT_ROBUSTNESS, GLFW_NO_RESET_NOTIFICATION);
        //glfwWindowHint(GLFW_CONTEXT_ROBUSTNESS, GLFW_LOSE_CONTEXT_ON_RESET);
        //glfwWindowHint(GLFW_CONTEXT_ROBUSTNESS, GLFW_NO_ROBUSTNESS);

        // https://registry.khronos.org/OpenGL/extensions/KHR/KHR_context_flush_control.txt
        glfwWindowHint(GLFW_CONTEXT_RELEASE_BEHAVIOR, GLFW_ANY_RELEASE_BEHAVIOR);
        //glfwWindowHint(GLFW_CONTEXT_RELEASE_BEHAVIOR, GLFW_RELEASE_BEHAVIOR_FLUSH);
        //glfwWindowHint(GLFW_CONTEXT_RELEASE_BEHAVIOR, GLFW_RELEASE_BEHAVIOR_NONE);

        glfwWindowHint(GLFW_CONTEXT_NO_ERROR, GLFW_FALSE);
        glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, hints.debug_context);

        // **** Window & Framebuffer ****
        // glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, hints.resizable);
        glfwWindowHint(GLFW_VISIBLE, hints.visible);
        glfwWindowHint(GLFW_DECORATED, hints.decorated);
        glfwWindowHint(GLFW_FOCUSED, GLFW_TRUE);
        glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_TRUE);
        glfwWindowHint(GLFW_FLOATING, GLFW_FALSE);
        glfwWindowHint(GLFW_MAXIMIZED, GLFW_FALSE);
        glfwWindowHint(GLFW_CENTER_CURSOR, GLFW_TRUE);
        glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, hints.transparent_framebuffer);
        glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_TRUE);
        glfwWindowHint(GLFW_SCALE_TO_MONITOR, hints.scale_to_monitor);
        glfwWindowHint(GLFW_SAMPLES, hints.samples);
        glfwWindowHint(GLFW_REFRESH_RATE, hints.refresh_rate);
        glfwWindowHint(GLFW_RED_BITS, hints.red_bits);
        glfwWindowHint(GLFW_GREEN_BITS, hints.green_bits);
        glfwWindowHint(GLFW_BLUE_BITS, hints.blue_bits);

        glfwWindowHint(GLFW_SRGB_CAPABLE, hints.srgb);
        srgb_requested = hints.srgb;
    }


    export struct VideoMode {
        int width;
        int height;
        int red_bits;
        int green_bits;
        int blue_bits;
        int refresh_rate;
    };

    export VideoMode primary_video_mode() {
        GLFWmonitor *      monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode *mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
        if (!mode) {
            throw std::runtime_error("No primary monitor to query a video mode from");
        }

        return {
            .width = mode->width,
            .height = mode->height,
            .red_bits = mode->redBits,
            .green_bits = mode->greenBits,
            .blue_bits = mode->blueBits,
            .refresh_rate = mode->refreshRate
        };
    }


    export struct Window {
        GLFWwindow *handle{nullptr};

        struct Metrics {
            struct Changes {
                bool logical_extent;
                bool framebuffer_extent;
                bool content_scale;
                bool iconified;

                explicit operator bool() const {
                    return logical_extent or framebuffer_extent or content_scale or iconified;
                }
            };

            // Window width and height in screen coordinates, not framebuffer pixels.
            glm::uvec2 logical_extent;
            // Framebuffer width and height in pixels.
            glm::uvec2 framebuffer_extent;
            // Horizontal and vertical content scaling factors reported by GLFW.
            glm::fvec2 content_scale;
            // Whether the window is minimized.
            bool       iconified;

            [[nodiscard]] Changes changed(const Metrics &rhs) const {
                return {
                    .logical_extent = logical_extent != rhs.logical_extent,
                    .framebuffer_extent = framebuffer_extent != rhs.framebuffer_extent,
                    .content_scale = content_scale != rhs.content_scale,
                    .iconified = iconified != rhs.iconified
                };
            }
        };

        Window(
            const int    width,
            const int    height,
            const char * title,
            GLFWmonitor *monitor = nullptr,
            GLFWwindow * share = nullptr
        )
            : handle(glfwCreateWindow(width, height, title, monitor, share)) {
            if (!handle) {
                glfwPollEvents();
                throw std::runtime_error("Failed to create GLFW window");
            }
            glfwMakeContextCurrent(handle);

            if (!gladLoadGL(glfwGetProcAddress)) {
                glfwDestroyWindow(handle);
                glfwPollEvents();
                throw std::runtime_error("Failed to initialize OpenGL context");
            }

            if (srgb_requested) {
                glEnable(GL_FRAMEBUFFER_SRGB);
            }

            std::cout << "GLFW " << glfwGetVersionString() << std::endl;
            std::cout << "OpenGL " << glGetString(GL_VERSION) << std::endl;

            // GLFW_SAMPLES is a soft constraint, so report what the driver actually gave us.
            std::cout << "MSAA samples: " << samples() << std::endl;
        }

        explicit Window(GLFWwindow *window) : handle(window) {}

        Window(const Window &) = delete;
        Window& operator=(const Window &) = delete;

        Window(Window &&other) noexcept : handle(std::exchange(other.handle, nullptr)) {}

        Window& operator=(Window &&other) noexcept {
            std::swap(handle, other.handle);
            return *this;
        }

        ~Window() {
            glfwDestroyWindow(handle);
            handle = nullptr;
        }

        void poll_events() const { // NOLINT(*-convert-member-functions-to-static)
            glfwPollEvents();
        }

        void attach_input(Input::Bus &bus) const {
            glfwSetWindowUserPointer(handle, &bus);

            glfwSetCursorPosCallback(handle, on_cursor_pos);
            glfwSetKeyCallback(handle, on_key);
            glfwSetMouseButtonCallback(handle, on_mouse_button);
            glfwSetScrollCallback(handle, on_scroll);
            glfwSetCharCallback(handle, on_char);
        }

        void sync_cursor(Input::Bus &bus) const {
            double x, y;
            glfwGetCursorPos(handle, &x, &y);
            bus.cursor = glm::dvec2{x, y};
        }

        void swap_interval(const int interval) const { // NOLINT(*-convert-member-functions-to-static)
            glfwSwapInterval(interval);
        }

        void swap_buffers() const { glfwSwapBuffers(handle); }

        [[nodiscard]] int samples() const { // NOLINT(*-convert-member-functions-to-static)
            GLint value{0};
            glGetIntegerv(GL_SAMPLES, &value);
            return value;
        }

        // ReSharper disable once CppNonExplicitConversionOperator
        operator GLFWwindow*() const { return handle; } // NOLINT(*-explicit-constructor)

        [[nodiscard]] Metrics get_metrics() const {
            int logical_width, logical_height;
            glfwGetWindowSize(handle, &logical_width, &logical_height);
            int framebuffer_width, framebuffer_height;
            glfwGetFramebufferSize(handle, &framebuffer_width, &framebuffer_height);
            float content_scale_x, content_scale_y;
            glfwGetWindowContentScale(handle, &content_scale_x, &content_scale_y);

            return {
                .logical_extent = glm::uvec2{positive_dimension(logical_width), positive_dimension(logical_height)},
                .framebuffer_extent =
                glm::uvec2{positive_dimension(framebuffer_width), positive_dimension(framebuffer_height)},
                .content_scale = glm::fvec2{content_scale_x, content_scale_y},
                .iconified = glfwGetWindowAttrib(handle, GLFW_ICONIFIED) != GLFW_FALSE
            };
        }

        [[nodiscard]] bool should_close() const { return glfwWindowShouldClose(handle) != GLFW_FALSE; }

        void should_close(const bool value) const { glfwSetWindowShouldClose(handle, value); }
    };
} // namespace glfw
