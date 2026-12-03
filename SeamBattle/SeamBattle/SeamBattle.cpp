#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <wchar.h>
#include <wctype.h>
#include <locale.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

#define SIZE 10
#define SHIP_COUNT 10
#define TOTAL_CELLS 20
#define MAX_RESTARTS 100
#define MAX_ATTEMPTS 1000

typedef struct {
    int length;
    int row;
    int col;
    bool horizontal;
} Ship;

typedef struct {
    char own[SIZE][SIZE];       /* ~ вода, # корабль, X попадание, * промах */
    char shots[SIZE][SIZE];     /* поле выстрелов игрока */
    int hits;
} Board;

static const wchar_t* columns[SIZE] = {
    L"А", L"Б", L"В", L"Г", L"Д", L"Е", L"Ж", L"З", L"И", L"К"
};
void clearScreen(void) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD written;
    COORD home = { 0, 0 };
    if (GetConsoleScreenBufferInfo(h, &info)) {
        DWORD cells = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
        FillConsoleOutputCharacterW(h, L' ', cells, home, &written);
        FillConsoleOutputAttribute(h, info.wAttributes, cells, home, &written);
        SetConsoleCursorPosition(h, home);
    }
#else
    wprintf(L"\x1b[2J\x1b[H");
#endif
}

void pauseEnter(void) {
    wint_t ch;
    wprintf(L"\nНажмите Enter...");
    while ((ch = getwchar()) != L'\n' && ch != WEOF) {}
}

void initField(char field[SIZE][SIZE]) {
    int r, c;
    for (r = 0; r < SIZE; r++)
        for (c = 0; c < SIZE; c++) field[r][c] = '~';
}

void initBoard(Board* b) {
    initField(b->own);
    initField(b->shots);
    b->hits = 0;
}

bool canPlace(char field[SIZE][SIZE], Ship s) {
    int i, dr, dc;
    for (i = 0; i < s.length; i++) {
        int r = s.row + (s.horizontal ? 0 : i);
        int c = s.col + (s.horizontal ? i : 0);
        if (r < 0 || r >= SIZE || c < 0 || c >= SIZE) return false;
        for (dr = -1; dr <= 1; dr++) {
            for (dc = -1; dc <= 1; dc++) {
                int nr = r + dr, nc = c + dc;
                if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE && field[nr][nc] == '#') return false;
            }
        }
    }
    return true;
}

void placeShip(char field[SIZE][SIZE], Ship s) {
    int i;
    for (i = 0; i < s.length; i++) {
        int r = s.row + (s.horizontal ? 0 : i);
        int c = s.col + (s.horizontal ? i : 0);
        field[r][c] = '#';
    }
}

bool autoPlaceFleet(char field[SIZE][SIZE]) {
    const int lengths[SHIP_COUNT] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    int restart;
    for (restart = 0; restart < MAX_RESTARTS; restart++) {
        int k;
        bool success = true;
        initField(field);
        for (k = 0; k < SHIP_COUNT; k++) {
            int attempt;
            bool placed = false;
            for (attempt = 0; attempt < MAX_ATTEMPTS; attempt++) {
                Ship s;
                s.length = lengths[k];
                s.row = rand() % SIZE;
                s.col = rand() % SIZE;
                s.horizontal = (rand() % 2 == 0);
                if (canPlace(field, s)) {
                    placeShip(field, s);
                    placed = true;
                    break;
                }
            }
            if (!placed) { success = false; break; }
        }
        if (success) return true;
    }
    return false;
}

bool shipCell(char x) { return x == '#' || x == 'X'; }

bool isSunk(char field[SIZE][SIZE], int row, int col) {
    int r = row, c = col, i;
    bool horizontal = (col > 0 && shipCell(field[row][col - 1])) ||
        (col + 1 < SIZE && shipCell(field[row][col + 1]));
    if (horizontal) {
        while (c > 0 && shipCell(field[row][c - 1])) c--;
        for (i = c; i < SIZE && shipCell(field[row][i]); i++) if (field[row][i] == '#') return false;
    }
    else {
        while (r > 0 && shipCell(field[r - 1][col])) r--;
        for (i = r; i < SIZE && shipCell(field[i][col]); i++) if (field[i][col] == '#') return false;
    }
    return true;
}

