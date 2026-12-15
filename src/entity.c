#include "entity.h"
#include "utils.h"
#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FloorEntities* floor_entities_create(void) {
    FloorEntities* fe = (FloorEntities*)malloc(sizeof(FloorEntities));
    if (!fe) return NULL;
    fe->entities = NULL;
    fe->count = 0;
    fe->capacity = 0;
    fe->resources_total = 0;
    fe->resources_killed = 0;
    fe->monsters_killed = 0;
    fe->nature_wrath = 0;
    return fe;
}

void floor_entities_free(FloorEntities* fe) {
    if (!fe) return;
    if (fe->entities) {
        printf("Память массива сущностей по адресу %p освобождена\n",
            (void*)fe->entities);
        free(fe->entities);
        fe->entities = NULL;
    }
    free(fe);
}

static int scaled(int base, int floor) {
    double m = 1.0;
    for (int i = 1; i < floor; i++)
        m *= DEPTH_MULT;
    return (int)(base * m + 0.5);
}

static void init_entity(Entity* e, EntityType type, int x, int y, int floor) {
    e->type = type;
    e->x = x;
    e->y = y;
    e->is_alive = 1;
    e->attack = 0;
    e->defense = 0;
    e->drop_item_id = 0;

    switch (type) {
    case ENT_TREE:
        e->symbol = 'T';
        e->max_hp = scaled(8, floor);
        e->hp = e->max_hp;
        e->drop_item_id = ITEM_WOOD;
        break;
    case ENT_ROCK:
        e->symbol = 'R';
        e->max_hp = scaled(12, floor);
        e->hp = e->max_hp;
        e->drop_item_id = ITEM_STONE;
        break;
    case ENT_HEAL:
        e->symbol = '+';
        e->max_hp = 1;
        e->hp = 1;
        break;
    case ENT_MONSTER:
        e->symbol = 'M';
        e->max_hp = scaled(15, floor);
        e->hp = e->max_hp;
        e->attack = scaled(6, floor);
        e->defense = scaled(2, floor);
        e->drop_item_id = (rand() % 100 < 40) ? (1 + rand() % 9) : 0;
        break;
    case ENT_ENT:
        e->symbol = 'E';
        e->max_hp = scaled(25, floor);
        e->hp = e->max_hp;
        e->attack = scaled(8, floor);
        e->defense = scaled(2, floor) + ENT_ARMOR_BONUS;
        e->drop_item_id = ITEM_WOOD;
        break;
    default:
        e->symbol = '?';
        e->max_hp = 1;
        e->hp = 1;
        break;
    }
}

int entities_spawn(FloorEntities* fe, char** cells, int height, int width,
    int floor, int heal_factor) {
    if (!fe || !cells) return 0;

    if (fe->entities) {
        free(fe->entities);
        fe->entities = NULL;
    }
    fe->count = 0;
    fe->resources_total = 0;
    fe->resources_killed = 0;
    fe->monsters_killed = 0;
    fe->nature_wrath = 0;

    int area = height * width;
    int target = (area * ENTITY_DENSITY_PERCENT) / 100;
    if (target < 4) target = 4;
    if (target > 40) target = 40;

    fe->capacity = target + 10;
    fe->entities = (Entity*)malloc(fe->capacity * sizeof(Entity));
    if (!fe->entities) {
        printf("Ошибка выделения памяти под сущности!\n");
        return 0;
    }

    int* fx = (int*)malloc(area * sizeof(int));
    int* fy = (int*)malloc(area * sizeof(int));
    if (!fx || !fy) {
        free(fx); free(fy); free(fe->entities); fe->entities = NULL;
        return 0;
    }

    int free_n = 0;
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            if (cells[y][x] == '.') {
                fx[free_n] = x;
                fy[free_n] = y;
                free_n++;
            }
        }
    }

    for (int i = free_n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tx = fx[i]; fx[i] = fx[j]; fx[j] = tx;
        int ty = fy[i]; fy[i] = fy[j]; fy[j] = ty;
    }

    int placed = 0;
    int heals = 0;
    int max_heals = (1 + rand() % 3) * heal_factor;

    for (int i = 0; i < free_n && placed < target; i++) {
        int x = fx[i], y = fy[i];
        EntityType t;
        int r = rand() % 100;

        if (heals < max_heals && r < 12) {
            t = ENT_HEAL;
            heals++;
        }
        else if (r < 45) {
            t = ENT_TREE;
            fe->resources_total++;
        }
        else if (r < 70) {
            t = ENT_ROCK;
            fe->resources_total++;
        }
        else {
            t = ENT_MONSTER;
        }

        init_entity(&fe->entities[placed], t, x, y, floor);
        cells[y][x] = fe->entities[placed].symbol;
        placed++;
    }

    fe->count = placed;
    free(fx);
    free(fy);

    printf("Этажи %d: объектов %d (ресурсов %d, аптечек %d).\n",
        floor, placed, fe->resources_total, heals);
    return 1;
}

