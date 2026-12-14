#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "player.h"
#include "utils.h"
#include "map.h"
#include "save.h"

static void print_main_menu(const char* name) {
    printf("\n============= Меню (%s) =============\n",
        name ? name : "нет персонажа");

    printf("[0] Выход\n");
    printf("[1] Создать / пересоздать персонажа\n");
    printf("[2] Карточка персонажа\n");
    printf("[3] Управление временем\n");
    printf("[4] Инвентарь\n");
    printf("[5] Записать в дневник\n");
    printf("[6] Расшифровать записи (квесты)\n");
    printf("[7] Снять талисман\n");
    printf("[8] Отправиться в приключение\n");
    printf("[S] Сохранить (текст + бинарник)\n");
    printf("[B] Загрузить save.bin\n");
    printf("[L] Загрузить save.txt\n");
    printf("[P] Показать статистику\n");
    printf("=====================================\n");
    printf("Что хотите сделать?: ");
}

static void inventory_submenu(GameState* gs) {
    int sub = -1;
    while (sub != 0) {
        printf("\n--- Инвентарь ---\n");
        printf("[0] Назад\n");
        printf("[1] Показать инвентарь\n");
        printf("[2] Положить предмет в слот\n");
        printf("[3] Выбросить предмет\n");
        printf("[4] Очистить от мусора (по ID)\n");
        printf("[5] Поиск предмета по названию\n");
        printf("Выбор: ");

        if (!fool_check(scanf("%d", &sub))) continue;

        switch (sub) {
        case 0: break;
        case 1:
            player_print_inventory(gs->player, gs->item_names);
            break;
        case 2: {
            int slot, id;
            printf("Введите индекс слота (0-%d): ", INVENTORY_SIZE - 1);
            if (!fool_check(scanf("%d", &slot))) break;
            printf("Введите ID предмета (0-%d): ", MAX_ITEMS - 1);
            if (!fool_check(scanf("%d", &id))) break;
            player_put_item(gs->player, slot, id, gs->item_names);
            break;
        }
        case 3: {
            int slot;
            printf("Введите индекс слота (0-%d): ", INVENTORY_SIZE - 1);
            if (!fool_check(scanf("%d", &slot))) break;
            player_drop_item(gs->player, slot);
            break;
        }
        case 4: {
            int id;
            printf("Введите ID предмета (1-%d): ", MAX_ITEMS - 1);
            if (!fool_check(scanf("%d", &id))) break;
            player_clear_item_id(gs->player, id, gs->item_names);
            break;
        }
        case 5: {
            char word[MAX_NAME_LEN];
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF);
            printf("Введите название предмета: ");
            if (fgets(word, sizeof(word), stdin) == NULL) break;
            word[strcspn(word, "\r\n")] = '\0';
            if (word[0] == '\0') {
                printf("Название не может быть пустым.\n");
                break;
            }
            player_find_item_by_name(gs->player, word, gs->item_names);
            break;
        }
        default:
            printf("Неверный пункт.\n");
            break;
        }
    }
}

static void time_submenu(GameState* gs) {
    int sub = -1;
    while (sub != 0) {
        printf("\n--- Управление временем ---\n");
        printf("[0] Назад\n");
        printf("[1] Посмотреть на часы\n");
        printf("[2] Пропустить время (поработать)\n");
        printf("[3] Отдых (Лечь спать)\n");
        printf("Выбор: ");

        if (!fool_check(scanf("%d", &sub))) continue;

        switch (sub) {
        case 0: break;
        case 1:
            print_time(gs->current_day, gs->current_hour);
            break;
        case 2: {
            int hours;
            printf("Сколько часов промотать (от 1)? ");
            if (!fool_check(scanf("%d", &hours))) break;
            int advanced = advance_time(&gs->current_day, &gs->current_hour, hours);
            if (advanced > 0) {
                printf("Прошло %d ч. ", advanced);
                print_time(gs->current_day, gs->current_hour);
            }
            break;
        }
        case 3:
            sleep_until_morning(&gs->current_day, &gs->current_hour, gs->player);
            break;
        default:
            printf("Неверный пункт.\n");
            break;
        }
    }
}