void markAroundSunk(char field[SIZE][SIZE], int row, int col) {
    int r = row, c = col, len = 0, i, dr, dc;
    bool horizontal = (col > 0 && field[row][col - 1] == 'X') ||
        (col + 1 < SIZE && field[row][col + 1] == 'X');
    if (horizontal) {
        while (c > 0 && field[row][c - 1] == 'X') c--;
        while (c + len < SIZE && field[row][c + len] == 'X') len++;
    }
    else {
        while (r > 0 && field[r - 1][col] == 'X') r--;
        while (r + len < SIZE && field[r + len][col] == 'X') len++;
    }
    for (i = 0; i < len; i++) {
        int sr = r + (horizontal ? 0 : i);
        int sc = c + (horizontal ? i : 0);
        for (dr = -1; dr <= 1; dr++) for (dc = -1; dc <= 1; dc++) {
            int nr = sr + dr, nc = sc + dc;
            if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE && field[nr][nc] == '~') field[nr][nc] = '*';
        }
    }
}

bool hasShips(char field[SIZE][SIZE]) {
    int r, c;
    for (r = 0; r < SIZE; r++) for (c = 0; c < SIZE; c++) if (field[r][c] == '#') return true;
    return false;
}

int parseColumn(const wchar_t* s) {
    wchar_t upper[16];
    size_t i, n = wcslen(s);
    if (n == 0 || n >= 16) return -1;
    for (i = 0; i <= n; i++) upper[i] = towupper(s[i]);
    for (i = 0; i < SIZE; i++) if (wcscmp(upper, columns[i]) == 0) return (int)i;
    /* Дополнительные латинские обозначения */
    if (!wcscmp(upper, L"A")) return 0;
    if (!wcscmp(upper, L"B")) return 1;
    if (!wcscmp(upper, L"V")) return 2;
    if (!wcscmp(upper, L"G")) return 3;
    if (!wcscmp(upper, L"D")) return 4;
    if (!wcscmp(upper, L"E")) return 5;
    if (!wcscmp(upper, L"YO")) return 6;
    if (!wcscmp(upper, L"ZH")) return 7;
    if (!wcscmp(upper, L"Z")) return 8;
    if (!wcscmp(upper, L"I")) return 9;
    return -1;
}

bool readCoordinates(int* row, int* col) {
    wchar_t token[32];
    int number = 0, i = 0;
    wchar_t letter[16];
    if (wscanf(L"%31ls", token) != 1) return false;
    while (token[i] && !iswdigit(token[i]) && i < 15) { letter[i] = token[i]; i++; }
    letter[i] = L'\0';
    if (token[i]) {
        wchar_t* end;
        long value = wcstol(token + i, &end, 10);
        if (*end != L'\0') return false;
        number = (int)value;
    }
    else if (wscanf(L"%d", &number) != 1) return false;
    *col = parseColumn(letter);
    *row = number - 1;
    return *col >= 0 && *row >= 0 && *row < SIZE;
}

void printCell(char cell) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (cell == '~') { SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE); putwchar(L'□'); }
    else if (cell == 'X') { SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED); putwchar(L'■'); }
    else if (cell == '*') { SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN); putwchar(L'■'); }
    else if (cell == '#') { SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_GREEN); putwchar(L'■'); }
    SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
    if (cell == '~') wprintf(L"\x1b[97m□\x1b[0m");
    else if (cell == 'X') wprintf(L"\x1b[91m■\x1b[0m");
    else if (cell == '*') wprintf(L"\x1b[93m■\x1b[0m");
    else if (cell == '#') wprintf(L"\x1b[92m■\x1b[0m");
#endif
    putwchar(L' ');
}

void printField(const wchar_t* title, char field[SIZE][SIZE], bool hideShips) {
    int r, c;
    wprintf(L"\n%s\n   ", title);
    for (c = 0; c < SIZE; c++) wprintf(L"%ls ", columns[c]);
    wprintf(L"\n");
    for (r = 0; r < SIZE; r++) {
        wprintf(L"%2d ", r + 1);
        for (c = 0; c < SIZE; c++) {
            char x = field[r][c];
            if (hideShips && x == '#') x = '~';
            printCell(x);
        }
        wprintf(L"\n");
    }
}

