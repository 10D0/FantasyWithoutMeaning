#include "gameLogic.h"
#include "ecs.h"
#include "gameData.h"

#include <SDL2/SDL_timer.h>
#include <stdbool.h>

bool can_move_to(ECSWorld *ecsWorld, EntityId e, int offsetX, int offsetY, World* voxelWorld) {
    Position *pos = &ecsWorld->position[e];
    Collider *col = &ecsWorld->collider[e];
    
    // Player dimensions in pixels
    const int player_width = col->w;
    const int player_height = col->h;
    
    // Calculate future bounding box
    int future_left = pos->x + offsetX;
    int future_top = pos->y + offsetY;
    int future_right = future_left + col->w;
    int future_bottom = future_top + col->h;
    
    // Convert to voxel coordinates
    int min_voxel_x = future_left / PIXELS_PER_VOXEL;
    int min_voxel_y = future_top / PIXELS_PER_VOXEL;
    int max_voxel_x = future_right / PIXELS_PER_VOXEL;
    int max_voxel_y = future_bottom / PIXELS_PER_VOXEL;
    
    // Check all voxels under the player's area
    for (int y = min_voxel_y; y <= max_voxel_y; y++) {
        for (int x = min_voxel_x; x <= max_voxel_x; x++) {
            // Skip if outside world bounds
            if (x < 0 || x >= SCREEN_WIDTH_VOXELS || y < 0 || y >= SCREEN_HEIGHT_VOXELS) {
                printf("borders\tleft border: %d\nright border: %d\ntop border: %d\nbottom border: %d\nplayer x: %d, y: %d\n",0,SCREEN_WIDTH_VOXELS,0,SCREEN_HEIGHT_VOXELS,x,y);
                return false;
            }
            
            int chunkX = x / CHUNK_SIZE;
            int chunkY = y / CHUNK_SIZE;
            int localVoxelX = x % CHUNK_SIZE;
            int localVoxelY = y % CHUNK_SIZE;
            
            if (chunkX >= 0 && chunkX < SCREEN_WIDTH_CHUNKS && 
                chunkY >= 0 && chunkY < SCREEN_HEIGHT_CHUNKS) {
                Chunk* chunk = voxelWorld->chunks[chunkX][chunkY];
                if (chunk->voxels[localVoxelX][localVoxelY].is_dense) {
                    //printf("on the ground\n");
                    Jump *jump = &ecsWorld->jump[e];
                    jump->isAbleToJump = true;
                    jump->currentJumps = 0;
                    return false; // Collision detected
                }
            }
        }
    }
    return true; // No collision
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