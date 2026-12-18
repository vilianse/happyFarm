#define _CRT_SECURE_NO_WARNINGS
#include "entity.h"
#include <math.h>

static int scaleStat(int base, double mul, int floor_num)
{
    double v = base * pow(mul, floor_num - 1);
    return (int)(v + 0.5);
}

static int calcDamage(int attack, int defense)
{
    int dmg = attack - defense / 2;
    return dmg < MIN_DAMAGE ? MIN_DAMAGE : dmg;
}

static int isCellFreeForEntity(char** cells, int x, int y)
{
    return cells[y][x] == CELL_EMPTY;
}

EntityList* generateEntities(int map_w, int map_h,
    char** cells,
    int floor_num,
    int safe_x, int safe_y,
    int d_x, int d_y,
    int u_x, int u_y,
    int has_mirror, int mirror_vertical,
    int mirror_pos)
{
    int area = (map_w - 2) * (map_h - 2);
    int total = area * ENT_DENSITY_PCT / 100;
    if (total < RESOURCE_CELLS_MIN + MONSTER_CELLS_MIN + HEAL_CELLS_MIN)
        total = RESOURCE_CELLS_MIN + MONSTER_CELLS_MIN + HEAL_CELLS_MIN;

    EntityList* list = (EntityList*)malloc(sizeof(EntityList));
    if (!list) return NULL;
    list->items = (Entity*)calloc(total, sizeof(Entity));
    if (!list->items) { free(list); return NULL; }
    list->count = 0;

    int placed_tree = 0, placed_rock = 0, placed_mon = 0, placed_heal = 0;

    /* --- ресурсы и аптечки --- */
    for (int attempt = 0; attempt < total * 30 && list->count < total; attempt++)
    {
        int x, y;
        if (has_mirror && mirror_vertical)
        {
            x = 1 + rand() % (mirror_pos - 1);
            y = 1 + rand() % (map_h - 2);
        }
        else if (has_mirror && !mirror_vertical)
        {
            x = 1 + rand() % (map_w - 2);
            y = 1 + rand() % (mirror_pos - 1);
        }
        else
        {
            x = 1 + rand() % (map_w - 2);
            y = 1 + rand() % (map_h - 2);
        }

        if (!isCellFreeForEntity(cells, x, y)) continue;
        if (x == safe_x && y == safe_y) continue;
        if (x == d_x && y == d_y) continue;
        if (x == u_x && y == u_y) continue;

        Entity e;
        memset(&e, 0, sizeof(e));
        e.x = x; e.y = y; e.is_alive = 1;

        int roll = rand() % 100;
        if (roll < 45)
        {
            /* дерево */
            e.type = ENT_TREE;
            e.symbol = CELL_TREE;
            e.max_hp = scaleStat(TREE_HP, SCALE_HP, floor_num);
            e.hp = e.max_hp;
            e.drop_item_id = 1;  /* Дерево */
            placed_tree++;
        }
        else if (roll < 85)
        {
            /* камень */
            e.type = ENT_ROCK;
            e.symbol = CELL_ROCK;
            e.max_hp = scaleStat(ROCK_HP, SCALE_HP, floor_num);
            e.hp = e.max_hp;
            e.drop_item_id = 2;  /* Камень */
            placed_rock++;
        }
        else
        {
            /* аптечка */
            e.type = ENT_HEAL;
            e.symbol = CELL_HEAL;
            e.hp = 1; e.max_hp = 1;
            placed_heal++;
        }
        list->items[list->count++] = e;
        cells[y][x] = e.symbol;
    }

    /* --- монстры --- */
    for (int attempt = 0; attempt < 2000 && placed_mon < MONSTER_CELLS_MIN; attempt++)
    {
        int x = 1 + rand() % (map_w - 2);
        int y = 1 + rand() % (map_h - 2);
        if (!isCellFreeForEntity(cells, x, y)) continue;
        if (x == safe_x && y == safe_y) continue;
        if (x == d_x && y == d_y) continue;
        if (x == u_x && y == u_y) continue;
        if (has_mirror && mirror_vertical && x >= mirror_pos) continue;
        if (has_mirror && !mirror_vertical && y >= mirror_pos) continue;

        if (list->count >= total) break;

        Entity e;
        memset(&e, 0, sizeof(e));
        e.type = ENT_MONSTER;
        e.symbol = CELL_MONSTER;
        e.x = x; e.y = y;
        e.max_hp = scaleStat(MONSTER_HP, SCALE_HP, floor_num);
        e.hp = e.max_hp;
        e.attack = scaleStat(MONSTER_ATTACK, SCALE_ATK, floor_num);
        e.defense = scaleStat(MONSTER_DEFENSE, SCALE_DEF, floor_num);
        e.gold_reward = MONSTER_GOLD * floor_num;
        e.is_alive = 1;
        list->items[list->count++] = e;
        cells[y][x] = e.symbol;
        placed_mon++;
    }

    /* --- БОСС на каждом 3-м этаже --- */
    if (floor_num % BOSS_EVERY_N_FLOOR == 0)
    {
        for (int attempt = 0; attempt < 3000; attempt++)
        {
            int x, y;
            if (has_mirror && mirror_vertical)
            {
                x = 1 + rand() % (mirror_pos - 1);
                y = 1 + rand() % (map_h - 2);
            }
            else if (has_mirror && !mirror_vertical)
            {
                x = 1 + rand() % (map_w - 2);
                y = 1 + rand() % (mirror_pos - 1);
            }
            else
            {
                x = 1 + rand() % (map_w - 2);
                y = 1 + rand() % (map_h - 2);
            }
            if (!isCellFreeForEntity(cells, x, y)) continue;
            if (x == safe_x && y == safe_y) continue;
            if (x == d_x && y == d_y) continue;
            if (x == u_x && y == u_y) continue;

            /* расширяем массив на 1 */
            Entity* grown = (Entity*)realloc(list->items,
                (list->count + 1) * sizeof(Entity));
            if (!grown) break;
            list->items = grown;

            Entity e;
            memset(&e, 0, sizeof(e));
            e.type = ENT_BOSS;
            e.symbol = CELL_BOSS;
            e.x = x; e.y = y;
            e.max_hp = scaleStat(MONSTER_HP * 2, SCALE_HP, floor_num);
            e.hp = e.max_hp;
            e.attack = scaleStat(MONSTER_ATTACK * 2, SCALE_ATK, floor_num);
            e.defense = scaleStat(MONSTER_DEFENSE * 1, SCALE_DEF, floor_num);
            e.gold_reward = BOSS_GOLD * floor_num;
            e.drop_item_id = BOSS_LOOT_ID;
            e.is_alive = 1;
            e.is_boss = 1;
            list->items[list->count++] = e;
            cells[y][x] = e.symbol;
            break;
        }
    }

    return list;
}

