#include <cstdint>
#include <vector>

using WindowID = uint32_t;

#include <SDL3/SDL.h> // Or <SDL2/SDL.h>
#include <cstdint>

namespace sabre::render {

constexpr WindowID kInvalidWindowID = std::numeric_limits<WindowID>::max();

struct Window {
  // Platform Identifiers
  SDL_Window *handle = nullptr;
  std::uint32_t sdl_id = 0; // Added: Derived via SDL_GetWindowID(handle)
  SDL_GLContext gl_context = nullptr;

  // Configuration / Specifications
  std::uint32_t width = 800;
  std::uint32_t height = 600;
  bool is_fullscreen = false;
  bool is_minimized = false;
  char title[64] = "Window";

  // State Tracking / Input
  bool close_event = false;
  int mouse_x = 0;
  int mouse_y = 0;
};

struct WindowSystemData {
  std::vector<Window> window_pool;

  uint32_t GetWindowIndexBySdlId(WindowID id);
};

WindowID CreateWindow(WindowSystemData &window_system, const char *title,
                      uint32_t a_width, uint32_t a_height,
                      uint64_t custom_flags);

void DestroyWindow(WindowSystemData &window_system, WindowID win_id);

} // namespace sabre::render
