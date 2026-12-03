#pragma once

#include <SDL3/SDL_init.h>
#include <string>
namespace sabre::core {

// Filter mode for scaling textures
enum TextureFilterMode { NEAREST, LINEAR, BILINEAR };

// Sabre global context data and functions
struct GlobalContext {
  TextureFilterMode defaultFilterMode;
  // initialisation values
  SDL_InitFlags sdl_flags;
  // file loading settings
  std::string project_dir = "./";
};

struct Transform {
  float x;
  float y;
  float rot;
  float scaleX;
  float scaleY;
};

std::string LoadFile(GlobalContext gctx, const std::string &path);

bool Init(GlobalContext &gctx);
void Quit();

} // namespace sabre::core

namespace sabre::log {

void error(std::string message);
void error(std::string message, int code);

void warn(std::string message);

void info(std::string message);

} // namespace sabre::log
