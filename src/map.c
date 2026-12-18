#define _CRT_SECURE_NO_WARNINGS
#include "map.h"
#include <time.h>

Map* createMap(int w, int h)
{
    Map* m = (Map*)malloc(sizeof(Map));
    if (!m) return NULL;
    m->width = w;
    m->height = h;

    m->cells = (char**)malloc(h * sizeof(char*));
    if (!m->cells) { free(m); return NULL; }
    for (int i = 0; i < h; i++)
    {
        m->cells[i] = (char*)malloc(w * sizeof(char));
        if (!m->cells[i])
        {
            for (int k = 0; k < i; k++) free(m->cells[k]);
            free(m->cells); free(m);
            return NULL;
        }
    }

    m->hero_x = 0; m->hero_y = 0;
    m->mirror_active = 0;
    m->mirror_vertical = 1;
    m->mirror_pos = 0;
    m->d_x = m->d_y = -1;
    m->u_x = m->u_y = -1;
    m->has_d = 0;
    m->has_u = 0;
    return m;
}

void freeMap(Map* m)
{
    if (!m) return;
    for (int i = 0; i < m->height; i++)
        free(m->cells[i]);
    free(m->cells);
    printf("Память структуры по адресу %p освобождена\n", (void*)m);
    free(m);
}

void buildMirror(Map* m)
{
    int vertical = (m->width >= m->height) ? 1 : 0;
    m->mirror_vertical = vertical;
    m->mirror_active = 1;

    if (vertical)
    {
        int mid = m->width / 2;
        m->mirror_pos = mid;
        for (int y = 0; y < m->height; y++)
            m->cells[y][mid] = MIRROR_WALL;
        for (int y = 0; y < m->height; y++)
            for (int x = 1; x < mid; x++)
            {
                int mx = 2 * mid - x;
                if (mx < m->width - 1)
                {
                    char c = m->cells[y][x];
                    if (c == TREE || c == ROCK || c == WALL)
                        m->cells[y][mx] = c;
                }
            }
    }
    else
    {
        int mid = m->height / 2;
        m->mirror_pos = mid;
        for (int x = 0; x < m->width; x++)
            m->cells[mid][x] = MIRROR_WALL_H;
        for (int x = 0; x < m->width; x++)
            for (int y = 1; y < mid; y++)
            {
                int my = 2 * mid - y;
                if (my < m->height - 1)
                {
                    char c = m->cells[y][x];
                    if (c == TREE || c == ROCK || c == WALL)
                        m->cells[my][x] = c;
                }
            }
    }
}

void removeMirror(Map* m)
{
    if (!m->mirror_active) return;
    if (m->mirror_vertical)
    {
        for (int y = 0; y < m->height; y++)
            if (m->cells[y][m->mirror_pos] == MIRROR_WALL)
                m->cells[y][m->mirror_pos] = FLOOR;
    }
    else
    {
        for (int x = 0; x < m->width; x++)
            if (m->cells[m->mirror_pos][x] == MIRROR_WALL_H)
                m->cells[m->mirror_pos][x] = FLOOR;
    }
    m->mirror_active = 0;
}

