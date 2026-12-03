#pragma once

#include <SDL3/SDL.h>

namespace sabre::debug {

bool InitImGui(SDL_Window *window, SDL_GLContext gl_context);
void ProcessImGuiEvent(const SDL_Event &event);
void BeginImGuiFrame();
void EndImGuiFrame();
void ShutdownImGui();

} // namespace sabre::debug
