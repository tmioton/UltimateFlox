#include "pch.hpp"

// #include "Algorithm/DirectLoopAlgorithm.hpp"
// #include "Algorithm/QuadtreeAlgorithm.hpp"
// #include "Algorithm/ThreadedAlgorithm.hpp"
// #include "Algorithm/DirectComputeAlgorithm.hpp"

// #define FLOX_DEBUG_TIMINGS

import Common;
import Input;
import glfw;

import Boid;
import Flock;
import Rectangle;
import Camera;

import ThreadedAlgorithm;

import BufferAllocator;
import DebugCommon;
import DebugGeometry;
import DebugRenderer;
import DebugWriter;
import DrawList;
import FlockRenderer;
import ImmediateWriter;
import QuadtreeWriter;
import WorldBlock;

using namespace lwvl::debug;

using HostClock = std::chrono::steady_clock;


/* Ideas:
  . Singular "Systems" global class that stores the other classes we would have made globals.
  . Job system with local and global queues https://www.youtube.com/watch?v=1ZMasi_9g_A
  . Background texture displaying the path of the boid?
  . Compute shaders
  . Shader uniform buffers
  . Dev console
  . Single large renderer class
    . Maintains small objects that represent a piece of the pipeline like a texture
    . Attach small objects to one "pipeline", can be easily swapped out
    . Helps with the "attach camera to every shader" issue.
    ? Objects like uniforms have "Static", "Dynamic", and "Stream" properties to mark how often they should be updated.

spdlog is just a less readable output to the console.
 When we have something special to output to, then we'll use spdlog.
*/

namespace {
    // Helper template to combine lambdas (C++17+)
    template <class ...Ts>
    struct overloaded : Ts ... {
        using Ts::operator() ...;
    };

    // Explicit deduction guide (needed in C++17, optional in C++20)
    template <class ...Ts>
    overloaded(Ts ...) -> overloaded<Ts ...>;
}

template <class Clock>
static double delta(std::chrono::time_point<Clock> start) {
    return 0.000001 * static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(
        HostClock::now() - start
    ).count());
}


