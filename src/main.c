#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <time.h>
#include "utils.h"
#include "player.h"
#include "map.h"
#include "save.h"

// Перечисление меню (чтобы все было по красоте, а не какие-то цифорки)
typedef enum {
    MENU_EXIT = 0,
    MENU_CREATE_PLAYER,
    MENU_CARD,
    MENU_CLOCK,
    MENU_WAIT,
    MENU_SLEEP,
    MENU_INVENTORY,
    MENU_SWAP,
    MENU_DROP,
    MENU_CHECK_NEARBY,
    MENU_SEARCH,
    MENU_DIARY,
    MENU_QUESTS,
    MENU_ADVENTURE,
    MENU_SAVE,
    MENU_LOAD,
    MENU_STATS
} MenuItem;

// Состояние мира (день, час и т.д.)
typedef struct {
    int day;
    int hour;
    char itemNames[MAX_ITEMS][MAX_NAME_LEN];
    Player* player;      /* NULL, пока не создан */
} GameState;

static void printMenu(void)
{
    setColor(5);
    printf("====== МЕНЮ ========\n");
    setColor(7);
    printf(" [0] Выход\n");
    printf(" [1] Создать / пересоздать персонажа\n");
    printf(" [2] Карточка персонажа\n");
    printf(" [3] Посмотреть на часы\n");
    printf(" [4] Ждать (промотать время)\n");
    printf(" [5] Лечь спать\n");
    printf(" [6] Посмотреть инвентарь\n");
    printf(" [7] Положить предмет в слот\n");
    printf(" [8] Выбросить предмет\n");
    printf(" [9] Проверка соседних ячеек\n");
    printf(" [10] Поиск предмета по названию\n");
    printf(" [11] Записать дневник\n");
    printf(" [12] Доска объявлений\n");
    printf(" [13] Отправиться в приключение (Башня)\n");
    printf(" [14] Сохранить персонажа\n");
    printf(" [15] Загрузить персонажа\n");
    printf(" [16] Показать статистику\n");
}

static int isNight(int hour) { return hour == 2; }

static void handleCreatePlayer(GameState* gs)
{
    if (gs->player != NULL)
    {
        printf("Персонаж уже создан. Удалить и создать заново? (1 — да, 0 — нет): ");
        int ok = readInt();
        if (ok != 1) return;
        freePlayer(gs->player);
        gs->player = NULL;
    }
    gs->player = createPlayer();
}

static void handleCard(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    printPlayerCard(gs->player, gs->itemNames, gs->day, gs->hour);
}

static void handleClock(GameState* gs)
{
    setColor(10);
    printf("Текущее время: день %d, %02d:00\n", gs->day, gs->hour);
    setColor(7);
}

static void handleWait(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    printf("Сколько часов ждать? (от 1 до 02:00 ночи): ");
    int h = readInt();
    if (h <= 0) { printf("Неверное значение.\n"); return; }

    /* до 02:00 следующей ночи */
    int target = gs->hour + h;
    /* запрет пересекать 02:00 */
    /* «02:00» — это early morning. Простое правило: если проматываем
       через 24 и попадаем в 0..2 — нельзя */
    int h24 = gs->hour;
    for (int i = 0; i < h; i++)
    {
        int next = (h24 + 1) % 24;
        if (next == 2 && i < h - 1)  /* пересечение 02:00 не в конце */
        {
            printf("Нельзя проматывать через 02:00 — пора спать!\n");
            return;
        }
        if (next == 2)
        {
            /* можно дойти ровно до 2:00 */
            gs->hour = 2;
            if (gs->hour < h24) gs->day++;
            return;
        }
        h24 = next;
    }
    gs->hour = target % 24;
    gs->day += target / 24;
}

static void handleSleep(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    gs->day++;
    gs->hour = 8;
    gs->player->hp = gs->player->max_hp;
    gs->player->stamina = gs->player->max_stamina;
    printf(">>> Новый день %d, 08:00. Силы восстановлены!\n", gs->day);
}

static void handleInventory(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    for (int i = 0; i < MAX_ITEMS; i++)
        printf("Слот %d: %s\n", i, gs->itemNames[gs->player->inventory[i]]);
}

static void handleSwap(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    handleInventory(gs);
    printf("Слот для замены (0..9): ");
    int slot = readInt();
    if (slot < 0 || slot > 9) { printf("Неверный слот.\n"); return; }

    for (int i = 0; i < MAX_ITEMS; i++)
        printf("Предмет %d: %s\n", i, gs->itemNames[i]);
    printf("Какой предмет положить? ");
    int item = readInt();
    if (item < 0 || item > 9) { printf("Неверный предмет.\n"); return; }

    gs->player->inventory[slot] = item;
    printf("В слот %d положен %s.\n", slot, gs->itemNames[item]);
}

