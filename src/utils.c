#define _CRT_SECURE_NO_WARNINGS
#include "utils.h"
#include <windows.h>
#include <ctype.h>

int readInt(void)
{
    int value;
    if (scanf_s("%d", &value) != 1)
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
        return -1;
    }
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
    return value;
}

char readCommand(void)
{
    char line[64];
    if (fgets(line, sizeof(line), stdin) == NULL) return 0;
    for (int i = 0; line[i]; i++)
    {
        if (line[i] != ' ' && line[i] != '\t' &&
            line[i] != '\n' && line[i] != '\r')
            return line[i];
    }
    return 0;
}

void readString(char* buf, int size)
{
    if (fgets(buf, size, stdin) == NULL) { buf[0] = '\0'; return; }
    /* если строка не влезла целиком — съедаем остаток */
    if (strchr(buf, '\n') == NULL)
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

void toLowerRussian(char* str)
{
    for (int i = 0; str[i]; i++)
    {
        unsigned char a = (unsigned char)str[i];
        if (a == 0xD0 && (unsigned char)str[i + 1] >= 0x90 &&
            (unsigned char)str[i + 1] <= 0x9F)
            str[i + 1] += 0x20;
        else if (a == 0xD0 && (unsigned char)str[i + 1] == 0x81)
            str[i + 1] = 0x91;
    }
}

void setColor(int color)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void fillDefaultItems(char itemNames[][MAX_NAME_LEN])
{
    const char* defaults[MAX_ITEMS] = {
        "Пусто", "Дерево", "Камень", "Семена", "Железо",
        "Яблоко", "Лопата", "Ветка", "Мясо", "Вода"
    };
    for (int i = 0; i < MAX_ITEMS; i++)
        strcpy_s(itemNames[i], MAX_NAME_LEN, defaults[i]);
}

void loadItems(const char* filename, char itemNames[][MAX_NAME_LEN])
{
    fillDefaultItems(itemNames);

    FILE* f = NULL;
    if (fopen_s(&f, filename, "r") != 0 || f == NULL)
    {
        printf("[!] Файл %s не найден. Используются названия по умолчанию.\n", filename);
        return;
    }
    char line[MAX_NAME_LEN];
    int i = 0;
    while (i < MAX_ITEMS && fgets(line, sizeof(line), f) != NULL)
    {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] != '\0')
        {
            strcpy_s(itemNames[i], MAX_NAME_LEN, line);
            i++;
        }
    }
    fclose(f);
    printf("[+] Загружено предметов из %s: %d\n", filename, i);
}

void writeAdventureReport(int start_day, int final_floor,
    int resources, int monsters, int success)
{
    FILE* f = NULL;
    if (fopen_s(&f, "diary.txt", "a") != 0 || !f)
    {
        printf("[!] Не удалось открыть diary.txt\n");
        return;
    }
    fprintf(f, "\n=== Поход ===\n");
    fprintf(f, "День начала: %d\n", start_day);
    fprintf(f, "Достигнут этаж: %d\n", final_floor);
    fprintf(f, "Добыто ресурсов: %d\n", resources);
    fprintf(f, "Побеждено монстров: %d\n", monsters);
    fprintf(f, "Исход: %s\n", success ? "Штатный выход" : "Обморок");
    fprintf(f, "=============================\n");
    fclose(f);
}
