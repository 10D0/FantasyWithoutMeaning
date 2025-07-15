#ifndef SYSTEM_H
#define SYSTEM_H

#include "ecs.h"
#include "gameData.h"

#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>

void InputSystem(ECSWorld *escWorld, float delta_time,InputState *input);
void PhysicSystem(ECSWorld *ecsWorld, float delta_time, World *world);
void RenderSystem(ECSWorld *ecsWorld,SDL_Renderer *renderer);
void HealthSystem(ECSWorld *ecsWorld);

#endif // SYSTEM_H