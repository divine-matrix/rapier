
#include "sabre/render/texture.h"
#include "sabre/core/core.h"
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <string>
#include <vector>

namespace sabre::render {
namespace {

constexpr const char *kDefaultVertShaderPath = "shaders/proc_texture.vert";
constexpr const char *kDefaultFragShaderPath = "shaders/proc_texture.frag";

// 1. Static centered unit quad (-0.5 to 0.5) with top-left (0,0) UVs
constexpr float kUnitQuadVertices[6 * 4] = {
    -0.5f, -0.5f, 0.0f, 0.0f, // Top-Left
    0.5f,  -0.5f, 1.0f, 0.0f, // Top-Right
    0.5f,  0.5f,  1.0f, 1.0f, // Bottom-Right

    -0.5f, -0.5f, 0.0f, 0.0f, // Top-Left
    0.5f,  0.5f,  1.0f, 1.0f, // Bottom-Right
    -0.5f, 0.5f,  0.0f, 1.0f  // Bottom-Left
};

struct CoreQuadRenderer {
  bool initialized = false;
  GLuint shaderProgram = 0;
  GLuint vao = 0;
  GLuint vbo = 0;
  GLint textureUniformLoc = -1;
  GLint projectionUniformLoc = -1; // Added cached uniform location
  GLint modelUniformLoc = -1;      // Added cached uniform location
};

CoreQuadRenderer gQuadRenderer{};

GLenum toGlFilterMode(sabre::core::TextureFilterMode mode) {
  switch (mode) {
  case sabre::core::TextureFilterMode::LINEAR:
  case sabre::core::TextureFilterMode::BILINEAR:
    return GL_LINEAR;
  case sabre::core::TextureFilterMode::NEAREST:
  default:
    return GL_NEAREST;
  }
}

GLuint compileShaderFromFile(const sabre::core::GlobalContext &gctx,
                             GLenum shaderType, const char *shaderPath) {
  const std::string sourceStr = LoadFile(gctx, shaderPath);
  if (sourceStr.empty()) {
    std::cerr << "Failed to load shader file via LoadFile: " << shaderPath
              << "\n";
    return 0;
  }

  const char *sourcePtr = sourceStr.c_str();
  const GLuint shaderId = glCreateShader(shaderType);
  glShaderSource(shaderId, 1, &sourcePtr, nullptr);
  glCompileShader(shaderId);

  GLint compiled = GL_FALSE;
  glGetShaderiv(shaderId, GL_COMPILE_STATUS, &compiled);
  if (compiled == GL_FALSE) {
    GLint logLength = 0;
    glGetShaderiv(shaderId, GL_INFO_LOG_LENGTH, &logLength);
    std::string log(static_cast<size_t>(logLength > 1 ? logLength : 1), '\0');
    glGetShaderInfoLog(shaderId, logLength, nullptr, log.data());
    std::cerr << "Shader compile failed (" << shaderPath << "): " << log
              << "\n";
    glDeleteShader(shaderId);
    return 0;
  }
  return shaderId;
}

bool ensureCoreQuadRenderer(const sabre::core::GlobalContext &gctx) {
  if (gQuadRenderer.initialized) {
    return true;
  }

  const GLuint vertShader =
      compileShaderFromFile(gctx, GL_VERTEX_SHADER, kDefaultVertShaderPath);
  if (vertShader == 0) {
    return false;
  }

  const GLuint fragShader =
      compileShaderFromFile(gctx, GL_FRAGMENT_SHADER, kDefaultFragShaderPath);
  if (fragShader == 0) {
    glDeleteShader(vertShader);
    return false;
  }

  const GLuint program = glCreateProgram();
  glAttachShader(program, vertShader);
  glAttachShader(program, fragShader);
  glBindAttribLocation(program, 0, "aPos");
  glBindAttribLocation(program, 1, "aTexCoord");
  glLinkProgram(program);

  glDeleteShader(vertShader);
  glDeleteShader(fragShader);

  GLint linked = GL_FALSE;
  glGetProgramiv(program, GL_LINK_STATUS, &linked);
  if (linked == GL_FALSE) {
    GLint logLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
    std::string log(static_cast<size_t>(logLength > 1 ? logLength : 1), '\0');
    glGetProgramInfoLog(program, logLength, nullptr, log.data());
    std::cerr << "Shader link failed: " << log << "\n";
    glDeleteProgram(program);
    return false;
  }

  GLuint vao = 0;
  GLuint vbo = 0;
  glGenVertexArrays(1, &vao);
  glGenBuffers(1, &vbo);

  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  // 2. Upload kUnitQuadVertices once using GL_STATIC_DRAW
  glBufferData(GL_ARRAY_BUFFER, sizeof(kUnitQuadVertices), kUnitQuadVertices,
               GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4,
                        reinterpret_cast<const void *>(0));

  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4,
                        reinterpret_cast<const void *>(sizeof(float) * 2));

  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  gQuadRenderer.shaderProgram = program;
  gQuadRenderer.vao = vao;
  gQuadRenderer.vbo = vbo;
  // 3. Cache all uniform locations at startup
  gQuadRenderer.textureUniformLoc = glGetUniformLocation(program, "uTexture");
  gQuadRenderer.projectionUniformLoc =
      glGetUniformLocation(program, "projection");
  gQuadRenderer.modelUniformLoc = glGetUniformLocation(program, "model");
  gQuadRenderer.initialized = true;
  return true;
}

void initializeTextureObject(TextureRect &procTex, uint32_t width,
                             uint32_t height,
                             sabre::core::TextureFilterMode filterMode) {
  procTex.width = width;
  procTex.height = height;
  procTex.filterMode = filterMode;
  procTex.textureBuffer.assign(static_cast<size_t>(width) * height,
                               0xFF000000u);
  procTex.isDirty = true;

  if (procTex.glTextureId == 0) {
    glGenTextures(1, &procTex.glTextureId);
  }

  const GLenum glFilter = toGlFilterMode(filterMode);

  glBindTexture(GL_TEXTURE_2D, procTex.glTextureId);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glFilter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glFilter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width),
               static_cast<GLsizei>(height), 0, GL_RGBA, GL_UNSIGNED_BYTE,
               procTex.textureBuffer.data());
  glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace

