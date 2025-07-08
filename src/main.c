#include <SDL2/SDL_render.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_timer.h>
#include <SDL2/SDL_video.h>
#include <SDL2/SDL_image.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <stdlib.h>
#include <wchar.h>

#ifdef VITA_BUILD
#include <psp2/kernel/processmgr.h>
#include <psp2/ctrl.h>
#endif

#include <stdio.h>
#include <stdbool.h>
#include <math.h>

#define WINDOW_TITLE "SDl2 game"
#define MAX_RECT_WIDTH 300
#define MIN_RECT_WIDTH 30
#define MAX_RECT_HEIGHT 200
#define MIN_RECT_HEIGHT 20
#define IMAGE_FLAGS IMG_INIT_PNG

struct Game {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *background;
};

bool sdl_initialize(struct Game *game);
bool load_media(struct Game *game);
void sdl_cleanup(struct Game *game, int exit_status);

int main(int argc, char* argv[]) {
    struct Game game = {
        .window = NULL,
        .renderer = NULL,
        .background = NULL,
    };

    if(sdl_initialize(&game)){
        sdl_cleanup(&game,EXIT_FAILURE);
    }
    if(load_media(&game)){
        sdl_cleanup(&game,EXIT_FAILURE);
    }

#ifdef VITA_BUILD
	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
#endif

    const float speed = 100.0f; // px per sec
    int win_width, win_height;
    float rotating_angle = 0.0f;


    SDL_GetWindowSizeInPixels(game.window, &win_width, &win_height);
    
    // Use floating-point positions
    float rect_x = (win_width - MAX_RECT_WIDTH) / 2.0f;
    float rect_y = (win_height - MAX_RECT_HEIGHT) / 2.0f;
    float rect_w = MAX_RECT_WIDTH; 
    float rect_h = MAX_RECT_HEIGHT;
    
    // Create a texture for rotation (ONCE at startup)
    SDL_Texture* rect_texture = SDL_CreateTexture(game.renderer, 
            SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, MAX_RECT_WIDTH, MAX_RECT_HEIGHT);
    if (!rect_texture) {
        printf("Texture creation failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(game.renderer);
        SDL_DestroyWindow(game.window);
        SDL_Quit();
        return 1;
    }
    
    // Set up texture (do this once)
    SDL_SetTextureBlendMode(rect_texture, SDL_BLENDMODE_BLEND);
    SDL_SetRenderTarget(game.renderer, rect_texture);
    SDL_SetRenderDrawColor(game.renderer, 255, 128, 128, 255);
    SDL_RenderClear(game.renderer);
    SDL_SetRenderDrawColor(game.renderer, 0, 0, 0, 255);
    SDL_Rect border = {0, 0, MAX_RECT_WIDTH, MAX_RECT_HEIGHT};
    SDL_RenderDrawRect(game.renderer, &border);
    SDL_SetRenderTarget(game.renderer, NULL);

    Uint32 prev_time = SDL_GetTicks(); 
#ifdef VITA_BUILD
	SceCtrlData ctrl;
#endif




    SDL_Event event;
    uint8_t change_color_speed = rand()%40+10;
    while (true) {

#ifdef VITA_BUILD
        sceCtrlPeekBufferPositive(0, &ctrl, 1);
#endif  
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                sdl_cleanup(&game, EXIT_SUCCESS);
            }
            if (event.type == SDL_KEYDOWN){
                if(event.key.keysym.sym == SDLK_ESCAPE) {
                    sdl_cleanup(&game, EXIT_SUCCESS);
                }
            }
        }
         
        SDL_Delay(16);
        SDL_RenderClear(game.renderer);
        SDL_SetRenderTarget(game.renderer, rect_texture);
        SDL_SetRenderDrawColor(game.renderer, round(sin((rect_x+rect_y)/change_color_speed)*255), round(sin(rect_x/change_color_speed)*255), round(sin(rect_y/change_color_speed)*255), 255);
        //SDL_RenderClear(game.renderer);
        SDL_RenderClear(game.renderer);
        SDL_SetRenderDrawColor(game.renderer, 0, 0, 0, 255);
        SDL_RenderDrawRect(game.renderer, &border);
        SDL_SetRenderTarget(game.renderer, NULL);
        SDL_RenderCopy(game.renderer, game.background,NULL,NULL);

        Uint32 current_time = SDL_GetTicks();
        float delta_time = (current_time - prev_time) / 1000.0f;
        prev_time = current_time;
        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        
        // Movement with floating-point positions
        if(keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A] 
#ifdef VITA_BUILD
            || ctrl.lx < 0x20
#endif
        ) rect_x -= speed * delta_time;
        if(keys[SDL_SCANCODE_RIGHT]|| keys[SDL_SCANCODE_D] 
#ifdef VITA_BUILD
            || ctrl.lx > 0xDF
#endif
        ) rect_x += speed * delta_time;
        if(keys[SDL_SCANCODE_UP]   || keys[SDL_SCANCODE_W] 
#ifdef VITA_BUILD
            || ctrl.ly < 0x20
#endif
        ) rect_y -= speed * delta_time;
        if(keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S] 
