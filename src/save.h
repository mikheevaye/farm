#ifndef SAVE_H
#define SAVE_H

#include "player.h"
#include "map.h"

// Форматы сериализации
#define SAVE_TEXT_FILE   "save.txt"
#define SAVE_BIN_FILE    "save.bin"

// Сохранение
int save_profile_text(const GameState* gs, const char* filename);

#endif /* SAVE_H */