uint32_t CreateTextureRect(sabre::core::GlobalContext &gctx,
                           TextureRectSystem &sys, uint32_t width,
                           uint32_t height) {
  const uint32_t handle = getFreeTextureHandle(sys);
  if (handle == kInvalidHandle) {
    return kInvalidHandle;
  }

  const uint32_t slot = getSlot(sys, handle);
  TextureRect procTex;
  initializeTextureObject(procTex, width, height, gctx.defaultFilterMode);

  const size_t slotSize = static_cast<size_t>(slot) + 1;
  // 4. Resize sys.transform instead of removed destx/desty/destwidth/destheight
  if (sys.transform.size() < slotSize) {
    sys.transform.resize(slotSize);
    sys.width.resize(slotSize);
    sys.height.resize(slotSize);
    sys.filterMode.resize(slotSize);
    sys.isDirty.resize(slotSize);
    sys.buffers.resize(slotSize);
    sys.glTextureId.resize(slotSize);
    sys.isRendered.resize(slotSize);
  }

  sys.transform[slot] = core::Transform{};
  sys.width[slot] = procTex.width;
  sys.height[slot] = procTex.height;
  sys.filterMode[slot] = procTex.filterMode;
  sys.isDirty[slot] = procTex.isDirty;
  sys.buffers[slot].buffer = std::move(procTex.textureBuffer);
  sys.glTextureId[slot] = procTex.glTextureId;
  sys.isRendered[slot] = true;
  return handle;
}