#ifdef VITA_BUILD
            || ctrl.ly > 0xDF
#endif
        ) rect_y += speed * delta_time;
        
        // Scaling with center preservation
        if(keys[SDL_SCANCODE_R] 
#ifdef VITA_BUILD
            || (ctrl.buttons == SCE_CTRL_TRIANGLE && ctrl.buttons != SCE_CTRL_CROSS)
#endif
        )  {
            float old_w = rect_w;
            float old_h = rect_h;
            
            rect_w += speed * 1.5f * delta_time;
            rect_h += speed * delta_time;
            
            if (rect_w > MAX_RECT_WIDTH) rect_w = MAX_RECT_WIDTH;
            if (rect_h > MAX_RECT_HEIGHT) rect_h = MAX_RECT_HEIGHT;
            
            // Adjust position to maintain center
            rect_x -= (rect_w - old_w) / 2;
            rect_y -= (rect_h - old_h) / 2;
        }
        
        if(keys[SDL_SCANCODE_F]
#ifdef VITA_BUILD
            || (ctrl.buttons != SCE_CTRL_TRIANGLE && ctrl.buttons == SCE_CTRL_CROSS)
#endif
        )  {
            float old_w = rect_w;
            float old_h = rect_h;
            
            rect_w -= speed * 1.5f * delta_time;
            rect_h -= speed * delta_time;
            
            if (rect_w < MIN_RECT_WIDTH) rect_w = MIN_RECT_WIDTH;
            if (rect_h < MIN_RECT_HEIGHT) rect_h = MIN_RECT_HEIGHT;
            
            // Adjust position to maintain center
            rect_x += (old_w - rect_w) / 2;
            rect_y += (old_h - rect_h) / 2;
        }

        // Rotation
        if(keys[SDL_SCANCODE_Q]             
#ifdef VITA_BUILD
            || (ctrl.buttons == SCE_CTRL_LTRIGGER && ctrl.buttons != SCE_CTRL_RTRIGGER)
#endif
        ) rotating_angle -= speed * delta_time;
        if(keys[SDL_SCANCODE_E] 
#ifdef VITA_BUILD
            || (ctrl.buttons != SCE_CTRL_LTRIGGER && ctrl.buttons == SCE_CTRL_RTRIGGER)
#endif
        ) rotating_angle += speed * delta_time;

        // Clear screen
        SDL_SetRenderDrawColor(game.renderer, 0, 0, 0, 255);

        // Create destination rectangle
        SDL_Rect dest_rect = {
            (int)rect_x,
            (int)rect_y,
            (int)rect_w,
            (int)rect_h
        };
        
        // Rotation center (center of rectangle)
        SDL_Point center = {(int)rect_w/2, (int)rect_h/2};
        
        // Draw rotated rectangle
        SDL_RenderCopyEx(game.renderer, rect_texture, NULL, &dest_rect, 
                         rotating_angle, &center, SDL_FLIP_NONE);

        SDL_RenderPresent(game.renderer);
    }

#ifdef VITA_BUILD
    sceKernelExitProcess(0);
#else
    // Cleanup
    sdl_cleanup(&game,EXIT_SUCCESS);
#endif
}

void sdl_cleanup(struct Game *game, int exit_status){
    SDL_DestroyTexture(game->background);
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    IMG_Quit();
    SDL_Quit();
    exit(exit_status);
}

// returns true if errors
bool sdl_initialize(struct Game *game){
    if(SDL_Init(SDL_INIT_EVERYTHING)){
        fprintf(stderr, "Error initialize SDL: %s\n",SDL_GetError());
        return true;
    }

    int img_init = IMG_Init(IMAGE_FLAGS);
    if((img_init & IMAGE_FLAGS) != IMAGE_FLAGS){
        fprintf(stderr, "Error initializing sdl image: %s\n",SDL_GetError());
        return true;
    }

    game->window = SDL_CreateWindow(
        WINDOW_TITLE,
        0, 
        0, 
        SDL_WINDOW_FULLSCREEN_DESKTOP, 
        SDL_WINDOW_FULLSCREEN_DESKTOP, 
        SDL_WINDOW_FULLSCREEN
    );
    if(!game->window){
        fprintf(stderr, "Error creating window: %s\n",SDL_GetError());
        return true;
    }
    
    game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!game->renderer) {
        fprintf(stderr, "Error creating renderer: %s\n",SDL_GetError());
        return true;
    }

    srand((unsigned int)time(NULL));

    return false;
}

bool load_media(struct Game *game){
    game->background = IMG_LoadTexture(game->renderer, "../../sce_sys/pic0.png");
    if(!game->background){
        fprintf(stderr, "Error loading texture: %s\n",SDL_GetError());
        return true;
    }
    return false;
}