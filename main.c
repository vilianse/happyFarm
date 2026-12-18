#include <stdio.h>
#include <locale.h> 
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>


// глобальные переменные для хранения текущего дня и часа
int current_day = 1;
int current_hour = 8;
//переменная могла быть использована
int experience = 0;
//имя пользователя
char username[33];//учитываем нулевой символ в конце строки
//захотелось добавить общее время работы(можно убрать но мне показалось это прикольным)

#define MAX_ITEMS    10
#define MAX_NAME_LEN 32

char item_names[MAX_ITEMS][MAX_NAME_LEN];

// немного измененный массив инвентаря
int inventory[MAX_ITEMS] = { 0, 2, 8, 5, 1, 8, 3, 5, 4, 2 };

#define MAP_MIN_SIZE      5
#define MAP_MAX_SIZE      30
#define OBSTACLE_MIN_PCT  15
#define OBSTACLE_MAX_PCT  30

#define FLOOR        '.'
#define WALL         '#'
#define HERO         '@'
#define DOWN_STAIRS  'D'
#define UP_STAIRS    'U'
#define TREE         'T'
#define ROCK         'R'
#define MIRROR_WALL  '|'   // вертикальная стена-разделитель
#define MIRROR_WALL_H '-'  // горизонтальная стена-разделитель
#define SWITCH       'S'   // переключатель, убирающий зеркало

typedef struct {
    char** cells;        // динамический двумерный массив (массив указателей)
    int width, height;
    int hero_x, hero_y;
    int mirror_active;   // 1 — зеркало стоит, 0 — убрано
    int mirror_vertical; // 1 — вертикальное, 0 — горизонтальное
    int mirror_pos;      // координата разделителя
    int d_x, d_y;        // координаты лестницы вниз D
    int u_x, u_y;        // координаты лестницы вверх U
    int has_d, has_u;    // флаги наличия D/U
} Map;

// заполняет массив дефолтными значениями в случае если не загрузится файл items
void fillDefaultItems()
{
	const char* defaults[MAX_ITEMS] = {
		"Пусто", "Дерево", "Камень", "Семена", "Железо",
		"Яблоко", "Лопата", "Ветка", "Мясо", "Вода"
	};
	for (int i = 0; i < MAX_ITEMS; i++)
		strcpy_s(item_names[i], MAX_NAME_LEN, defaults[i]); // заполняет инвентарь по дефолту
}


// функция для проверки ввода, очень поможет на всем промежутке работы
int readInt()
{
	int value;
	// проверяем, что scanf_s вернул 1 (т.е. успешно прочитал число)
	if (scanf_s("%d", &value) != 1)
	{
		while (getchar() != '\n');
		return -1;
	}
	while (getchar() != '\n');
	return value;
}

// функция для считывания предметов из файда
void loadItems(const char* filename)
{
	fillDefaultItems();   // сначала заменяем массив дефолтными значениями на случай если в файле чего то будет не хватать

	FILE* f = NULL;
	if (fopen_s(&f, filename, "r") != 0 || f == NULL)
	{
		printf("[!] Файл %s не найден. Используются названия по умолчанию.\n", filename);
		return;
	}

	char line[MAX_NAME_LEN];
	int i = 0;
	while (i < MAX_ITEMS && fgets(line, sizeof(line), f) != NULL)
	{
		line[strcspn(line, "\r\n")] = '\0';   // убираем \n и \r
		if (line[0] != '\0')                  // пустые строки пропускаем
		{
			strcpy_s(item_names[i], MAX_NAME_LEN, line);
			i++;
		}
	}
	fclose(f);
	printf("[+] Загружено предметов из %s: %d\n", filename, i);
}

// запрос имени фермера
void askName()
{
	printf("Как тебя зовут, фермер?: ");
	fgets(username, sizeof(username), stdin);
	username[strcspn(username, "\r\n")] = '\0'; // обрезает конец
	if (username[0] == '\0') //дает дефолтное имя
		strcpy_s(username, sizeof(username), "Фермер");
}


