#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

/* Константы перса */
#define PLAYER_START_HP        100
#define PLAYER_START_STAMINA   50
#define PLAYER_START_GOLD      50
#define SLEEP_RESTORE_HP       100
#define SLEEP_RESTORE_STAMINA  100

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

typedef struct {
    int total_steps;
    int resources_collected;
    int heals_collected;
    int monsters_killed;
    int max_floor_reached;
    int max_damage_dealt;
    int max_damage_taken;
    int best_floor_time_sec;
    long total_play_seconds;
} Stats;

/* Игрок */
typedef struct {
    char name[MAX_NAME_LEN];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold;
    int attack;
    int defense;
    int x, y;                          /* координаты на карте */
    int inventory[MAX_ITEMS];          /* ID предметов в слотах */
    Relic relic;                       /* активный талисман */
    Stats stats;
} Player;

Player* createPlayer(void);
void freePlayer(Player* p);
void printPlayerCard(Player* p, char itemNames[][MAX_NAME_LEN], int day, int hour);
void printPlayerHUD(Player* p, int floor, int day, int hour);
void printPlayerStats(Player* p);

void updateRelicName(Relic* r);
const char* relicDescription(RelicType type);

void resetStats(Stats* s);

#endif // PLAYER_H
