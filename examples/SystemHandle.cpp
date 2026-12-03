#include "sabre/core/core.h"
#include "sabre/render/texture.h"
#include <cstdint>
#include <iostream>

int main() {
  int fails = 0;
  sabre::render::TextureRectSystem sys;
  std::cout << sabre::render::kInvalidSlot;
  std::cout << sabre::render::kInvalidHandle;

  uint32_t id = sabre::render::getFreeTextureHandle(sys);
  if (id != sabre::render::getHandle(sys, 0)) {
    sabre::log::info("[F] - getHandle test");
    fails++;
  }
  if (0 != sabre::render::getSlot(sys, id)) {
    sabre::log::info("[F] - getSlot test");
    fails++;
  }
  sabre::render::releaseTextureHandle(sys, id);
  if (sys.freeHandles.empty()) {
    sabre::log::info("[F] - releaseTextureHandle test");
    fails++;
  }

  uint32_t newID = sabre::render::getFreeTextureHandle(sys);

  if (newID != id) {
    sabre::log::info("[F] - Handle recycling test");
    fails++;
  }

  sabre::render::releaseTextureHandle(sys, newID);

  if (fails == 0) {
    sabre::log::info("Passed all tests");
  }
}
