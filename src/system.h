#ifndef SYSTEM_H
#define SYSTEM_H

#include "ecs.h"
#include "gameData.h"

#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>


bool InputSystem(ECSWorld *ecsWorld, float delta_time, InputState *input, World *world);
void PhysicSystem(ECSWorld *ecsWorld, float delta_time, World *world);
void RenderSystem(ECSWorld *ecsWorld,SDL_Renderer *renderer);
void HealthSystem(ECSWorld *ecsWorld);

#endif // SYSTEM_H