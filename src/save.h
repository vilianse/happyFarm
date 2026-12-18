#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define SAVE_TXT_FILE  "save.txt"
#define SAVE_BIN_FILE  "save.bin"

/* Текстовый формат */
int savePlayerText(Player* p, const char* filename, int day, int hour);
int loadPlayerText(Player** pp, const char* filename, int* day, int* hour);

/* Бинарный формат */
int savePlayerBinary(Player* p, const char* filename, int day, int hour);
int loadPlayerBinary(Player** pp, const char* filename, int* day, int* hour);

/* Размер файла в байтах; -1 если файла нет */
long fileSize(const char* filename);

#endif // SAVE_H
