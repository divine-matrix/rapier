#include "sabre/core/core.h"
#include <SDL3/SDL_init.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace sabre::core {

bool Init(GlobalContext &gctx) {
  if (!SDL_Init(gctx.sdl_flags)) {
    std::cout << "[engine - init] [error] - Failed to initialise SDL"
              << std::endl;
    std::cerr << "Failed to initialise SDL";
    return false;
  }

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  // FIXED: In SDL3, forward compatibility is passed via SDL_GL_CONTEXT_FLAGS
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,
                      SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  return true;
}

void Quit() { SDL_Quit(); }

} // namespace sabre::core
