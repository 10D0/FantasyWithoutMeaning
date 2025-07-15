#ifndef GAMEDATA_H
#define GAMEDATA_H

//#include "gameLogic.h"
#include <stdbool.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>

#define WINDOW_TITLE "SDl2 voxels"
#define CHUNK_SIZE 16
#define PIXELS_PER_VOXEL 8
#define WORLD_CHUNKS_X 10
#define WORLD_CHUNKS_Y 5
#define WORLD_VOXELS_X (WORLD_CHUNKS_X * CHUNK_SIZE)
#define WORLD_VOXELS_Y (WORLD_CHUNKS_Y * CHUNK_SIZE)
#define SCREEN_WIDTH (WORLD_VOXELS_X * PIXELS_PER_VOXEL)
#define SCREEN_HEIGHT (WORLD_VOXELS_Y * PIXELS_PER_VOXEL)

#define GRAVITY 9,81 * 100

typedef enum {
    AIR = 0,
    STONE,
    DIRT,
    SAND,
    MATERIAL_COUNT
} materialType;

typedef struct{
    uint8_t health;
    const uint8_t max_health;
} Entity;

typedef struct {
    materialType materialType;
    uint8_t health;
    bool is_grounded;
    bool is_dense;
} Voxel;

typedef struct{
    Voxel voxels[CHUNK_SIZE][CHUNK_SIZE];
} Chunk;

typedef struct {
    Chunk *chunks[WORLD_CHUNKS_X][WORLD_CHUNKS_Y]; 
} World;

typedef struct {
    Voxel body[2][4];
    int x, y;
    float speed;
    Entity entity;
} SPlayer;

typedef struct  {
    SDL_Window* window;
    SDL_Renderer* renderer;
    World* world;
    uint32_t seed; 
} Game;
typedef struct {
    bool space_pressed;
    bool space_was_pressed;
} InputState;

#endif // GAMEDATA_H