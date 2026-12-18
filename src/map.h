#ifndef MAP_H
#define MAP_H

#include "player.h"

/* ======================= КОНСТАНТЫ КАРТЫ ======================= */
#define MAP_MIN_SIZE      5
#define MAP_MAX_SIZE      30
#define OBSTACLE_MIN_PCT  15
#define OBSTACLE_MAX_PCT  30

#define GOLD_PER_FLOOR    10    /* золото за этаж = GOLD_PER_FLOOR * этаж */
#define RELIC_FIND_CHANCE 20    /* шанс найти реликвию при переходе, %   */
#define RELIC_SELL_PRICE  25    /* цена продажи реликвии                 */
#define STEP_STAMINA      1     /* обычный расход стамины за шаг         */
#define FLOOR_STAMINA     5     /* расход стамины за смену этажа         */
#define FLOOR_TIME_HOURS  1     /* часов за смену этажа                  */

#define FLOOR        '.'
#define WALL         '#'
#define HERO         '@'
#define DOWN_STAIRS  'D'
#define UP_STAIRS    'U'
#define TREE         'T'
#define ROCK         'R'
#define MIRROR_WALL  '|'
#define MIRROR_WALL_H '-'
#define SWITCH       'S'

/* ======================= ПЕРЕЧИСЛЕНИЯ ======================= */

/* Направление движения */
typedef enum {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_QUIT,
    DIR_OTHER
} Direction;

/* ======================= СТРУКТУРА КАРТЫ ======================= */
typedef struct {
    char** cells;
    int width, height;
    int hero_x, hero_y;
    int mirror_active;
    int mirror_vertical;
    int mirror_pos;
    int d_x, d_y;
    int u_x, u_y;
    int has_d, has_u;
} Map;

/* ======================= ПРОТОТИПЫ ======================= */

Map* createMap(int w, int h);
void freeMap(Map* m);

void generateFloor(Map* m, int floor_num);
void buildMirror(Map* m);
void removeMirror(Map* m);
void printMap(Map* m, Player* p, int floor_num);

int  canEnter(Map* m, int nx, int ny);
int  heroOnDownStairs(Map* m);

/* Результат хода */
typedef enum {
    MOVE_OK = 0,
    MOVE_BLOCKED,
    MOVE_UPSTAIRS,      /* переход на новый этаж */
    MOVE_SWITCH         /* наступил на переключатель */
} MoveResult;

MoveResult tryMove(Map* m, int dx, int dy);

/* Главная функция приключения */
void adventure(Player* p, char itemNames[][MAX_NAME_LEN],
    int* day, int* hour);

#endif // MAP_H
