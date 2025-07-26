#include "system.h"
#include "ecs.h"

#include "SDL2/SDL_stdinc.h"
#include "SDL2/SDL_keyboard.h"
#include "gameData.h"
#include "gameLogic.h"
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_mouse.h>
#include <SDL2/SDL_scancode.h>
#include <stdbool.h>
#include <stdint.h>

bool InputSystem(ECSWorld *ecsWorld, float delta_time, InputState *input, World *world){
    bool modified = false;
#ifdef VITA_BUILD
        sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
        SceCtrlData ctrl;
#endif
    static bool space_was_pressed = false;
    bool space_is_pressed = false;
    for(int32_t i = 0; i<ecsWorld->count; ++i){
        EntityId e = ecsWorld->entities[i];
        if(ecsWorld->playerTag[e].value){
            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            input->space_was_pressed = input->space_pressed;
            input->space_pressed = keys[SDL_SCANCODE_SPACE];
            space_is_pressed = keys[SDL_SCANCODE_SPACE];

            Velocity *vel = &ecsWorld->velocity[e];
            vel->dx = 0; 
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

            if(keys[SDL_SCANCODE_J]
#ifdef VITA_BUILD
            || ctrl.buttons > SCE_CTRL_TRIANGLE
#endif
            ) {
                Position *pos = &ecsWorld->position[e];
                Collider *col = &ecsWorld->collider[e];             

                for (int32_t _y = pos->y - PIXELS_PER_VOXEL; _y < pos->y + col->h + 2*PIXELS_PER_VOXEL; _y+=PIXELS_PER_VOXEL
                ) {                  
                    // Convert pixel to voxel coordinates
                    int32_t _y_voxel = _y / PIXELS_PER_VOXEL;
    
                    // Skip if Y is out of world bounds
                    if (_y_voxel < 0 || _y_voxel >= SCREEN_HEIGHT_VOXELS) continue;

                    // Compute chunk and local voxel Y
                    int32_t _y_chunk = _y_voxel / CHUNK_SIZE;
                    int32_t _y_local = _y_voxel % CHUNK_SIZE;               
                    
                    for (int32_t _x = pos->x - PIXELS_PER_VOXEL; _x < pos->x + col->w + 2*PIXELS_PER_VOXEL; _x+=PIXELS_PER_VOXEL) {
                        // Convert pixel to voxel coordinates
                        int32_t _x_voxel = _x / PIXELS_PER_VOXEL;
                        
                        // Skip if X is out of world bounds
                        if (_x_voxel < 0 || _x_voxel >= SCREEN_WIDTH_VOXELS) continue;

                        // Compute chunk and local voxel X
                        int32_t _x_chunk = _x_voxel / CHUNK_SIZE;
                        int32_t _x_local = _x_voxel % CHUNK_SIZE;               

                        // Ensure chunk exists (defensive programming)
                        if (_x_chunk >= 0 && _x_chunk < SCREEN_WIDTH_CHUNKS &&
                            _y_chunk >= 0 && _y_chunk < SCREEN_HEIGHT_CHUNKS) {
                            //printf("lols\n");
                                // Modify voxel
                            Chunk *chunk = world->chunks[_y_chunk][_x_chunk];
                            chunk->voxels[_x_local][_y_local].materialType = AIR;
                            chunk->voxels[_x_local][_y_local].is_dense = false;
                        }
                    }
                }
                modified = true;
            }

            if((keys[SDL_SCANCODE_SPACE] 
#ifdef VITA_BUILD
            || ctrl.buttons == SCE_CTRL_CROSS
#endif
            ) && input->space_pressed && !input->space_was_pressed) {
                Jump *jump = &ecsWorld->jump[e];
                if(jump->isAbleToJump && jump->currentJumps < jump->jumpCount){
                    vel->dy = -jump->jumpForce;
                    jump->currentJumps++;
                    if(jump->currentJumps == jump->jumpCount){
                        jump->isAbleToJump = false;
                    }
                }
            }
            int x,y;
            if(SDL_GetMouseState(&x, &y) == 1){
                Position *pos = &ecsWorld->position[e];
                uint16_t breakLong = 8*PIXELS_PER_VOXEL;
                // if(
                //     !(pos->x - (breakLong * PIXELS_PER_VOXEL) < x && x < pos->x + (breakLong * PIXELS_PER_VOXEL)
                //     && 
                //     pos->y - (breakLong * PIXELS_PER_VOXEL) < y && y < pos->y + (breakLong * PIXELS_PER_VOXEL))
                // )
                int16_t dx = pos->x - x,
                        dy = pos->y - y;
                uint16_t dd = sqrt(pow(dx,2) + pow(dy,2));
                    printf("%d\n",dd);
                if(
                    breakLong <= dd
                )
                    continue;
                int32_t _x_voxel = x / PIXELS_PER_VOXEL;
                int32_t _x_chunk = _x_voxel / CHUNK_SIZE;
                int32_t _x_local = _x_voxel % CHUNK_SIZE; 
                int32_t _y_voxel = y / PIXELS_PER_VOXEL;  
                int32_t _y_chunk = _y_voxel / CHUNK_SIZE;
                int32_t _y_local = _y_voxel % CHUNK_SIZE;     
                Chunk *chunk = world->chunks[_y_chunk][_x_chunk];
                            chunk->voxels[_x_local][_y_local].materialType = AIR;
                            chunk->voxels[_x_local][_y_local].is_dense = false;
                modified = true; 
            }
            input->space_was_pressed = input->space_pressed;
        }
    }
        
    return modified;         
}
    
void PhysicSystem(ECSWorld *ecsWorld, float delta_time, World *world){
    for(int32_t i = 0; i < ecsWorld->count; ++i){
        EntityId e = ecsWorld->entities[i];
        Position *pos = &ecsWorld->position[e];
        Velocity *vel = &ecsWorld->velocity[e];

        vel->dy += GRAVITY * delta_time;
        
        int newX = pos->x + (vel->dx * delta_time);
        if (can_move_to(ecsWorld, e, newX - pos->x, 0, world)) {
            pos->x = newX;
        } 
        else {
            int extraNewY = pos->y - PIXELS_PER_VOXEL;
            if (can_move_to(ecsWorld, e, newX - pos->x, extraNewY - pos->y, world)) {
                pos->x = newX;
                pos->y = extraNewY;
            }
        }
        
        int newY = pos->y + (vel->dy * delta_time);
        if (can_move_to(ecsWorld, e, 0, newY - pos->y, world)) {
            pos->y = newY;
        }
        else {
            vel->dy = 0;
        }
        vel->dx *= 0.8f;
        vel->dy *= 0.8f;
    }
}

void RenderSystem(ECSWorld *ecsWorld,SDL_Renderer *renderer){
    for(unsigned int i = 0; i < ecsWorld->count;++i){
        EntityId e = ecsWorld->entities[i];
        Position *pos = &ecsWorld->position[e];
        Renderable *r = &ecsWorld->renderable[e];
        
        // if(ecsWorld->playerTag[e].value == true){
        //     printf("#%d\tx: %d,\ty: %d,\tw: %d,\th: %d\tcolor: %d,%d,%d,%d\n",e,pos->x,pos->y,r->w,r->h,r->color.r,r->color.g,r->color.b,r->color.a);
        // }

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