void setTextureBuffer(TextureRectSystem &sys, std::vector<uint32_t> buffer,
                      uint32_t id) {
  const uint32_t idx = getSlot(sys, id);
  if (idx == kInvalidSlot || idx >= sys.buffers.size() ||
      idx >= sys.isDirty.size()) {
    sabre::log::error("setTextureBuffer: Invalid texture handle");
    return;
  }

  if (buffer.size() == sys.buffers[idx].buffer.size()) {
    std::copy(buffer.begin(), buffer.end(), sys.buffers[idx].buffer.begin());

    sys.isDirty[idx] = true;
    // Note: pass `id` (the handle), not `idx` (the slot), to
    // uploadTextureBuffer!
    uploadTextureBuffer(sys, id);
  } else {
    std::cerr << "Buffer of incorrect size provided to setTextureBuffer. "
                 "Original buffer size: "
              << sys.buffers[idx].buffer.size()
              << "B, provided buffer size: " << buffer.size() << std::endl;
  }
}

void uploadTextureBuffer(TextureRectSystem &sys, uint32_t id) {
  const uint32_t slot = getSlot(sys, id);
  if (slot == kInvalidSlot || slot >= sys.isDirty.size() ||
      slot >= sys.glTextureId.size() || slot >= sys.buffers.size() ||
      slot >= sys.width.size() || slot >= sys.height.size()) {
    sabre::log::error("uploadTextureBuffer: Invalid texture handle");
    return;
  }

  if (!sys.isDirty[slot] || sys.glTextureId[slot] == 0 ||
      sys.buffers[slot].buffer.empty()) {
    return;
  }

  glBindTexture(GL_TEXTURE_2D, sys.glTextureId[slot]);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(sys.width[slot]),
                  static_cast<GLsizei>(sys.height[slot]), GL_RGBA,
                  GL_UNSIGNED_BYTE, sys.buffers[slot].buffer.data());
  glBindTexture(GL_TEXTURE_2D, 0);
  sys.isDirty[slot] = false;
}

void RenderTextureRect(const sabre::core::GlobalContext &gctx,
                       SDL_Window *window, TextureRectSystem &sys,
                       uint32_t id) {
  const uint32_t slot = getSlot(sys, id);
  // 5. Validate against sys.transform instead of destx/desty
  if (slot == kInvalidSlot || slot >= sys.width.size() ||
      slot >= sys.height.size() || slot >= sys.glTextureId.size() ||
      slot >= sys.transform.size()) {
    sabre::log::error("RenderTextureRect: Invalid texture handle");
    return;
  }

  if (!window || sys.width[slot] == 0 || sys.height[slot] == 0 ||
      sys.glTextureId[slot] == 0) {
    return;
  }

  int pixelW = 0;
  int pixelH = 0;
  SDL_GetWindowSizeInPixels(window, &pixelW, &pixelH);
  if (pixelW <= 0 || pixelH <= 0) {
    return;
  }

  if (!ensureCoreQuadRenderer(gctx)) {
    return;
  }

  uploadTextureBuffer(sys, id);

  const float screenWidth = static_cast<float>(pixelW);
  const float screenHeight = static_cast<float>(pixelH);
  const core::Transform &t = sys.transform[slot];

  glViewport(0, 0, pixelW, pixelH);
  glUseProgram(gQuadRenderer.shaderProgram);

  // 6. Build projection and per-slot model matrix
  const glm::mat4 projection =
      glm::ortho(0.0f, screenWidth, screenHeight, 0.0f, -1.0f, 1.0f);

  glm::mat4 model = glm::mat4(1.0f);
  model = glm::translate(model, glm::vec3(t.x, t.y, t.z));
  model = glm::rotate(model, glm::radians(t.rot), glm::vec3(0.0f, 0.0f, 1.0f));
  model = glm::scale(
      model, glm::vec3(static_cast<float>(sys.width[slot]) * t.scaleX,
                       static_cast<float>(sys.height[slot]) * t.scaleY, 1.0f));

  if (gQuadRenderer.projectionUniformLoc >= 0) {
    glUniformMatrix4fv(gQuadRenderer.projectionUniformLoc, 1, GL_FALSE,
                       glm::value_ptr(projection));
  }
  if (gQuadRenderer.modelUniformLoc >= 0) {
    glUniformMatrix4fv(gQuadRenderer.modelUniformLoc, 1, GL_FALSE,
                       glm::value_ptr(model));
  }

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, sys.glTextureId[slot]);
  if (gQuadRenderer.textureUniformLoc >= 0) {
    glUniform1i(gQuadRenderer.textureUniformLoc, 0);
  }

  glBindVertexArray(gQuadRenderer.vao);
  glDrawArrays(GL_TRIANGLES, 0, 6);
  glBindVertexArray(0);

  glBindTexture(GL_TEXTURE_2D, 0);
  glUseProgram(0);
}