void mirrorEntities(EntityList* list, int map_w, int map_h,
    int mirror_vertical, int mirror_pos)
{
    if (!list) return;
    int original_count = list->count;

    for (int i = 0; i < original_count; i++)
    {
        Entity src = list->items[i];
        if (!src.is_alive) continue;
        /* в первой половине? */
        if (mirror_vertical)
        {
            if (src.x >= mirror_pos) continue;
        }
        else
        {
            if (src.y >= mirror_pos) continue;
        }

        int mx = src.x, my = src.y;
        if (mirror_vertical) mx = 2 * mirror_pos - src.x;
        else                 my = 2 * mirror_pos - src.y;

        if (mx <= 0 || my <= 0 || mx >= map_w - 1 || my >= map_h - 1)
            continue;

        /* не дублируем D/U/S/героя и не дублируем то, что уже есть */
        if (findEntityAt(list, mx, my)) continue;

        Entity copy = src;
        copy.x = mx;
        copy.y = my;
        copy.hp = copy.max_hp;  /* полное HP */

        Entity* grown = (Entity*)realloc(list->items,
            (list->count + 1) * sizeof(Entity));
        if (!grown) break;
        list->items = grown;
        list->items[list->count++] = copy;
    }
}

void freeEntities(EntityList* list)
{
    if (!list) return;
    if (list->items)
        printf("Память массива сущностей по адресу %p освобождена\n",
            (void*)list->items);
    free(list->items);
    free(list);
}

Entity* findEntityAt(EntityList* list, int x, int y)
{
    if (!list) return NULL;
    for (int i = 0; i < list->count; i++)
        if (list->items[i].is_alive &&
            list->items[i].x == x && list->items[i].y == y)
            return &list->items[i];
    return NULL;
}

Entity* findBoss(EntityList* list)
{
    if (!list) return NULL;
    for (int i = 0; i < list->count; i++)
        if (list->items[i].is_alive && list->items[i].is_boss)
            return &list->items[i];
    return NULL;
}

