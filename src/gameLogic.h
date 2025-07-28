#ifndef GAMELOGIC_H
#define GAMELOGIC_H

#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>

#include <stdbool.h>

#include "gameData.h"
#include "system.h"

static Uint32 fps_last_time = 0;
static int frame_count = 0;
static int fps = 0;

bool can_move_to(ECSWorld *ecsWorld,EntityId e, int offsetX, int offsetY, World* voxelWorld);

void show_loading_screen(SDL_Renderer* renderer, float progress);
void update_loading_progress(float progress);
//int CalculateFrameRate(uint32_t *current_time, uint32_t *last_time);

typedef struct {
    Uint32 last_time;
    int frame_count;
    int fps;
} FPSCounter;

int CalculateFrameRate(FPSCounter* counter);

#endif // GAMELOGIC_H