//добавляем функцию для смены цвета текста в консоли, чтобы сделать интерфейс более приятным
void setColor(int color)
{
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

//полностью украдено у чата гпт потому что хочется сделать чтобы учитывало все регистры а не получается
void toLowerRussian(char* str)
{
	for (int i = 0; str[i]; i++)
	{
		unsigned char a = (unsigned char)str[i];

		if (a == 0xD0 && (unsigned char)str[i + 1] >= 0x90 &&
			(unsigned char)str[i + 1] <= 0x9F)
			str[i + 1] += 0x20;

		else if (a == 0xD0 && (unsigned char)str[i + 1] == 0x81)
			str[i + 1] = 0x91;
	}
}

//функция которая считает время работы
void work()
{

	printf("Сколько вы хотите поработать:");
	int workTime = readInt();
	if (workTime > 16)
	{
		printf("Не стоит так много работать((( \n");
		//формальные ограничения можно добавить return если захочется 
	}

	if (workTime < 0)
	{
		printf("Нельзя столько работать\n");
		return;
	}
	current_hour += workTime;

	//расчет отработанных часов
	if (current_hour >= 24)
	{
		current_day += current_hour / 24;
		current_hour = current_hour % 24;
		experience += workTime;
	}
	setColor(10);
	printf("Текущее время: день %d, время %d:00\n", current_day, current_hour);
	setColor(7);
}

void Inventory()
{
	//перебор и вывод интентаря
	// был дан немгного другой пример но я считаю что такое оформление более понятно пользователю тем более про количество предметов и тому подобное слов не было да и лопаты 3 в кармане не может быть
	for (int i = 0; i < MAX_ITEMS; i++)
	{
		printf("Слот %d: %s\n", i, item_names[inventory[i]]);

	}


}


void swapItem()
{
	int slot, item;
	//показываем весь инвентарь
	Inventory();
	printf("Выберите слот который хотите заменить:\n");
	slot = readInt();
	//проверка на то чтобы число не выходило за диапазон
	if (slot < 0 || slot > 9) { printf("Неверный номер слота!\n"); return; }
	//показываем все доступные предметы
	for (int i = 0; i < 10; i++)
	{
		if (item_names[i] == 0)
			printf("Слот %d: пусто\n", i);
		else
			printf("Предмет %d: %s\n", i, item_names[i]);
	}
	printf("Выберите предмет который хотете положить в слот:\n");
	item = readInt();

	if (item < 0 || item > 9) { printf("Неверный ввод\n"); return; }
	inventory[slot] = item;
	printf("В слот %d положен предмет %s\n", slot, item_names[item]);
}

void dropItem()
{
	//выводим инвентарь чтобы пользователь видел что у него есть
	Inventory();
	int slot;
	printf("Выберите прдемт который хотите выбросить: ");
	slot = readInt();
	if (slot < 0 || slot > 9) { printf("Неверный номер слота!\n"); return; }
	inventory[slot] = 0; // просто обнуляем слот
	printf("Предмет безвозвратно выброшен(((\n");
}


void checkNearbyItems()
{
	int item1, item2;
	int found = 0;
	//выводим инвентарь и сами предметы для удобства пользователя
	printf("Инвентарь:\n");
	Inventory();
	printf("Список предметов:\n");
	for (int i = 0; i < MAX_ITEMS; i++)
	{
		if (item_names[i] == 0)
			printf("Слот %d: пусто\n", i);
		else
			printf("Предмет %d: %s\n", i, item_names[i]);
	}
	printf("Введите ID первого предмета: ");
	item1 = readInt();
	printf("Введите ID второго предмета: ");
	item2 = readInt();

	if (item1 < 0 || item1 > 9 || item2 < 0 || item2 > 9)
	{
		printf("Неверный ID предмета!\n");
		return;
	}
	//проверяем лежат ли предметы в соседних слотах
	for (int i = 0; i < 9; i++)
	{
		if ((inventory[i] == item1 && inventory[i + 1] == item2) ||
			(inventory[i] == item2 && inventory[i + 1] == item1))
		{
			printf("Предметы находятся рядом! Слоты: %d и %d\n", i, i + 1);
			found = 1;
		}
	}

	if (found == 0)
	{
		printf("Предметы не лежат рядом!\n");
	}
}

//поиск предмета по названию в инвентаре
void searchItemByName()
{
	char query[MAX_NAME_LEN];
	int count = 0;

	printf("Введите название предмета: ");
	fgets(query, sizeof(query), stdin);
	//проверяем, что введенная строка не превышает размер
	if (strchr(query, '\n') == NULL)
	{
		while (getchar() != '\n');
		printf("Слишком длинное название!\n");
		return;
	}
	query[strcspn(query, "\r\n")] = '\0';

	toLowerRussian(query);
	//ищем предмет в массиве item_names
	for (int i = 1; i < MAX_ITEMS; i++)
	{
		char name[MAX_NAME_LEN];
		strcpy_s(name, MAX_NAME_LEN, item_names[i]);
		toLowerRussian(name);

		if (strcmp(name, query) == 0)
		{
			printf("Найден предмет: %s\nСлоты: ", item_names[i]);

			for (int j = 0; j < MAX_ITEMS; j++)
				if (inventory[j] == i)
				{
					printf("%d ", j);
					count++;
				}

			printf("\nКоличество: %d\n", count);
			return;
		}
	}

	printf("Предмет не найден!\n");
}


// Заполнение дневника текущим состоянием фермы
void saveDiary()
{
	FILE* file = NULL;

	// открываем/создаем файл для записи
	if (fopen_s(&file, "diary.txt", "a") != 0 || file == NULL)
	{
		printf("[!] Не удалось открыть diary.txt\n");
		return;
	}
	//записываем основную информацию
	printf("Фермер: %s\n", username);
	fprintf(file, "Фермер: %s\n", username);

	printf("День: %d\n", current_day);
	fprintf(file, "День: %d\n", current_day);

	printf("Время: %02d:00\n", current_hour);
	fprintf(file, "Время: %02d:00\n", current_hour);

	printf("\nИнвентарь:\n");
	fprintf(file, "\nИнвентарь:\n");

	for (int i = 0; i < MAX_ITEMS; i++)
	{
		char* itemName = item_names[inventory[i]];

		printf("Слот %d: %s\n", i, itemName);
		fprintf(file, "Слот %d: %s\n", i, itemName);
	}
	//делаем разделитель чтобы было удобнее читать
	printf("=====================================\n");
	fprintf(file, "=====================================\n");

	fclose(file);

	printf("\n[+] Состояние фермы сохранено в diary.txt\n");
}

//доска объявлений
//доска объявлений
void boardOfQuests()
{
	// открываем файл input.txt для чтения и output.txt для записи
	FILE* fin = NULL, * fout = NULL;
	if (fopen_s(&fin, "input.txt", "r") != 0 || !fin)
	{
		printf("[!] input.txt не найден\n");
		return;
	}
	if (fopen_s(&fout, "output.txt", "w") != 0 || !fout)
	{
		printf("[!] output.txt не создать\n");
		fclose(fin);

		return;
	}


	printf("=== Доска объявлений (день %d) ===\n\n", current_day);
	fprintf(fout, "=== Доска объявлений (день %d) ===\n\n", current_day);
	// читаем строки из input.txt и выводим их на экран и в output.txt
	char line[256];
	int total = 0, ready_count = 0;

	while (fgets(line, sizeof(line), fin))
	{
		int day, reward;
		char customer[64], item[32];

		if (sscanf_s(line, "%d|%63[^|]|%31[^|]|%d",
			&day, customer, (unsigned)sizeof(customer),
			item, (unsigned)sizeof(item), &reward) != 4)
			continue;

		if (day > current_day) continue;
		total++;


		int ready = 0;
		for (int i = 0; i < MAX_ITEMS; i++)
		{
			if (inventory[i] != 0 &&
				strcmp(item_names[inventory[i]], item) == 0)
			{
				ready = 1;
				break;
			}
		}
		if (ready) ready_count++;

		const char* status = ready ? "[ГОТОВО К СДАЧЕ]" : "[В ПРОЦЕССЕ]";


		printf("День %d | %s | %s | %d | %s\n",
			day, customer, item, reward, status);
		fprintf(fout, "День %d | %s | %s | %d | %s\n",
			day, customer, item, reward, status);
	}

	fclose(fin);

	printf("\nИтого: доступно %d, готово к сдаче %d\n", total, ready_count);
	fprintf(fout, "\nИтого: доступно %d, готово к сдаче %d\n", total, ready_count);

	fclose(fout);
	printf("\n[+] Результат сохранён в output.txt\n");
}

Map* createMap(int w, int h)
// Выделяет память под карту размером w×h
{
    Map* m = (Map*)malloc(sizeof(Map));
    if (!m) return NULL;
    m->width = w;
    m->height = h;

    // массив указателей на строки
    m->cells = (char**)malloc(h * sizeof(char*));
    if (!m->cells) { free(m); return NULL; }

    // каждая строка — отдельный malloc
    for (int i = 0; i < h; i++)
    {
        m->cells[i] = (char*)malloc(w * sizeof(char));
        if (!m->cells[i])
        {
            // откат: освобождаем всё, что успели выделить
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
// Освобождает память карты (в обратном порядке!)
{
    if (!m) return;
    for (int i = 0; i < m->height; i++)
        free(m->cells[i]);   // сначала строки
    free(m->cells);          // потом массив указателей
    free(m);                 // потом саму структуру
}

void buildMirror(Map* m)
// Строит зеркальную стену и отражает препятствия во второй половине
{
    int vertical = (m->width >= m->height) ? 1 : 0;
    m->mirror_vertical = vertical;
    m->mirror_active = 1;

    if (vertical)
    {
        int mid = m->width / 2;
        m->mirror_pos = mid;

        // разделитель по всей высоте
        for (int y = 0; y < m->height; y++)
            m->cells[y][mid] = MIRROR_WALL;

        // зеркальное отражение препятствий: столбец x → 2*mid - x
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

        // зеркальное отражение: строка y → 2*mid - y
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
// Убирает стену-разделитель (после нажатия переключателя S)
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
// Генерирует новый этаж: стены, препятствия, зеркало, герой, D, U, S
{
    // 1. База: всё пол, границы — стены
    for (int y = 0; y < m->height; y++)
        for (int x = 0; x < m->width; x++)
        {
            if (x == 0 || y == 0 || x == m->width - 1 || y == m->height - 1)
                m->cells[y][x] = WALL;
            else
                m->cells[y][x] = FLOOR;
        }

    // 2. Случайные препятствия 15–30%
    int obs_pct = OBSTACLE_MIN_PCT +
        rand() % (OBSTACLE_MAX_PCT - OBSTACLE_MIN_PCT + 1);
    for (int y = 1; y < m->height - 1; y++)
        for (int x = 1; x < m->width - 1; x++)
            if (rand() % 100 < obs_pct)
                m->cells[y][x] = (rand() % 2) ? TREE : ROCK;

    // 3. Зеркальная комната
    buildMirror(m);

    // 4. Герой — в первой половине, на свободной клетке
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

    // 5. Лестница вниз D — под персонажем на старте этажа
    m->d_x = sx;
    m->d_y = sy;
    m->has_d = 1;
    m->cells[sy][sx] = DOWN_STAIRS;

    // 6. Лестница вверх U — минимум одна, не на клетке D
    m->has_u = 0;
    m->u_x = -1;
    m->u_y = -1;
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
            m->u_x = ux;
            m->u_y = uy;
            m->has_u = 1;
            placed_u = 1;
        }
    }

    // 7. Переключатель S — не на D и не на U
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
    (void)floor_num; // параметр оставлен для расширения
}

void printMap(Map* m, int floor_num)
// Рисует карту на экране. Герой рисуется поверх клетки (не затирая её)
{
    system("cls");
    printf("=== Башня, этаж: %d ===\n", floor_num);
    if (m->mirror_active)
        printf("Зеркало активно. Найди переключатель S, чтобы убрать стену.\n");
    else
        printf("Зеркало разрушено — можешь ходить по всей карте.\n");

    for (int y = 0; y < m->height; y++)
    {
        for (int x = 0; x < m->width; x++)
        {
            if (x == m->hero_x && y == m->hero_y)
                putchar(HERO);          // герой рисуется поверх
            else
                putchar(m->cells[y][x]);
        }
        putchar('\n');
    }
    printf("W/A/S/D — движение, Q — домой (только на D)\n");
}

int canEnter(Map* m, int nx, int ny)
// Проверяет: может ли герой войти в клетку (nx, ny)
{
    // границы (внешние стены)
    if (nx <= 0 || ny <= 0 || nx >= m->width - 1 || ny >= m->height - 1)
        return 0;

    char c = m->cells[ny][nx];
    // стены и препятствия непроходимы
    if (c == WALL || c == TREE || c == ROCK) return 0;

    // если зеркало ещё стоит — в чужую половину нельзя
    if (m->mirror_active)
    {
        if (m->mirror_vertical)
        {
            if (nx >= m->mirror_pos) return 0;
        }
        else
        {
            if (ny >= m->mirror_pos) return 0;
        }
    }
    return 1;
}

int heroOnDownStairs(Map* m)
// Проверяет: стоит ли герой на лестнице вниз D
{
    return m->has_d && m->hero_x == m->d_x && m->hero_y == m->d_y;
}

int tryMove(Map* m, int dx, int dy, int* floor_num)
// Пытается сдвинуть героя на (dx, dy)
// Возвращает: 0 — обычный ход, 1 — переход на новый этаж по U
{
    int nx = m->hero_x + dx;
    int ny = m->hero_y + dy;

    if (!canEnter(m, nx, ny)) return 0; // клетка непроходима

    char target = m->cells[ny][nx];

    // наступил на переключатель — убираем зеркало
    if (target == SWITCH)
    {
        removeMirror(m);
        printf("\n>>> Переключатель щёлкнул! Зеркало исчезло.\n");
    }

    // обновляем координаты героя
    m->hero_x = nx;
    m->hero_y = ny;

    // наступил на U — новый этаж
    if (m->has_u && nx == m->u_x && ny == m->u_y)
    {
        (*floor_num)++;
        return 1;
    }

    return 0;
}

void tower()
// Главный цикл игры в башне
{
    int floor_num = 1;
    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    Map* m = createMap(w, h);
    if (!m) { printf("[!] Не удалось выделить память под карту\n"); return; }

    generateFloor(m, floor_num);

    while (1)
    {
        printMap(m, floor_num);

        // читаем ход игрока надёжно, через строку
        char c = 0;
        printf("Ход> ");
        char line[64];
        if (fgets(line, sizeof(line), stdin) == NULL) continue;
        for (int i = 0; line[i]; i++)
        {
            if (line[i] != ' ' && line[i] != '\t' &&
                line[i] != '\n' && line[i] != '\r')
            {
                c = line[i];
                break;
            }
        }
        if (c == 0) continue;

        int dx = 0, dy = 0;
        switch (c)
        {
        case 'w': case 'W': dy = -1; break;
        case 's': case 'S': dy = 1; break;
        case 'a': case 'A': dx = -1; break;
        case 'd': case 'D': dx = 1; break;
        case 'q': case 'Q':
            // Q работает только если герой стоит на D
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
        default:
            printf("Неверная клавиша.\n");
            continue;
        }

        int result = tryMove(m, dx, dy, &floor_num);

        if (result == 1)
        {
            // переход на новый этаж по U
            printf("\n>>> Поднимаешься на этаж выше...\n");
            freeMap(m);   // старую карту обязательно освобождаем
            int nw = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
            int nh = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
            m = createMap(nw, nh);
            if (!m) { printf("[!] Не удалось выделить память\n"); return; }
            generateFloor(m, floor_num);
        }
    }
}

//выводим меню в отдельную функцию
void main_menu()
{
	askName();
	while (1)
	{
		setColor(5);
		printf("Фермер: %s\n", username);   //  шапка с именем
		setColor(14);
		printf("====== МЕНЮ ========\n");
		setColor(7);
		printf(" [0] Выход \n");
		printf(" [1] Посмотреть на часы \n");
		printf(" [2] Промотать время (Поработать) \n");
		printf(" [3] Посмотреть инвентарь \n");
		printf(" [4] Положить предмет в слот \n");
		printf(" [5] Выбросить предмет \n");
		printf(" [6] Проверка соседних ячеек \n");
		printf(" [7] Поиск предмета в рюкзаке по названию \n");
		printf(" [8] Записать состояние в дневник фермера \n");
		printf(" [9] Доска объявлений \n");
		printf(" [10] Отправиться в приключение (Башня) \n");
		int choice = readInt();
		switch (choice)
		{
		case(0):
		{
			//выход из игры
			return;
		}

		case(1):
		{
			system("cls");
			//пока что оставим так но возможно стоит вывести как отдельную функцию
			setColor(10);
			printf("Текущее время: день %d, время %d:00\n", current_day, current_hour);
			setColor(7);
			break;
		}

		case(2):
		{
			system("cls");
			work();
			break;
		}
		case(3):
		{
			system("cls");
			Inventory();
			break;
		}

		case(4):
		{
			system("cls");
			swapItem();
			break;
		}

		case(5):
		{
			system("cls");
			dropItem();
			break;
		}

		case(6):
		{
			system("cls");
			checkNearbyItems();
			break;
		}
		case(7):
		{
			system("cls");
			searchItemByName();
			break;
		}
		case(8):
		{
			system("cls");
			saveDiary();
			break;
		}
		case(9):
		{
			system("cls");
			boardOfQuests();
			break;
		}
		case(10):
		{
			system("cls");
			tower(); 
			break;
		}
		default: printf("Не вырный пункт меню!\n"); system("cls");break; //добавила очистку и получилось приклоно
		}
	}

}


int main()
{
	// выводим меню на русском языке
	SetConsoleCP(65001);
	SetConsoleOutputCP(65001);
	SetConsoleTitleA("happy farm");// добавляем название консоли чтобы было прикольно, хотелось еще ее по центру сделать но там слишком много странного кода
	srand((unsigned)time(NULL)); // инициализация генератора случайных чисел
	loadItems("items.txt");
	main_menu();
}
