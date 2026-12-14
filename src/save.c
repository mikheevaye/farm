#include "save.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Статистика
void print_stats(const Player* p) {
    if (!p) {
        printf("Персонажа нет.\n");
        return;
    }
    printf("\n===== СТАТИСТИКА «%s» =====\n", p->name);
    printf("Шагов:              %d\n", p->stats.total_steps);
    printf("Ресурсов добыто:    %d\n", p->stats.collected_resources);
    printf("Аптечек собрано:    %d\n", p->stats.heals_collected);
    printf("Монстров убито:     %d\n", p->stats.monsters_killed);
    printf("Макс. этаж:         %d\n", p->stats.max_floor);
    printf("Макс. урон нанесён: %d\n", p->stats.max_damage_dealt);
    printf("Макс. урон получен: %d\n", p->stats.max_damage_taken);
    printf("Рекорд этажа (сек): %.0f\n", p->stats.min_floor_time_sec);
    printf("Всего в игре (сек): %.0f\n", p->stats.total_play_time_sec);
    printf("=============================\n");
}

int save_text(const GameState* gs, const char* filename) {
    if (!gs || !gs->player) return 0;

    FILE* f = fopen(filename, "w");
    if (!f) {
        printf("Не могу открыть %s на запись!\n", filename);
        return 0;
    }

    Player* p = gs->player;

    fprintf(f, "FERM_TEXT\n");
    fprintf(f, "%s\n", p->name);
    fprintf(f, "%d %d\n", p->hp, p->max_hp);
    fprintf(f, "%d %d\n", p->stamina, p->max_stamina);
    fprintf(f, "%d\n", p->gold);
    fprintf(f, "%d %d\n", p->x, p->y);
    fprintf(f, "%d %d\n", p->attack, p->defense);

    /* инвентарь — 10 чисел в строку */
    for (int i = 0; i < INVENTORY_SIZE; i++)
        fprintf(f, "%d ", (int)p->inventory[i]);
    fprintf(f, "\n");

    fprintf(f, "%d\n", (int)p->active_relic.effect);
    fprintf(f, "%s\n", p->active_relic.name);

    /* статистика */
    fprintf(f, "%d %d %d %d %d\n",
        p->stats.total_steps,
        p->stats.collected_resources,
        p->stats.heals_collected,
        p->stats.monsters_killed,
        p->stats.max_floor);
    fprintf(f, "%d %d\n",
        p->stats.max_damage_dealt,
        p->stats.max_damage_taken);
    fprintf(f, "%.0f %.0f\n",
        p->stats.min_floor_time_sec,
        p->stats.total_play_time_sec);

    /* игровое время */
    fprintf(f, "%d %d\n", gs->current_day, gs->current_hour);
    fprintf(f, "END\n");

    fclose(f);
    printf("Текст сохранён в %s\n", filename);
    return 1;
}

typedef struct {
    char name[MAX_PLAYER_NAME];
    int  hp, max_hp;
    int  stamina, max_stamina;
    int  gold;
    int  x, y;
    int  attack, defense;
    int  inventory[INVENTORY_SIZE];
    int  relic_effect;
    char relic_name[MAX_NAME_LEN];
    int  total_steps;
    int  collected_resources;
    int  heals_collected;
    int  monsters_killed;
    int  max_floor;
    int  max_damage_dealt;
    int  max_damage_taken;
    double min_floor_time_sec;
    double total_play_time_sec;
    int  current_day;
    int  current_hour;
} SaveBin;

int save_bin(const GameState* gs, const char* filename) {
    if (!gs || !gs->player) return 0;

    SaveBin b;
    Player* p = gs->player;

    strcpy(b.name, p->name);
    b.hp = p->hp; b.max_hp = p->max_hp;
    b.stamina = p->stamina; b.max_stamina = p->max_stamina;
    b.gold = p->gold;
    b.x = p->x; b.y = p->y;
    b.attack = p->attack; b.defense = p->defense;
    for (int i = 0; i < INVENTORY_SIZE; i++)
        b.inventory[i] = (int)p->inventory[i];
    b.relic_effect = (int)p->active_relic.effect;
    strcpy(b.relic_name, p->active_relic.name);

    b.total_steps = p->stats.total_steps;
    b.collected_resources = p->stats.collected_resources;
    b.heals_collected = p->stats.heals_collected;
    b.monsters_killed = p->stats.monsters_killed;
    b.max_floor = p->stats.max_floor;
    b.max_damage_dealt = p->stats.max_damage_dealt;
    b.max_damage_taken = p->stats.max_damage_taken;
    b.min_floor_time_sec = p->stats.min_floor_time_sec;
    b.total_play_time_sec = p->stats.total_play_time_sec;

    b.current_day = gs->current_day;
    b.current_hour = gs->current_hour;

    FILE* f = fopen(filename, "wb");
    if (!f) {
        printf("Не могу открыть %s на запись (bin)!\n", filename);
        return 0;
    }
    fwrite(&b, sizeof(SaveBin), 1, f);
    fclose(f);
    printf("Бинарник сохранён в %s\n", filename);
    return 1;
}

static long get_size(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz;
}

int save_both(const GameState* gs) {
    int ok_1 = save_text(gs, SAVE_TEXT_FILE);
    int ok_2 = save_bin(gs, SAVE_BIN_FILE);

    long txt = get_size(SAVE_TEXT_FILE);
    long bin = get_size(SAVE_BIN_FILE);

    printf("\n===== СРАВНЕНИЕ ФОРМАТОВ =====\n");
    printf("Текстовый %s: %ld байт\n", SAVE_TEXT_FILE, t);
    printf("Бинарный  %s: %ld байт\n", SAVE_BIN_FILE, b);
    if (txt > 0 && bin > 0)
        printf("Разница: %ld байт\n", txt - bin);
    printf("===============================\n");

    return ok_1 && ok_2;
}