
#include <SDL2/SDL.h>
#include <stdio.h>

void CalculateFrameRate();

int main(int argc, char* argv[]) {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    // Create a window
    SDL_Window *window = SDL_CreateWindow(
        "SDL2 learning",             // Title
        0,  // X position
        0,  // Y position
        SDL_WINDOW_FULLSCREEN_DESKTOP,                     // Width
        SDL_WINDOW_FULLSCREEN_DESKTOP,                     // Height
        SDL_WINDOW_FULLSCREEN         // Flags
    );

    if (window == NULL) {
        printf("SDL_CreateWindow Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Create a renderer
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        printf("SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Main loop
    int running = 1;
    SDL_Event event;
    float speed = 100.0f;
    int width = 200;
    int height = 150;
    int win_width;
    int win_height;
    SDL_GetWindowSizeInPixels(window,&win_width,&win_height);
    SDL_Rect rect = {
        (win_width-width)/2,
        (win_height-height)/2,
         width, 
         height};

    Uint32 prev_time = SDL_GetTicks(); 
    // game loop     
    while (running) {
        CalculateFrameRate();

        // Handle events
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
        }

        Uint32 current_time = SDL_GetTicks();
        float delta_time = (current_time - prev_time) / 1000.0f;  // Convert to seconds
        prev_time = current_time;
        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        if(keys[SDL_SCANCODE_LEFT]) rect.x  -= speed * delta_time;
        if(keys[SDL_SCANCODE_RIGHT]) rect.x += speed * delta_time;
        if(keys[SDL_SCANCODE_UP]) rect.y    -= speed * delta_time;
        if(keys[SDL_SCANCODE_DOWN]) rect.y  += speed * delta_time;
        // Clear screen (black)
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // Draw a red rectangle
        
        SDL_SetRenderDrawColor(renderer, 255, 128, 128, 255);
        SDL_RenderFillRect(renderer, &rect);

        // Update screen
        SDL_RenderPresent(renderer);
    }

    // Cleanup
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
void CalculateFrameRate() {
    static Uint32 last_time = 0;
    static int frame_count = 0;
    static int fps = 0;
    
    Uint32 current_time = SDL_GetTicks();
    frame_count++;
    
    if (current_time - last_time > 1000) {  // Every second
        fps = frame_count;
        frame_count = 0;
        last_time = current_time;
        SDL_Log("FPS: %d", fps);
    }
}