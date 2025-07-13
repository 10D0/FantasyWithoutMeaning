#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <SDL2/SDL_rect.h>

#include <SDL2/SDL_scancode.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#include "customPerlinNoise.h"

#define WINDOW_TITLE "SDl2 voxels"
#define CHUNK_SIZE 16
#define PIXELS_PER_VOXEL 8
#define WORLD_CHUNKS_X 10
#define WORLD_CHUNKS_Y 5
#define WORLD_VOXELS_X (WORLD_CHUNKS_X * CHUNK_SIZE)
#define WORLD_VOXELS_Y (WORLD_CHUNKS_Y * CHUNK_SIZE)
#define SCREEN_WIDTH (WORLD_VOXELS_X * PIXELS_PER_VOXEL)
#define SCREEN_HEIGHT (WORLD_VOXELS_Y * PIXELS_PER_VOXEL)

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

void heal(Entity *target, const int8_t heal_amont){
    if(heal_amont+target->health<target->max_health){
        target->health+=heal_amont;
    }else{
        target->health=target->max_health;
    }
}
void destroy(Entity *target){
    target = NULL;
}
void damage(Entity *target, const int8_t damage_amont){
    if(target->health-damage_amont<0){
        destroy(target);
    }else{
        target->health-=damage_amont;
    }
}
typedef struct {
    materialType materialType;
    Entity *entity;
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
}Player;\

struct Game {
    SDL_Window* window;
    SDL_Renderer* renderer;
    World* world;
    uint32_t seed;
    Player *player;
};

bool sdl_initialize(struct Game* game);
void sdl_cleanup(struct Game* game, int exit_status);

void generate_world(struct Game* game);
void draw_world(struct Game* game);
void free_world(World* world);

bool can_move_to(struct Game* game, int offsetX, int offsetY);

int main(int argc, char *argv[])
{
    struct Game game = {
        .window = NULL,
        .renderer = NULL,
        .world = NULL,
        .seed = 0,
        .player = NULL,
    };

    if(sdl_initialize(&game)){
        sdl_cleanup(&game,EXIT_FAILURE);
    }
    game.player->x = (SCREEN_WIDTH-2*PIXELS_PER_VOXEL)/2;
    game.player->y = 16;
    game.player->speed = 4;
    generate_world(&game);
    bool running = true;

    Uint32 prev_time = SDL_GetTicks(); 
    while (running) {
        SDL_Event event;
        Uint32 current_time = SDL_GetTicks();
        float delta_time = (current_time - prev_time) / 100.0f;
        prev_time = current_time;
        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN){
                if(event.key.keysym.sym == SDLK_ESCAPE) {
                    sdl_cleanup(&game, EXIT_SUCCESS);
                }
                // if(event.key.keysym.sym == SDLK_SPACE) {
                //     for(int i=0;i<500;i++){
                //         game.
                //     }
                // }
            }
            
        }
        if(keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) {
    int offset = (int)(game.player->speed * delta_time) * PIXELS_PER_VOXEL;
    if (can_move_to(&game, 0, offset)) {
        game.player->y += offset;
    }
}

if(keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) {
    int offset = (int)(game.player->speed * delta_time) * PIXELS_PER_VOXEL;
    if (can_move_to(&game, 0, -offset)) {
        game.player->y -= offset;
    }
}

if(keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) {
    int offset = (int)(game.player->speed * delta_time) * PIXELS_PER_VOXEL;
    if (can_move_to(&game, -offset, 0)) {
        game.player->x -= offset;
    }
}

if(keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) {
    int offset = (int)(game.player->speed * delta_time) * PIXELS_PER_VOXEL;
    if (can_move_to(&game, offset, 0)) {
        game.player->x += offset;
    }
}

        SDL_SetRenderDrawColor(game.renderer, 30, 30, 50, 255);
        SDL_RenderClear(game.renderer);

        SDL_SetRenderDrawColor(game.renderer, 255, 120, 120, 255);
        
        // Draw world
        draw_world(&game);
        SDL_Rect rect = {
            .x = game.player->x,
            .y = game.player->y,
            .w = 2 * PIXELS_PER_VOXEL,
            .h = 4 * PIXELS_PER_VOXEL
        };
        SDL_RenderFillRect(game.renderer, &rect);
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
        
    game->player = malloc(sizeof(Player));

    return false;
}

