#include "gameLogic.h"
#include "ecs.h"
#include "gameData.h"

#include <SDL2/SDL_timer.h>
#include <stdbool.h>

#define max(a,b) \
   ({ __typeof__ (a) _a = (a); \
       __typeof__ (b) _b = (b); \
     _a > _b ? _a : _b; })

#define min(a,b) \
   ({ __typeof__ (a) _a = (a); \
       __typeof__ (b) _b = (b); \
     _a < _b ? _a : _b; })

bool can_move_to(ECSWorld *ecsWorld, EntityId e, int offsetX, int offsetY, World* voxelWorld) {
    Position *pos = &ecsWorld->position[e];
    Collider *col = &ecsWorld->collider[e];
    //printf("pos\tx %d y %d\noffset\tx %d y %d\nborders %d %d %d %d\n",pos->x,pos->y,offsetX,offsetY,0,0,SCREEN_WIDTH,SCREEN_HEIGHT);
    
    // Player dimensions in pixels
    const int32_t player_width = col->w;
    const int32_t player_height = col->h;
    
    // Calculate future bounding box
    int32_t future_left = pos->x + offsetX;
    int32_t future_top = pos->y + offsetY;
    int32_t future_right = future_left + player_width;
    int32_t future_bottom = future_top + player_height;
    
    // Convert to voxel coordinates (using floor division)
    int32_t min_voxel_x = future_left / PIXELS_PER_VOXEL;
    int32_t min_voxel_y = future_top / PIXELS_PER_VOXEL;
    int32_t max_voxel_x = (future_right + PIXELS_PER_VOXEL - 1) / PIXELS_PER_VOXEL;
    int32_t max_voxel_y = (future_bottom + PIXELS_PER_VOXEL - 1) / PIXELS_PER_VOXEL;
    
    if (future_left < 0 + SCREEN_WIDTH_OFFSET || future_right > SCREEN_WIDTH - SCREEN_WIDTH_OFFSET ||
        future_top < 0 + SCREEN_HEIGHT_OFFSET || future_bottom > SCREEN_HEIGHT - SCREEN_HEIGHT_OFFSET) {
        return false;
    }
    const int world_width_voxels = SCREEN_WIDTH_CHUNKS * CHUNK_SIZE;
    const int world_height_voxels = SCREEN_HEIGHT_CHUNKS * CHUNK_SIZE;
    
    for (int y = min_voxel_y; y < max_voxel_y; y++) {
        for (int x = min_voxel_x; x < max_voxel_x; x++) {     
            int32_t chunkX = x / CHUNK_SIZE;
            int32_t chunkY = y / CHUNK_SIZE;
            int32_t localVoxelX = x % CHUNK_SIZE;
            int32_t localVoxelY = y % CHUNK_SIZE;
            
            if (chunkX >= 0 && chunkX < SCREEN_WIDTH_CHUNKS && 
                chunkY >= 0 && chunkY < SCREEN_HEIGHT_CHUNKS) {
                Chunk* chunk = voxelWorld->chunks[chunkY][chunkX];
                if (chunk->voxels[localVoxelX][localVoxelY].is_dense) {
                    if(chunk->voxels[pos->x/PIXELS_PER_VOXEL%CHUNK_SIZE][localVoxelY+1].is_dense
                        ||
                        chunk->voxels[(pos->x+PIXELS_PER_VOXEL)/PIXELS_PER_VOXEL%CHUNK_SIZE][localVoxelY+1].is_dense
                    ){
                        Jump *jump = &ecsWorld->jump[e];
                        jump->isAbleToJump = true;
                        jump->currentJumps = 0;
                    }
                    return false; // Collision detected
                }
            }
            else {
                return false;
            }
        }
    }
    return true;
}

int CalculateFrameRate(FPSCounter* counter) {
    Uint32 current_time = SDL_GetTicks();
    counter->frame_count++;
    
    if (current_time - counter->last_time >= 1000) {
        counter->fps = counter->frame_count;
        counter->frame_count = 0;
        counter->last_time = current_time;
    }
    
    return counter->fps;
}

void show_loading_screen(SDL_Renderer* renderer, float progress) {
    // Clear screen
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    // Draw progress bar
    int barWidth = SCREEN_WIDTH * 0.7;
    int barHeight = 30;
    int barX = (SCREEN_WIDTH - barWidth) / 2;
    int barY = SCREEN_HEIGHT / 2;
    
    // Background
    SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
    SDL_Rect bgRect = {barX, barY, barWidth, barHeight};
    SDL_RenderFillRect(renderer, &bgRect);
    
    // Progress
    SDL_SetRenderDrawColor(renderer, 0, 150, 255, 255);
    SDL_Rect progressRect = {barX, barY, (int)(barWidth * progress), barHeight};
    SDL_RenderFillRect(renderer, &progressRect);
    
    // Border
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
    SDL_RenderDrawRect(renderer, &bgRect);
    
    // Text (simplified)
    if(progress > 0.3) {
        const char* msg = progress < 0.9 ? "Generating world..." : "Finalizing...";
        // Actual text rendering would go here (SDL_ttf)
    }
    
    SDL_RenderPresent(renderer);
}