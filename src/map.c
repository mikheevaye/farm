#include "map.h"
#include "utils.h"
#include "entity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

Map* map_create(int height, int width) {
    Map* m = (Map*)malloc(sizeof(Map));
    if (m == NULL) {
        printf("Ошибка выделения памяти под Map!\n");
        return NULL;
    }
    m->height = height;
    m->width = width;
    m->floor = 1;
    m->is_vertical = rand() % 2;
    m->wall_active = 1;
    m->under = SYM_FLOOR;

    m->cells = (char**)malloc(height * sizeof(char*));
    if (m->cells == NULL) {
        free(m);
        return NULL;
    }
    for (int i = 0; i < height; i++) {
        m->cells[i] = (char*)malloc(width * sizeof(char));
        if (m->cells[i] == NULL) {
            for (int j = 0; j < i; j++) free(m->cells[j]);
            free(m->cells);
            free(m);
            return NULL;
        }
    }
    return m;
}

void map_free(Map* m) {
    if (m == NULL) return;
    if (m->cells) {
        for (int i = 0; i < m->height; i++)
            free(m->cells[i]);
        free(m->cells);
    }
    printf("Память структуры по адресу %p освобождена\n", (void*)m);
    free(m);
}

void map_generate_floor(Map* m, int* player_x, int* player_y) {
    int mid = m->is_vertical ? m->width / 2 : m->height / 2;

    for (int y = 0; y < m->height; y++)
        for (int x = 0; x < m->width; x++)
            m->cells[y][x] = SYM_FLOOR;

    for (int y = 0; y < m->height; y++) {
        m->cells[y][0] = SYM_WALL;
        m->cells[y][m->width - 1] = SYM_WALL;
    }
    for (int x = 0; x < m->width; x++) {
        m->cells[0][x] = SYM_WALL;
        m->cells[m->height - 1][x] = SYM_WALL;
    }

    if (m->is_vertical) {
        mid = m->width / 2;
        for (int y = 0; y < m->height; y++)
            m->cells[y][mid] = SYM_WALL;
    }
    else {
        mid = m->height / 2;
        for (int x = 0; x < m->width; x++)
            m->cells[mid][x] = SYM_WALL;
    }

    int x, y;
    do {
        x = 1 + rand() % (m->width - 2);
        y = 1 + rand() % (m->height - 2);
    } while (m->cells[y][x] != SYM_FLOOR ||
        (m->is_vertical ? (x >= mid) : (y >= mid)));
    *player_x = x;
    *player_y = y;
    m->under = SYM_LADDER_DOWN;
    m->cells[y][x] = SYM_PLAYER;

    do {
        x = 1 + rand() % (m->width - 2);
        y = 1 + rand() % (m->height - 2);
    } while (m->cells[y][x] != SYM_FLOOR ||
        (m->is_vertical ? (x >= mid) : (y >= mid)));
    m->cells[y][x] = SYM_SWITCH;

    do {
        x = 1 + rand() % (m->width - 2);
        y = 1 + rand() % (m->height - 2);
    } while (m->cells[y][x] != SYM_FLOOR);
    m->cells[y][x] = SYM_LADDER_UP;
}

static int step_stamina_cost(const Player* p) {
    if (p && p->active_relic.effect == RELIC_GREED) return 2;
    return 1;
}

static int floor_stamina_cost(const Player* p) {
    if (p && p->active_relic.effect == RELIC_SPEED) return 1;
    return 5;
}

static int floor_gold_reward(const Player* p, int floor) {
    int base = BASE_GOLD_MULTIPLIER * floor;
    if (p && p->active_relic.effect == RELIC_GREED) return base * 2;
    return base;
}