void shutdownProcTextureRenderer() {
  if (gQuadRenderer.vbo != 0) {
    glDeleteBuffers(1, &gQuadRenderer.vbo);
    gQuadRenderer.vbo = 0;
  }
  if (gQuadRenderer.vao != 0) {
    glDeleteVertexArrays(1, &gQuadRenderer.vao);
    gQuadRenderer.vao = 0;
  }
  if (gQuadRenderer.shaderProgram != 0) {
    glDeleteProgram(gQuadRenderer.shaderProgram);
    gQuadRenderer.shaderProgram = 0;
  }
  gQuadRenderer.textureUniformLoc = -1;
  gQuadRenderer.projectionUniformLoc = -1;
  gQuadRenderer.modelUniformLoc = -1;
  gQuadRenderer.initialized = false;
}

void destroyTextureRect(TextureRectSystem &sys, uint32_t id) {
  const uint32_t slot = getSlot(sys, id);
  if (slot == kInvalidSlot) {
    sabre::log::error("destroyProcTextureObject: Invalid texture handle");
    return;
  }

  // 1. Delete the GPU texture object
  if (slot < sys.glTextureId.size() && sys.glTextureId[slot] != 0) {
    glDeleteTextures(1, &sys.glTextureId[slot]);
    sys.glTextureId[slot] = 0;
  }

  // 2. Clear CPU pixel buffer and reset metadata for this slot
  if (slot < sys.buffers.size()) {
    sys.buffers[slot].buffer.clear();
  }
  if (slot < sys.width.size()) {
    sys.width[slot] = 0;
  }
  if (slot < sys.height.size()) {
    sys.height[slot] = 0;
  }
  if (slot < sys.isDirty.size()) {
    sys.isDirty[slot] = false;
  }
  if (slot < sys.isRendered.size()) {
    sys.isRendered[slot] = false;
  }
  if (slot < sys.transform.size()) {
    sys.transform[slot] = core::Transform{};
  }

  // 3. Recycle the handle and unmap the slot
  releaseTextureHandle(sys, id);
}

uint32_t getFreeTextureHandle(TextureRectSystem &sys) {
  uint32_t handleId = kInvalidHandle;

  if (!sys.freeHandles.empty()) {
    handleId = sys.freeHandles.back();
    sys.freeHandles.pop_back();
  } else {
    if (sys.currentHandle == kInvalidHandle) {
      return kInvalidHandle;
    }
    handleId = sys.currentHandle;
    ++sys.currentHandle;
  }

  const uint32_t newSlotIndex = static_cast<uint32_t>(sys.slotToHandle.size());

  if (handleId >= sys.handleToSlot.size()) {
    sys.handleToSlot.resize(static_cast<size_t>(handleId) + 1, kInvalidSlot);
  }
  sys.handleToSlot[handleId] = newSlotIndex;

  if (newSlotIndex >= sys.slotToHandle.size()) {
    sys.slotToHandle.resize(static_cast<size_t>(newSlotIndex) + 1,
                            kInvalidHandle);
  }
  sys.slotToHandle[newSlotIndex] = handleId;

  return handleId;
}

void releaseTextureHandle(TextureRectSystem &sys, uint32_t handle) {
  if (handle >= sys.handleToSlot.size()) {
    std::cerr << "releaseTextureHandle: Handle " << handle << " does not exist."
              << std::endl;
    return;
  }

  const uint32_t slot = sys.handleToSlot[handle];
  if (slot == kInvalidSlot) {
    return;
  }

  if (slot < sys.slotToHandle.size()) {
    sys.slotToHandle[slot] = kInvalidHandle;
  }
  sys.handleToSlot[handle] = kInvalidSlot;
  sys.freeHandles.push_back(handle);
}