static void handleDrop(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    handleInventory(gs);
    printf("Слот для удаления (0..9): ");
    int slot = readInt();
    if (slot < 0 || slot > 9) { printf("Неверный слот.\n"); return; }
    gs->player->inventory[slot] = 0;
    printf("Слот %d очищен.\n", slot);
}

static void handleCheckNearby(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    handleInventory(gs);
    for (int i = 0; i < MAX_ITEMS; i++)
        printf("Предмет %d: %s\n", i, gs->itemNames[i]);

    printf("ID первого предмета: ");
    int a = readInt();
    printf("ID второго предмета: ");
    int b = readInt();
    if (a < 0 || a > 9 || b < 0 || b > 9)
    {
        printf("Неверный ID.\n"); return;
    }

    int found = 0;
    for (int i = 0; i < MAX_ITEMS - 1; i++)
    {
        if ((gs->player->inventory[i] == a && gs->player->inventory[i + 1] == b) ||
            (gs->player->inventory[i] == b && gs->player->inventory[i + 1] == a))
        {
            printf("Рядом! Слоты %d и %d.\n", i, i + 1);
            found = 1;
        }
    }
    if (!found) printf("Не рядом.\n");
}

static void handleSearch(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    printf("Название предмета: ");
    char query[MAX_NAME_LEN];
    readString(query, MAX_NAME_LEN);
    toLowerRussian(query);

    for (int i = 1; i < MAX_ITEMS; i++)
    {
        char name[MAX_NAME_LEN];
        strcpy_s(name, MAX_NAME_LEN, gs->itemNames[i]);
        toLowerRussian(name);
        if (strcmp(name, query) == 0)
        {
            printf("Найден: %s. Слоты: ", gs->itemNames[i]);
            int count = 0;
            for (int j = 0; j < MAX_ITEMS; j++)
                if (gs->player->inventory[j] == i)
                {
                    printf("%d ", j); count++;
                }
            printf("\nКоличество: %d\n", count);
            return;
        }
    }
    printf("Не найден.\n");
}

static void handleDiary(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    FILE* f = NULL;
    if (fopen_s(&f, "diary.txt", "a") != 0 || !f)
    {
        printf("[!] Не удалось открыть diary.txt\n"); return;
    }

    fprintf(f, "Фермер: %s\n", gs->player->name);
    fprintf(f, "День: %d\n", gs->day);
    fprintf(f, "Время: %02d:00\n", gs->hour);
    fprintf(f, "HP: %d/%d\n", gs->player->hp, gs->player->max_hp);
    fprintf(f, "Выносливость: %d/%d\n",
        gs->player->stamina, gs->player->max_stamina);
    fprintf(f, "Золото: %d\n", gs->player->gold);
    fprintf(f, "Реликвия: %s\n", gs->player->relic.name);
    fprintf(f, "Инвентарь:\n");
    for (int i = 0; i < MAX_ITEMS; i++)
        fprintf(f, "  Слот %d: %s\n", i,
            gs->itemNames[gs->player->inventory[i]]);
    fprintf(f, "=====================================\n");
    fclose(f);
    printf("[+] Дневник обновлён.\n");
}

static void handleQuests(GameState* gs)
{
    FILE* fin = NULL, * fout = NULL;
    if (fopen_s(&fin, "input.txt", "r") != 0 || !fin)
    {
        printf("[!] input.txt не найден\n"); return;
    }
    if (fopen_s(&fout, "output.txt", "w") != 0 || !fout)
    {
        printf("[!] output.txt не создать\n"); fclose(fin); return;
    }

    char line[MAX_LINE_LEN];
    int total = 0, ready = 0;
    while (fgets(line, sizeof(line), fin))
    {
        int day, reward;
        char customer[64], item[32];
        if (sscanf_s(line, "%d|%63[^|]|%31[^|]|%d",
            &day, customer, (unsigned)sizeof(customer),
            item, (unsigned)sizeof(item), &reward) != 4)
            continue;
        if (day > gs->day) continue;
        total++;
        int has = 0;
        if (gs->player)
            for (int i = 0; i < MAX_ITEMS; i++)
                if (gs->player->inventory[i] != 0 &&
                    strcmp(gs->itemNames[gs->player->inventory[i]], item) == 0)
                {
                    has = 1; break;
                }
        if (has) ready++;
        const char* st = has ? "[ГОТОВО]" : "[В ПРОЦЕССЕ]";
        printf("День %d | %s | %s | %d | %s\n", day, customer, item, reward, st);
        fprintf(fout, "День %d | %s | %s | %d | %s\n",
            day, customer, item, reward, st);
    }
    fclose(fin);
    printf("Итого: %d, готово: %d\n", total, ready);
    fprintf(fout, "Итого: %d, готово: %d\n", total, ready);
    fclose(fout);
    printf("[+] output.txt сохранён.\n");
}