void sdl_cleanup(struct Game *game, int exit_status){
    free_world(game->world);
    game->player = NULL;
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
    exit(exit_status);
}

void generate_world(struct Game *game){
    // allocate 
    game->world = malloc(sizeof(World));
    // WORLD_CHUNKS_X = WORLD_CHUNKS_X;
    // WORLD_CHUNKS_Y = WORLD_CHUNKS_Y;

    int totalChanks = WORLD_CHUNKS_X * WORLD_CHUNKS_Y;
    //game->world->chunks = malloc(sizeof(Chunk)*totalChanks);

    for(int chunks_y = 0; chunks_y < WORLD_CHUNKS_Y; chunks_y++){
        for(int chunks_x = 0; chunks_x < WORLD_CHUNKS_X; chunks_x++){
            game->world->chunks[chunks_x][chunks_y] = malloc(sizeof(Chunk));
            Chunk *chunk = game->world->chunks[chunks_x][chunks_y];

            for(int voxels_y = 0; voxels_y < CHUNK_SIZE; voxels_y++){
                for(int voxels_x = 0; voxels_x < CHUNK_SIZE; voxels_x++){
                    int worldY = chunks_y * CHUNK_SIZE + voxels_y;
                    int worldX = chunks_x * CHUNK_SIZE + voxels_x;
                    
                    double noise_val = (perlin2d(
                        worldX, 
                        worldY,
                        0.05,  // Lower frequency for smoother terrain
                        4,     // More octaves for detail
                        game->seed
                    ))/1;

                    int material_noise = (int)(noise_val * (MATERIAL_COUNT - 1)) + 1;
                    if(material_noise >= MATERIAL_COUNT) material_noise = MATERIAL_COUNT - 1;
                    int blend = 0;
                    // Define world height thresholds

                    const int sky_level = blend + WORLD_VOXELS_Y / 3;
                    const int surface_level = blend + WORLD_VOXELS_Y / 2;
                    const int underground_level = blend + WORLD_VOXELS_Y / 1.5;
                    
                    if(worldY < sky_level) {
                        if(noise_val > 0.9){
                            chunk->voxels[voxels_x][voxels_y].materialType = material_noise;
                            chunk->voxels[voxels_x][voxels_y].is_dense =  true;
                        }
                        else{
                            chunk->voxels[voxels_x][voxels_y].materialType = AIR; 
                            chunk->voxels[voxels_x][voxels_y].is_dense = false;
                        }
                    }
                    else if(worldY < surface_level) {
                        chunk->voxels[voxels_x][voxels_y].materialType = material_noise;
                        chunk->voxels[voxels_x][voxels_y].is_dense =  true;
                    }
                    else if(worldY < underground_level) {
                        chunk->voxels[voxels_x][voxels_y].materialType = material_noise;
                        chunk->voxels[voxels_x][voxels_y].is_dense =  true;
                    }
                    else {
                       chunk->voxels[voxels_x][voxels_y].materialType = material_noise;
                       chunk->voxels[voxels_x][voxels_y].is_dense =  true;
                    }
                    chunk->voxels[voxels_x][voxels_y].entity = malloc (sizeof(Entity));
                    chunk->voxels[voxels_x][voxels_y].entity->health = 100;
                    chunk->voxels[voxels_x][voxels_y].is_grounded =  (worldY >SCREEN_HEIGHT/2);
                }
            }
        }
    }
}

