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
    m->entities = NULL;
    return m;
}

void freeMap(Map* m)
{
    if (!m) return;
    if (m->entities)
    {
        freeEntities(m->entities);
        m->entities = NULL;
    }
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
        if (floor_num % BOSS_EVERY_N_FLOOR == 0)
        {
            /* ставим X на клетки D и U */
            if (m->has_d) m->cells[m->d_y][m->d_x] = CELL_GRILLE;
            if (m->has_u) m->cells[m->u_y][m->u_x] = CELL_GRILLE;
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
            {
                putchar(HERO);
                continue;
            }
            Entity* e = findEntityAt(m->entities, x, y);
            if (e)
            {
                putchar(e->symbol);
                continue;
            }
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
    if (c == WALL) return 0;
    if (c == CELL_GRILLE) return 0;  /* решётка непроходима */
    if (m->mirror_active)
    {
        if (m->mirror_vertical) { if (nx >= m->mirror_pos) return 0; }
        else { if (ny >= m->mirror_pos) return 0; }
    }
    return 1;
}

void openGrille(Map* m)
{
    if (!m) return;
    if (m->has_d && m->cells[m->d_y][m->d_x] == CELL_GRILLE)
        m->cells[m->d_y][m->d_x] = DOWN_STAIRS;
    if (m->has_u && m->cells[m->u_y][m->u_x] == CELL_GRILLE)
        m->cells[m->u_y][m->u_x] = UP_STAIRS;
}

int heroOnDownStairs(Map* m)
{
    if (!m->has_d) return 0;
    if (m->hero_x != m->d_x || m->hero_y != m->d_y) return 0;
    /* если решётка ещё стоит — выйти нельзя */
    if (m->cells[m->d_y][m->d_x] == CELL_GRILLE) return 0;
    return 1;
}

MoveResult tryMove(Map* m, int dx, int dy)
{
    int nx = m->hero_x + dx;
    int ny = m->hero_y + dy;

    /* 1. Если в клетке есть живая сущность — взаимодействие */
    Entity* e = findEntityAt(m->entities, nx, ny);
    if (e)
        return MOVE_INTERACT;

    /* 2. Проверяем проходимость статичной карты */
    if (!canEnter(m, nx, ny)) return MOVE_BLOCKED;

    char target = m->cells[ny][nx];

    if (target == SWITCH)
    {
        removeMirror(m);
        m->cells[ny][nx] = FLOOR; /* стираем S с карты, клетка становится полом */
        m->hero_x = nx;
        m->hero_y = ny;
        return MOVE_SWITCH;
    }

    m->hero_x = nx; m->hero_y = ny;

    if (m->has_u && nx == m->u_x && ny == m->u_y &&
        m->cells[ny][nx] != CELL_GRILLE)
        return MOVE_UPSTAIRS;

    return MOVE_OK;
}

/* Найти реликвию*/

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

static void updatePlayTime(Player* p, time_t* last_tick)
{
    time_t now = time(NULL);
    if (last_tick && *last_tick != 0)
        p->stats.total_play_seconds += (long)difftime(now, *last_tick);
    if (last_tick) *last_tick = now;
}

void adventure(Player* p, char itemNames[][MAX_NAME_LEN],
    int* day, int* hour)
{
    if (!p) { printf("[!] Персонаж не создан.\n"); return; }
    if (p->stamina <= 0)
    {
        printf("[!] Выносливость 0 — отдохни.\n"); return;
    }
    if (*hour == 2)
    {
        printf("[!] 02:00 ночи — пора спать.\n"); return;
    }

    time_t last_tick = time(NULL);
    time_t floor_start = last_tick;

    int floor_num = 1;
    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    Map* m = createMap(w, h);
    if (!m) { printf("[!] Нет памяти\n"); return; }

    generateFloor(m, floor_num);
    m->entities = generateEntities(w, h, m->cells, floor_num,
        m->hero_x, m->hero_y,
        m->d_x, m->d_y, m->u_x, m->u_y,
        m->mirror_active, m->mirror_vertical,
        m->mirror_pos);

    if (m->mirror_active) mirrorEntities(m->entities, m->width, m->height, m->mirror_vertical, m->mirror_pos);

    char event[256] = "Начало похода.";
    int collected_resources = 0;
    int killed_monsters = 0;
    int start_day = *day;
    int start_hour = *hour;

    while (1)
    {
        /* Render */
        drawEntities(m->entities, m->cells);
        printMap(m, p, floor_num);
        printf("Последнее событие: %s\n", event);

        /* обморок */
        if (p->stamina <= 0 || p->hp <= 0 || *hour == 2)
        {
            int penalty = p->gold / 2;
            p->gold -= penalty;
            printf("\n>>> Герой падает без сил! -%d золота. Домой...\n",
                penalty);
            
            writeAdventureReport(start_day, floor_num,
                collected_resources,
                killed_monsters, 0);

            updatePlayTime(p, &last_tick);
            
            freeMap(m);
            *day = start_day + 1;
            *hour = 8;
            p->hp = p->max_hp;
            p->stamina = p->max_stamina;
            return;
        }

        /* Input */
        char c = readCommand();
        if (c == 0) continue;

        int dx = 0, dy = 0;
        Direction dir = DIR_OTHER;
        switch (c)
        {
        case 'w': case 'W': dy = -1; dir = DIR_UP;    break;
        case 's': case 'S': dy = 1; dir = DIR_DOWN;  break;
        case 'a': case 'A': dx = -1; dir = DIR_LEFT;  break;
        case 'd': case 'D': dx = 1; dir = DIR_RIGHT; break;
        case 'q': case 'Q': dir = DIR_QUIT; break;
        default:
            strcpy(event, "Неверная клавиша.");
            continue;
        }

        if (dir == DIR_QUIT)
        {
            if (heroOnDownStairs(m))
            {
                printf("\n>>> Возвращаешься домой...\n");
                writeAdventureReport(start_day, floor_num,
                    collected_resources,
                    killed_monsters, 1);

                updatePlayTime(p, &last_tick);
                freeMap(m);
                return;
            }
            strcpy(event, "Здесь нет выхода (нужна D без решётки).");
            continue;
        }

        /* Update */
        int old_monsters = killed_monsters;

        MoveResult r = tryMove(m, dx, dy);

        if (r == MOVE_BLOCKED)
        {
            if (m->cells[m->hero_y + dy][m->hero_x + dx] == CELL_GRILLE)
                strcpy(event, "Решётка! Победи Босса.");
            else
                strcpy(event, "Стена.");
            continue;
        }

        if (r == MOVE_INTERACT)
        {
            int tx = m->hero_x + dx;
            int ty = m->hero_y + dy;
            Entity* e = findEntityAt(m->entities, tx, ty);
        
            p->stamina -= INTERACT_STAMINA;
            if (p->stamina < 0) p->stamina = 0;
        
            int was_alive = e->is_alive;
            int was_heal = (e->type == ENT_HEAL);
            interactWithEntity(m->entities, e, p, floor_num, itemNames, event);
        
            /* аптечка: герой шагает на клетку и подбирает */
            if (was_heal && was_alive && !e->is_alive)
            {
                m->cells[ty][tx] = CELL_EMPTY;
                m->hero_x = tx;
                m->hero_y = ty;
                p->stats.total_steps++;          /* <-- шаг на аптечку */
                p->stats.heals_collected++;      /* <-- +1 аптечка */
                continue;
            }
        
            /* дерево/камень: герой остаётся на месте */
            if ((e->type == ENT_TREE || e->type == ENT_ROCK) &&
                was_alive && !e->is_alive)
            {
                collected_resources++;
                p->stats.resources_collected++;  /* <-- +1 ресурс */
                m->cells[ty][tx] = CELL_EMPTY;
            }
        
            /* монстр/босс: если убит — убираем */
            if ((e->type == ENT_MONSTER || e->type == ENT_BOSS) &&
                was_alive && !e->is_alive)
            {
                killed_monsters++;
                p->stats.monsters_killed++;      /* <-- +1 монстр */
                m->cells[ty][tx] = CELL_EMPTY;
                if (e->is_boss)
                {
                    openGrille(m);
                    strcat(event, " Решётка открыта!");
                }
            }
            continue;
        }
        
        /* обычный ход */
        p->stamina -= STEP_STAMINA;
        if (p->stamina < 0) p->stamina = 0;
        
        p->stats.total_steps++;   /* <-- обычный шаг: MOVE_OK / MOVE_SWITCH / MOVE_UPSTAIRS */
        
        if (r == MOVE_SWITCH)
            strcpy(event, "Переключатель! Зеркало исчезло.");
        
        if (r == MOVE_UPSTAIRS)
        {
            int reward = GOLD_PER_FLOOR * floor_num;
            p->gold += reward;
            (*hour)++;
            if (*hour >= 24) { *hour %= 24; (*day)++; }
            p->stamina -= FLOOR_STAMINA;
            if (p->stamina < 0) p->stamina = 0;
        
            /* --- время этажа и рекорд скорости --- */
            long elapsed = (long)difftime(time(NULL), floor_start);
            if (p->stats.best_floor_time_sec == 0 ||
                elapsed < p->stats.best_floor_time_sec)
                p->stats.best_floor_time_sec = (int)elapsed;
        
            updatePlayTime(p, &last_tick);
            floor_start = time(NULL);
        
            /* --- рекорд глубины --- */
            if (floor_num > p->stats.max_floor_reached)
                p->stats.max_floor_reached = floor_num;
        
            sprintf(event, "Этаж %d! +%d золота.", floor_num + 1, reward);
        
            floor_num++;
            freeMap(m);
            int nw = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
            int nh = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
            m = createMap(nw, nh);
            if (!m) { printf("[!] Нет памяти\n"); return; }
            generateFloor(m, floor_num);
            m->entities = generateEntities(nw, nh, m->cells, floor_num,
                m->hero_x, m->hero_y,
                m->d_x, m->d_y, m->u_x, m->u_y,
                m->mirror_active,
                m->mirror_vertical,
                m->mirror_pos);
        
            /* при переходе на новый этаж, если зеркало активное — зеркальные сущности */
            if (m->mirror_active)
                mirrorEntities(m->entities, m->width, m->height,
                    m->mirror_vertical, m->mirror_pos);
        
            /* реликвия из лабы 5 */
            tryFindRelic(p);
        }
        (void)old_monsters;
    }
}
