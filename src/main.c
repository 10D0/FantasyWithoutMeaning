#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#include "customPerlinNoise.h"

#define WINDOW_TITLE "SDl2 voxels"
#define CHUNK_SIZE 16
#define WORLD_CHUNKS_X 20  // World size in chunks
#define WORLD_CHUNKS_Y 15
#define SCREEN_WIDTH (CHUNK_SIZE * CHUNK_SIZE)  // 256
#define SCREEN_HEIGHT (CHUNK_SIZE * CHUNK_SIZE) // 256

typedef enum {
    AIR = 0,
    STONE,
    DIRT,
    SAND,
    MATERIAL_COUNT
} materialType;

typedef struct {
    materialType materialType;
    uint8_t health;
    bool is_grounded;
} Voxel;

typedef struct{
    Voxel voxels[CHUNK_SIZE][CHUNK_SIZE];
} Chunk;

typedef struct {
    int width;  // in chunks
    int height; // in chunks
    Chunk* chunks; // Flat array: chunks[x + y * width]
} World;

struct Game {
    SDL_Window* window;
    SDL_Renderer* renderer;
    World* world;
    uint32_t seed;
};

bool sdl_initialize(struct Game* game);
void sdl_cleanup(struct Game* game, int exit_status);

void generate_world(struct Game* game);
void draw_world(struct Game* game);
void free_world(World* world);

int main(int argc, char *argv[])
{
    struct Game game = {
        .window = NULL,
        .renderer = NULL,
        .world = NULL,
        .seed = 0,
    };

    if(sdl_initialize(&game)){
        sdl_cleanup(&game,EXIT_FAILURE);
    }

    generate_world(&game);
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }
        SDL_SetRenderDrawColor(game.renderer, 30, 30, 50, 255);
        SDL_RenderClear(game.renderer);
        
        // Draw world
        draw_world(&game);
        
        // Present to screen
        SDL_RenderPresent(game.renderer);
        SDL_Delay(16); // ~60 FPS
    }
    sdl_cleanup(&game, EXIT_SUCCESS);
    return 0;
}

bool sdl_initialize(struct Game *game){
    if(SDL_Init(SDL_INIT_EVERYTHING)){
        fprintf(stderr, "Error initialize SDL: %s\n",SDL_GetError());
        return true;
    }

    game->window = SDL_CreateWindow(
        WINDOW_TITLE,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    if(!game->window){
        fprintf(stderr, "Error creating window: %s\n",SDL_GetError());
        return true;
    }
    
    game->renderer = SDL_CreateRenderer(
        game->window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (!game->renderer) {
        fprintf(stderr, "Error creating renderer: %s\n",SDL_GetError());
        return true;
    }

    srand((unsigned int)time(NULL));

    if(game->seed == 0){
        game->seed = (uint32_t)time(NULL);
    }
    srand(game->seed);
        
    return false;
}

void sdl_cleanup(struct Game *game, int exit_status){
    free_world(game->world);
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
    exit(exit_status);
}

void generate_world(struct Game *game){
    // allocate 
    game->world = malloc(sizeof(World));
    game->world->width = WORLD_CHUNKS_X;
    game->world->height = WORLD_CHUNKS_Y;

    int totalChanks = WORLD_CHUNKS_X * WORLD_CHUNKS_Y;
    game->world->chunks = malloc(sizeof(Chunk)*totalChanks);

    for(int chunks_y = 0; chunks_y < WORLD_CHUNKS_Y; chunks_y++){
        for(int chunks_x = 0; chunks_x < WORLD_CHUNKS_X; chunks_x++){
            Chunk *chunk = &game->world->chunks[chunks_x+chunks_y*WORLD_CHUNKS_X];
            
            for(int voxels_y = 0; voxels_y < CHUNK_SIZE; voxels_y++){
                for(int voxels_x = 0; voxels_x < CHUNK_SIZE; voxels_x++){
                    int worldY = chunks_y * CHUNK_SIZE + voxels_y;
                    int worldX = chunks_x * CHUNK_SIZE + voxels_x;
                    
                    //chunk->voxels[voxels_x][voxels_y].materialType = (int)perlin2d(worldX, worldY, CHUNK_SIZE, MATERIAL_COUNT-AIR, game->seed)%MATERIAL_COUNT-AIR;
                    
                    // Simple terrain pattern
                    if (worldY > (SCREEN_HEIGHT - noise2d(voxels_x, voxels_y, game->seed)) / 2) {
                        chunk->voxels[voxels_x][voxels_y].materialType = STONE;
                    } else if (worldY > (SCREEN_HEIGHT - noise2d(voxels_x, voxels_y, game->seed)) / 3) {
                        chunk->voxels[voxels_x][voxels_y].materialType = DIRT;
                    } else if (worldY > (SCREEN_HEIGHT - noise2d(voxels_x, voxels_y, game->seed)) / 4) {
                        chunk->voxels[voxels_x][voxels_y].materialType = SAND;
                    } else {
                        chunk->voxels[voxels_x][voxels_y].materialType = AIR;
                    }
                    
                    chunk->voxels[voxels_x][voxels_y].health = 100;
                    chunk->voxels[voxels_x][voxels_y].is_grounded =  (worldY >SCREEN_HEIGHT/2); // Example
                }
            }
        }
    }
}

void draw_world(struct Game* game) {
    World *world = game->world;
    for(int chunks_y = 0; chunks_y < SCREEN_HEIGHT; chunks_y++){
        for(int chunks_x = 0; chunks_x < SCREEN_WIDTH; chunks_x++){
            Chunk *chunk = &game->world->chunks[chunks_x+chunks_y*WORLD_CHUNKS_X];
            
            for(int voxels_y = 0; voxels_y < CHUNK_SIZE; voxels_y++){
                for(int voxels_x = 0; voxels_x < CHUNK_SIZE; voxels_x++){
                    int screenX = chunks_x * CHUNK_SIZE + voxels_x;
                    int screenY = chunks_y * CHUNK_SIZE + voxels_y;

                    if (chunk->voxels[chunks_x][chunks_y].materialType == AIR) continue;

                    switch (chunk->voxels[chunks_x][chunks_y].materialType) {
                        case STONE:
                            SDL_SetRenderDrawColor(game->renderer, 120, 120, 120, 255);
                            break;
                        case DIRT:
                            SDL_SetRenderDrawColor(game->renderer, 101, 67, 33, 255);
                            break;
                        case SAND:
                            SDL_SetRenderDrawColor(game->renderer, 194, 178, 128, 255);
                            break;
                        default:
                            continue; // Skip unknown materials
                    }
                    SDL_RenderDrawPoint(game->renderer, screenX, screenY);
                }
            }
        }
    }
}

void free_world(World* world) {
    if (world) {
        free(world->chunks);
        free(world);
    }
}