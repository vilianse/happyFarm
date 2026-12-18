#define _CRT_SECURE_NO_WARNINGS
#include "player.h"

void updateRelicName(Relic* r)
{
    switch (r->type)
    {
    case RELIC_GREED_RING:
        strcpy_s(r->name, MAX_NAME_LEN, "Кольцо жадности"); break;
    case RELIC_SPEED_BOOTS:
        strcpy_s(r->name, MAX_NAME_LEN, "Сапоги-скороходы"); break;
    case RELIC_TROLL_STONE:
        strcpy_s(r->name, MAX_NAME_LEN, "Камень тролля"); break;
    default:
        strcpy_s(r->name, MAX_NAME_LEN, "Нет"); break;
    }
}

const char* relicDescription(RelicType type)
{
    switch (type)
    {
    case RELIC_GREED_RING:
        return "x2 золото за этаж, но шаг тратит 2 стамины";
    case RELIC_SPEED_BOOTS:
        return "смена этажа тратит 1 стамину вместо 5";
    case RELIC_TROLL_STONE:
        return "+1 HP за каждый шаг";
    default:
        return "нет реликвии";
    }
}

Player* createPlayer(void)
{
    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) return NULL;

    printf("Как тебя зовут, фермер?: ");
    readString(p->name, MAX_NAME_LEN);
    if (p->name[0] == '\0')
        strcpy_s(p->name, MAX_NAME_LEN, "Фермер");

    p->max_hp = PLAYER_START_HP;
    p->hp = p->max_hp;
    p->max_stamina = PLAYER_START_STAMINA;
    p->stamina = p->max_stamina;
    p->gold = PLAYER_START_GOLD;
    p->attack = 5;
    p->defense = 2;
    p->x = 0; p->y = 0;

    int startInv[MAX_ITEMS] = { 0, 2, 8, 5, 1, 8, 3, 5, 4, 2 };
    for (int i = 0; i < MAX_ITEMS; i++)
        p->inventory[i] = startInv[i];

    p->relic.type = RELIC_NONE;
    updateRelicName(&p->relic);

    resetStats(&p->stats);   /* новый герой — статистика с нуля */

    printf("[+] Персонаж %s создан (адрес %p)\n", p->name, (void*)p);
    return p;
}

void printPlayerStats(Player* p)
{
    if (!p) { printf("[!] Персонаж не создан.\n"); return; }

    setColor(14);
    printf("====== СТАТИСТИКА ======\n");
    setColor(7);
    printf("Игрок: %s\n", p->name);
    printf("Шагов сделано: %d\n", p->stats.total_steps);
    printf("Ресурсов добыто: %d\n", p->stats.resources_collected);
    printf("Аптечек собрано: %d\n", p->stats.heals_collected);
    printf("Монстров побеждено: %d\n", p->stats.monsters_killed);
    printf("Макс. этаж: %d\n", p->stats.max_floor_reached);
    printf("Макс. урон героя: %d\n", p->stats.max_damage_dealt);
    printf("Макс. полученный урон: %d\n", p->stats.max_damage_taken);
    if (p->stats.best_floor_time_sec > 0)
        printf("Рекорд скорости этажа: %d сек\n", p->stats.best_floor_time_sec);
    else
        printf("Рекорд скорости этажа: —\n");
    printf("Всего времени в игре: %ld сек (~%ld мин)\n",
        p->stats.total_play_seconds,
        p->stats.total_play_seconds / 60);
}

void resetStats(Stats* s)
{
    if (!s) return;
    s->total_steps = 0;
    s->resources_collected = 0;
    s->heals_collected = 0;
    s->monsters_killed = 0;
    s->max_floor_reached = 0;
    s->max_damage_dealt = 0;
    s->max_damage_taken = 0;
    s->best_floor_time_sec = 0;
    s->total_play_seconds = 0;
}

void freePlayer(Player* p)
{
    if (!p) return;
    printPlayerStats(p);  /* требование: итоговая статистика перед free */
    printf("Память структуры по адресу %p освобождена\n", (void*)p);
    free(p);
}

void printPlayerCard(Player* p,
    char itemNames[][MAX_NAME_LEN],
    int day, int hour)
{
    if (!p)
    {
        printf("[!] Персонаж ещё не создан.\n");
        return;
    }
    setColor(14);
    printf("====== КАРТОЧКА ПЕРСОНАЖА ======\n");
    setColor(7);
    printf("Имя: %s\n", p->name);
    printf("HP: %d/%d\n", p->hp, p->max_hp);
    printf("Выносливость: %d/%d\n", p->stamina, p->max_stamina);
    printf("Золото: %d\n", p->gold);
    printf("Реликвия: %s (%s)\n", p->relic.name,
        relicDescription(p->relic.type));
    printf("Время: день %d, %02d:00\n", day, hour);

    printf("\nИнвентарь:\n");
    for (int i = 0; i < MAX_ITEMS; i++)
        printf("  Слот %d: %s\n", i, itemNames[p->inventory[i]]);
}

void printPlayerHUD(Player* p, int floor, int day, int hour)
{
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00",
        p->hp, p->max_hp, p->stamina, p->max_stamina,
        p->gold, floor, hour);
    if (p->relic.type != RELIC_NONE)
        printf(" | Реликвия: %s", p->relic.name);
    printf("\n");
    (void)day;
}
