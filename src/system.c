#include "system.h"
#include "gameLogic.h"

#include "SDL2/SDL_stdinc.h"
#include "SDL2/SDL_keyboard.h"
#include <SDL2/SDL_scancode.h>

void InputSystem(ECSWorld *escWorld, float delta_time){
    for(unsigned int i = 0; i<escWorld->count; ++i){
        EntityId e = escWorld->entities[i];
        if(escWorld->playerTag[e].value){
            Velocity *vel = &escWorld->velocity[i];
            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            if(keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]
#ifdef VITA_BUILD
            || ctrl.ly > 0xDF
#endif
            ) {
                vel->dy = vel->speed;
            }       

            if(keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]
#ifdef VITA_BUILD
            || ctrl.ly < 0x20
#endif
            ) {
                vel->dy = -vel->speed;
            }

            if(keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]
#ifdef VITA_BUILD
            || ctrl.lx < 0x20
#endif
            ) {
                vel->dx = -vel->speed;
            }

            if(keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]
#ifdef VITA_BUILD
            || ctrl.lx > 0xDF
#endif
            ) {
                vel->dx = vel->speed;
            }
        }
    }
}

void PhysicSystem(ECSWorld *ecsWorld, float delta_time, World *world){
    for(unsigned int i = 0; i < ecsWorld->count; ++i){
        EntityId e = ecsWorld->entities[i];
        Position *pos = &ecsWorld->position[e];
        Velocity *vel = &ecsWorld->velocity[e];

        vel->dy += GRAVITY * delta_time;

        int newX = pos->x + (int)(vel->speed*delta_time);
        if(can_move_to(ecsWorld,e, newX - pos->x, 0, world)){
            pos->x = newX;
        }
        int newY = pos->y + (int)(vel->speed*delta_time);
        if(can_move_to(ecsWorld,e, 0, newY-pos->y,world)){
            pos->y = newY;
        }
    }
}

void RenderSystem(ECSWorld *ecsWorld,SDL_Renderer *renderer){
    for(unsigned int i = 0; i < ecsWorld->count;++i){
        EntityId e = ecsWorld->entities[i];
        Position *pos = &ecsWorld->position[e];
        Renderable *r = &ecsWorld->renderable[e];
        
        SDL_Rect rect = {pos->x,pos->y,r->w,r->h};
        SDL_SetRenderDrawColor(renderer, r->color.r,r->color.g,r->color.b,r->color.a);
        SDL_RenderFillRect(renderer, &rect);
    }
}

void HealthSystem(ECSWorld *ecsWorld){
    for(unsigned int i = 0;i<ecsWorld->count;++i){
        EntityId e = ecsWorld->entities[i];
        if(ecsWorld->health[e].health<=0){
            ECS_RemoveEntity(ecsWorld, e);
        }
    }
}
