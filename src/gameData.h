#ifndef GAMEDATA_H
#define GAMEDATA_H

//#include "gameLogic.h"
#include <stdbool.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_video.h>
#include <stdint.h>

#define WINDOW_TITLE "SDl2 voxels"

#define BASE_HEIGHT 10
#define TERRAIN_RANGE 8*2
#define DETAIL_RANGE 4*5
#define GRAVITY 9,81 * 100

#define CHUNK_SIZE 16 // in voxels

#define PIXELS_PER_VOXEL 8

// width of screen (in pixels)
extern int32_t SCREEN_WIDTH;
// height of screen (in pixels)
extern int32_t SCREEN_HEIGHT;
// width of screen (in chunks)
extern int32_t SCREEN_WIDTH_CHUNKS;
// height of screen (in chunks)
extern int32_t SCREEN_HEIGHT_CHUNKS;
// width of screen (in voxels)
extern int32_t SCREEN_WIDTH_VOXELS;
// height of screen (in voxels)
extern int32_t SCREEN_HEIGHT_VOXELS;
// horizontal bordes offset (in pixels)
extern int32_t SCREEN_WIDTH_OFFSET;
// vertical bordes offset (in pixels)
extern int32_t SCREEN_HEIGHT_OFFSET;

typedef enum {
    AIR = 0,
    SAND,
    GRASS,
    DIRT,
    STONE,
    COAL,
    IRON,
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
    Chunk ***chunks; 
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
    
    SDL_Texture* worldTexture;
    bool worldTextureDirty; 
} Game;
typedef struct {
    bool space_pressed;
    bool space_was_pressed;
} InputState;

#endif // GAMEDATA_H