static void create_or_recreate_player(GameState* gs) {
    if (gs->player != NULL) {
        printf("Персонаж уже существует. Удалить и создать нового? (1=да, 0=нет): ");
        int conf = 0;
        if (!fool_check(scanf("%d", &conf)) || conf != 1) {
            printf("Отменено.\n");
            return;
        }
        player_free(gs->player);
        gs->player = NULL;
    }
    gs->player = player_create();
    if (gs->player == NULL)
        printf("Не удалось создать персонажа!\n");
}

static int ends_with_bin(const char* s) {
    size_t n = strlen(s);
    if (n < 4) return 0;
    return strcmp(s + n - 4, ".bin") == 0;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    srand((unsigned int)time(NULL));

    GameState gs;
    gs.player = NULL;
    gs.map = NULL;
    gs.current_day = 1;
    gs.current_hour = MORNING_HOUR;
    items_catalog(gs.item_names);

    printf("Добро пожаловать в «Весёлый фермер» (ЛР №7, вариант 9 — Бинарная сериализация)!\n");

    /* ЛР №7: быстрая загрузка через аргумент командной строки */
    if (argc > 1) {
        printf("Пытаюсь загрузить профиль из %s...\n", argv[1]);
        int ok;
        if (ends_with_bin(argv[1]))
            ok = load_bin(&gs, argv[1]);
        else
            ok = load_text(&gs, argv[1]);

        if (!ok)
            printf("Не удалось загрузить — запускаемся в обычном режиме.\n");
    }
    else {
        printf("Сначала создайте персонажа (пункт 1) или загрузите (L/B).\n");
    }

    int choice = -1;
    while (choice != 0) {
        const char* pname = gs.player ? gs.player->name : NULL;
        print_main_menu(pname);

        char cmd[16];
        if (scanf("%15s", cmd) != 1) {
            int ch; while ((ch = getchar()) != '\n' && ch != EOF);
            continue;
        }
        int ch; while ((ch = getchar()) != '\n' && ch != EOF);

        if (cmd[0] == 'S' || cmd[0] == 's') {
            if (!gs.player) { printf("Нет персонажа!\n"); continue; }
            save_both(&gs);
            continue;
        }
        if (cmd[0] == 'L' || cmd[0] == 'l') {
            load_text(&gs, SAVE_TEXT_FILE);
            continue;
        }
        if (cmd[0] == 'B' || cmd[0] == 'b') {
            load_bin(&gs, SAVE_BIN_FILE);
            continue;
        }
        if (cmd[0] == 'P' || cmd[0] == 'p') {
            if (!gs.player) { printf("Нет персонажа!\n"); continue; }
            print_stats(gs.player);
            continue;
        }

        choice = atoi(cmd);

        if (choice >= 2 && choice <= 8 && gs.player == NULL) {
            printf("Сначала создайте персонажа (пункт 1)!\n");
            continue;
        }

        switch (choice) {
        case 0:
            printf("Вы вышли из игры. Увидимся!\n");
            break;
        case 1:
            create_or_recreate_player(&gs);
            break;
        case 2:
            player_print_card(gs.player, gs.current_day, gs.current_hour, gs.item_names);
            break;
        case 3:
            time_submenu(&gs);
            break;
        case 4:
            inventory_submenu(&gs);
            break;
        case 5:
            save_diary_action(gs.player, gs.current_day, gs.current_hour, gs.item_names);
            break;
        case 6:
            process_quests_action(gs.current_day, gs.player->inventory, gs.item_names);
            break;
        case 7:
            if (gs.player->active_relic.effect == RELIC_NONE)
                printf("У вас нет активного талисмана.\n");
            else {
                printf("Снят талисман: %s\n", gs.player->active_relic.name);
                player_clear_relic(gs.player);
            }
            break;
        case 8:
            adventure_run(&gs);
            break;
        default:
            printf("Неверный пункт меню.\n");
            break;
        }
    }

    if (gs.map) { map_free(gs.map); gs.map = NULL; }
    if (gs.player) { player_free(gs.player); gs.player = NULL; }
    return 0;
}