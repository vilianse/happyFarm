#ifndef ENTITY_H
#define ENTITY_H

#include "utils.h"
#include "player.h"

// КОНСТАНТЫ СУЩНОСТЕЙ
#define ENT_DENSITY_PCT      20     /* % клеток карты под сущности       */
#define TREE_HP              10     /* прочность дерева на 1 этаже       */
#define ROCK_HP              15     /* прочность камня на 1 этаже        */
#define HEAL_HP_BONUS        20     /* сколько HP лечит "+"              */
#define HEAL_STAMINA_BONUS   15     /* сколько стамины даёт "+"          */
#define MONSTER_HP           15     /* здоровье обычного монстра         */
#define MONSTER_ATTACK       4      /* атака обычного монстра            */
#define MONSTER_DEFENSE      1      /* защита обычного монстра           */
#define MONSTER_GOLD         10     /* золото за монстра (базово)        */
#define MONSTER_LOOT_CHANCE  30     /* % шанс трофея с монстра           */

#define SCALE_HP             1.15   /* множитель hp за этаж              */
#define SCALE_ATK            1.10   /* множитель атаки за этаж           */
#define SCALE_DEF            1.05   /* множитель защиты за этаж          */

#define BOSS_EVERY_N_FLOOR   3      /* босс на каждом 3-м этаже          */
#define BOSS_MULTIPLIER      3      /* характеристики босса ×3           */
#define BOSS_GOLD            50     /* золото за босса (базово)          */
#define BOSS_LOOT_ID         8      /* ID гарантированного трофея (Мясо) */

#define INTERACT_STAMINA     2      /* стоимость активного действия      */
#define MIN_DAMAGE           1      /* минимальный урон                  */

#define RESOURCE_CELLS_MIN   8      /* минимум ресурсов на карте         */
#define MONSTER_CELLS_MIN    2      /* минимум монстров на карте         */
#define HEAL_CELLS_MIN       1      /* минимум аптечек на карте          */

#define CELL_EMPTY           '.'
#define CELL_TREE            'T'
#define CELL_ROCK            'R'
#define CELL_HEAL            '+'
#define CELL_MONSTER         'M'
#define CELL_BOSS            'B'
#define CELL_GRILLE          'X'

// Перечисление
typedef enum {
    ENT_NONE = 0,
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_BOSS
} EntityType;

// Структура сущности
typedef struct {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int gold_reward;
    int is_alive;
    int is_boss;
} Entity;

/* Массив сущностей этажа */
typedef struct {
    Entity* items;
    int count;
} EntityList;

// Прототипы

EntityList* generateEntities(int map_w, int map_h,
    char** cells,
    int floor_num,
    int safe_x, int safe_y,
    int d_x, int d_y,
    int u_x, int u_y,
    int has_mirror, int mirror_vertical,
    int mirror_pos);

void freeEntities(EntityList* list);
void mirrorEntities(EntityList* list, int map_w, int map_h, int mirror_vertical, int mirror_pos);

/* найти живую сущность в клетке (x, y) */
Entity* findEntityAt(EntityList* list, int x, int y);

/* найти босса */
Entity* findBoss(EntityList* list);

/* нарисовать сущности поверх карты */
void drawEntities(EntityList* list, char** cells);

/* взаимодействие: возвращает текст в event */
void interactWithEntity(EntityList* list, Entity* e,
    Player* p, int floor_num,
    char itemNames[][MAX_NAME_LEN],
    char* event);

/* бой: герой бьёт монстра, монстр отвечает */
void fightMonster(Entity* mon, Player* p,
    char itemNames[][MAX_NAME_LEN],
    char* event);

#endif // ENTITY_H
