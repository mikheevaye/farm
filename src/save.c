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