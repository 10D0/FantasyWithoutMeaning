#include "gameLogic.h"
#include "ecs.h"
#include "gameData.h"

#include <SDL2/SDL_timer.h>
#include <stdbool.h>

bool can_move_to(ECSWorld *ecsWorld, EntityId e, int offsetX, int offsetY, World* voxelWorld) {
    
    Position *pos = &ecsWorld->position[e];
    Collider *col = &ecsWorld->collider[e];
    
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
    
    const int world_width_voxels = voxelWorld->width_chunks * CHUNK_SIZE;
    const int world_height_voxels = voxelWorld->height_chunks * CHUNK_SIZE;
    // Check all voxels under the player's area
    for (int32_t y = min_voxel_y; y <= max_voxel_y; y++) {
        for (int32_t x = min_voxel_x; x <= max_voxel_x; x++) {
            // Use WORLD dimensions instead of SCREEN dimensions
            if (x < 0 || x >= world_width_voxels || 
                y < 0 || y >= world_height_voxels) {
                return false;
            }
            
            int32_t chunkX = x / CHUNK_SIZE;
            int32_t chunkY = y / CHUNK_SIZE;
            int32_t localVoxelX = x % CHUNK_SIZE;
            int32_t localVoxelY = y % CHUNK_SIZE;
            
            // Check chunk boundaries
            if (chunkX >= 0 && chunkX < voxelWorld->width_chunks && 
                chunkY >= 0 && chunkY < voxelWorld->height_chunks) {
                Chunk* chunk = voxelWorld->chunks[chunkY][chunkX];
                
                // Null-check chunk pointer
                if (!chunk) {
                    fprintf(stderr, "Missing chunk at [%d][%d]\n", chunkX, chunkY);
                    return false;
                }
                
                if (chunk->voxels[localVoxelX][localVoxelY].is_dense) {
                    Jump *jump = &ecsWorld->jump[e];
                    jump->isAbleToJump = true;
                    jump->currentJumps = 0;
                    return false;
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