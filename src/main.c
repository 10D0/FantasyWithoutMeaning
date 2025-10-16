#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <SDL2/SDL_mutex.h>
#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_scancode.h>
#include <SDL2/SDL_thread.h>
#include <SDL2/SDL_video.h>
#include <SDL2/SDL_mutex.h>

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
void game_init(World *world);
bool is_position_clear(World *world, uint32_t x_vox, uint32_t y_vox, uint32_t w_px, uint32_t h_px);
void sdl_cleanup(Game* game, uint32_t exit_status);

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

    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    if(sdl_initialize(game)){
        sdl_cleanup(game,EXIT_FAILURE);
    }
    calculate_screen_segemntation();
    show_loading_screen(game->renderer, 0.0f);

    generate_world(game);
    game_init(game->world);

    // Final loading screen update
    show_loading_screen(game->renderer, 1.0f);
    SDL_Delay(500);

    Uint32 prev_time = SDL_GetTicks(); 
    bool running = true;
#ifdef VITA_BUILD
	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
	SceCtrlData ctrl;
    sceCtrlPeekBufferPositive(0, &ctrl, 1);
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
        HealthSystem(ecsWorld);
        SDL_RenderClear(game->renderer);

        draw_world(game);
        RenderSystem(ecsWorld,game->renderer);

        SDL_RenderPresent(game->renderer);
        //SDL_Delay(16); // ~60 FPS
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
    for(uint32_t cy = 0; cy < SCREEN_HEIGHT_CHUNKS; cy++) {
        for(uint32_t cx = 0; cx < SCREEN_WIDTH_CHUNKS; cx++) {
            Chunk *chunk = world->chunks[cy][cx];
            for(uint32_t vy = 0; vy < CHUNK_SIZE; vy++) {
                for(uint32_t vx = 0; vx < CHUNK_SIZE; vx++) {
                    Voxel* voxel = &chunk->voxels[vx][vy];
                    if (voxel->materialType == AIR) continue;

                    uint32_t worldX = cx * CHUNK_SIZE + vx;
                    uint32_t worldY = cy * CHUNK_SIZE + vy;
                    uint32_t screenX = worldX * PIXELS_PER_VOXEL;
                    uint32_t screenY = worldY * PIXELS_PER_VOXEL;

                    SDL_Rect rect = {screenX, screenY, PIXELS_PER_VOXEL, PIXELS_PER_VOXEL};

                    SDL_RenderFillRect(game->renderer, &rect);
                }
            }
        }
    }
    SDL_SetRenderTarget(game->renderer, NULL);
    game->worldTextureDirty = false;
}

