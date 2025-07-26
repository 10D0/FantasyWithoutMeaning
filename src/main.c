#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_scancode.h>
#include <SDL2/SDL_video.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "ecs.h"
#include "gameLogic.h"
#include "system.h"
#include "gameData.h"
#include "customPerlinNoise.h"

#ifdef VITA_BUILD
#include <psp2/kernel/processmgr.h>
#include <psp2/ctrl.h>
#include <freetype2/freetype/freetype.h>
#endif

int32_t SCREEN_WIDTH;
int32_t SCREEN_HEIGHT;
int32_t SCREEN_WIDTH_CHUNKS;
int32_t SCREEN_HEIGHT_CHUNKS;
int32_t SCREEN_WIDTH_VOXELS;
int32_t SCREEN_HEIGHT_VOXELS;
int32_t SCREEN_WIDTH_OFFSET;
int32_t SCREEN_HEIGHT_OFFSET;

ECSWorld *ecsWorld;
Game *game;
FPSCounter fpsCounter = {0};
InputState input;

bool sdl_initialize(Game* game);
void game_init();
void sdl_cleanup(Game* game, int exit_status);

void generate_world(Game* game);
void draw_world(Game* game);
void free_world(World* world);

void update_world_texture(Game* game);

void calculate_screen_segemntation();

int main(int argc, char **argv)
{
    game = malloc(sizeof(Game));
    ecsWorld = malloc(sizeof(ECSWorld));
    game->window = NULL;
    game->renderer = NULL;
    game->world = NULL;
    game->seed = 0;
    game->worldTexture = NULL;
    game->worldTextureDirty = true;


    //game->input.space_was_pressed = game->input.space_pressed;
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    //game->input.space_pressed = keys[SDL_SCANCODE_SPACE];

    if(sdl_initialize(game)){
        sdl_cleanup(game,EXIT_FAILURE);
    }
    calculate_screen_segemntation();


    game_init();
    generate_world(game);

    Uint32 prev_time = SDL_GetTicks(); 
    bool running = true;
#ifdef VITA_BUILD
	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
	SceCtrlData ctrl;
#endif
    while (running) {
        int fps = CalculateFrameRate(&fpsCounter);
        char charFps[20];
        sprintf(charFps, "%d fps", fps);
        SDL_SetWindowTitle(game->window, charFps);

#ifdef VITA_BUILD
        sceCtrlPeekBufferPositive(0, &ctrl, 1);
#endif  
        SDL_Rect rect = {0,0,SCREEN_WIDTH,SCREEN_HEIGHT};

        SDL_SetRenderDrawColor(game->renderer,0,0,0,255);
        SDL_RenderFillRect(game->renderer, &rect);


        SDL_Event event;
        Uint32 current_time = SDL_GetTicks();
        
        float delta_time = (current_time - prev_time) / 100.0f;
        prev_time = current_time;

        
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN){
                if(event.key.keysym.sym == SDLK_ESCAPE) {
                    sdl_cleanup(game, EXIT_SUCCESS);
                }
            }
        }
        bool worldModified = InputSystem(ecsWorld, delta_time, &input, game->world);
        if (worldModified) {
            game->worldTextureDirty = true;
        }

        PhysicSystem(ecsWorld, delta_time, game->world);
        //printf("lolss\n");
        HealthSystem(ecsWorld);
        SDL_RenderClear(game->renderer);

        // if (game->worldTextureDirty) {
        //     update_world_texture(game);
        // }
        draw_world(game);
        RenderSystem(ecsWorld,game->renderer);

        SDL_RenderPresent(game->renderer);
        SDL_Delay(16); // ~60 FPS
    }
#ifdef VITA_BUILD
    sceKernelExitProcess(0);
#else
    sdl_cleanup(game, EXIT_SUCCESS);
    return 0;
#endif
}

