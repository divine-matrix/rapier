#include "sabre/core/core.h"
#include <SDL3/SDL_init.h>
#include <string>

namespace sabre::core {
bool Init(GlobalContext &gctx);
void Quit();
} // namespace sabre::core
