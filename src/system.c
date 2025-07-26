#include "system.h"
#include "ecs.h"

#include "SDL2/SDL_stdinc.h"
#include "SDL2/SDL_keyboard.h"
#include "gameData.h"
#include "gameLogic.h"
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_mouse.h>
#include <SDL2/SDL_scancode.h>
#include <limits.h>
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
                if(
                    breakLong*breakLong <= dx*dx + dy*dy
                )
                    continue;
                int32_t _x_voxel = (x-PIXELS_PER_VOXEL/2) / PIXELS_PER_VOXEL;
                int32_t _x_chunk = _x_voxel / CHUNK_SIZE;
                int32_t _x_local = _x_voxel % CHUNK_SIZE; 
                int32_t _y_voxel = (y-PIXELS_PER_VOXEL/2) / PIXELS_PER_VOXEL;  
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
    
void PhysicSystem(ECSWorld *ecsWorld, float delta_time, World *world) {
    for(int32_t i = 0; i < ecsWorld->count; ++i) {
        EntityId e = ecsWorld->entities[i];
        Position *pos = &ecsWorld->position[e];
        Velocity *vel = &ecsWorld->velocity[e];
        Collider *col = &ecsWorld->collider[e];

        vel->dy += GRAVITY * delta_time;
        
        // Horizontal movement with wall sliding (unchanged)
        int dx = (int)(vel->dx * delta_time);
        int newX = pos->x;
        
        if (dx != 0) {
            int sign = (dx > 0) ? 1 : -1;
            int step = 0;
            
            for (; step != dx; step += sign) {
                newX = pos->x + step;
                if (!can_move_to(ecsWorld, e, step, 0, world)) {
                    newX -= sign;
                    break;
                }
            }
            
            if (step != dx) {
                int extraNewY = pos->y - PIXELS_PER_VOXEL;
                if (can_move_to(ecsWorld, e, dx, extraNewY - pos->y, world)) {
                    newX = pos->x + dx;
                    pos->y = extraNewY;
                }
            }
        }
        pos->x = newX;
        
        // Vertical movement with pixel-by-pixel detection
        int dy = (int)(vel->dy * delta_time);
        int newY = pos->y;
        
        if (dy != 0) {
            int sign = (dy > 0) ? 1 : -1;
            int step = 0;
            
            // Move pixel by pixel until collision
            for (; step != dy; step += sign) {
                newY = pos->y + step;
                if (!can_move_to(ecsWorld, e, 0, step, world)) {
                    newY -= sign;  // Step back before collision
                    break;
                }
            }
            
            // Reset vertical velocity when hitting ceiling or ground
            if (step != dy) {
                vel->dy = 0;
            }
        }
        pos->y = newY;
        
        vel->dx *= 0.9f;
        vel->dy *= 0.9f;
    }
}

void RenderSystem(ECSWorld *ecsWorld,SDL_Renderer *renderer){
    for(int32_t i = 0; i < ecsWorld->count;++i){
        EntityId e = ecsWorld->entities[i];
        Position *pos = &ecsWorld->position[e];
        Renderable *r = &ecsWorld->renderable[e];

        SDL_Rect rect = {
            pos->x+SCREEN_WIDTH_OFFSET,
            pos->y+SCREEN_HEIGHT_OFFSET,
            r->w,
            r->h
        };
            
        SDL_SetRenderDrawColor(renderer, r->color.r,r->color.g,r->color.b,r->color.a);
        SDL_RenderFillRect(renderer, &rect);
    }
}

void HealthSystem(ECSWorld *ecsWorld){
    for(int32_t i = 0;i<ecsWorld->count;++i){
        EntityId e = ecsWorld->entities[i];
        if(ecsWorld->health[e].health<=0){
            ECS_RemoveEntity(ecsWorld, e);
        }
    }
}