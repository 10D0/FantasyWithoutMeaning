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

#define CHUNK_SIZE 16

// screen sizes
#define PIXELS_PER_VOXEL 8

//#define SCREEN_WIDTH_CHUNKS 10
//#define SCREEN_HEIGHT_CHUNKS 5
//#define SCREEN_WIDTH_VOXELS (SCREEN_WIDTH_CHUNKS * CHUNK_SIZE)
//#define SCREEN_HEIGHT_VOXELS (SCREEN_HEIGHT_CHUNKS * CHUNK_SIZE)
//#define SCREEN_WIDTH (SCREEN_WIDTH_VOXELS * PIXELS_PER_VOXEL)
//#define SCREEN_HEIGHT (SCREEN_HEIGHT_VOXELS * PIXELS_PER_VOXEL)


#define GRAVITY 9,81 * 100

#define BASE_HEIGHT 10
#define TERRAIN_RANGE 8*2
#define DETAIL_RANGE 4*5

static int32_t SCREEN_WIDTH;
static int32_t SCREEN_HEIGHT;
static int32_t SCREEN_WIDTH_CHUNKS;
static int32_t SCREEN_HEIGHT_CHUNKS;
static int32_t SCREEN_WIDTH_VOXELS;
static int32_t SCREEN_HEIGHT_VOXELS;

static int32_t SCREEN_WIDTH_OFFSET;
static int32_t SCREEN_HEIGHT_OFFSET;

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