int entity_at(const FloorEntities* fe, int x, int y) {
    if (!fe || !fe->entities) return -1;
    for (int i = 0; i < fe->count; i++) {
        if (fe->entities[i].is_alive &&
            fe->entities[i].x == x && fe->entities[i].y == y)
            return i;
    }
    return -1;
}

static int dmg_calc(int atk, int def) {
    int d = atk - (def / 2);
    return d < 1 ? 1 : d;
}

static int inv_add(Player* p, int id) {
    if (!p || id <= 0 || id >= MAX_ITEMS) return 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] == ITEM_EMPTY) {
            p->inventory[i] = (ItemType)id;
            return 1;
        }
    }
    return 0;
}

int entity_interact(FloorEntities* fe, int idx, Player* p,
    char** cells,
    char item_names[MAX_ITEMS][MAX_NAME_LEN],
    char* last_event) {
    if (!fe || !p || idx < 0 || idx >= fe->count) return 0;
    Entity* e = &fe->entities[idx];
    if (!e->is_alive) return 0;

    p->stamina -= 2;
    if (p->stamina < 0) p->stamina = 0;

    if (e->type == ENT_TREE || e->type == ENT_ROCK) {
        int dmg = dmg_calc(p->attack, e->defense);
        e->hp -= dmg;
        if (e->hp < 0) e->hp = 0;

        /* --- СТАТИСТИКА: макс. нанесённый урон --- */
        if (dmg > p->stats.max_damage_dealt)
            p->stats.max_damage_dealt = dmg;

        snprintf(last_event, LAST_EVENT_LEN,
            "Рубите %c: -%d прочности (%d/%d).",
            e->symbol, dmg, e->hp, e->max_hp);

        if (e->hp <= 0) {
            int ok = inv_add(p, e->drop_item_id);
            const char* name = (e->drop_item_id >= 0 && e->drop_item_id < MAX_ITEMS)
                ? item_names[e->drop_item_id] : "???";

            if (ok)
                snprintf(last_event, LAST_EVENT_LEN,
                    "Вы разрубили объект и получили: %s!", name);
            else
                snprintf(last_event, LAST_EVENT_LEN,
                    "Рюкзак полон! %s пропал.", name);

            fe->resources_killed++;
            if (fe->resources_total > 0)
                fe->nature_wrath = (fe->resources_killed * 100) / fe->resources_total;

            cells[e->y][e->x] = '.';
            e->is_alive = 0;

            /* --- СТАТИСТИКА: добыто ресурсов --- */
            p->stats.collected_resources++;
        }
        return 0;
    }

    if (e->type == ENT_HEAL) {
        int h = 20 + rand() % 15;
        int s = 10 + rand() % 10;
        p->hp += h;
        if (p->hp > p->max_hp) p->hp = p->max_hp;
        p->stamina += s;
        if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;

        /* --- СТАТИСТИКА: аптечки --- */
        p->stats.heals_collected++;

        snprintf(last_event, LAST_EVENT_LEN,
            "Целебный куст: +%d HP, +%d выносливости.", h, s);
        cells[e->y][e->x] = '.';
        e->is_alive = 0;
        return 0;
    }

    if (e->type == ENT_MONSTER || e->type == ENT_ENT) {
        int dmg_m = dmg_calc(p->attack, e->defense);
        e->hp -= dmg_m;
        if (e->hp < 0) e->hp = 0;

        /* --- СТАТИСТИКА: макс. нанесённый урон --- */
        if (dmg_m > p->stats.max_damage_dealt)
            p->stats.max_damage_dealt = dmg_m;

        int dmg_p = 0;
        if (e->hp > 0) {
            dmg_p = dmg_calc(e->attack, p->defense);
            p->hp -= dmg_p;
            if (p->hp < 0) p->hp = 0;

            /* --- СТАТИСТИКА: макс. полученный урон --- */
            if (dmg_p > p->stats.max_damage_taken)
                p->stats.max_damage_taken = dmg_p;
        }

        if (e->hp <= 0) {
            int gold = 8 + rand() % (10 + (e->type == ENT_ENT ? 20 : 5));
            if (e->type == ENT_ENT) gold += 15;
            p->gold += gold;
            fe->monsters_killed++;

            /* --- СТАТИСТИКА: убито монстров --- */
            p->stats.monsters_killed++;

            int trophy = 0;
            if (e->drop_item_id > 0 && inv_add(p, e->drop_item_id))
                trophy = 1;

            if (trophy)
                snprintf(last_event, LAST_EVENT_LEN,
                    "Победа над %c! +%d золота, трофей: %s. (урон: %d)",
                    e->symbol, gold, item_names[e->drop_item_id], dmg_p);
            else
                snprintf(last_event, LAST_EVENT_LEN,
                    "Победа над %c! +%d золота. (урон вам: %d)",
                    e->symbol, gold, dmg_p);

            if (e->type == ENT_ENT) {
                fe->resources_killed++;
                if (fe->resources_total > 0)
                    fe->nature_wrath = (fe->resources_killed * 100) / fe->resources_total;
            }

            cells[e->y][e->x] = '.';
            e->is_alive = 0;
        }
        else {
            snprintf(last_event, LAST_EVENT_LEN,
                "Бой с %c: нанесли %d, получили %d. HP %d/%d.",
                e->symbol, dmg_m, dmg_p, e->hp, e->max_hp);
        }

        if (p->hp <= 0) {
            snprintf(last_event, LAST_EVENT_LEN, "Вы пали в бою...");
            return 1;
        }
        return 0;
    }

    return 0;
}

