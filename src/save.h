#ifndef SAVE_H
#define SAVE_H

#include "player.h"
#include "map.h"

// Форматы сериализации
#define SAVE_TEXT_FILE   "save.txt"
#define SAVE_BIN_FILE    "save.bin"

// Статистика
void print_stats(const Player* p);

// Сохранение
int save_profile_text(const GameState* gs, const char* filename);
int save_bin(const GameState* gs, const char* filename);
static long get_size(const char* filename);
int save_both(const GameState* gs); // оба файла сразу + их сравнение 

// Загрузка
int load_text(GameState* gs, const char* filename);
int load_bin(GameState* gs, const char* filename);

#endif /* SAVE_H */