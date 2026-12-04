#include "sabre/core/core.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace sabre::core {

std::string LoadFile(GlobalContext gctx, const std::string &path) {
  std::filesystem::path p(gctx.project_dir + path);
  auto size = std::filesystem::file_size(p);
  std::string content(size, '\0');
  std::ifstream file(p, std::ios::binary);
  file.read(content.data(), size);
  return content;
}

template <typename T> uint32_t getFreeTextureHandle(T &sys) {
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

template <typename T> void releaseTextureHandle(T &sys, uint32_t handle) {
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

template <typename T> uint32_t getSlot(T &sys, uint32_t handle) {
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

template <typename T> uint32_t getHandle(T &texSystem, uint32_t slot) {
  if (slot >= texSystem.slotToHandle.size()) {
    return kInvalidHandle;
  }
  return texSystem.slotToHandle[slot];
}

} // namespace sabre::core

namespace sabre::log {

void error(std::string message) {
  std::cerr << "[ERROR] - " << message << std::endl;
}
void error(std::string message, int code) {
  std::cerr << "[ERROR] - " << message << "\n         Error code: " << code
            << std::endl;
}

void warn(std::string message) {
  std::cout << "[WARN] - " << message << std::endl;
}

void info(std::string message) {
  std::cout << "[INFO] - " << message << std::endl;
}

} // namespace sabre::log
