#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_scancode.h>
#include <SDL2/SDL_video.h>
#include <stdbool.h>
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


int main(int argc, char **argv)
{
    game = malloc(sizeof(Game));
    ecsWorld = malloc(sizeof(ECSWorld));
    game->window = NULL;
    game->renderer = NULL;
    game->world = NULL;
    game->seed = 0;
    //game->input.space_was_pressed = game->input.space_pressed;
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    //game->input.space_pressed = keys[SDL_SCANCODE_SPACE];


    if(sdl_initialize(game)){
        sdl_cleanup(game,EXIT_FAILURE);
    }

    game_init();
    generate_world(game);

#ifdef VITA_BUILD
	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    #endif
    Uint32 prev_time = SDL_GetTicks(); 
    bool running = true;
#ifdef VITA_BUILD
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
        InputSystem(ecsWorld, delta_time, &input);
        PhysicSystem(ecsWorld, delta_time, game->world);
        HealthSystem(ecsWorld);
        SDL_RenderClear(game->renderer);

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
void game_init() {
    printf("%s","init ecs logic...\n");
    ECS_init(ecsWorld,256);
    EntityId player = ECS_CreateEntity(ecsWorld);
    ECS_AddComponent(ecsWorld, player, &(Position){.x=SCREEN_WIDTH/2, .y=16},COMP_POSITION);
    ECS_AddComponent(ecsWorld, player, &(Velocity){.speed=4},COMP_VELOCITY);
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
            .jumpCount = 3,
            .jumpForce = 300,
            .isAbleToJump = true
        },
        COMP_JUMP);
}
void sdl_cleanup(Game *game, int exit_status){
    printf("%s","Cleaning memory...\n");
    free_world(game->world);
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
    exit(exit_status);
}

void generate_world(Game *game){
    printf("%s","Generating world...\n");
    // allocate 
    game->world = malloc(sizeof(World));

    int totalChanks = WORLD_CHUNKS_X * WORLD_CHUNKS_Y;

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
                    //if(material_noise <1 ) material_noise = 1;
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
                    //chunk->voxels[voxels_x][voxels_y].entity = malloc (sizeof(Entity));
                    chunk->voxels[voxels_x][voxels_y].health = 100;
                    chunk->voxels[voxels_x][voxels_y].is_grounded =  (worldY >SCREEN_HEIGHT/2);
                    

                    // if(worldY < sky_level && chunk->voxels[voxels_x][voxels_y].materialType != AIR) {
                    //     SDL_SetRenderDrawColor(game->renderer, 255, 0, 0, 255);  // Red for sky blocks
                    // }
                }
            }
        }
    }
}

void draw_world(Game* game) {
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
        for(int y = 0; y <WORLD_CHUNKS_Y; y++){
            for(int x = 0; x <WORLD_CHUNKS_X; x++){
                if(world->chunks[x][y]){
                    // for(int vy = 0; vy < CHUNK_SIZE; vy++){
                    //     for(int vx = 0; vx < CHUNK_SIZE; vx++){
                    //         free(world->chunks[x][y]->voxels[vx][vy].entity);
                    //     }  
                    // }
                    free(world->chunks[x][y]);
                }
            }
        }
        free(world);
    }
}