void drawEntities(EntityList* list, char** cells)
{
    if (!list) return;
    for (int i = 0; i < list->count; i++)
    {
        if (!list->items[i].is_alive) continue;
        cells[list->items[i].y][list->items[i].x] = list->items[i].symbol;
    }
}

// Взаимодействие

static void addToInventory(Player* p, int itemId,
    char itemNames[][MAX_NAME_LEN], char* event)
{
    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (p->inventory[i] == 0)
        {
            p->inventory[i] = itemId;
            sprintf(event, "Получено: %s!", itemNames[itemId]);
            return;
        }
    }
    sprintf(event, "Рюкзак полон! %s потерян.", itemNames[itemId]);
}

void fightMonster(Entity* mon, Player* p,
    char itemNames[][MAX_NAME_LEN],
    char* event)
{
    /* удар героя */
    int dmg = calcDamage(p->attack, mon->defense);
    mon->hp -= dmg;
    if (dmg > p->stats.max_damage_dealt)
    p->stats.max_damage_dealt = dmg;       /* новый рекорд урона */
    
    sprintf(event, "Ты ударил %s на %d (у него %d HP).",
        mon->is_boss ? "БОССА" : "монстра",
        dmg, mon->hp < 0 ? 0 : mon->hp);

    if (mon->hp <= 0)
    {
        mon->is_alive = 0;
        p->gold += mon->gold_reward;
        p->stats.monsters_killed++;              /* +1 монстр */
        char buf[128];
        sprintf(buf, " %s повержен! +%d золота.",
            mon->is_boss ? "БОСС" : "Монстр",
            mon->gold_reward);
        strcat(event, buf);

        /* трофей */
        if (mon->is_boss)
        {
            char inv[128];
            addToInventory(p, mon->drop_item_id, itemNames, inv);
            strcat(event, " ");
            strcat(event, inv);
        }
        else if (rand() % 100 < MONSTER_LOOT_CHANCE)
        {
            int loot = 1 + rand() % 9;
            char inv[128];
            addToInventory(p, loot, itemNames, inv);
            strcat(event, " ");
            strcat(event, inv);
        }
        return;
    }

    /* ответ монстра */
    int back = calcDamage(mon->attack, p->defense);
    p->hp -= back;
    if (back > p->stats.max_damage_taken)
    p->stats.max_damage_taken = back;       /* новый рекорд полученного */
    
    char buf[128];
    sprintf(buf, " %s бьёт в ответ на %d (HP: %d).",
        mon->is_boss ? "БОСС" : "Монстр", back, p->hp < 0 ? 0 : p->hp);
    strcat(event, buf);
}

void interactWithEntity(EntityList* list, Entity* e,
    Player* p, int floor_num,
    char itemNames[][MAX_NAME_LEN],
    char* event)
{
    (void)list; (void)floor_num;

    switch (e->type)
    {
    case ENT_TREE:
    case ENT_ROCK:
    {
        int dmg = calcDamage(p->attack, 0);
        e->hp -= dmg;
        if (e->hp <= 0)
        {
            e->is_alive = 0;
            p->stats.resources_collected++;
            char inv[128];
            addToInventory(p, e->drop_item_id, itemNames, inv);
            sprintf(event, "Разрушено (%d урона). %s", dmg, inv);
        }
        else
        {
            sprintf(event, "Удар по %s: -%d (осталось %d HP).",
                e->type == ENT_TREE ? "дереву" : "камню",
                dmg, e->hp);
        }
        break;
    }
    case ENT_HEAL:
    {
        int healed_hp = 0, healed_st = 0;
        if (p->hp < p->max_hp)
        {
            healed_hp = HEAL_HP_BONUS;
            if (p->hp + healed_hp > p->max_hp)
                healed_hp = p->max_hp - p->hp;
            p->hp += healed_hp;
        }
        if (p->stamina < p->max_stamina)
        {
            healed_st = HEAL_STAMINA_BONUS;
            if (p->stamina + healed_st > p->max_stamina)
                healed_st = p->max_stamina - p->stamina;
            p->stamina += healed_st;
        }
        e->is_alive = 0;
        p->stats.heals_collected++;
        sprintf(event, "Аптечка: +%d HP, +%d выносливости.",
            healed_hp, healed_st);
        break;
    }
    case ENT_MONSTER:
    case ENT_BOSS:
    {
        fightMonster(e, p, itemNames, event);
        break;
    }
    default:
        sprintf(event, "...");
        break;
    }
}