void generateFloor(Map* m, int floor_num)
{
    for (int y = 0; y < m->height; y++)
        for (int x = 0; x < m->width; x++)
        {
            if (x == 0 || y == 0 || x == m->width - 1 || y == m->height - 1)
                m->cells[y][x] = WALL;
            else
                m->cells[y][x] = FLOOR;
        }

    int obs_pct = OBSTACLE_MIN_PCT +
        rand() % (OBSTACLE_MAX_PCT - OBSTACLE_MIN_PCT + 1);
    for (int y = 1; y < m->height - 1; y++)
        for (int x = 1; x < m->width - 1; x++)
            if (rand() % 100 < obs_pct)
                m->cells[y][x] = (rand() % 2) ? TREE : ROCK;

    buildMirror(m);

    int sx = 1, sy = 1;
    int tries = 0;
    do {
        if (m->mirror_vertical)
        {
            sx = 1 + rand() % (m->mirror_pos - 1);
            sy = 1 + rand() % (m->height - 2);
        }
        else
        {
            sx = 1 + rand() % (m->width - 2);
            sy = 1 + rand() % (m->mirror_pos - 1);
        }
        tries++;
    } while (m->cells[sy][sx] != FLOOR && tries < 1000);
    m->hero_x = sx;
    m->hero_y = sy;

    m->d_x = sx; m->d_y = sy;
    m->has_d = 1;
    m->cells[sy][sx] = DOWN_STAIRS;

    m->has_u = 0; m->u_x = -1; m->u_y = -1;
    int placed_u = 0;
    for (int attempt = 0; attempt < 2000 && !placed_u; attempt++)
    {
        int ux, uy;
        if (m->mirror_vertical)
        {
            ux = 1 + rand() % (m->mirror_pos - 1);
            uy = 1 + rand() % (m->height - 2);
        }
        else
        {
            ux = 1 + rand() % (m->width - 2);
            uy = 1 + rand() % (m->mirror_pos - 1);
        }
        if (m->cells[uy][ux] == FLOOR &&
            !(ux == m->d_x && uy == m->d_y))
        {
            m->cells[uy][ux] = UP_STAIRS;
            m->u_x = ux; m->u_y = uy;
            m->has_u = 1;
            placed_u = 1;
        }
    }

    int placed_s = 0;
    for (int attempt = 0; attempt < 2000 && !placed_s; attempt++)
    {
        int sx2, sy2;
        if (m->mirror_vertical)
        {
            sx2 = 1 + rand() % (m->mirror_pos - 1);
            sy2 = 1 + rand() % (m->height - 2);
        }
        else
        {
            sx2 = 1 + rand() % (m->width - 2);
            sy2 = 1 + rand() % (m->mirror_pos - 1);
        }
        if (m->cells[sy2][sx2] == FLOOR &&
            !(sx2 == m->d_x && sy2 == m->d_y) &&
            !(sx2 == m->u_x && sy2 == m->u_y))
        {
            m->cells[sy2][sx2] = SWITCH;
            placed_s = 1;
        }
    }
    (void)floor_num;
}

void printMap(Map* m, Player* p, int floor_num)
{
    system("cls");
    printf("=== Башня, этаж: %d ===\n", floor_num);
    printPlayerHUD(p, floor_num, 0, 0);
    if (m->mirror_active)
        printf("Зеркало активно. Найди переключатель S.\n");
    else
        printf("Зеркало разрушено.\n");

    for (int y = 0; y < m->height; y++)
    {
        for (int x = 0; x < m->width; x++)
        {
            if (x == m->hero_x && y == m->hero_y)
                putchar(HERO);
            else
                putchar(m->cells[y][x]);
        }
        putchar('\n');
    }
    printf("W/A/S/D — ход, Q — домой (на D)\n");
}

int canEnter(Map* m, int nx, int ny)
{
    if (nx <= 0 || ny <= 0 || nx >= m->width - 1 || ny >= m->height - 1)
        return 0;
    char c = m->cells[ny][nx];
    if (c == WALL || c == TREE || c == ROCK) return 0;
    if (m->mirror_active)
    {
        if (m->mirror_vertical) { if (nx >= m->mirror_pos) return 0; }
        else { if (ny >= m->mirror_pos) return 0; }
    }
    return 1;
}

int heroOnDownStairs(Map* m)
{
    return m->has_d && m->hero_x == m->d_x && m->hero_y == m->d_y;
}

MoveResult tryMove(Map* m, int dx, int dy)
{
    int nx = m->hero_x + dx;
    int ny = m->hero_y + dy;

    if (!canEnter(m, nx, ny)) return MOVE_BLOCKED;

    char target = m->cells[ny][nx];

    if (target == SWITCH)
    {
        removeMirror(m);
        m->hero_x = nx; m->hero_y = ny;
        return MOVE_SWITCH;
    }

    m->hero_x = nx; m->hero_y = ny;

    if (m->has_u && nx == m->u_x && ny == m->u_y)
        return MOVE_UPSTAIRS;

    return MOVE_OK;
}

/* =============== ВСПОМОГАТЕЛЬНОЕ: найти реликвию =============== */

static void tryFindRelic(Player* p)
{
    if (rand() % 100 >= RELIC_FIND_CHANCE) return;

    RelicType types[3] = {
        RELIC_GREED_RING, RELIC_SPEED_BOOTS, RELIC_TROLL_STONE
    };
    Relic found;
    found.type = types[rand() % 3];
    updateRelicName(&found);

    printf("\n>>> Найден амулет: %s (%s)!\n",
        found.name, relicDescription(found.type));
    printf("    [1] Надеть (старая реликвия пропадёт)\n");
    printf("    [2] Продать за %d золота\n", RELIC_SELL_PRICE);

    int choice = readInt();
    if (choice == 1)
    {
        p->relic = found;
        printf(">>> Ты надел %s.\n", p->relic.name);
    }
    else
    {
        p->gold += RELIC_SELL_PRICE;
        printf(">>> Ты продал %s за %d золота.\n",
            found.name, RELIC_SELL_PRICE);
    }
}