static void handleAdventure(GameState* gs)
{
    adventure(gs->player, gs->itemNames, &gs->day, &gs->hour);
}

static void handleSave(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }

    int ok1 = savePlayerText(gs->player, SAVE_TXT_FILE, gs->day, gs->hour);
    int ok2 = savePlayerBinary(gs->player, SAVE_BIN_FILE, gs->day, gs->hour);

    if (ok1 && ok2)
    {
        long szTxt = fileSize(SAVE_TXT_FILE);
        long szBin = fileSize(SAVE_BIN_FILE);
        printf("\n=== Сводка по размерам ===\n");
        printf("save.txt (текст)   : %ld байт\n", szTxt);
        printf("save.bin (бинарный): %ld байт\n", szBin);
        if (szTxt > 0 && szBin > 0)
        {
            double ratio = 100.0 * (double)szBin / (double)szTxt;
            printf("Бинарный занимает %.1f%% от текстового\n", ratio);
        }
    }
    else
        printf("[!] Не все форматы сохранены.\n");
}

static void handleLoad(GameState* gs)
{
    if (gs->player)
    {
        freePlayer(gs->player);
        gs->player = NULL;
    }
    int loaded = 0;
    if (fileSize(SAVE_BIN_FILE) > 0)
        loaded = loadPlayerBinary(&gs->player, SAVE_BIN_FILE, &gs->day, &gs->hour);
    if (!loaded)
        loaded = loadPlayerText(&gs->player, SAVE_TXT_FILE, &gs->day, &gs->hour);

    if (loaded && gs->player)
        printf("[+] Персонаж %s загружен.\n", gs->player->name);
    else
        printf("[!] Не удалось загрузить сохранение.\n");
}

static void handleStats(GameState* gs)
{
    if (!gs->player) { printf("[!] Персонаж не создан.\n"); return; }
    printPlayerStats(gs->player);
}

static void mainMenu(GameState* gs)
{
    while (1)
    {
        if (gs->player)
            printf("Фермер: %s\n", gs->player->name);
        else
            printf("Фермер: (не создан)\n");

        printMenu();
        int choice = readInt();
        system("cls");

        switch ((MenuItem)choice)
        {
        case MENU_EXIT: return;
        case MENU_CREATE_PLAYER: handleCreatePlayer(gs); break;
        case MENU_CARD:          handleCard(gs);         break;
        case MENU_CLOCK:         handleClock(gs);        break;
        case MENU_WAIT:          handleWait(gs);         break;
        case MENU_SLEEP:         handleSleep(gs);        break;
        case MENU_INVENTORY:     handleInventory(gs);    break;
        case MENU_SWAP:          handleSwap(gs);         break;
        case MENU_DROP:          handleDrop(gs);         break;
        case MENU_CHECK_NEARBY:  handleCheckNearby(gs);  break;
        case MENU_SEARCH:        handleSearch(gs);       break;
        case MENU_DIARY:         handleDiary(gs);        break;
        case MENU_QUESTS:        handleQuests(gs);       break;
        case MENU_ADVENTURE:     handleAdventure(gs);    break;
        case MENU_SAVE:          handleSave(gs);         break;
        case MENU_LOAD:          handleLoad(gs);         break;
        case MENU_STATS:         handleStats(gs);        break;
        default:
            printf("Неверный пункт меню.\n");
            break;
        }
    }
}

int main(int argc, char* argv[])
{
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    SetConsoleTitleA("happy farm");
    srand((unsigned)time(NULL));

    GameState gs;
    gs.day = 1;
    gs.hour = 8;
    gs.player = NULL;
    loadItems("items.txt", gs.itemNames);

    if (argc > 1)
    {
        const char* path = argv[1];
        int loaded = 0;
        size_t len = strlen(path);
        if (len >= 4 && strcmp(path + len - 4, ".bin") == 0)
            loaded = loadPlayerBinary(&gs.player, path, &gs.day, &gs.hour);
        else
            loaded = loadPlayerText(&gs.player, path, &gs.day, &gs.hour);

        if (loaded && gs.player)
            printf("[+] Автозагрузка: %s (персонаж %s)\n", path, gs.player->name);
        else
            printf("[!] Автозагрузка не удалась: %s\n", path);
    }

    mainMenu(&gs);

    if (gs.player) freePlayer(gs.player);
    return 0;
}
