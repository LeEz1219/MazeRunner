#include "app/Desktop.hpp"
#include "app/GameApplication.hpp"
#include "app/InputHandler.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <chrono>
#include <thread>
#include <stdexcept>

/// Initialize GLEW after context creation, retaining the narrow Wayland exception
/// used by V4.4 and verifying the actual GL capabilities before rendering.
void initialize_glew() {
    glewExperimental = GL_TRUE;
    GLenum status = glewInit();
    bool no_glx_on_wayland = false;
#if defined(GLFW_PLATFORM_WAYLAND) && defined(GLEW_ERROR_NO_GLX_DISPLAY)
    no_glx_on_wayland = status == GLEW_ERROR_NO_GLX_DISPLAY && glfwGetPlatform() == GLFW_PLATFORM_WAYLAND;
#endif
    if (status != GLEW_OK && !no_glx_on_wayland)
        throw std::runtime_error(std::string("Failed to initialize GLEW: ") + reinterpret_cast<const char*>(glewGetErrorString(status)));
    if (!GLEW_VERSION_3_3 || !GLEW_VERSION_3_0 || !GLEW_VERSION_2_0 || !GLEW_VERSION_1_5 ||
        !glCreateShader || !glCreateProgram || !glGenVertexArrays || !glGenBuffers)
        throw std::runtime_error("OpenGL 3.3 shader, vertex-array, and buffer support is required.");
    // Drain loader diagnostics; core-profile GL_INVALID_ENUM is tolerated here only.
    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError())
        if (error != GL_INVALID_ENUM) throw std::runtime_error("OpenGL initialization error: " + std::to_string(error));
}

/// Open the graphical setup immediately. Loading, play, pause, and results share
/// one window; elapsed menu/loading time never advances the maze simulation.
int run_graphical(std::uint32_t seed,bool quiet,bool verbose,
                  Difficulty difficulty,bool fixed_seed,const MonsterArt& art) {
    if(!glfwInit())throw std::runtime_error("Failed to initialize GLFW.");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS,24);glfwWindowHint(GLFW_SAMPLES,0);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
#endif
    GLFWwindow* window=glfwCreateWindow(1280,960,MAZERUNNER_TITLE,nullptr,nullptr);
    if(!window) {glfwTerminate();throw std::runtime_error("Failed to create GLFW window.");}
    try {
        glfwMakeContextCurrent(window);glfwSwapInterval(1);initialize_glew();
        glfwSetWindowSizeLimits(window,800,600,GLFW_DONT_CARE,GLFW_DONT_CARE);
        GameApplication app(seed,fixed_seed,quiet,verbose,difficulty,art);
        glfwSetWindowUserPointer(window,&app);glfwSetKeyCallback(window,key_callback);
        glfwSetCharCallback(window,character_callback);glfwSetMouseButtonCallback(window,mouse_callback);
        glfwSetScrollCallback(window,scroll_callback);glfwSetWindowFocusCallback(window,focus_callback);
        if(!quiet)std::cout<<MAZERUNNER_TITLE " | Graphical setup ready.\n"
            <<"WASD/arrows: move | G: auto-solve | Esc: pause | Q: quit\n"
            <<"Wheel or +/-: zoom | Home: fit maze | State logs enabled.\n";
        auto previous=std::chrono::steady_clock::now();
        while(!glfwWindowShouldClose(window)&&!app.ui.quit) {
            auto current=std::chrono::steady_clock::now();
            // Frame limiter: with vsync disabled by the driver, cap the loop near
            // 240 fps instead of spinning a CPU core at 100%.
            const auto frame_deadline=current+std::chrono::microseconds(4166);
            Millis delta=std::chrono::duration_cast<std::chrono::milliseconds>(current-previous).count();
            previous+=std::chrono::milliseconds(delta);
            // A stalled loop (window drag, sleep, debugger) must not be replayed as one
            // burst the player cannot react to. The browser build uses the same cap.
            app.tick(std::min<Millis>(delta,MAX_FRAME_MS));glfwPollEvents();
            if(app.ui.quit||glfwWindowShouldClose(window))break;
            if(app.ui.screen==Screen::Setup&&app.maze)app.discard_game();
            app.finish_generation(glfwGetWindowAttrib(window,GLFW_FOCUSED)==GLFW_TRUE);
            auto mouse=ui_cursor(window);app.ui.hover=app.ui.hit(mouse.first,mouse.second,app.maze.get());
            int width=0,height=0;glfwGetFramebufferSize(window,&width,&height);
            app.draw(width,height);glfwSwapBuffers(window);
            // Publish the loading screen before starting CPU-heavy generation.
            if(app.ui.screen==Screen::Loading&&!app.generation.valid()) {
                try {app.begin_generation();}
                catch(const std::exception& error) {
                    app.ui.show(Screen::Setup);app.ui.message="COULD NOT START MAZE GENERATION. TRY AGAIN.";
                    std::cerr<<"Maze setup failed: "<<error.what()<<'\n';
                }
            }
            if(app.ui.screen!=Screen::Playing)glfwWaitEventsTimeout(0.016);
            else std::this_thread::sleep_until(frame_deadline);
        }
        glfwSetWindowUserPointer(window,nullptr);
    } catch(...) {glfwSetWindowUserPointer(window,nullptr);glfwDestroyWindow(window);glfwTerminate();throw;}
    glfwDestroyWindow(window);glfwTerminate();return 0;
}