static void handle_relic_find(Player* p) {
    if (p == NULL) return;
    if (rand() % 100 >= RELIC_FIND_CHANCE) return;

    Relic found = get_random_relic();
    printf("\n*** Вы нашли реликвию: «%s»! ***\n", found.name);
    printf("Эффект: %s\n", relic_effect_description(found.effect));
    printf("[1] Надеть (старый талисман пропадёт)\n");
    printf("[2] Продать на месте за %d золота\n", RELIC_SELL_PRICE);
    printf("Ваш выбор: ");

    int choice = 0;
    if (!fool_check(scanf("%d", &choice))) {
        printf("Реликвия потеряна в суматохе...\n");
        return;
    }

    if (choice == 1) {
        if (p->active_relic.effect != RELIC_NONE) {
            printf("Старый талисман «%s» пропал.\n", p->active_relic.name);
            player_clear_relic(p);
        }
        player_set_relic(p, found);
    }
    else if (choice == 2) {
        p->gold += RELIC_SELL_PRICE;
        printf("Вы продали «%s» за %d золота. Теперь у вас %d золота.\n",
            found.name, RELIC_SELL_PRICE, p->gold);
    }
    else {
        printf("Вы проигнорировали находку.\n");
    }
}

static void write_adventure_diary(const Player* p, int day, int floor,
    int resources, int monsters, int emergency) {
    FILE* f = fopen("diary.txt", "a");
    if (!f) return;
    fprintf(f, "===== Отчёт о вылазке =====\n");
    fprintf(f, "Герой: %s | День: %d | Этаж: %d\n", p->name, day, floor);
    fprintf(f, "Добыто ресурсов: %d | Побеждено монстров: %d\n",
        resources, monsters);
    fprintf(f, "Исход: %s\n",
        emergency ? "Обморок / эвакуация" : "Успешный возврат");
    fprintf(f, "===========================\n\n");
    fclose(f);
}

static void render(const Map* m, const Player* p, const FloorEntities* fe,
    int hour, const char* last_event) {
    int mid = m->is_vertical ? m->width / 2 : m->height / 2;

    printf("\n=== Башня: этаж %d ===\n", m->floor);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            char c;
            int hidden = m->wall_active &&
                ((m->is_vertical && x > mid) ||
                    (!m->is_vertical && y > mid));
            if (hidden) {
                int mx = m->is_vertical ? (m->width - 1 - x) : x;
                int my = m->is_vertical ? y : (m->height - 1 - y);
                c = m->cells[my][mx];
            }
            else {
                c = m->cells[y][x];
            }
            printf("%c ", c);
        }
        printf("\n");
    }

    printf("HP: %d/%d | Вын: %d/%d | ATK:%d DEF:%d | Золото: %d | Этаж: %d | %02d:00\n",
        p->hp, p->max_hp, p->stamina, p->max_stamina,
        p->attack, p->defense, p->gold, m->floor, hour);
    if (p->active_relic.effect != RELIC_NONE)
        printf("Талисман: %s\n", p->active_relic.name);
    if (fe)
        printf("Гнев природы: %d%% (%d/%d ресурсов)\n",
            fe->nature_wrath, fe->resources_killed, fe->resources_total);
    printf("Последнее событие: %s\n",
        (last_event && last_event[0]) ? last_event : "—");
    printf("W/A/S/D - ходить, Q - сбежать (на %c)\n", SYM_LADDER_DOWN);
}