void game_init(World *world) {
    printf("%s", "Initializing ECS...\n");
    ECS_init(ecsWorld, 256);
    EntityId player = ECS_CreateEntity(ecsWorld);

    int w = 2 * PIXELS_PER_VOXEL;
    int h = 4 * PIXELS_PER_VOXEL;
    
    bool found = false;
    int startX = 0;
    int startY = 0;
    
    for (int y = 5; y < 20 && !found; y++) {
        int pixelY = y * PIXELS_PER_VOXEL;
        int centerX = (SCREEN_WIDTH_VOXELS / 2) * PIXELS_PER_VOXEL;
        
        if (is_position_clear(world, centerX/PIXELS_PER_VOXEL, y, w, h)) {
            startX = centerX;
            startY = pixelY;
            found = true;
            printf("Found spawn position at top center: %d, %d\n", startX, startY);
            break;
        }
    }
    
    if (!found) {
        printf("Top center search failed, trying systematic search...\n");
        for (int y = 0; y < SCREEN_HEIGHT_VOXELS && !found; y++) {
            for (int x = SCREEN_WIDTH_VOXELS / 2; x >= 0 && !found; x--) {
                // Try left side from center
                if (is_position_clear(world, x, y, w, h)) {
                    startX = x * PIXELS_PER_VOXEL;
                    startY = y * PIXELS_PER_VOXEL;
                    found = true;
                    printf("Found spawn position at: %d, %d (voxels: %d, %d)\n", 
                           startX, startY, x, y);
                    break;
                }
                // Try right side from center
                int rightX = SCREEN_WIDTH_VOXELS - 1 - x;
                if (is_position_clear(world, rightX, y, w, h)) {
                    startX = rightX * PIXELS_PER_VOXEL;
                    startY = y * PIXELS_PER_VOXEL;
                    found = true;
                    printf("Found spawn position at: %d, %d (voxels: %d, %d)\n", 
                           startX, startY, rightX, y);
                    break;
                }
            }
        }
    }
    
    if (!found) {
        printf("No clear position found, using forced position\n");
        // Clear a 3x6 area at a safe location
        int forceX = SCREEN_WIDTH_VOXELS / 2;
        int forceY = 10;
        
        // Clear area around spawn point
        for (int dy = -2; dy <= 3; dy++) {
            for (int dx = -1; dx <= 2; dx++) {
                int clearX = forceX + dx;
                int clearY = forceY + dy;
                if (clearX >= 0 && clearX < SCREEN_WIDTH_VOXELS && 
                    clearY >= 0 && clearY < SCREEN_HEIGHT_VOXELS) {
                    int chunkX = clearX / CHUNK_SIZE;
                    int chunkY = clearY / CHUNK_SIZE;
                    int localX = clearX % CHUNK_SIZE;
                    int localY = clearY % CHUNK_SIZE;
                    
                    world->chunks[chunkY][chunkX]->voxels[localX][localY].materialType = AIR;
                    world->chunks[chunkY][chunkX]->voxels[localX][localY].is_dense = false;
                }
            }
        }
        
        startX = forceX * PIXELS_PER_VOXEL;
        startY = forceY * PIXELS_PER_VOXEL;
        found = true;
        printf("Using forced spawn position: %d, %d\n", startX, startY);
    }

    if (!found) {
        startX = (SCREEN_WIDTH_VOXELS / 2) * PIXELS_PER_VOXEL;
        startY = 5 * PIXELS_PER_VOXEL;
        printf("Using fallback spawn position: %d, %d\n", startX, startY);
    }

    // Add components to player entity
    ECS_AddComponent(ecsWorld, player, &(Position){.x = startX, .y = startY}, COMP_POSITION);
    ECS_AddComponent(ecsWorld, player, &(Velocity){.speed = PIXELS_PER_VOXEL * 2}, COMP_VELOCITY);
    ECS_AddComponent(ecsWorld, player, 
        &(Renderable){.w = w, .h = h, .color = {255, 0, 0, 255}},  // Red color for visibility
        COMP_RENDERABLE);
    ECS_AddComponent(ecsWorld, player, 
        &(Collider){.w = w, .h = h}, 
        COMP_COLLIDER);
    ECS_AddComponent(ecsWorld, player, &(PlayerTag){.value = true}, COMP_PLAYERTAG);
    ECS_AddComponent(ecsWorld, player, 
        &(Jump){
            .currentJumps = 0,
            .jumpCount = 2,
            .jumpForce = GRAVITY*1.5,
            .isAbleToJump = true
        },
        COMP_JUMP);
    ECS_AddComponent(ecsWorld, player, 
        &(Health){.health = 100, .max_health = 100}, 
        COMP_HEALTH);
    
    printf("Player created at %d, %d (success: %s)\n", startX, startY, found ? "true" : "false");
}

bool is_position_clear(World *world, uint32_t x_vox, uint32_t y_vox, uint32_t w_px, uint32_t h_px) {
    int w_vox = (w_px + PIXELS_PER_VOXEL - 1) / PIXELS_PER_VOXEL;
    int h_vox = (h_px + PIXELS_PER_VOXEL - 1) / PIXELS_PER_VOXEL;
    
    for (int dy = 0; dy < h_vox; dy++) {
        for (int dx = 0; dx < w_vox; dx++) {
            int checkX = x_vox + dx;
            int checkY = y_vox + dy;
            
            if (checkX < 0 || checkX >= SCREEN_WIDTH_VOXELS || 
                checkY < 0 || checkY >= SCREEN_HEIGHT_VOXELS) {
                return false;
            }
            
            int chunkX = checkX / CHUNK_SIZE;
            int chunkY = checkY / CHUNK_SIZE;
            int localX = checkX % CHUNK_SIZE;
            int localY = checkY % CHUNK_SIZE;
            
            if (world->chunks[chunkY][chunkX]->voxels[localX][localY].is_dense) {
                return false;
            }
        }
    }
    
    return true;
}

void sdl_cleanup(Game *game, uint32_t exit_status){
    printf("%s","Cleaning memory...\n");
    free_world(game->world);
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_DestroyTexture(game->worldTexture);
    SDL_Quit();
    printf("Cleaned\n");
    exit(exit_status);
}