int run() {
    glfw::Library glfw_lib;

    size_t     flock_size = 1024;
    float      world_bound = 500.0f;
    int        sample_count = 0; // MSAA samples per pixel; 0 disables, 4 is a typical choice.
    const auto [w, h] = [sample_count] {
        const glfw::VideoMode mode = glfw::primary_video_mode();

        glfw::set_hints(
            glfw::Hints{
                .samples = sample_count,
                .red_bits = mode.red_bits,
                .green_bits = mode.green_bits,
                .blue_bits = mode.blue_bits,
                .refresh_rate = mode.refresh_rate,
                .visible = true,
                .resizable = false,
                .debug_context = Debug
            }
        );

        return std::tuple(static_cast<int>(mode.width * 0.9), static_cast<int>(mode.height * 0.9));
    }();

    auto window{
        glfw::Window{w, h, "Flox"}
    };
    window.swap_interval(0);

    const auto [width, height] = [](glfw::Window::Metrics window_metrics) {
        return std::tuple(window_metrics.logical_extent.x, window_metrics.logical_extent.y);
    }(window.get_metrics());

    lwvl::Program::clear();
    // Must outlive the frame loop; its destructor unregisters the GL debug callback.
    GLEventListener listener(
        [](
            [[maybe_unused]] const Source       source,
            [[maybe_unused]] const Type         type,
            [[maybe_unused]] const Severity     severity,
            [[maybe_unused]] const unsigned int id,
            [[maybe_unused]] const int          length,
            [[maybe_unused]] const char *       message,
            [[maybe_unused]] const void *       userState
        ) {
            if (type != Type::OTHER) {
                std::cout << "[OpenGL] " << message << std::endl;
            }
        },
        Debug
    );

    Input::Bus input_bus;
    window.attach_input(input_bus);

    // Move all of this to Register type variables
    bool   console_open = false;
    bool   paused = false;
    bool   debug_visual = false;
    bool   render_boids = true;
    bool   render_vision = false;
    bool   render_quadtree_colored = false;
    bool   render_quadtree_lines = false;
    bool   render_debug_rectangles = false;
    bool   mouse_1_pressed = false;
    Vector cursor_position{0.0f, 0.0f};
    Color  clear_color{0.0f, 0.0f, 0.0f, 1.0f};

    const float  aspect = static_cast<float>(width) / static_cast<float>(height);
    const Vector bounds{
        aspect >= 1.0f ? world_bound * aspect : world_bound,
        aspect < 1.0f ? world_bound * aspect : world_bound
    };
    const Rectangle bounding_box{bounds};

    Flock flock{flock_size};

    // Unused algorithms are dead code, but having them as components allows easier testing.
    //DirectLoopAlgorithm direct_loop_algorithm{bounds};
    //QuadtreeAlgorithm quadtree_algorithm{bounds};
    ThreadedAlgorithm threaded_algorithm{bounds};
    //DirectComputeAlgorithm compute_algorithm {bounding_box};
    //structures::Quadtree<std::ptrdiff_t> quadtree {bounding_box};

    //Algorithm* algorithm = &direct_loop_algorithm;
    //QuadtreeAlgorithm *qt_algorithm = &quadtree_algorithm;
    ThreadedAlgorithm *qt_algorithm = &threaded_algorithm;
    Algorithm *        algorithm = &threaded_algorithm;
    //Algorithm *algorithm = &compute_algorithm;

    Projection projection{
        1.0f / bounds.x,
        0.0f,
        0.0f,
        0.0f,
        0.0f,
        1.0f / bounds.y,
        0.0f,
        0.0f,
        0.0f,
        0.0f,
        1.0f,
        0.0f,
        0.0f,
        0.0f,
        0.0f,
        1.0f
    };

    // Lay out test points for the 4 sides of the screen. Passing them is how we test if the camera is too far.
    Camera camera{bounding_box, bounds};
    Camera static_camera{bounding_box, bounds};

    //Camera &active_camera {camera};
    Camera &active_camera{static_camera};

    FlockRenderer renderer{flock_size};

    // rectangle_renderer.push(bounding_box);
    // auto camera_rectangle_link = rectangle_renderer.push(bounding_box, Color{0.94118f, 0.63529f, 0.00784f, 1.0f});

    Model classic_model{loadObject(boidShape, classicIndices, lwvl::PrimitiveMode::Lines)};
    Model filled_model{loadObject(boidShape, filledIndices, lwvl::PrimitiveMode::Triangles)};
    Model vision_model{loadObject(visionShape, visionIndices, lwvl::PrimitiveMode::Lines)};

    Model *active_model = &filled_model;

    renderer.attachData(&classic_model);
    renderer.attachData(&filled_model);
    renderer.attachData(&vision_model);

    DefaultBoidShader default_boid_shader{};
    SpeedDebugShader  speed_debug_shader{};
    VisionShader      vision_shader{};
    BoidShader *      active_shader = &default_boid_shader;

    Render::BufferAllocator buffer_allocator;

    WorldBlock world_block;
    world_block.projection(projection);

    Render::Debug::Geometry             debug_geometry{buffer_allocator};
    std::vector<Render::Debug::Writer*> debug_writers{};
    Render::Debug::ImmediateWriter      debug_immediate{};

    Render::Debug::Renderer debug_renderer{};

    #ifdef FLOX_SHOW_DEBUG_INFO
    std::cout << "Setup took " << delta(setup_start) << " seconds." << std::endl;
    auto second_start = HostClock::now();
    #endif
    auto frame_start = HostClock::now();

    #ifdef FLOX_SHOW_DEBUG_INFO
    double event_duration_average = 0.0;
    double update_duration_average = 0.0;
    double render_update_duration_average = 0.0;
    double render_duration_average = 0.0;
    #endif

    //L.pushNumber(1.0 / 60.0);
    //L.setGlobal("fps");

    // glPolygonMode( GL_FRONT_AND_BACK, GL_LINE );

    #ifdef FLOX_DEBUG_TIMINGS
    std::ofstream file;
    file.open("UltimateFlox - Frame Times.txt");
    int total_frame_count = 0;
    #endif

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    uint64_t render_tick{0};
    for (int frame_count = 1; !window.should_close(); frame_count++) {
        // Calculate the time since last frame
        const auto dt = static_cast<float>(delta(frame_start));
        frame_start = HostClock::now();

        #ifdef FLOX_DEBUG_TIMINGS
        if (total_frame_count >= 1800) {
            window.should_close(true);
            continue;
        }
        #endif


        #ifdef FLOX_SHOW_DEBUG_INFO
        auto average_start = HostClock::now();
        #endif

        // Fill event stack
        window.poll_events();

        // Handle incoming events
        for (const auto &e : input_bus.events) {
            // This is where we need an event system with the ability to consume events
            // bool handle_event(...) { return true; }

            std::visit(
                overloaded{
                    [&](const Input::CursorEvent &event) {
                        const Vector cursor_previous_position = cursor_position;
                        {
                            const auto x_pos = static_cast<float>(event.cursor.x) / static_cast<float>(width);
                            const auto y_pos = 1.0f - (static_cast<float>(event.cursor.y) / static_cast<float>(height));
                            cursor_position = Vector{
                                (x_pos * 2.0f - 1.0f) * bounds.x, (y_pos * 2.0f - 1.0f) * bounds.y
                            };
                        }

                        if (!mouse_1_pressed) {
                            return;
                        }

                        const Vector cursor_delta{cursor_position - cursor_previous_position};

                        // Can't move left if the left edge of the camera would extend too far off the space.
                        // bounds / zoom level is acceptable camera space?
                        // Extra: Camera is context-aware. Quadtree can grow the allowed camera space.

                        const Vector slowdown{1.0f / (glm::log(active_camera.zoom_vector()) * 3.0f + 1.0f + Epsilon)};
                        const Vector camera_delta{-cursor_delta * slowdown};

                        active_camera.move(camera_delta);
                        // camera_rectangle_link.get().rectangle = active_camera.box();
                    },
                    [&](const Input::KeyEvent &event) {
                        if (event.action != Input::Action::Release) {
                            return;
                        }

                        //if (event.mods & GLFW_MOD_SHIFT && event.key == GLFW_KEY_ESCAPE) {
                        if (event.key == Input::Key::Escape) {
                            window.should_close(true);
                            return;
                        }

                        if (event.key == Input::Key::GraveAccent) {
                            console_open ^= true;
                            return;
                        }

                        if (console_open) {
                            return;
                        }

                        switch (event.key) {
                                using Input::Key;
                            case Key::Space: paused ^= true;
                                return;
                            case Key::One: if (active_model == &filled_model && active_shader == &default_boid_shader) {
                                    // default_boid_shader.nextColor();
                                } else {
                                    active_model = &filled_model;
                                }
                                return;
                            case Key::Two: if (active_model == &classic_model && active_shader == &
                                    default_boid_shader) {
                                    // default_boid_shader.nextColor();
                                } else {
                                    active_model = &classic_model;
                                }
                                return;
                            case Key::B: render_boids ^= true;
                                return;
                            case Key::V: render_vision ^= true;
                                return;
                            case Key::Q: render_quadtree_lines ^= true;
                                return;
                            case Key::C: render_quadtree_colored ^= true;
                                return;
                            case Key::S: debug_visual ^= true;
                                if (debug_visual) {
                                    active_shader = &speed_debug_shader;
                                } else {
                                    active_shader = &default_boid_shader;
                                }
                                return;
                            default: return;
                        }
                    },
                    [&](const Input::MouseButtonEvent &event) {
                        if (event.button == Input::MouseButton::One) {
                            mouse_1_pressed = event.action == Input::Action::Press;
                        }
                    },
                    [&](const Input::ScrollEvent &event) {
                        constexpr float zoom_multiplier = 0.5f;
                        const float     current_zoom{active_camera.zoom()};
                        const auto      offset = static_cast<float>(event.offset.y) * zoom_multiplier;
                        float           new_zoom = current_zoom;

                        // Figure out a good multiplier for scroll zoom.
                        if (current_zoom + offset < 1.0f) {
                            new_zoom = 1.0f;
                        } else if (current_zoom + offset > 25.0f) {
                            new_zoom = 25.0f;
                        } else {
                            new_zoom += offset;
                        }

                        if (new_zoom == current_zoom) {
                            return;
                        }

                        active_camera.zoom(new_zoom);
                        // camera_rectangle_link.get().rectangle = active_camera.box();
                    },
                    [&](const Input::TextEvent &event) {},
                },
                e
            );
        }

        input_bus.clear();

        #ifdef FLOX_SHOW_DEBUG_INFO
        event_duration_average += delta(average_start);
        average_start = HostClock::now();
        #else
        #ifdef FLOX_DEBUG_TIMINGS
        auto averageStart = HostClock::now();
        #endif
        #endif

        // Update engine
        bool do_updates = !paused && !console_open;
        if (do_updates) {
            flock.update(algorithm, dt);
        }

        #ifdef FLOX_DEBUG_TIMINGS
        auto update_delta = std::chrono::duration_cast<std::chrono::microseconds>(HostClock::now() - average_start).
            count();
        if (total_frame_count > 1199) {
            if (total_frame_count == 1200) {
                std::cout << "Started timing capture." << std::endl;
                file << update_delta;
            } else {
                file << ',' << update_delta;
            }
        }
        ++total_frame_count;
        #endif
        #ifdef FLOX_SHOW_DEBUG_INFO
        update_duration_average += delta(average_start);
        average_start = HostClock::now();
        #endif

        // Rendering
        world_block.view(static_camera.data());
        world_block.update();
        world_block.bind();

        if (render_boids || render_vision) {
            renderer.update(flock.boids());
        }

        #ifdef FLOX_SHOW_DEBUG_INFO
        render_update_duration_average += delta(average_start);
        average_start = HostClock::now();
        #endif

        if (!render_quadtree_colored) {
            glClearColor(clear_color.r, clear_color.g, clear_color.b, clear_color.a);
        } else {
            glClearColor(0.43137f, 0.64314f, 0.74902f, 1.0f);
        }
        lwvl::clear();

        Render::Debug::QuadtreeWriter quadtree_color_writer{
            {.mode = Render::DrawMode::Triangles}, qt_algorithm->tree()
        };
        if (render_quadtree_colored) {
            debug_writers.emplace_back(&quadtree_color_writer);
        }

        Render::Debug::QuadtreeWriter quadtree_line_writer{
            {.mode = Render::DrawMode::Lines}, qt_algorithm->tree()
        };
        if (render_quadtree_lines) {
            debug_writers.emplace_back(&quadtree_line_writer);
        }

        if (render_debug_rectangles) {
            debug_immediate.rect(bounding_box, glm::fvec4{1.0f, 1.0f, 1.0f, 1.0f});
            debug_immediate.rect(active_camera.box(), glm::fvec4{1.0f, 1.0f, 1.0f, 1.0f});
        }

        // Always registered: when nothing was submitted it has no sections and costs nothing.
        debug_writers.emplace_back(&debug_immediate);

        buffer_allocator.update(render_tick);
        debug_renderer.draw(debug_geometry.write(debug_writers));
        debug_writers.clear();
        debug_immediate.clear();

        if (render_vision) {
            vision_shader.radius(Boid::cohesiveRadius);
            renderer.draw(&vision_model, &vision_shader);
            vision_shader.radius(Boid::disruptiveRadius);
            renderer.draw(&vision_model, &vision_shader);
        }

        if (render_boids) {
            renderer.draw(active_model, active_shader);
        }

        window.swap_buffers();

        #ifdef FLOX_SHOW_DEBUG_INFO
        render_duration_average += delta(average_start);
        #endif

        if (delta(frame_start) <= 0.008) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        // Framerate display
        if ((frame_count & 0x3F) == 0) {
            #ifdef FLOX_SHOW_DEBUG_INFO
            double fps = 64.0 / delta(second_start);
            second_start = HostClock::now();
            const auto frameth = 1.0 / static_cast<double>(frame_count);
            std::cout << "Average framerate for last " << frame_count << " frames: " << fps << " | " << 1.0 / fps << 's'
                << '\n';
            std::cout << "Event updates: " << event_duration_average * frameth << "s, ";
            std::cout << "Flock updates: " << update_duration_average * frameth << "s, ";
            std::cout << "Rendering Updates: " << render_update_duration_average * frameth << "s, ";
            std::cout << "Rendering: " << render_duration_average * frameth << 's' << '\n';
            std::cout << '\n';

            // Reset time variables.
            event_duration_average = 0.0;
            update_duration_average = 0.0;
            render_update_duration_average = 0.0;
            render_duration_average = 0.0;
            #endif
            frame_count = 0;
        }

        ++render_tick;
    }

    return 0;
}

#ifdef WIN32

//#ifdef NDEBUG
//#include <windows.h>
//int WINAPI wWinMain(
//    HINSTANCE hInstance,     // HANDLE TO AN INSTANCE.
//    HINSTANCE hPrevInstance, // USELESS on modern windows (totally ignore hPrevInstance).
//    PWSTR szCmdLine,         // Command line arguments.
//    int iCmdShow             // Start window maximized, minimized, etc.
//)
//#else // NDEBUG
int wmain()
//#endif // NDEBUG
#else // WIN32
int main()
#endif // WIN32
{
    try {
        return run();
    } catch (const std::bad_alloc &_) {
        std::cerr << "Unable to allocate memory for program. Exiting." << std::endl;
        return -1;
    } catch (const std::exception &e) {
        #ifdef WIN32
        std::cerr << e.what() << std::endl;
        #endif
        return -1;
    }
}