void adventure_run(GameState* gs) {
    if (gs == NULL || gs->player == NULL) {
        printf("Сначала создайте персонажа!\n");
        return;
    }
    Player* p = gs->player;

    if (p->stamina <= 0) {
        printf("Вы слишком устали (выносливость = 0). Отдохните!\n");
        return;
    }
    if (gs->current_hour == NIGHT_HOUR) {
        printf("Уже 02:00 ночи. Фермер должен спать!\n");
        return;
    }

    int height = 7 + (rand() % 6) * 2;
    int width = 7 + (rand() % 6) * 2;
    Map* m = map_create(height, width);
    if (m == NULL) return;
    gs->map = m;

    FloorEntities* fe = floor_entities_create();
    if (!fe) {
        map_free(m);
        gs->map = NULL;
        return;
    }

    int heal_factor = 1;
    map_generate_floor(m, &p->x, &p->y);
    if (!entities_spawn(fe, m->cells, m->height, m->width, m->floor, heal_factor)) {
        floor_entities_free(fe);
        map_free(m);
        gs->map = NULL;
        return;
    }
    m->cells[p->y][p->x] = SYM_PLAYER;

    time_t floor_start = time(NULL); /* таймер этажа */

    int emergency = 0;
    int total_res = 0, total_mon = 0;
    char last_event[LAST_EVENT_LEN] = "Вы вошли в башню.";
    int next_heal = 1;

    while (1) {
        render(m, p, fe, gs->current_hour, last_event);

        char move;
        printf("Ваш ход: ");
        if (scanf(" %c", &move) != 1) {
            int ch; while ((ch = getchar()) != '\n' && ch != EOF);
            continue;
        }
        {
            int ch; while ((ch = getchar()) != '\n' && ch != EOF);
        }

        Direction dir = DIR_NONE;
        if (move == 'w' || move == 'W') dir = DIR_UP;
        else if (move == 's' || move == 'S') dir = DIR_DOWN;
        else if (move == 'a' || move == 'A') dir = DIR_LEFT;
        else if (move == 'd' || move == 'D') dir = DIR_RIGHT;
        else if (move == 'q' || move == 'Q') dir = DIR_QUIT;

        if (dir == DIR_QUIT) {
            if (m->under == SYM_LADDER_DOWN) {
                printf("\nВы успешно сбежали домой!\n");
                strcpy(last_event, "Успешный выход.");
                break;
            }
            printf("\nВыход только на лестнице вниз (%c)!\n", SYM_LADDER_DOWN);
            continue;
        }
        if (dir == DIR_NONE) {
            printf("Используйте W, A, S, D или Q!\n");
            continue;
        }

        int nx = p->x, ny = p->y;
        if (dir == DIR_UP)    ny--;
        if (dir == DIR_DOWN)  ny++;
        if (dir == DIR_LEFT)  nx--;
        if (dir == DIR_RIGHT) nx++;

        if (nx < 0 || nx >= m->width || ny < 0 || ny >= m->height) {
            printf("Край карты.\n");
            continue;
        }

        if (m->cells[ny][nx] == SYM_WALL) {
            printf("Нельзя пройти сквозь стену.\n");
            continue;
        }

        int eidx = entity_at(fe, nx, ny);
        if (eidx >= 0) {
            Entity* e = &fe->entities[eidx];
            int was_heal = (e->type == ENT_HEAL);

            int die = entity_interact(fe, eidx, p, m->cells,
                gs->item_names, last_event);

            nature_try_spawn_ents(fe, m->cells, m->height, m->width, m->floor);

            if (die || p->hp <= 0) {
                emergency = 1;
                break;
            }

            if (!was_heal || e->is_alive) {
                if (p->stamina <= 0) {
                    emergency = 1;
                    strcpy(last_event, "Выносливость исчерпана.");
                    break;
                }
                continue;
            }
        }

        m->cells[p->y][p->x] = m->under;
        p->x = nx;
        p->y = ny;
        m->under = m->cells[p->y][p->x];
        if (m->under == SYM_PLAYER) m->under = SYM_FLOOR;
        m->cells[p->y][p->x] = SYM_PLAYER;

        p->stats.total_steps++;

        p->stamina -= step_stamina_cost(p);
        if (p->stamina < 0) p->stamina = 0;

        if (p->active_relic.effect == RELIC_TROLL) {
            p->hp += 1;
            if (p->hp > p->max_hp) p->hp = p->max_hp;
        }

        if (m->under == SYM_SWITCH) {
            printf("\n*ЩЕЛК* Стена посередине исчезла!\n");
            strcpy(last_event, "Переключатель. Стена исчезла.");
            m->wall_active = 0;
            if (m->is_vertical) {
                int mid = m->width / 2;
                for (int y = 1; y < m->height - 1; y++)
                    m->cells[y][mid] = SYM_FLOOR;
            }
            else {
                int mid = m->height / 2;
                for (int x = 1; x < m->width - 1; x++)
                    m->cells[mid][x] = SYM_FLOOR;
            }
            m->under = SYM_FLOOR;
        }

        if (m->under == SYM_LADDER_UP) {
            printf("\nВы поднялись на следующий этаж!\n");
            strcpy(last_event, "Поднялись на следующий этаж.");

            total_res += fe->resources_killed;
            total_mon += fe->monsters_killed;
            next_heal = nature_next_heal_factor(fe);
            if (next_heal > 1)
                printf("Природа довольна! Больше целебных кустов на след. этаже.\n");

            p->stamina -= floor_stamina_cost(p);
            if (p->stamina < 0) p->stamina = 0;

            gs->current_hour++;
            if (gs->current_hour >= HOURS_IN_DAY) {
                gs->current_hour = 0;
                gs->current_day++;
            }

            int reward = floor_gold_reward(p, m->floor);
            p->gold += reward;
            printf("Вы получили %d золота за этаж %d!\n", reward, m->floor);
            handle_relic_find(p);

            /* Таймер этажа и рекорд */
            double dt = difftime(time(NULL), floor_start);
            if (dt > 0 && (p->stats.min_floor_time_sec == 0.0 ||
                dt < p->stats.min_floor_time_sec))
                p->stats.min_floor_time_sec = dt;
            floor_start = time(NULL);

            m->floor++;
            if (m->floor > p->stats.max_floor)
                p->stats.max_floor = m->floor;

            for (int i = 0; i < m->height; i++) free(m->cells[i]);
            free(m->cells);
            m->cells = NULL;

            m->height = 7 + (rand() % 6) * 2;
            m->width = 7 + (rand() % 6) * 2;
            m->is_vertical = rand() % 2;
            m->wall_active = 1;

            m->cells = (char**)malloc(m->height * sizeof(char*));
            if (!m->cells) {
                printf("Ошибка памяти!\n");
                emergency = 1;
                break;
            }
            int ok = 1;
            for (int i = 0; i < m->height; i++) {
                m->cells[i] = (char*)malloc(m->width * sizeof(char));
                if (!m->cells[i]) {
                    for (int j = 0; j < i; j++) free(m->cells[j]);
                    free(m->cells);
                    m->cells = NULL;
                    ok = 0;
                    emergency = 1;
                    break;
                }
            }
            if (!ok) break;

            map_generate_floor(m, &p->x, &p->y);
            if (!entities_spawn(fe, m->cells, m->height, m->width,
                m->floor, next_heal)) {
                emergency = 1;
                break;
            }
            m->cells[p->y][p->x] = SYM_PLAYER;
        }

        if (p->stamina <= 0 || gs->current_hour == NIGHT_HOUR) {
            emergency = 1;
            printf("\n*** Вы падаете без сил! ***\n");
            if (gs->current_hour == NIGHT_HOUR)
                strcpy(last_event, "Наступила ночь (02:00).");
            else
                strcpy(last_event, "Выносливость исчерпана.");
            break;
        }
    }

    total_res += fe->resources_killed;
    total_mon += fe->monsters_killed;

    if (m->floor > p->stats.max_floor)
        p->stats.max_floor = m->floor;

    if (emergency) {
        int lost = p->gold / 2;
        p->gold -= lost;
        printf("Спасатели доставили вас домой, забрав %d золота.\n", lost);
        printf("Осталось золота: %d\n", p->gold);
        p->hp = p->max_hp / 2;
        if (p->hp < 1) p->hp = 1;
        p->stamina = p->max_stamina / 2;
        gs->current_day++;
        gs->current_hour = MORNING_HOUR;
    }

    write_adventure_diary(p, gs->current_day, m->floor,
        total_res, total_mon, emergency);
    printf("Отчёт о вылазке записан в diary.txt\n");

    floor_entities_free(fe);
    map_free(m);
    gs->map = NULL;
}