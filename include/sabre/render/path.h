#pragma once
#include "sabre/core/core.h"
namespace sabre::render {

template <typename T> uint32_t getFreeTextureHandle(T &sys);
// Deletes texture handle, and recycles it
template <typename T> void releaseTextureHandle(T &sys, uint32_t handle);
// Returns a slot index based on handle
template <typename T> uint32_t getSlot(T &sys, uint32_t handle);
// Returns handle based on slot index
template <typename T> uint32_t getHandle(T &sys, uint32_t slot);

} // namespace sabre::render
