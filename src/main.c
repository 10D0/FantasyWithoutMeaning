#include <psp2/kernel/processmgr.h>

#include <SDL2/SDL.h>
#include <stdio.h>
#include <math.h>
#include <psp2/ctrl.h>


int main(int argc, char* argv[]) {
    //psvDebugScreenInit();
    /* to enable analog sampling */
	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
	//SceTouchData touch[SCE_TOUCH_PORT_MAX_NUM];
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    // Create a window
    SDL_Window *window = SDL_CreateWindow(
        "SDL2 learning",             // Title
        0,                           // X position
        0,                           // Y position
        SDL_WINDOW_FULLSCREEN_DESKTOP, // Width
        SDL_WINDOW_FULLSCREEN_DESKTOP, // Height
        SDL_WINDOW_FULLSCREEN        // Flags
    );

    if (window == NULL) {
        printf("SDL_CreateWindow Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Create a renderer
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (renderer == NULL) {
        printf("SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Main loop variables
    int running = 1;
    SDL_Event event;
    const float speed = 100.0f; // px per sec
    
    int win_width, win_height;
    float rotating_angle = 0.0f;
    const int max_width = 300;
    const int min_width = 30;
    const int max_height = 200;
    const int min_height = 20;

    SDL_GetWindowSizeInPixels(window, &win_width, &win_height);
    
    // Use floating-point positions
    float rect_x = (win_width - max_width) / 2.0f;
    float rect_y = (win_height - max_height) / 2.0f;
    float rect_w = max_width; 
    float rect_h = max_height;
    
    // Create a texture for rotation (ONCE at startup)
    SDL_Texture* rect_texture = SDL_CreateTexture(renderer, 
            SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, max_width, max_height);
    if (!rect_texture) {
        printf("Texture creation failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    
    // Set up texture (do this once)
    SDL_SetTextureBlendMode(rect_texture, SDL_BLENDMODE_BLEND);
    SDL_SetRenderTarget(renderer, rect_texture);
    SDL_SetRenderDrawColor(renderer, 255, 128, 128, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_Rect border = {0, 0, max_width, max_height};
    SDL_RenderDrawRect(renderer, &border);
    SDL_SetRenderTarget(renderer, NULL);

    Uint32 prev_time = SDL_GetTicks(); 
    
	SceCtrlData ctrl;
    // Game loop     
    while (running) {
        sceCtrlPeekBufferPositive(0, &ctrl, 1);
        //CalculateFrameRate();
        
        // Handle events
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = 0;
            }
        }

        Uint32 current_time = SDL_GetTicks();
        float delta_time = (current_time - prev_time) / 1000.0f;
        prev_time = current_time;
        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        
        // Movement with floating-point positions
        if(keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A] || ctrl.lx < 0x20)  rect_x -= speed * delta_time;
        if(keys[SDL_SCANCODE_RIGHT]|| keys[SDL_SCANCODE_D] || ctrl.lx > 0xDF) rect_x += speed * delta_time;
        if(keys[SDL_SCANCODE_UP]   || keys[SDL_SCANCODE_W] || ctrl.ly < 0x20) rect_y -= speed * delta_time;
        if(keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S] || ctrl.ly > 0xDF) rect_y += speed * delta_time;
        
        // Scaling with center preservation
        if(keys[SDL_SCANCODE_R] || (ctrl.buttons == SCE_CTRL_TRIANGLE && ctrl.buttons != SCE_CTRL_CROSS))  {
            float old_w = rect_w;
            float old_h = rect_h;
            
            rect_w += speed * 1.5f * delta_time;
            rect_h += speed * delta_time;
            
            if (rect_w > max_width) rect_w = max_width;
            if (rect_h > max_height) rect_h = max_height;
            
            // Adjust position to maintain center
            rect_x -= (rect_w - old_w) / 2;
            rect_y -= (rect_h - old_h) / 2;
        }
        
        if(keys[SDL_SCANCODE_F]|| (ctrl.buttons != SCE_CTRL_TRIANGLE && ctrl.buttons == SCE_CTRL_CROSS))  {
            float old_w = rect_w;
            float old_h = rect_h;
            
            rect_w -= speed * 1.5f * delta_time;
            rect_h -= speed * delta_time;
            
            if (rect_w < min_width) rect_w = min_width;
            if (rect_h < min_height) rect_h = min_height;
            
            // Adjust position to maintain center
            rect_x += (old_w - rect_w) / 2;
            rect_y += (old_h - rect_h) / 2;
        }

        // Rotation
        if(keys[SDL_SCANCODE_Q] || (ctrl.buttons == SCE_CTRL_LTRIGGER && ctrl.buttons != SCE_CTRL_RTRIGGER)) rotating_angle -= speed * delta_time;
        if(keys[SDL_SCANCODE_E] || (ctrl.buttons != SCE_CTRL_LTRIGGER && ctrl.buttons == SCE_CTRL_RTRIGGER)) rotating_angle += speed * delta_time;

        // Clear screen
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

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
        SDL_RenderCopyEx(renderer, rect_texture, NULL, &dest_rect, 
                         rotating_angle, &center, SDL_FLIP_NONE);

        // Update screen
        SDL_RenderPresent(renderer);
    }

    // Cleanup
    SDL_DestroyTexture(rect_texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}