void draw_world(struct Game* game) {
    World *world = game->world;
    for(int cy = 0; cy < WORLD_CHUNKS_Y; cy++) {
        for(int cx = 0; cx < WORLD_CHUNKS_X; cx++) {
            Chunk *chunk = world->chunks[cx][cy];
            
            for(int vy = 0; vy < CHUNK_SIZE; vy++) {
                for(int vx = 0; vx < CHUNK_SIZE; vx++) {
                    Voxel* voxel = &chunk->voxels[vx][vy];
                    if (voxel->materialType == AIR) continue;

                    int worldX = cx * CHUNK_SIZE + vx;
                    int worldY = cy * CHUNK_SIZE + vy;
                    
                    // Calculate screen position with scaling
                    int screenX = worldX * PIXELS_PER_VOXEL;
                    int screenY = worldY * PIXELS_PER_VOXEL;
                    
                    // Draw scaled voxel
                    SDL_Rect rect = {
                        .x = screenX,
                        .y = screenY,
                        .w = PIXELS_PER_VOXEL,
                        .h = PIXELS_PER_VOXEL
                    };
                    if(rand()%1000==4){
                        destroy(voxel->entity);
                        voxel->materialType=AIR;
                        voxel->is_dense = false;
                    }
                    switch (voxel->materialType) {
                        case STONE:
                            SDL_SetRenderDrawColor(game->renderer, 120, 120, 120, 255);
                            break;
                        case DIRT:
                            SDL_SetRenderDrawColor(game->renderer, 101, 67, 33, 255);
                            break;
                        case SAND:
                            SDL_SetRenderDrawColor(game->renderer, 194, 178, 128, 255);
                            break;
                        default: continue;
                    }
                    SDL_RenderFillRect(game->renderer, &rect);
                }
            }
        }
    }
}

void free_world(World* world) {
    if (world) {
        for(int y = 0; y <WORLD_CHUNKS_X; y++){
            for(int x = 0; x <WORLD_CHUNKS_X; x++){
                for(int vy = 0; vy < CHUNK_SIZE; vy++){
                    for(int vx = 0; vx < CHUNK_SIZE; vx++){
                        free(world->chunks[x][y]->voxels[vx][vy].entity);
                    }  
                }
            }
        }
        free(world->chunks);
        free(world);
    }
}
bool can_move_to(struct Game* game, int offsetX, int offsetY) {
    // Player dimensions in pixels
    const int player_width = 2 * PIXELS_PER_VOXEL;
    const int player_height = 4 * PIXELS_PER_VOXEL;
    
    // Calculate future bounding box
    int future_left = game->player->x + offsetX;
    int future_top = game->player->y + offsetY;
    int future_right = future_left + player_width - 1;
    int future_bottom = future_top + player_height - 1;
    
    // Convert to voxel coordinates
    int min_voxel_x = future_left / PIXELS_PER_VOXEL;
    int min_voxel_y = future_top / PIXELS_PER_VOXEL;
    int max_voxel_x = future_right / PIXELS_PER_VOXEL;
    int max_voxel_y = future_bottom / PIXELS_PER_VOXEL;
    
    // Check all voxels under the player's area
    for (int y = min_voxel_y; y <= max_voxel_y; y++) {
        for (int x = min_voxel_x; x <= max_voxel_x; x++) {
            // Skip if outside world bounds
            if (x < 0 || x >= WORLD_VOXELS_X || y < 0 || y >= WORLD_VOXELS_Y) {
                return false;
            }
            
            int chunkX = x / CHUNK_SIZE;
            int chunkY = y / CHUNK_SIZE;
            int localVoxelX = x % CHUNK_SIZE;
            int localVoxelY = y % CHUNK_SIZE;
            
            if (chunkX >= 0 && chunkX < WORLD_CHUNKS_X && 
                chunkY >= 0 && chunkY < WORLD_CHUNKS_Y) {
                Chunk* chunk = game->world->chunks[chunkX][chunkY];
                if (chunk->voxels[localVoxelX][localVoxelY].is_dense) {
                    return false; // Collision detected
                }
            }
        }
    }
    
    return true; // No collision
}
