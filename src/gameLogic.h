#ifndef GAMELOGIC_H
#define GAMELOGIC_H

#include <SDL2/SDL_mutex.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>

#include <stdbool.h>

#include "gameData.h"
#include "system.h"

static uint32_t fps_last_time = 0;
static uint32_t frame_count = 0;
static uint32_t fps = 0;

bool can_move_to(ECSWorld *ecsWorld,EntityId e, uint32_t offsetX, uint32_t offsetY, World* voxelWorld);

// loading
void show_loading_screen(SDL_Renderer* renderer, float progress);
void update_loading_progress(float progress);

typedef struct {
    Uint32 last_time;
    uint32_t frame_count;
    uint32_t fps;
} FPSCounter;

typedef struct{
    uint32_t chunksLoaded;
    uint32_t maxChunks;
} WorldLoading;

typedef struct {
    uint32_t thread_id;
    SDL_mutex *task_mutex;
    uint32_t xStart, xEnd, yStart, yEnd;
    World *world;
    WorldLoading *loading;
} ThreadData;

int CalculateFrameRate(FPSCounter* counter);

#endif // GAMELOGIC_H