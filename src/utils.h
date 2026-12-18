#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================= КОНСТАНТЫ ======================= */
#define MAX_ITEMS        10
#define MAX_NAME_LEN     32
#define MAX_LINE_LEN     256

/* ======================= ПРОТОТИПЫ ======================= */

/* Ввод */
int readInt(void);                       /* читает целое, -1 при ошибке */
char readCommand(void);                  /* читает первую непробельную букву */
void readString(char* buf, int size);    /* читает строку, обрезает \r\n */
void writeAdventureReport(int start_day, int final_floor, int resources, int monsters, int success);

/* Строки */
void toLowerRussian(char* str);          /* русские буквы в нижний регистр */

/* Цвет */
void setColor(int color);                /* цвет текста в консоли */

/* Файлы */
void fillDefaultItems(char itemNames[][MAX_NAME_LEN]);
void loadItems(const char* filename, char itemNames[][MAX_NAME_LEN]);

#endif // UTILS_H
