#include "system.h"
#include "ecs.h"

#include "SDL2/SDL_stdinc.h"
#include "SDL2/SDL_keyboard.h"
#include "gameData.h"
#include "gameLogic.h"
#include <SDL2/SDL_scancode.h>
#include <limits.h>
#include <stdbool.h>

#ifdef VITA_BUILD
#include <psp2/ctrl.h>
#endif

void InputSystem(ECSWorld *ecsWorld, float delta_time,InputState *input,World *world){
#ifdef VITA_BUILD
	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
	SceCtrlData ctrl;
#endif
    static bool space_was_pressed = false;
    bool space_is_pressed = false;
    for(unsigned int i = 0; i<ecsWorld->count; ++i){
        EntityId e = ecsWorld->entities[i];
        if(ecsWorld->playerTag[e].value){
            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            input->space_was_pressed = input->space_pressed;
            input->space_pressed = keys[SDL_SCANCODE_SPACE];
            space_is_pressed = keys[SDL_SCANCODE_SPACE];

            Velocity *vel = &ecsWorld->velocity[e];
            
            
            if(keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]
#ifdef VITA_BUILD
            || ctrl.ly > 0xDF
#endif
            ) {
                vel->dy = vel->speed;
                printf("down\n");
            }       

            if(keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]
#ifdef VITA_BUILD
            || ctrl.ly < 0x20
#endif
            ) {
                vel->dy = -vel->speed;
                printf("up\n");
            }

            if(keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]
#ifdef VITA_BUILD
            || ctrl.lx < 0x20
#endif
            ) {
                vel->dx = -vel->speed;
                printf("left\n");
            }

            if(keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]
#ifdef VITA_BUILD
            || ctrl.lx > 0xDF
#endif
            ) {
                vel->dx = vel->speed;
                printf("right\n");
            }

            if(keys[SDL_SCANCODE_J]
#ifdef VITA_BUILD
            || ctrl.buttons > SCE_CTRL_TRIANGLE
#endif
            ) {
                Position *pos = &ecsWorld->position[e];
                Collider *col = &ecsWorld->collider[e];             

                for (int _y = pos->y - PIXELS_PER_VOXEL; _y < pos->y + col->h + 2*PIXELS_PER_VOXEL; _y+=PIXELS_PER_VOXEL) {
                    // Convert pixel to voxel coordinates
                    int _y_voxel = _y / PIXELS_PER_VOXEL;

                    // Skip if Y is out of world bounds
                    if (_y_voxel < 0 || _y_voxel >= SCREEN_HEIGHT_VOXELS) continue;

                    // Compute chunk and local voxel Y
                    int _y_chunk = _y_voxel / CHUNK_SIZE;
                    int _y_local = _y_voxel % CHUNK_SIZE;               

                    for (int _x = pos->x - PIXELS_PER_VOXEL; _x < pos->x + col->w + 2*PIXELS_PER_VOXEL; _x+=PIXELS_PER_VOXEL) {
                        // Convert pixel to voxel coordinates
                        int _x_voxel = _x / PIXELS_PER_VOXEL;

                        // Skip if X is out of world bounds
                        if (_x_voxel < 0 || _x_voxel >= SCREEN_WIDTH_VOXELS) continue;

                        // Compute chunk and local voxel X
                        int _x_chunk = _x_voxel / CHUNK_SIZE;
                        int _x_local = _x_voxel % CHUNK_SIZE;               

                        // Ensure chunk exists (defensive programming)
                        if (_x_chunk >= 0 && _x_chunk < SCREEN_WIDTH_CHUNKS &&
                            _y_chunk >= 0 && _y_chunk < SCREEN_HEIGHT_CHUNKS) {
                            // Modify voxel
                            Chunk *chunk = world->chunks[_x_chunk][_y_chunk];
                            chunk->voxels[_x_local][_y_local].materialType = AIR;
                            chunk->voxels[_x_local][_y_local].is_dense = false;
                        }
                    }
                }
            }

            if((keys[SDL_SCANCODE_SPACE] 
#ifdef VITA_BUILD
            || ctrl.buttons == SCE_CTRL_CROSS
#endif
            ) && input->space_pressed && !input->space_was_pressed) {
                Jump *jump = &ecsWorld->jump[e];
                //printf("jump\n");
                if(jump->isAbleToJump && jump->currentJumps < jump->jumpCount){
                    //printf("jump\n");
                    vel->dy = -jump->jumpForce;
                    jump->currentJumps++;
                    //printf("%d/%d\n",jump->currentJumps,jump->jumpCount);
                    if(jump->currentJumps == jump->jumpCount){
                        jump->isAbleToJump = false;
                        //printf("no jump\n");
                    }

                }
            }
            input->space_was_pressed = input->space_pressed;
        }
    }
}

    void PhysicSystem(ECSWorld *ecsWorld, float delta_time, World *world){
        for(unsigned int i = 0; i < ecsWorld->count; ++i){
            EntityId e = ecsWorld->entities[i];
            Position *pos = &ecsWorld->position[e];
            Velocity *vel = &ecsWorld->velocity[e];
            //printf("gravity\n");
            vel->dy += GRAVITY * delta_time;

            int newX = pos->x + (vel->dx * delta_time);

            if (can_move_to(ecsWorld, e, newX - pos->x, 0, world)) {
                pos->x = newX;
            } else {
                int extraNewY = pos->y - PIXELS_PER_VOXEL;
                if (can_move_to(ecsWorld, e, newX - pos->x, extraNewY - pos->y, world)) {
                    pos->x = newX;
                    pos->y = extraNewY;
                }
                else{
                    printf("moving unavailable\n");
                }
            }
            
            int newY = pos->y + (vel->dy * delta_time);
            if (can_move_to(ecsWorld, e, 0, newY - pos->y, world)) {
                pos->y = newY;
            }
            else {
                // Player hit ground/ceiling; reset vertical velocity
                vel->dy = 0;
                printf("moving unavailable\n");
            }
            vel->dx *= 0.9f;
            vel->dy *= 0.9f;
            //printf("x: %d,\ty: %d\n",pos->x,pos->y);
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

        SDL_Rect rect = {
            pos->x+SCREEN_WIDTH_OFFSET,
            pos->y+SCREEN_HEIGHT_OFFSET,
            r->w,
            r->h};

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