void printBoard(Board* b, bool hideOwn) {
    printField(L"ТВОИ ВЫСТРЕЛЫ", b->shots, false);
    printField(L"ТВОЁ ПОЛЕ", b->own, hideOwn);
    wprintf(L"\nПопадания: %d из %d\n", b->hits, TOTAL_CELLS);
}

/* Возвращает: 0 — мимо, 1 — ранил, 2 — убил, -1 — повторный выстрел. */
int shootAt(Board* target, int row, int col) {
    if (target->own[row][col] == 'X' || target->own[row][col] == '*') return -1;
    if (target->own[row][col] == '#') {
        target->own[row][col] = 'X';
        target->hits++;
        if (isSunk(target->own, row, col)) {
            markAroundSunk(target->own, row, col);
            return 2;
        }
        return 1;
    }
    target->own[row][col] = '*';
    return 0;
}

void recordShot(Board* attacker, int row, int col, int result) {
    if (result == 0) attacker->shots[row][col] = '*';
    else {
        attacker->shots[row][col] = 'X';
        if (result == 2) markAroundSunk(attacker->shots, row, col);
    }
    if (result > 0) attacker->hits++;
}

void showResult(int result) {
    if (result == 0) wprintf(L"МИМО!");
    else if (result == 1) wprintf(L"ПОПАЛ! РАНИЛ!");
    else if (result == 2) wprintf(L"УБИЛ! Корабль потоплен!");
}

void playWithBot(void) {
    Board player, bot;
    bool playerTurn = true;
    initBoard(&player); initBoard(&bot);
    if (!autoPlaceFleet(player.own) || !autoPlaceFleet(bot.own)) { wprintf(L"Не удалось расставить флот.\n"); return; }
    wprintf(L"Флот игрока и компьютера автоматически расставлен.\n");
    pauseEnter();
    while (hasShips(player.own) && hasShips(bot.own)) {
        int row, col, result;
        clearScreen();
        printField(L"ТВОИ ВЫСТРЕЛЫ ПО КОМПЬЮТЕРУ", player.shots, false);
        printField(L"ТВОЁ ПОЛЕ", player.own, false);
        wprintf(L"\nТвои попадания: %d/20 | Попадания компьютера: %d/20\n", bot.hits, player.hits);
        if (playerTurn) {
            wprintf(L"\nТВОЙ ХОД. Введи координату (например, б 5 или Б5): ");
            if (!readCoordinates(&row, &col)) { wprintf(L"Неверные координаты.\n"); pauseEnter(); continue; }
            result = shootAt(&bot, row, col);
            if (result == -1) { wprintf(L"В эту клетку уже стреляли.\n"); pauseEnter(); continue; }
            recordShot(&player, row, col, result);
            showResult(result); wprintf(L"\n");
            if (!hasShips(bot.own)) break;
            if (result == 0) playerTurn = false;
            pauseEnter();
        }
        else {
            /* Простой бот: случайно выбирает ещё не обстрелянную клетку. */
            do { row = rand() % SIZE; col = rand() % SIZE; } while (player.own[row][col] == 'X' || player.own[row][col] == '*');
            result = shootAt(&player, row, col);
            wprintf(L"\nХОД КОМПЬЮТЕРА: %ls %d — ", columns[col], row + 1);
            showResult(result); wprintf(L"\n");
            if (!hasShips(player.own)) break;
            if (result == 0) playerTurn = true;
            pauseEnter();
        }
    }
    clearScreen();
    printField(L"ТВОИ ВЫСТРЕЛЫ", player.shots, false);
    printField(L"ТВОЁ ПОЛЕ", player.own, false);
    if (!hasShips(bot.own)) wprintf(L"\nПОБЕДА! Ты уничтожил весь флот компьютера.\n");
    else wprintf(L"\nПОРАЖЕНИЕ! Компьютер уничтожил твой флот.\n");
    pauseEnter();
}