bool sdl_initialize(Game *game){
    printf("%s","Initializing...\n");
    if(SDL_Init(SDL_INIT_EVERYTHING)){
        fprintf(stderr, "Error initialize SDL: %s\n",SDL_GetError());
        return true;
    }

    game->window = SDL_CreateWindow(
        WINDOW_TITLE,
        0,
        0,
        SDL_WINDOW_FULLSCREEN_DESKTOP,
        SDL_WINDOW_FULLSCREEN_DESKTOP,
        SDL_WINDOW_FULLSCREEN_DESKTOP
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

void update_world_texture(Game* game) {
    if (!game->worldTexture) {
        int texWidth = SCREEN_WIDTH_VOXELS * PIXELS_PER_VOXEL;
        int texHeight = SCREEN_HEIGHT_VOXELS * PIXELS_PER_VOXEL;
        game->worldTexture = SDL_CreateTexture(
            game->renderer,
            SDL_PIXELFORMAT_RGBA8888,
            SDL_TEXTUREACCESS_TARGET,
            texWidth,
            texHeight
        );
        if (!game->worldTexture) {
            fprintf(stderr, "Failed to create world texture: %s\n", SDL_GetError());
            return;
        }
    }

    SDL_SetRenderTarget(game->renderer, game->worldTexture);
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 0);
    SDL_RenderClear(game->renderer);

    World *world = game->world;
    for(int cy = 0; cy < SCREEN_HEIGHT_CHUNKS; cy++) {
        for(int cx = 0; cx < SCREEN_WIDTH_CHUNKS; cx++) {
            Chunk *chunk = world->chunks[cy][cx];
            for(int vy = 0; vy < CHUNK_SIZE; vy++) {
                for(int vx = 0; vx < CHUNK_SIZE; vx++) {
                    Voxel* voxel = &chunk->voxels[vx][vy];
                    if (voxel->materialType == AIR) continue;

                    int worldX = cx * CHUNK_SIZE + vx;
                    int worldY = cy * CHUNK_SIZE + vy;
                    int screenX = worldX * PIXELS_PER_VOXEL;
                    int screenY = worldY * PIXELS_PER_VOXEL;

                    SDL_Rect rect = {screenX, screenY, PIXELS_PER_VOXEL, PIXELS_PER_VOXEL};

                    // ... color setting same as draw_world ...
                    SDL_RenderFillRect(game->renderer, &rect);
                }
            }
        }
    }
    SDL_SetRenderTarget(game->renderer, NULL);
    game->worldTextureDirty = false;
}

void game_init() {
    printf("%s","init ecs logic...\n");
    ECS_init(ecsWorld,256);
    EntityId player = ECS_CreateEntity(ecsWorld);
    ECS_AddComponent(ecsWorld, player, &(Position){.x=SCREEN_WIDTH/2, .y=PIXELS_PER_VOXEL*2},COMP_POSITION);
    ECS_AddComponent(ecsWorld, player, &(Velocity){.speed=PIXELS_PER_VOXEL*2},COMP_VELOCITY);
    int w = 2 * PIXELS_PER_VOXEL;
    int h = 4 * PIXELS_PER_VOXEL;
    ECS_AddComponent(
        ecsWorld, 
        player, 
        &(Renderable){
            .w = w, 
            .h = h,
            .color = {255, 255, 255, 255}},     
        COMP_RENDERABLE);
    
    ECS_AddComponent(ecsWorld, 
        player,
        &(Collider){
        .w = w,
        .h = h,
        }, 
    COMP_COLLIDER);
    ECS_AddComponent(ecsWorld, player, &(PlayerTag){.value = true},COMP_PLAYERTAG);
    ECS_AddComponent(ecsWorld, player, &(Jump){
            .currentJumps = 0,
            .jumpCount = 2,
            .jumpForce = PIXELS_PER_VOXEL*10,
            .isAbleToJump = true
        },
        COMP_JUMP);
}
void sdl_cleanup(Game *game, int exit_status){
    printf("%s","Cleaning memory...\n");
    free_world(game->world);
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_DestroyTexture(game->worldTexture);
    SDL_Quit();
    printf("Cleaned\n");
    exit(exit_status);
}

void generate_world(Game *game){
    printf("%s","Generating world...\n");
    // allocate 
    game->world = malloc(sizeof(World));
    
    int totalChanks = SCREEN_WIDTH_CHUNKS * SCREEN_HEIGHT_CHUNKS;
    
    game->world->chunks = malloc(sizeof(Chunk**) * SCREEN_HEIGHT_CHUNKS);
    for(int chunks_y = 0; chunks_y < SCREEN_HEIGHT_CHUNKS; chunks_y++){
        
        game->world->chunks[chunks_y] = malloc(sizeof(Chunk*) * SCREEN_WIDTH_CHUNKS);
        
        for(int chunks_x = 0; chunks_x < SCREEN_WIDTH_CHUNKS; chunks_x++){
            game->world->chunks[chunks_y][chunks_x] = malloc(sizeof(Chunk));
            
            Chunk *chunk = game->world->chunks[chunks_y][chunks_x];
            
            for(int voxels_y = 0; voxels_y < CHUNK_SIZE; voxels_y++){
                for(int voxels_x = 0; voxels_x < CHUNK_SIZE; voxels_x++){
                    int worldY = chunks_y * CHUNK_SIZE + voxels_y;
                    int worldX = chunks_x * CHUNK_SIZE + voxels_x;
                    
                    double height_noise = perlin2d(worldX, 0, 0.01, 4, game->seed);
                    double detail_noise = perlin2d(worldX, worldY, 0.1, 3, game->seed);
                    int surface_height = BASE_HEIGHT + 
                        (int)(TERRAIN_RANGE * height_noise) +
                        (int)(DETAIL_RANGE * (detail_noise - 0.5));
                        //int surface_height = WORLD_VOXELS_Y * 0.4 + (WORLD_VOXELS_Y * 0.4) * height_noise;
                        
                        double noise_val = (perlin2d(
                        worldX, 
                        worldY,
                        0.08,  // Lower frequency for smoother terrain
                        2,     // More octaves for detail
                        game->seed
                    )+perlin2d(
                        worldX, 
                        worldY,
                        0.04,  // Lower frequency for smoother terrain
                        2,     // More octaves for detail
                        game->seed
                    )+perlin2d(
                        worldX, 
                        worldY,
                        0.08,  // Lower frequency for smoother terrain
                        2,     // More octaves for detail
                        game->seed
                    ))/3;

                    int blend = 0;
                    // Define world height thresholds

                    const int sky_level = blend + SCREEN_HEIGHT_VOXELS / 3;
                    const int surface_level = blend + SCREEN_HEIGHT_VOXELS / 2;
                    const int underground_level = blend + SCREEN_HEIGHT_VOXELS / 1.5;
                    
                    if(worldY < sky_level) {
                        chunk->voxels[voxels_x][voxels_y].materialType = AIR; 
                            chunk->voxels[voxels_x][voxels_y].is_dense = false;
                    }
                    
                    if (worldY < surface_height) {
                        chunk->voxels[voxels_x][voxels_y].materialType = AIR;
                        chunk->voxels[voxels_x][voxels_y].is_dense = false;
                    } else if (worldY == surface_height) {
                        chunk->voxels[voxels_x][voxels_y].materialType = GRASS;  // Surface layer
                        chunk->voxels[voxels_x][voxels_y].is_dense = true;
                    } else if (worldY <= surface_height + 3) {
                        chunk->voxels[voxels_x][voxels_y].materialType = DIRT;   // Topsoil
                        chunk->voxels[voxels_x][voxels_y].is_dense = true;
                    } else if (worldY < surface_height + 8) {
                        chunk->voxels[voxels_x][voxels_y].materialType = STONE;  // Upper stone
                        chunk->voxels[voxels_x][voxels_y].is_dense = true;
                    } 
                    else {
                        // Deep underground with ore veins
                        double ore_noise = perlin2d(worldX, worldY, 0.1, 2, game->seed);
                        chunk->voxels[voxels_x][voxels_y].materialType = (ore_noise > 0.85) ? COAL : 
                                  (ore_noise > 0.75) ? IRON : STONE;
                        chunk->voxels[voxels_x][voxels_y].is_dense = true;
                    }

                    double cave_noise = perlin2d(worldX, worldY, 0.05, 3, game->seed);
                    if( chunk->voxels[voxels_x][voxels_y].materialType != AIR && worldY > surface_height + 5){
                        if(cave_noise > 0.6 || perlin2d(worldX, worldY, 0.02, 3, game->seed) > 0.7){
                            chunk->voxels[voxels_x][voxels_y].materialType = AIR;
                            chunk->voxels[voxels_x][voxels_y].is_dense = false;
                        }
                    }

                    chunk->voxels[voxels_x][voxels_y].health = 100;
                    chunk->voxels[voxels_x][voxels_y].is_grounded =  (worldY > SCREEN_HEIGHT / 2);
                }
            }
        }
    }
}

void draw_world(Game* game) {
    World *world = game->world;
     int start_cx = 0;
    int end_cx = SCREEN_WIDTH / (CHUNK_SIZE * PIXELS_PER_VOXEL);
    int start_cy = 0;
    int end_cy = SCREEN_HEIGHT / (CHUNK_SIZE * PIXELS_PER_VOXEL);

    for (int cy = start_cy; cy <= end_cy && cy < SCREEN_HEIGHT_CHUNKS; cy++) {
        for (int cx = start_cx; cx <= end_cx && cx < SCREEN_WIDTH_CHUNKS; cx++) {
            Chunk *chunk = world->chunks[cy][cx];
            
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
                        .x = screenX + SCREEN_WIDTH_OFFSET,
                        .y = screenY + SCREEN_HEIGHT_OFFSET,
                        .w = PIXELS_PER_VOXEL,
                        .h = PIXELS_PER_VOXEL
                    };
                    
                    switch (voxel->materialType) {
                        case SAND:
                            SDL_SetRenderDrawColor(game->renderer, 194, 178, 128, 255);
                            break;
                        case GRASS:
                            SDL_SetRenderDrawColor(game->renderer, 71, 110, 21, 255);
                            break;
                        case DIRT:
                            SDL_SetRenderDrawColor(game->renderer, 101, 67, 33, 255);
                            break;
                        case STONE:
                            SDL_SetRenderDrawColor(game->renderer, 120, 120, 120, 255);
                            break;
                        case COAL:
                            SDL_SetRenderDrawColor(game->renderer, 51, 45, 45, 255);
                            break;
                        case IRON:
                            SDL_SetRenderDrawColor(game->renderer, 143, 134, 134, 255);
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
        for(int y = 0; y <SCREEN_HEIGHT_CHUNKS; y++){
            for(int x = 0; x <SCREEN_WIDTH_CHUNKS; x++){
                if(world->chunks[y][x]){
                    // for(int vy = 0; vy < CHUNK_SIZE; vy++){
                    //     for(int vx = 0; vx < CHUNK_SIZE; vx++){
                    //         free(world->chunks[x][y]->voxels[vx][vy].entity);
                    //     }  
                    // }
                    free(world->chunks[y][x]);
                }
            }
            free(world->chunks[y]);
        }
        free(world->chunks);
    } 
    free(world);
}
void calculate_screen_segemntation(){
    SDL_DisplayMode DM;
    SDL_GetCurrentDisplayMode(0, &DM);
    if (SDL_GetDesktopDisplayMode(0, &DM) != 0)
    {
        fprintf(stderr, "SDL_GetDesktopDisplayMode failed: %s\n",SDL_GetError());
        return;
    }
    // pixels size
    SCREEN_WIDTH = DM.w;
    SCREEN_HEIGHT = DM.h;
    // chunks size
    SCREEN_WIDTH_CHUNKS = (int)(SCREEN_WIDTH / CHUNK_SIZE); // count of chunks
    SCREEN_HEIGHT_CHUNKS = (int)(SCREEN_HEIGHT / CHUNK_SIZE);
    // voxels sizes
    SCREEN_WIDTH_VOXELS = SCREEN_WIDTH_CHUNKS * CHUNK_SIZE ;
    SCREEN_HEIGHT_VOXELS = SCREEN_HEIGHT_CHUNKS * CHUNK_SIZE;

    SCREEN_WIDTH_OFFSET = (SCREEN_WIDTH - SCREEN_WIDTH_CHUNKS  *CHUNK_SIZE) / 2; // left & right offset
    SCREEN_HEIGHT_OFFSET = (SCREEN_HEIGHT - SCREEN_HEIGHT_CHUNKS * CHUNK_SIZE) / 2; // top && down offset

    printf("pixels\tw: %d\th: %d\nchunks:\tw: %d\th: %d\nvoxels:\tw: %d\th: %d\noffset:\tw: %d\th: %d\n",SCREEN_WIDTH,SCREEN_HEIGHT,SCREEN_WIDTH_CHUNKS,SCREEN_HEIGHT_CHUNKS,SCREEN_WIDTH_VOXELS,SCREEN_HEIGHT_VOXELS,SCREEN_WIDTH_OFFSET,SCREEN_HEIGHT_OFFSET);
}