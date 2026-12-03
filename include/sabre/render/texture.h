#pragma once

#include "sabre/core/core.h"
#include <GL/glew.h>
#include <SDL3/SDL.h>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <limits>
#include <utility>
#include <vector>

namespace sabre::render {

struct TextureBuffer {
  std::vector<uint32_t> buffer;
};

constexpr uint32_t kInvalidSlot = std::numeric_limits<uint32_t>::max();
constexpr uint32_t kInvalidHandle = std::numeric_limits<uint32_t>::max();

struct TextureRectSystem {
  // Handle helper values
  uint32_t currentHandle = 0;
  std::vector<uint32_t> freeHandles;
  std::vector<uint32_t> handleToSlot;
  std::vector<uint32_t> slotToHandle;
  // NOTE: Basic metadata for texture
  std::vector<float> destx;
  std::vector<float> desty;
  std::vector<float> destwidth;
  std::vector<float> destheight;
  std::vector<uint32_t> width;
  std::vector<uint32_t> height;
  std::vector<sabre::core::TextureFilterMode> filterMode;
  std::vector<bool> isDirty;
  // NOTE: Texture buffer stuff
  std::vector<TextureBuffer> buffers;
  // Currently unused
  // std::vector<uint32_t> bufferIndex;
  std::vector<GLuint> glTextureId;
};
struct RenderRect {
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
};

// Deprecated. DO NOT USE
struct TextureRect {
  uint32_t width = 0;
  uint32_t height = 0;
  sabre::core::TextureFilterMode filterMode = sabre::core::TextureFilterMode::NEAREST;
  std::vector<uint32_t> textureBuffer;
  RenderRect renderRect{};
  GLuint glTextureId = 0;
  bool isDirty = true;
  uint32_t systemId;
};

// ===== System Dynamic Helper Function ======

// Gets a free texture handle/id that can be used to access textures in a
// TextureRectSystem
uint32_t getFreeTextureHandle(TextureRectSystem &sys);
// Deletes texture handle, and recycles it
void releaseTextureHandle(TextureRectSystem &sys, uint32_t handle);
// Returns a slot index based on handle
uint32_t getSlot(TextureRectSystem &sys, uint32_t handle);
// Returns handle based on slot index
uint32_t getHandle(TextureRectSystem &sys, uint32_t slot);

// ===== Other ======

TextureRect CreateProcTextureObject(sabre::core::GlobalContext &gctx,
                                    uint32_t width, uint32_t height);

TextureRect CreateProcTextureObject(sabre::core::GlobalContext &gctx, uint32_t width,
                                    uint32_t height,
                                    sabre::core::TextureFilterMode filterMode);

TextureRect getData(uint32_t idx);

void setTextureBuffer(TextureRectSystem &sys, std::vector<uint32_t> buffer,
                      uint32_t idx);

void uploadTextureBuffer(TextureRectSystem &sys, uint32_t id);

// FIX: Passed GlobalContext so shaders can be loaded via LoadFile
void RenderProcTextureObject(const sabre::core::GlobalContext &gctx, SDL_Window *window,
                             TextureRect &procTex);

void shutdownProcTextureRenderer();

void destroyProcTextureObject(TextureRect &procTex);

} // namespace sabre::render