void playWithFriend(void) {
    Board me;
    int starter, myNumber;
    bool myTurn;
    initBoard(&me);
    if (!autoPlaceFleet(me.own)) { wprintf(L"Не удалось расставить флот.\n"); return; }
    wprintf(L"\nРЕЖИМ С ДРУГОМ (по голосовой связи)\n");
    wprintf(L"Флот автоматически расставлен на твоём поле. Не показывай его другу.\n");
    wprintf(L"Кто ты? 1 — игрок №1, 2 — игрок №2: ");
    if (wscanf(L"%d", &myNumber) != 1 || (myNumber != 1 && myNumber != 2)) { wprintf(L"Неверный выбор.\n"); return; }
    wprintf(L"Кто ходит первым? Введите номер игрока (1 или 2): ");
    if (wscanf(L"%d", &starter) != 1 || (starter != 1 && starter != 2)) { wprintf(L"Неверный выбор.\n"); return; }
    myTurn = (starter == myNumber);
    wprintf(L"Важно: друг запускает эту же программу, выбирает противоположный номер игрока и указывает тот же номер первого игрока.\n");
    pauseEnter();
    while (me.hits < TOTAL_CELLS && hasShips(me.own)) {
        int row, col;
        clearScreen();
        printBoard(&me, false);
        if (myTurn) {
            wchar_t answer[16];
            int result = -1;
            wprintf(L"\nТВОЙ ХОД. Назови другу координату (например, б 5 или Б5): ");
            if (!readCoordinates(&row, &col)) { wprintf(L"Неверные координаты.\n"); pauseEnter(); continue; }
            if (me.shots[row][col] != '~') { wprintf(L"Эта координата уже использовалась.\n"); pauseEnter(); continue; }
            wprintf(L"Спроси у друга результат и введи: М — мимо, Р — ранил, У — убил: ");
            if (wscanf(L"%15ls", answer) != 1) { wprintf(L"Не удалось прочитать результат.\n"); pauseEnter(); continue; }
            {
                wchar_t ch = towupper(answer[0]);
                if (ch == L'М' || ch == L'M' || ch == L'*') result = 0;
                else if (ch == L'Р' || ch == L'R' || ch == L'Х' || ch == L'X') result = 1;
                else if (ch == L'У' || ch == L'U' || ch == L'К' || ch == L'K') result = 2;
            }
            if (result < 0) { wprintf(L"Неизвестный результат.\n"); pauseEnter(); continue; }
            recordShot(&me, row, col, result);
            showResult(result); wprintf(L"\n");
            if (me.hits >= TOTAL_CELLS) { wprintf(L"\nТы отметил все 20 попаданий. Проверьте результат с другом.\n"); break; }
            if (result == 0) myTurn = false;
            pauseEnter();
        }
        else {
            int result;
            wprintf(L"\nХОД ДРУГА. Введи координату, которую он назвал (например, б 5 или Б5): ");
            if (!readCoordinates(&row, &col)) { wprintf(L"Неверные координаты.\n"); pauseEnter(); continue; }
            result = shootAt(&me, row, col);
            if (result == -1) { wprintf(L"Друг уже стрелял в эту клетку. Проверьте координаты.\n"); pauseEnter(); continue; }
            wprintf(L"\nСООБЩИ ДРУГУ: %ls %d — ", columns[col], row + 1);
            showResult(result); wprintf(L"\n");
            if (!hasShips(me.own)) { wprintf(L"\nТвой флот уничтожен. Ты проиграл.\n"); break; }
            if (result == 0) myTurn = true;
            pauseEnter();
        }
    }
    if (me.hits >= TOTAL_CELLS) wprintf(L"\nПоздравляем! По введённым результатам ты уничтожил флот друга.\n");
    else if (!hasShips(me.own)) wprintf(L"\nИгра окончена: твой флот уничтожен.\n");
    pauseEnter();
}

int main(void) {
    int mode;
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);
#endif
    setlocale(LC_ALL, "");
    srand((unsigned int)time(NULL));
    while (1) {
        clearScreen();
        wprintf(L"=================================\n");
        wprintf(L"          МОРСКОЙ БОЙ 2.0\n");
        wprintf(L"=================================\n\n");
        wprintf(L"1. Играть против компьютера\n");
        wprintf(L"2. Играть с другом (по голосовой связи)\n");
        wprintf(L"0. Выход\n\nВыбери режим: ");
        if (wscanf(L"%d", &mode) != 1) return 0;
        if (mode == 1) playWithBot();
        else if (mode == 2) playWithFriend();
        else if (mode == 0) break;
        else { wprintf(L"Такого режима нет.\n"); pauseEnter(); }
    }
    return 0;
}