void nature_try_spawn_ents(FloorEntities* fe, char** cells,
    int height, int width, int floor) {
    if (!fe || !cells || fe->nature_wrath < NATURE_WRATH_PCT) return;
    if (fe->resources_total == 0) return;

    for (int i = 0; i < fe->count; i++) {
        if (fe->entities[i].is_alive && fe->entities[i].type == ENT_ENT)
            return;
    }

    printf("\n*** ГНЕВ ПРИРОДЫ! (%d%% ресурсов уничтожено) ***\n", fe->nature_wrath);
    printf("Появляются агрессивные Энты!\n");

    int area = height * width;
    int* fx = (int*)malloc(area * sizeof(int));
    int* fy = (int*)malloc(area * sizeof(int));
    if (!fx || !fy) { free(fx); free(fy); return; }

    int free_n = 0;
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            if (cells[y][x] == '.') {
                fx[free_n] = x;
                fy[free_n] = y;
                free_n++;
            }
        }
    }

    int n = 2 + rand() % 3;
    if (n > free_n) n = free_n;

    if (fe->count + n > fe->capacity) {
        int nc = fe->count + n + 4;
        Entity* neu = (Entity*)realloc(fe->entities, nc * sizeof(Entity));
        if (!neu) { free(fx); free(fy); return; }
        fe->entities = neu;
        fe->capacity = nc;
    }

    for (int i = free_n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tx = fx[i]; fx[i] = fx[j]; fx[j] = tx;
        int ty = fy[i]; fy[i] = fy[j]; fy[j] = ty;
    }

    for (int i = 0; i < n; i++) {
        init_entity(&fe->entities[fe->count], ENT_ENT, fx[i], fy[i], floor);
        cells[fy[i]][fx[i]] = 'E';
        fe->count++;
    }

    free(fx);
    free(fy);
}

int nature_next_heal_factor(const FloorEntities* fe) {
    if (!fe || fe->resources_total == 0) return 1;
    int pct = (fe->resources_killed * 100) / fe->resources_total;
    if (pct < NATURE_CARE_PCT) return HEAL_BONUS_FACTOR;
    return 1;
}