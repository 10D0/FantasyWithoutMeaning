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

#ifdef VITA_BUILD
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#endif

bool InputSystem(ECSWorld *ecsWorld, float delta_time, InputState *input, World *world){
    bool modified = false;
#ifdef VITA_BUILD
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    SceCtrlData ctrl;
    sceCtrlPeekBufferPositive(0, &ctrl, 1);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, 1);
	sceTouchEnableTouchForce(SCE_TOUCH_PORT_FRONT);
    SceTouchData touch[SCE_TOUCH_PORT_MAX_NUM];
    int port,i;
#endif
    static bool space_was_pressed = false;
    bool space_is_pressed = false;
    for(int32_t it = 0; it<ecsWorld->count; ++it){
        EntityId e = ecsWorld->entities[it];
        if(ecsWorld->playerTag[e].value){
            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            input->space_was_pressed = input->space_pressed;
#ifdef VITA_BUILD
input->space_pressed = ctrl.buttons & SCE_CTRL_CROSS;
#else
input->space_pressed = keys[SDL_SCANCODE_SPACE];
#endif

            Velocity *vel = &ecsWorld->velocity[e];
            vel->dx = 0; 
            if(
#ifndef VITA_BUILD
                keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]
#else
            ctrl.ly > 0xDF
#endif
            ) {
                vel->dy = vel->speed;
            }       

            if(
#ifndef VITA_BUILD
                keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]
#else
            ctrl.ly < 0x20
#endif
            ) {
                vel->dy = -vel->speed;
            }

            if(
#ifndef VITA_BUILD
                keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]
#else
            ctrl.lx < 0x20
#endif
            ) {
                vel->dx = -vel->speed;
            }

            if(
#ifndef VITA_BUILD
                keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]
#else
            ctrl.lx > 0xDF
#endif
            ) {
                vel->dx = vel->speed;
            }

            if((
#ifndef VITA_BUILD
                keys[SDL_SCANCODE_SPACE] 
#else
ctrl.buttons & SCE_CTRL_CROSS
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
#ifdef VITA_BUILD
            for(int port = 0; port < SCE_TOUCH_PORT_MAX_NUM; port++) {
                sceTouchPeek(port, &touch[port], 1);
                for(i = 0; i < SCE_TOUCH_MAX_REPORT; i++){
                    x = (touch[port].report[i].x*SCREEN_WIDTH)/1920; // touch coordinates 0 - 1920
                    y = (touch[port].report[i].y*SCREEN_HEIGHT)/1088; // 0 - 1088
                    x-=SCREEN_WIDTH_OFFSET;
                    y-=SCREEN_HEIGHT_OFFSET;
                    uint16_t breakLong = 8*PIXELS_PER_VOXEL;
                    Position *pos = &ecsWorld->position[e];
                    Collider *col = &ecsWorld->collider[e];
                    int16_t dx = pos->x - x;
                    int16_t dy = pos->y - y;
                    if(breakLong*breakLong <= dx*dx + dy*dy) {
                        continue;  // Skip if too far
                    }
                    int32_t _x_voxel = (x - PIXELS_PER_VOXEL/2) / PIXELS_PER_VOXEL;
                    int32_t _x_chunk = _x_voxel / CHUNK_SIZE;
                    int32_t _x_local = _x_voxel % CHUNK_SIZE; 
                    int32_t _y_voxel = (y - PIXELS_PER_VOXEL/2) / PIXELS_PER_VOXEL;  
                    int32_t _y_chunk = _y_voxel / CHUNK_SIZE;
                    int32_t _y_local = _y_voxel % CHUNK_SIZE;
                    if (_x_chunk >= 0 && _x_chunk < SCREEN_WIDTH_CHUNKS &&
                        _y_chunk >= 0 && _y_chunk < SCREEN_HEIGHT_CHUNKS) {
                        Chunk *chunk = world->chunks[_y_chunk][_x_chunk];
                        chunk->voxels[_x_local][_y_local].materialType = AIR;
                        chunk->voxels[_x_local][_y_local].is_dense = false;
                        modified = true; 
                    }
                }
            }
#else
            Uint32 buttons = SDL_GetMouseState(&x, &y);
            if (buttons && SDL_BUTTON(SDL_BUTTON_LEFT)) {
                x-=SCREEN_WIDTH_OFFSET;
                y-=SCREEN_HEIGHT_OFFSET;
                Position *pos = &ecsWorld->position[e];
                Collider *col = &ecsWorld->collider[e];
                int16_t breakLong = 8 * PIXELS_PER_VOXEL;
                int16_t dx = (pos->x+col->w/2) - x, 
                        dy = (pos->y+col->h/2) - y;
                if (breakLong * breakLong <= dx * dx + dy * dy){
                    continue;
                }
                int32_t _x_voxel = (x) / PIXELS_PER_VOXEL;
                int32_t _x_chunk = _x_voxel / CHUNK_SIZE;
                int32_t _x_local = _x_voxel % CHUNK_SIZE;

                int32_t _y_voxel = (y) / PIXELS_PER_VOXEL;
                int32_t _y_chunk = _y_voxel / CHUNK_SIZE;
                int32_t _y_local = _y_voxel % CHUNK_SIZE;

                Chunk *chunk = world->chunks[_y_chunk][_x_chunk];
                chunk->voxels[_x_local][_y_local].materialType = AIR;
                chunk->voxels[_x_local][_y_local].is_dense = false;
                modified = true;
            }
            input->space_was_pressed = input->space_pressed;
#endif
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
        
        int dx = (int)(vel->dx * delta_time);
        int newX = pos->x;
        
        if (dx != 0) {
            int sign = (dx > 0) ? 1 : -1;
            int step = 0;
            
            for (; step != dx; step += sign) {
                newX = pos->x + step;
                if (!can_move_to(ecsWorld, e, step, 0, world)) {
                    newX -= sign;
                    vel->dx=0;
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
        
        int dy = (int)(vel->dy * delta_time);
        int newY = pos->y;
        
        if (dy != 0) {
            int sign = (dy > 0) ? 1 : -1;
            int step = 0;
            
            for (; step != dy; step += sign) {
                newY = pos->y + step;
                if (!can_move_to(ecsWorld, e, 0, step, world)) {
                    newY -= sign;
                    break;
                }
            }
            
            if (step != dy) {
                vel->dy = 0;
            }
        }
        pos->y = newY;
        
        vel->dx *= 0.9f;
        vel->dy *= 0.9f;
    }
}

void RenderSystem(ECSWorld *ecsWorld, SDL_Renderer *renderer) {
    for(int32_t i = 0; i < ecsWorld->count; ++i) {
        EntityId e = ecsWorld->entities[i];
        Position *pos = &ecsWorld->position[e];
        Renderable *r = &ecsWorld->renderable[e];

        // Calculate screen position with bounds checking
        int renderX = pos->x + SCREEN_WIDTH_OFFSET;
        int renderY = pos->y + SCREEN_HEIGHT_OFFSET;
        
        // Vita screen bounds check
        if (renderX < 0 || renderX > SCREEN_WIDTH || 
            renderY < 0 || renderY > SCREEN_HEIGHT) {
            printf("Entity %d out of bounds: %d,%d\n", e, renderX, renderY);
            continue;
        }

        SDL_Rect rect = {renderX, renderY, r->w, r->h};
        SDL_SetRenderDrawColor(renderer, r->color.r, r->color.g, r->color.b, r->color.a);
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