uint32_t getSlot(TextureRectSystem &sys, uint32_t handle) {
  if (handle >= sys.handleToSlot.size()) {
    sabre::log::error("Handle does not have correlated slot");
    return kInvalidSlot;
  }

  const uint32_t slotIndex = sys.handleToSlot[handle];
  if (slotIndex == kInvalidSlot || slotIndex >= sys.slotToHandle.size() ||
      sys.slotToHandle[slotIndex] != handle) {
    return kInvalidSlot;
  }

  return slotIndex;
}

uint32_t getHandle(TextureRectSystem &texSystem, uint32_t slot) {
  if (slot >= texSystem.slotToHandle.size()) {
    return kInvalidHandle;
  }
  return texSystem.slotToHandle[slot];
}

void RenderTextureRects(const sabre::core::GlobalContext &gctx,
                        SDL_Window *window, TextureRectSystem &sys) {
  if (!window || sys.slotToHandle.empty()) {
    return;
  }

  int pixelW = 0;
  int pixelH = 0;
  SDL_GetWindowSizeInPixels(window, &pixelW, &pixelH);
  if (pixelW <= 0 || pixelH <= 0) {
    return;
  }

  if (!ensureCoreQuadRenderer(gctx)) {
    return;
  }

  const float screenWidth = static_cast<float>(pixelW);
  const float screenHeight = static_cast<float>(pixelH);

  // 1. Set viewport, shader, projection, and VAO ONCE for the entire frame
  glViewport(0, 0, pixelW, pixelH);

  // Clear previous frame and enable alpha transparency for PNG/procedural edges
  glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  glUseProgram(gQuadRenderer.shaderProgram);

  const glm::mat4 projection =
      glm::ortho(0.0f, screenWidth, screenHeight, 0.0f, -1.0f, 1.0f);
  if (gQuadRenderer.projectionUniformLoc >= 0) {
    glUniformMatrix4fv(gQuadRenderer.projectionUniformLoc, 1, GL_FALSE,
                       glm::value_ptr(projection));
  }

  glActiveTexture(GL_TEXTURE0);
  if (gQuadRenderer.textureUniformLoc >= 0) {
    glUniform1i(gQuadRenderer.textureUniformLoc, 0);
  }

  glBindVertexArray(gQuadRenderer.vao);

  // Track currently bound texture to skip redundant glBindTexture calls
  GLuint boundTexture = 0;
  const uint32_t slotCount = static_cast<uint32_t>(sys.slotToHandle.size());

  // 2. Iterate through all slots
  for (uint32_t slot = 0; slot < slotCount; ++slot) {
    const uint32_t handle = sys.slotToHandle[slot];

    // Skip freed handles, disabled textures, or invalid dimensions
    if (handle == kInvalidHandle || slot >= sys.isRendered.size() ||
        !sys.isRendered[slot] || sys.width[slot] == 0 ||
        sys.height[slot] == 0 || sys.glTextureId[slot] == 0) {
      continue;
    }

    // Upload pixel buffer to GPU if modified this frame
    if (sys.isDirty[slot]) {
      uploadTextureBuffer(sys, handle);
    }

    // Build per-slot model matrix
    const core::Transform &t = sys.transform[slot];
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(t.x, t.y, t.z));
    model =
        glm::rotate(model, glm::radians(t.rot), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(
        model,
        glm::vec3(static_cast<float>(sys.width[slot]) * t.scaleX,
                  static_cast<float>(sys.height[slot]) * t.scaleY, 1.0f));

    if (gQuadRenderer.modelUniformLoc >= 0) {
      glUniformMatrix4fv(gQuadRenderer.modelUniformLoc, 1, GL_FALSE,
                         glm::value_ptr(model));
    }

    // Bind texture only if it differs from the previous slot's texture
    if (boundTexture != sys.glTextureId[slot]) {
      boundTexture = sys.glTextureId[slot];
      glBindTexture(GL_TEXTURE_2D, boundTexture);
    }

    glDrawArrays(GL_TRIANGLES, 0, 6);
  }

  // 3. Clean up OpenGL state ONCE after drawing all sprites
  glBindVertexArray(0);
  glBindTexture(GL_TEXTURE_2D, 0);
  glUseProgram(0);
}

} // namespace sabre::render