/* =============== ГЛАВНАЯ ФУНКЦИЯ ПРИКЛЮЧЕНИЯ =============== */

void adventure(Player* p, char itemNames[][MAX_NAME_LEN],
    int* day, int* hour)
{
    /* допуск */
    if (!p) { printf("[!] Персонаж не создан.\n"); return; }
    if (p->stamina <= 0)
    {
        printf("[!] Выносливость 0 — сначала отдохни.\n");
        return;
    }
    if (*hour == 2)
    {
        printf("[!] 02:00 ночи — пора спать.\n");
        return;
    }

    int floor_num = 1;
    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    Map* m = createMap(w, h);
    if (!m) { printf("[!] Не удалось выделить память под карту\n"); return; }

    generateFloor(m, floor_num);

    while (1)
    {
        printMap(m, p, floor_num);

        /* проверки на обморок */
        if (p->stamina <= 0)
        {
            printf("\n>>> Герой падает без сил! Спасательная служба несёт домой...\n");
            int penalty = p->gold / 2;
            p->gold -= penalty;
            printf(">>> За услуги забрали %d золота. Осталось: %d\n",
                penalty, p->gold);
            freeMap(m);
            return;
        }
        if (*hour == 2)
        {
            printf("\n>>> 02:00 ночи! Герой засыпает на ходу...\n");
            int penalty = p->gold / 2;
            p->gold -= penalty;
            printf(">>> За услуги забрали %d золота. Осталось: %d\n",
                penalty, p->gold);
            freeMap(m);
            return;
        }

        char c = readCommand();
        if (c == 0) continue;

        Direction dir = DIR_OTHER;
        int dx = 0, dy = 0;
        switch (c)
        {
        case 'w': case 'W': dy = -1; dir = DIR_UP;    break;
        case 's': case 'S': dy = 1; dir = DIR_DOWN;  break;
        case 'a': case 'A': dx = -1; dir = DIR_LEFT;  break;
        case 'd': case 'D': dx = 1; dir = DIR_RIGHT; break;
        case 'q': case 'Q': dir = DIR_QUIT; break;
        default:
            printf("Неверная клавиша.\n");
            continue;
        }
        (void)dir;

        if (dir == DIR_QUIT)
        {
            if (heroOnDownStairs(m))
            {
                printf("\n>>> Возвращаешься домой...\n");
                freeMap(m);
                return;
            }
            else
            {
                printf("\n>>> Здесь нет выхода вниз (нужна D).\n");
                continue;
            }
        }

        MoveResult r = tryMove(m, dx, dy);

        if (r == MOVE_BLOCKED) continue;

        /* стоимость шага */
        int step_cost = STEP_STAMINA;
        if (p->relic.type == RELIC_GREED_RING) step_cost = 2;
        p->stamina -= step_cost;
        if (p->stamina < 0) p->stamina = 0;

        /* бонус Камня тролля */
        if (p->relic.type == RELIC_TROLL_STONE && p->hp < p->max_hp)
            p->hp += 1;

        /* смена этажа */
        if (r == MOVE_UPSTAIRS)
        {
            printf("\n>>> Поднимаешься на этаж выше...\n");

            /* расход стамины */
            int floor_cost = FLOOR_STAMINA;
            if (p->relic.type == RELIC_SPEED_BOOTS) floor_cost = 1;
            p->stamina -= floor_cost;
            if (p->stamina < 0) p->stamina = 0;

            /* время */
            (*hour) += FLOOR_TIME_HOURS;
            if (*hour >= 24) { (*hour) %= 24; (*day)++; }

            /* награда золотом */
            int reward = GOLD_PER_FLOOR * floor_num;
            if (p->relic.type == RELIC_GREED_RING) reward *= 2;
            p->gold += reward;
            printf(">>> Награда за этаж: +%d золота (всего %d).\n",
                reward, p->gold);

            /* новая карта */
            floor_num++;
            freeMap(m);
            int nw = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
            int nh = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
            m = createMap(nw, nh);
            if (!m) { printf("[!] Не удалось выделить память\n"); return; }
            generateFloor(m, floor_num);

            /* поиск реликвии */
            tryFindRelic(p);
        }
    }
}