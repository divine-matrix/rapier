#include "sabre/ui/imgui.h"
#include <SDL3/SDL_video.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

namespace sabre::debug {

bool InitImGui(SDL_Window *window, SDL_GLContext gl_context) {
  if (!window || !gl_context) {
    return false;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();

  ImGuiIO &io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

  ImGui::StyleColorsDark();

  // Scale UI cleanly on HiDPI displays
  const float scale = SDL_GetWindowDisplayScale(window);
  if (scale > 0.0f) {
    ImGui::GetStyle().ScaleAllSizes(scale);
    io.FontGlobalScale = scale;
  }

  if (!ImGui_ImplSDL3_InitForOpenGL(window, gl_context)) {
    return false;
  }
  if (!ImGui_ImplOpenGL3_Init("#version 330")) {
    ImGui_ImplSDL3_Shutdown();
    return false;
  }

  return true;
}

void ProcessImGuiEvent(const SDL_Event &event) {
  ImGui_ImplSDL3_ProcessEvent(&event);
}

void BeginImGuiFrame() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplSDL3_NewFrame();
  ImGui::NewFrame();
}

void EndImGuiFrame() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void ShutdownImGui() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();
}

} // namespace sabre::debug
