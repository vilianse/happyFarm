#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

/* ======================= КОНСТАНТЫ ПЕРСОНАЖА ======================= */
#define PLAYER_START_HP        100
#define PLAYER_START_STAMINA   50
#define PLAYER_START_GOLD      50
#define SLEEP_RESTORE_HP       100
#define SLEEP_RESTORE_STAMINA  100

/* ======================= ПЕРЕЧИСЛЕНИЯ ======================= */

/* Тип реликвии */
typedef enum {
    RELIC_NONE = 0,
    RELIC_GREED_RING,      /* Кольцо жадности: x2 золото, шаг -2 стамины */
    RELIC_SPEED_BOOTS,     /* Сапоги-скороходы: смена этажа -1 стамины    */
    RELIC_TROLL_STONE      /* Камень тролля: +1 HP за шаг                 */
} RelicType;

/* Реликвия */
typedef struct {
    RelicType type;
    char name[MAX_NAME_LEN];
} Relic;

/* Игрок */
typedef struct {
    char name[MAX_NAME_LEN];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold;
    int x, y;                          /* координаты на карте */
    int inventory[MAX_ITEMS];          /* ID предметов в слотах */
    Relic relic;                       /* активный талисман */
} Player;

/* ======================= ПРОТОТИПЫ ======================= */

Player* createPlayer(void);            /* выделяет и заполняет */
void freePlayer(Player* p);            /* освобождает с отладочным выводом */

void printPlayerCard(Player* p,
    char itemNames[][MAX_NAME_LEN],
    int day, int hour);

void printPlayerHUD(Player* p, int floor, int day, int hour);

void updateRelicName(Relic* r);        /* заполняет name по type */
const char* relicDescription(RelicType type);

#endif // PLAYER_H