int GenerateWorldsChunks(void* data){
    ThreadData* thread_data = (ThreadData*)data;
    for(uint32_t chunks_y = thread_data->yStart;chunks_y<thread_data->yEnd;chunks_y++){
        for(uint32_t chunks_x = thread_data->xStart;chunks_x<thread_data->xEnd;chunks_x++){
            thread_data->world->chunks[chunks_y][chunks_x] = malloc(sizeof(Chunk));
            Chunk *chunk = thread_data->world->chunks[chunks_y][chunks_x];
            for(uint32_t voxels_y = 0; voxels_y < CHUNK_SIZE; voxels_y++){
                for(uint32_t voxels_x = 0; voxels_x < CHUNK_SIZE; voxels_x++){
                    uint32_t worldY = chunks_y * CHUNK_SIZE + voxels_y;
                    uint32_t worldX = chunks_x * CHUNK_SIZE + voxels_x;
                    
                    double height_noise = perlin2d(worldX, 0, 0.01, 4, game->seed);
                    double detail_noise = perlin2d(worldX, worldY, 0.1, 3, game->seed);
                    uint32_t surface_height = BASE_HEIGHT + 
                        (uint32_t)(TERRAIN_RANGE * height_noise) +
                        (uint32_t)(DETAIL_RANGE * (detail_noise - 0.5));
                        
                        double noise_val = (perlin2d(
                        worldX,
                        worldY,
                        0.08,
                        2,
                        game->seed
                    )+perlin2d(
                        worldX,
                        worldY,
                        0.04,
                        2,
                        game->seed
                    )+perlin2d(
                        worldX,
                        worldY,
                        0.08,
                        2,
                        game->seed
                    ))/3;

                    uint32_t blend = 0;
                    const uint32_t sky_level = blend + SCREEN_HEIGHT_VOXELS / 3;
                    const uint32_t surface_level = blend + SCREEN_HEIGHT_VOXELS / 2;
                    const uint32_t underground_level = blend + SCREEN_HEIGHT_VOXELS / 1.5;
                    
                    if(worldY < sky_level) {
                        chunk->voxels[voxels_x][voxels_y].materialType = AIR; 
                        chunk->voxels[voxels_x][voxels_y].is_dense = false;
                    }
                    
                    if (worldY < surface_height) {
                        chunk->voxels[voxels_x][voxels_y].materialType = AIR;
                        chunk->voxels[voxels_x][voxels_y].is_dense = false;
                    } else if (worldY == surface_height) {
                        chunk->voxels[voxels_x][voxels_y].materialType = GRASS;
                        chunk->voxels[voxels_x][voxels_y].is_dense = true;
                    } else if (worldY <= surface_height + 3) {
                        chunk->voxels[voxels_x][voxels_y].materialType = DIRT;
                        chunk->voxels[voxels_x][voxels_y].is_dense = true;
                    } else if (worldY < surface_height + 8) {
                        chunk->voxels[voxels_x][voxels_y].materialType = STONE;
                        chunk->voxels[voxels_x][voxels_y].is_dense = true;
                    } 
                    else {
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
            SDL_LockMutex(thread_data->task_mutex);
            //printf("chunk #%d-%d\n", chunks_y, chunks_x);
            thread_data->loading->chunksLoaded++;
            float progress = (float)thread_data->loading->chunksLoaded / thread_data->loading->maxChunks;
            show_loading_screen(game->renderer, progress);
            SDL_UnlockMutex(thread_data->task_mutex);
        }
    }
    return 0;
}

void GenerateWorldsChunksPool(uint16_t numThreads, World *world, WorldLoading *loading){
    SDL_mutex *mutex = SDL_CreateMutex();
    SDL_Thread **threads = malloc(sizeof(SDL_Thread*) * numThreads);
    ThreadData *threads_data = malloc(sizeof(ThreadData) * numThreads);

    uint32_t rowsPerThread = SCREEN_HEIGHT_CHUNKS / numThreads;
    uint32_t remainder = SCREEN_HEIGHT_CHUNKS % numThreads;
    uint32_t yStart = 0;

    uint32_t dx = SCREEN_WIDTH_CHUNKS / numThreads;
    uint32_t dy = SCREEN_HEIGHT_CHUNKS / numThreads;
    for(uint32_t i = 0; i < numThreads; i++){
        uint32_t yEnd = yStart + rowsPerThread;
        if (i < remainder) {
            yEnd++;
        }
        threads_data[i] = (ThreadData) {
            .thread_id = i,
            .task_mutex = mutex,
            .xStart = 0,
            .xEnd = SCREEN_WIDTH_CHUNKS,
            .yStart = yStart,
            .yEnd = yEnd,
            .world = world,
            .loading = loading
        };
        threads[i] = SDL_CreateThread(GenerateWorldsChunks, "ChunkGenThread", (void*)&threads_data[i]);
        yStart = yEnd;
    }

    // wait until map generated 
     for (int i = 0; i < numThreads; i++) {
        SDL_WaitThread(threads[i], NULL);
    }

    free(threads);
    free(threads_data);
    SDL_DestroyMutex(mutex);
}

void generate_world(Game *game){
    printf("%s","Generating world...\n");
    // allocate memory
    game->world = malloc(sizeof(World));
    game->world->chunks = malloc(sizeof(Chunk**) * SCREEN_HEIGHT_CHUNKS);
    // pregenerate y chunks
    for(int chunks_y = 0; chunks_y < SCREEN_HEIGHT_CHUNKS; chunks_y++){
        game->world->chunks[chunks_y] = malloc(sizeof(Chunk*) * SCREEN_WIDTH_CHUNKS);
    }
    WorldLoading worldLoading ={
        .chunksLoaded = 0,
        .maxChunks = SCREEN_HEIGHT_CHUNKS*SCREEN_WIDTH_CHUNKS
    };
    
    uint16_t threads = SDL_GetCPUCount();
    GenerateWorldsChunksPool(threads,game->world,&worldLoading);
}

void draw_world(Game* game) {
    World *world = game->world;
    int32_t start_cx = 0;
    int32_t end_cx = SCREEN_WIDTH / (CHUNK_SIZE * PIXELS_PER_VOXEL);
    int32_t start_cy = 0;
    int32_t end_cy = SCREEN_HEIGHT / (CHUNK_SIZE * PIXELS_PER_VOXEL);

    for (int32_t cy = start_cy; cy <= end_cy && cy < SCREEN_HEIGHT_CHUNKS; cy++) {
        for (int32_t cx = start_cx; cx <= end_cx && cx < SCREEN_WIDTH_CHUNKS; cx++) {
            Chunk *chunk = world->chunks[cy][cx];
            
            for(int32_t vy = 0; vy < CHUNK_SIZE; vy++) {
                for(int32_t vx = 0; vx < CHUNK_SIZE; vx++) {
                    Voxel* voxel = &chunk->voxels[vx][vy];
                    if (voxel->materialType == AIR) continue;

                    int32_t worldX = cx * CHUNK_SIZE + vx;
                    int32_t worldY = cy * CHUNK_SIZE + vy;
                    
                    int32_t screenX = worldX * PIXELS_PER_VOXEL;
                    int32_t screenY = worldY * PIXELS_PER_VOXEL;
                    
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
        for(int32_t y = 0; y <SCREEN_HEIGHT_CHUNKS; y++){
            for(int32_t x = 0; x <SCREEN_WIDTH_CHUNKS; x++){
                if(world->chunks[y][x]){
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
#ifdef VITA_BUILD
    // Vita specific screen dimensions
    SCREEN_WIDTH = 960;
    SCREEN_HEIGHT = 544;    
#else
    // Existing desktop screen detection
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
#endif
    
    // chunks size
    SCREEN_WIDTH_CHUNKS = (int32_t)(SCREEN_WIDTH / (CHUNK_SIZE * PIXELS_PER_VOXEL));
    SCREEN_HEIGHT_CHUNKS = (int32_t)(SCREEN_HEIGHT / (CHUNK_SIZE * PIXELS_PER_VOXEL));
    // voxels sizes
    SCREEN_WIDTH_VOXELS = SCREEN_WIDTH_CHUNKS * CHUNK_SIZE;
    SCREEN_HEIGHT_VOXELS = SCREEN_HEIGHT_CHUNKS * CHUNK_SIZE;
    // boards offsets (waste of unused space)
    SCREEN_WIDTH_OFFSET = (SCREEN_WIDTH - SCREEN_WIDTH_VOXELS * PIXELS_PER_VOXEL) / 2;
    SCREEN_HEIGHT_OFFSET = (SCREEN_HEIGHT - SCREEN_HEIGHT_VOXELS * PIXELS_PER_VOXEL) / 2;

    printf("pixels\tw: %d\th: %d\nchunks:\tw: %d\th: %d\nvoxels:\tw: %d\th: %d\noffset:\tw: %d\th: %d\n",SCREEN_WIDTH,SCREEN_HEIGHT,SCREEN_WIDTH_CHUNKS,SCREEN_HEIGHT_CHUNKS,SCREEN_WIDTH_VOXELS,SCREEN_HEIGHT_VOXELS,SCREEN_WIDTH_OFFSET,SCREEN_HEIGHT_OFFSET);
}