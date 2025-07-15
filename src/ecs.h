#ifndef ECS_H
#define ECS_H

#include <iso646.h>
#include <stdbool.h>
#include <SDL2/SDL_pixels.h>

typedef unsigned int EntityId;
#define INVALID_ENTITY ((EntityId)-1)

typedef struct {
    int x, y;
} Position;

typedef struct{
    float dx, dy;
    float speed;
} Velocity;

typedef struct{
    uint8_t health, max_health;
} Health;

typedef struct{
    bool isAbleToJump;
    int jumpCount;
    int currentJumps;
    float jumpForce;
} Jump;

typedef struct{
    int w, h;
    SDL_Color color;
} Renderable;   

typedef struct{
    int w,h;
} Collider;

typedef struct{
    bool value;
} PlayerTag;


typedef struct{
    EntityId *entities;

    Position *position;
    Velocity *velocity;
    Health *health;
    Renderable *renderable;
    Collider *collider;
    PlayerTag *playerTag;
    Jump *jump;

    unsigned int *componentMasks; 
    unsigned int count;
    unsigned int capacity;
} ECSWorld;


typedef enum {
    COMP_POSITION = 0,
    COMP_VELOCITY,
    COMP_HEALTH,
    COMP_RENDERABLE,
    COMP_COLLIDER,
    COMP_PLAYERTAG,
    COMP_JUMP,
    COMPONENT_TYPE_COUNT
} COMPONENT_TYPE;

void ECS_init(ECSWorld* ecsWorld, unsigned int capacity);
EntityId ECS_CreateEntity(ECSWorld *ecsWorld);
void ECS_AddComponent(ECSWorld *ecsWorld, EntityId e, void* component, COMPONENT_TYPE type);
void ECS_RemoveEntity(ECSWorld *ecsWorld, EntityId e);

#endif //ECS_H