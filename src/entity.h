#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"

#define ENTITY_DENSITY_PERCENT  12
#define DEPTH_MULT              1.25
#define NATURE_WRATH_PCT        50
#define NATURE_CARE_PCT         10
#define ENT_ARMOR_BONUS         8
#define HEAL_BONUS_FACTOR       2
#define LAST_EVENT_LEN          160

typedef enum {
    ENT_NONE = 0,
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_ENT
} EntityType;

typedef struct {
    EntityType type;
    char       symbol;
    int        x, y;
    int        hp, max_hp;
    int        attack;
    int        defense;
    int        drop_item_id;
    int        is_alive;
} Entity;

typedef struct {
    Entity* entities;
    int     count;
    int     capacity;
    int     resources_total;
    int     resources_killed;
    int     monsters_killed;
    int     nature_wrath;
} FloorEntities;

FloorEntities* floor_entities_create(void);
void           floor_entities_free(FloorEntities* fe);

int  entities_spawn(FloorEntities* fe, char** cells, int height, int width,
    int floor, int heal_factor);
int  entity_at(const FloorEntities* fe, int x, int y);

int  entity_interact(FloorEntities* fe, int idx, Player* p,
    char** cells,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    char* last_event);

void nature_try_spawn_ents(FloorEntities* fe, char** cells,
    int height, int width, int floor);
int  nature_next_heal_factor(const FloorEntities* fe);

#endif /* ENTITY_H */