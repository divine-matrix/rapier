#pragma once

#include <SDL3/SDL_init.h>
#include <string>
namespace sabre::core {

constexpr uint32_t kInvalidSlot = std::numeric_limits<uint32_t>::max();
constexpr uint32_t kInvalidHandle = std::numeric_limits<uint32_t>::max();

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
  float z;
  float rot;
  float scaleX;
  float scaleY;
};

struct Point2D {
  float x;
  float y;
};

struct Vector2 {
  float x;
  float y;
};

template <typename T> uint32_t getFreeTextureHandle(T &sys);
// Deletes texture handle, and recycles it
template <typename T> void releaseTextureHandle(T &sys, uint32_t handle);
// Returns a slot index based on handle
template <typename T> uint32_t getSlot(T &sys, uint32_t handle);
// Returns handle based on slot index
template <typename T> uint32_t getHandle(T &sys, uint32_t slot);

std::string LoadFile(GlobalContext gctx, const std::string &path);

} // namespace sabre::core

namespace sabre::log {

void error(std::string message);
void error(std::string message, int code);

void warn(std::string message);

void info(std::string message);

} // namespace sabre::log
