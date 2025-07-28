
#include "ecs.h"

#include <stdlib.h>

void ECS_init(ECSWorld* ecsWorld, unsigned int capacity){
    ecsWorld->capacity = capacity;
    ecsWorld->count = 0;
    
    ecsWorld->entities = malloc(capacity * sizeof(EntityId));
    ecsWorld->collider = malloc(capacity * sizeof(Collider));
    ecsWorld->componentMasks = malloc(capacity * sizeof(unsigned int));
    ecsWorld->health = malloc(capacity * sizeof(Health));
    ecsWorld->playerTag = malloc(capacity * sizeof(PlayerTag));
    ecsWorld->position = malloc(capacity * sizeof(Position));
    ecsWorld->velocity = malloc(capacity * sizeof(Velocity));
    ecsWorld->renderable = malloc(capacity * sizeof(Renderable));
    ecsWorld->jump = malloc(capacity*sizeof(Jump));
}
EntityId ECS_CreateEntity(ECSWorld *ecsWorld){
    if(ecsWorld->count >=ecsWorld->capacity){
        return INVALID_ENTITY;
    }
    EntityId newId = ecsWorld->count++;
    ecsWorld->entities[newId] = newId;
    ecsWorld->componentMasks[newId] = 0;
    return newId;
}
void ECS_AddComponent(ECSWorld *ecsWorld, EntityId e, void* component, COMPONENT_TYPE type){
    if(e >=ecsWorld->count) 
        return;
    if(type == COMP_POSITION){
        ecsWorld->position[e] = *((Position*)component);
        ecsWorld->componentMasks[e] |= (1<<COMP_POSITION);
    }
    else if(type == COMP_VELOCITY){
        ecsWorld->velocity[e] = *((Velocity*)component);
        ecsWorld->componentMasks[e] |= (1<<COMP_VELOCITY);
    }
    else if(type == COMP_HEALTH){
        ecsWorld->health[e] = *((Health*)component);
        ecsWorld->componentMasks[e] |= (1<<COMP_HEALTH);
    }
    else if(type == COMP_RENDERABLE){
        ecsWorld->renderable[e] = *((Renderable*)component);
        ecsWorld->componentMasks[e] |= (1<<COMP_RENDERABLE);
    }
    else if(type == COMP_COLLIDER){
        ecsWorld->collider[e] = *((Collider*)component);
        ecsWorld->componentMasks[e] |= (1<<COMP_COLLIDER);
    }
    else if(type == COMP_PLAYERTAG){
        ecsWorld->playerTag[e] = *((PlayerTag*)component);
        ecsWorld->componentMasks[e] |= (1<<COMP_PLAYERTAG);
    }
    else if(type == COMP_JUMP){
        ecsWorld->jump[e] = *((Jump*)component);
        ecsWorld->componentMasks[e] |= (1<<COMP_JUMP);
    }
}
void ECS_RemoveEntity(ECSWorld *ecsWorld, EntityId e){
    if(e>=ecsWorld->count) return;
    for(EntityId i = e; i < ecsWorld->count;i++){
        ecsWorld->entities[i] = ecsWorld->entities[i+1];
        ecsWorld->collider[i] = ecsWorld->collider[i+1];
        ecsWorld->componentMasks[i] = ecsWorld->componentMasks[i+1];
        ecsWorld->health[i] = ecsWorld->health[i+1];
        ecsWorld->playerTag[i] = ecsWorld->playerTag[i+1];
        ecsWorld->position[i] = ecsWorld->position[i+1];
        ecsWorld->velocity[i] = ecsWorld->velocity[i+1];
        ecsWorld->renderable[i] = ecsWorld->renderable[i+1];
    }
    ecsWorld->count--;
}
