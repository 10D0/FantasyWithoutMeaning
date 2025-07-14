#ifndef GAMELOGIC_H
#define GAMELOGIC_H

#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>

#include "gameData.h"
#include "system.h"

bool can_move_to(ECSWorld *ecsWorld,EntityId e, int offsetX, int offsetY, World* voxelWorld);

#endif // GAMELOGIC_H