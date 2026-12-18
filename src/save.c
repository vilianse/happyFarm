#define _CRT_SECURE_NO_WARNINGS
#include "save.h"

/* ======================= ТЕКСТ ======================= */

int savePlayerText(Player* p, const char* filename, int day, int hour)
{
    if (!p) return 0;
    FILE* f = NULL;
    if (fopen_s(&f, filename, "w") != 0 || !f)
    {
        printf("[!] Не удалось открыть %s для записи\n", filename);
        return 0;
    }

    fprintf(f, "NAME %s\n", p->name);
    fprintf(f, "HP %d %d\n", p->hp, p->max_hp);
    fprintf(f, "STAMINA %d %d\n", p->stamina, p->max_stamina);
    fprintf(f, "GOLD %d\n", p->gold);
    fprintf(f, "ATK %d\n", p->attack);
    fprintf(f, "DEF %d\n", p->defense);
    fprintf(f, "POS %d %d\n", p->x, p->y);
    fprintf(f, "TIME %d %d\n", day, hour);
    fprintf(f, "RELIC %d %s\n", (int)p->relic.type, p->relic.name);

    fprintf(f, "INV");
    for (int i = 0; i < MAX_ITEMS; i++)
        fprintf(f, " %d", p->inventory[i]);
    fprintf(f, "\n");

    fprintf(f, "STATS %d %d %d %d %d %d %d %d %ld\n",
        p->stats.total_steps,
        p->stats.resources_collected,
        p->stats.heals_collected,
        p->stats.monsters_killed,
        p->stats.max_floor_reached,
        p->stats.max_damage_dealt,
        p->stats.max_damage_taken,
        p->stats.best_floor_time_sec,
        p->stats.total_play_seconds);

    fclose(f);
    printf("[+] Сохранено в %s (текст)\n", filename);
    return 1;
}

int loadPlayerText(Player** pp, const char* filename, int* day, int* hour)
{
    FILE* f = NULL;
    if (fopen_s(&f, filename, "r") != 0 || !f)
    {
        printf("[!] Файл %s не найден\n", filename);
        return 0;
    }

    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) { fclose(f); return 0; }
    memset(p, 0, sizeof(Player));

    char key[32];
    int ok = 1;

    while (fscanf_s(f, "%31s", key, (unsigned)sizeof(key)) == 1)
    {
        if (strcmp(key, "NAME") == 0)
            fscanf_s(f, "%31s", p->name, (unsigned)sizeof(p->name));
        else if (strcmp(key, "HP") == 0)
            fscanf_s(f, "%d %d", &p->hp, &p->max_hp);
        else if (strcmp(key, "STAMINA") == 0)
            fscanf_s(f, "%d %d", &p->stamina, &p->max_stamina);
        else if (strcmp(key, "GOLD") == 0)
            fscanf_s(f, "%d", &p->gold);
        else if (strcmp(key, "ATK") == 0)
            fscanf_s(f, "%d", &p->attack);
        else if (strcmp(key, "DEF") == 0)
            fscanf_s(f, "%d", &p->defense);
        else if (strcmp(key, "POS") == 0)
            fscanf_s(f, "%d %d", &p->x, &p->y);
        else if (strcmp(key, "TIME") == 0)
            fscanf_s(f, "%d %d", day, hour);
        else if (strcmp(key, "RELIC") == 0)
        {
            int t;
            fscanf_s(f, "%d %31s", &t, p->relic.name,
                (unsigned)sizeof(p->relic.name));
            p->relic.type = (RelicType)t;
        }
        else if (strcmp(key, "INV") == 0)
        {
            for (int i = 0; i < MAX_ITEMS; i++)
                fscanf_s(f, "%d", &p->inventory[i]);
        }
        else if (strcmp(key, "STATS") == 0)
        {
            fscanf_s(f, "%d %d %d %d %d %d %d %d %ld",
                &p->stats.total_steps,
                &p->stats.resources_collected,
                &p->stats.heals_collected,
                &p->stats.monsters_killed,
                &p->stats.max_floor_reached,
                &p->stats.max_damage_dealt,
                &p->stats.max_damage_taken,
                &p->stats.best_floor_time_sec,
                &p->stats.total_play_seconds);
        }
    }
    fclose(f);

    if (!ok) { free(p); return 0; }
    *pp = p;
    printf("[+] Загружено из %s (текст)\n", filename);
    return 1;
}

/* ======================= БИНАРНЫЙ ФОРМАТ ======================= */

/* Бинарный формат: пишем заголовок, структуру-«снимок» без указателей,
   затем день/час. Структура Player не содержит указателей, поэтому
   её можно писать/читать целиком через fwrite/fread. */

typedef struct {
    char magic[8];      /* "FARMER1\0" — метка формата */
    int day, hour;
    Player player;      /* копия Player (без указателей) */
} BinarySave;

int savePlayerBinary(Player* p, const char* filename, int day, int hour)
{
    if (!p) return 0;
    FILE* f = NULL;
    if (fopen_s(&f, filename, "wb") != 0 || !f)
    {
        printf("[!] Не удалось открыть %s для записи (бинарный)\n", filename);
        return 0;
    }

    BinarySave bs;
    memset(&bs, 0, sizeof(bs));
    strcpy_s(bs.magic, sizeof(bs.magic), "FARMER1");
    bs.day = day;
    bs.hour = hour;
    bs.player = *p;   /* копируем структуру целиком */

    size_t written = fwrite(&bs, sizeof(bs), 1, f);
    fclose(f);

    if (written != 1)
    {
        printf("[!] Ошибка записи бинарного файла\n");
        return 0;
    }
    printf("[+] Сохранено в %s (бинарный)\n", filename);
    return 1;
}

int loadPlayerBinary(Player** pp, const char* filename, int* day, int* hour)
{
    FILE* f = NULL;
    if (fopen_s(&f, filename, "rb") != 0 || !f)
    {
        printf("[!] Файл %s не найден (бинарный)\n", filename);
        return 0;
    }

    BinarySave bs;
    size_t n = fread(&bs, sizeof(bs), 1, f);
    fclose(f);

    if (n != 1 || strcmp(bs.magic, "FARMER1") != 0)
    {
        printf("[!] Файл %s повреждён или неверного формата\n", filename);
        return 0;
    }

    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) return 0;
    *p = bs.player;

    *day = bs.day;
    *hour = bs.hour;
    *pp = p;

    printf("[+] Загружено из %s (бинарный)\n", filename);
    return 1;
}

/* ======================= РАЗМЕР ФАЙЛА ======================= */

long fileSize(const char* filename)
{
    FILE* f = NULL;
    if (fopen_s(&f, filename, "rb") != 0 || !f)
        return -1;

    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz;
}