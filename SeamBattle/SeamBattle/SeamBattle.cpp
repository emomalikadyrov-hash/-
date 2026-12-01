#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <wchar.h>
#include <locale.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

#define SIZE 10
#define SHIP_COUNT 10
#define TOTAL_SHIP_CELLS 20
#define MAX_RESTARTS 100
#define MAX_PLACEMENT_ATTEMPTS 1000

typedef struct Ship {
    int length;
    int row;
    int col;
    bool isHorizontal;
} Ship;

typedef struct Game {
    char playerField[SIZE][SIZE];
    char marksField[SIZE][SIZE];
    int playerHits;
    int enemyHits;
} Game;

static const wchar_t* colNames[SIZE] = {
    L"А", L"Б", L"В", L"Г", L"Д", L"Е", L"Ё", L"Ж", L"З", L"И"
};

static const wchar_t* colNamesLower[SIZE] = {
    L"а", L"б", L"в", L"г", L"д", L"е", L"ё", L"ж", L"з", L"и"
};

static const wchar_t* colLatin[SIZE] = {
    L"a", L"b", L"v", L"g", L"d", L"e", L"yo", L"zh", L"z", L"i"
};

static const wchar_t* colLatinUpper[SIZE] = {
    L"A", L"B", L"V", L"G", L"D", L"E", L"YO", L"ZH", L"Z", L"I"
};

void clearScreen(void) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD written;
    COORD home = { 0, 0 };

    if (!GetConsoleScreenBufferInfo(h, &info)) {
        return;
    }

    DWORD cells = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
    FillConsoleOutputCharacterW(h, L' ', cells, home, &written);
    FillConsoleOutputAttribute(h, info.wAttributes, cells, home, &written);
    SetConsoleCursorPosition(h, home);
#else
    wprintf(L"\x1b[2J\x1b[H");
#endif
}

void waitEnter(void) {
    wint_t ch;
    wprintf(L"\nНажмите Enter, чтобы продолжить...");
    while ((ch = getwchar()) != L'\n' && ch != WEOF) {
    }
}

void printCell(wchar_t cell) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);

    if (cell == L'~') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        putwchar(L'□');
    }
    else if (cell == L'X') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED);
        putwchar(L'■');
    }
    else if (cell == L'*') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN);
        putwchar(L'■');
    }
    else if (cell == L'#') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_GREEN);
        putwchar(L'■');
    }

    SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
    if (cell == L'~') wprintf(L"\x1b[97m□\x1b[0m");
    else if (cell == L'X') wprintf(L"\x1b[91m■\x1b[0m");
    else if (cell == L'*') wprintf(L"\x1b[93m■\x1b[0m");
    else if (cell == L'#') wprintf(L"\x1b[92m■\x1b[0m");
#endif
    putwchar(L' ');
}

int parseColumn(const wchar_t* text) {
    int i;

    for (i = 0; i < SIZE; i++) {
        if (wcscmp(text, colNames[i]) == 0 || wcscmp(text, colNamesLower[i]) == 0) {
            return i;
        }
    }

    for (i = 0; i < SIZE; i++) {
        if (wcscmp(text, colLatin[i]) == 0 || wcscmp(text, colLatinUpper[i]) == 0) {
            return i;
        }
    }

    return -1;
}

void initField(char field[SIZE][SIZE]) {
    int row;
    int col;

    for (row = 0; row < SIZE; row++) {
        for (col = 0; col < SIZE; col++) {
            field[row][col] = '~';
        }
    }
}

void initGame(Game* game) {
    initField(game->playerField);
    initField(game->marksField);
    game->playerHits = 0;
    game->enemyHits = 0;
}

bool canPlaceShip(char field[SIZE][SIZE], Ship ship) {
    int i;

    for (i = 0; i < ship.length; i++) {
        int row = ship.row + (ship.isHorizontal ? 0 : i);
        int col = ship.col + (ship.isHorizontal ? i : 0);
        int dr;
        int dc;

        if (row < 0 || row >= SIZE || col < 0 || col >= SIZE) {
            return false;
        }

        for (dr = -1; dr <= 1; dr++) {
            for (dc = -1; dc <= 1; dc++) {
                int nearRow = row + dr;
                int nearCol = col + dc;

                if (nearRow >= 0 && nearRow < SIZE && nearCol >= 0 && nearCol < SIZE) {
                    if (field[nearRow][nearCol] == '#') {
                        return false;
                    }
                }
            }
        }
    }

    return true;
}

void placeShip(char field[SIZE][SIZE], Ship ship) {
    int i;

    for (i = 0; i < ship.length; i++) {
        int row = ship.row + (ship.isHorizontal ? 0 : i);
        int col = ship.col + (ship.isHorizontal ? i : 0);
        field[row][col] = '#';
    }
}

bool autoPlaceFleet(char field[SIZE][SIZE]) {
    const int lengths[SHIP_COUNT] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    int restart;

    for (restart = 0; restart < MAX_RESTARTS; restart++) {
        int shipIndex;
        bool allPlaced = true;

        initField(field);

        for (shipIndex = 0; shipIndex < SHIP_COUNT; shipIndex++) {
            bool placed = false;
            int attempt;

            for (attempt = 0; attempt < MAX_PLACEMENT_ATTEMPTS; attempt++) {
                Ship ship;

                ship.length = lengths[shipIndex];
                ship.row = rand() % SIZE;
                ship.col = rand() % SIZE;
                ship.isHorizontal = (rand() % 2 == 0);

                if (canPlaceShip(field, ship)) {
                    placeShip(field, ship);
                    placed = true;
                    break;
                }
            }

            if (!placed) {
                allPlaced = false;
                break;
            }
        }

        if (allPlaced) {
            return true;
        }
    }

    return false;
}

bool isShipCell(char cell) {
    return cell == '#' || cell == 'X';
}

bool isShipSunk(char field[SIZE][SIZE], int row, int col) {
    int startRow = row;
    int startCol = col;
    bool horizontal = false;
    int i;

    if (col > 0 && isShipCell(field[row][col - 1])) horizontal = true;
    if (col + 1 < SIZE && isShipCell(field[row][col + 1])) horizontal = true;

    if (horizontal) {
        while (startCol > 0 && isShipCell(field[row][startCol - 1])) startCol--;
        for (i = startCol; i < SIZE && isShipCell(field[row][i]); i++) {
            if (field[row][i] == '#') return false;
        }
    }
    else {
        while (startRow > 0 && isShipCell(field[startRow - 1][col])) startRow--;
        for (i = startRow; i < SIZE && isShipCell(field[i][col]); i++) {
            if (field[i][col] == '#') return false;
        }
    }

    return true;
}

void markAroundSunkShip(char field[SIZE][SIZE], int row, int col) {
    int startRow = row;
    int startCol = col;
    bool horizontal = false;
    int length = 0;
    int i;

    if (col > 0 && field[row][col - 1] == 'X') horizontal = true;
    if (col + 1 < SIZE && field[row][col + 1] == 'X') horizontal = true;

    if (horizontal) {
        while (startCol > 0 && field[row][startCol - 1] == 'X') startCol--;
        while (startCol + length < SIZE && field[row][startCol + length] == 'X') length++;
    }
    else {
        while (startRow > 0 && field[startRow - 1][col] == 'X') startRow--;
        while (startRow + length < SIZE && field[startRow + length][col] == 'X') length++;
    }

    for (i = 0; i < length; i++) {
        int shipRow = startRow + (horizontal ? 0 : i);
        int shipCol = startCol + (horizontal ? i : 0);
        int dr;
        int dc;

        for (dr = -1; dr <= 1; dr++) {
            for (dc = -1; dc <= 1; dc++) {
                int nearRow = shipRow + dr;
                int nearCol = shipCol + dc;

                if (nearRow >= 0 && nearRow < SIZE && nearCol >= 0 && nearCol < SIZE) {
                    if (field[nearRow][nearCol] == '~') {
                        field[nearRow][nearCol] = '*';
                    }
                }
            }
        }
    }
}

void printOneField(const wchar_t* title, char field[SIZE][SIZE], bool hideShips) {
    int row;
    int col;

    wprintf(L"\n%s\n   ", title);
    for (col = 0; col < SIZE; col++) {
        wprintf(L"%s ", colNames[col]);
    }
    wprintf(L"\n");

    for (row = 0; row < SIZE; row++) {
        wprintf(L"%2d ", row + 1);
        for (col = 0; col < SIZE; col++) {
            char cell = field[row][col];
            if (hideShips && cell == '#') cell = '~';
            printCell((wchar_t)cell);
        }
        wprintf(L"\n");
    }
}

void printFields(const Game* game) {
    printOneField(L"ПОЛЕ ОТМЕТОК (твои выстрелы по противнику)", (char (*)[SIZE])game->marksField, false);
    printOneField(L"ТВОЁ ПОЛЕ", (char (*)[SIZE])game->playerField, false);
    wprintf(L"\nТвои попадания: %d из %d\nПопадания противника: %d из %d\n",
        game->playerHits, TOTAL_SHIP_CELLS, game->enemyHits, TOTAL_SHIP_CELLS);
}

bool hasShips(char field[SIZE][SIZE]) {
    int row;
    int col;

    for (row = 0; row < SIZE; row++) {
        for (col = 0; col < SIZE; col++) {
            if (field[row][col] == '#') return true;
        }
    }

    return false;
}

bool readCoordinates(wchar_t* command, int* row, int* col, bool* enemyMove) {
    wchar_t columnText[16];
    wchar_t* columnStart;
    int rowNumber;

    if (wscanf(L"%15ls %d", command, &rowNumber) != 2) {
        return false;
    }

    *enemyMove = false;
    columnStart = command;

    if (command[0] == L'!') {
        *enemyMove = true;
        columnStart = command + 1;
    }

    wcsncpy(columnText, columnStart, 15);
    columnText[15] = L'\0';

    *col = parseColumn(columnText);
    *row = rowNumber - 1;

    return *col >= 0 && *row >= 0 && *row < SIZE;
}

int main(void) {
    Game game;
    wchar_t command[16];
    wchar_t resultText[16];

#ifdef _WIN32
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);
#endif

    setlocale(LC_ALL, "");
    srand((unsigned int)time(NULL));
    initGame(&game);

    if (!autoPlaceFleet(game.playerField)) {
        wprintf(L"Не удалось разместить флот. Попробуйте запустить игру ещё раз.\n");
        return 1;
    }

    while (true) {
        int row;
        int col;
        bool enemyMove;

        clearScreen();
        printFields(&game);

        if (game.playerHits >= TOTAL_SHIP_CELLS) {
            wprintf(L"\nПОБЕДА! Все 20 палуб противника уничтожены!\n");
            break;
        }

        if (!hasShips(game.playerField)) {
            wprintf(L"\nПОРАЖЕНИЕ! Весь твой флот уничтожен.\n");
            break;
        }

        wprintf(L"\nВВОД ХОДА:\n");
        wprintf(L"1) Твой выстрел: Буква Строка Результат (X — ранил, У — убил, * — мимо). Например: Б 3 X\n");
        wprintf(L"2) Выстрел противника: !Буква Строка. Например: !Б 3\n> ");

        if (!readCoordinates(command, &row, &col, &enemyMove)) {
            wprintf(L"Некорректный ввод или координаты.\n");
            waitEnter();
            continue;
        }

        if (enemyMove) {
            if (game.playerField[row][col] == 'X' || game.playerField[row][col] == '*') {
                wprintf(L"В эту клетку уже стреляли.\n");
                waitEnter();
                continue;
            }

            if (game.playerField[row][col] == '#') {
                game.playerField[row][col] = 'X';
                game.enemyHits++;

                if (isShipSunk(game.playerField, row, col)) {
                    markAroundSunkShip(game.playerField, row, col);
                    wprintf(L"Скажи сопернику: УБИЛ! (%s, %d)\n", colNames[col], row + 1);
                }
                else {
                    wprintf(L"Скажи сопернику: РАНИЛ! (%s, %d)\n", colNames[col], row + 1);
                }
            }
            else {
                game.playerField[row][col] = '*';
                wprintf(L"Скажи сопернику: МИМО (%s, %d)\n", colNames[col], row + 1);
            }

            waitEnter();
            continue;
        }

        wprintf(L"Результат выстрела (X, У или *): ");
        if (wscanf(L"%15ls", resultText) != 1) {
            wprintf(L"Не удалось прочитать результат выстрела.\n");
            waitEnter();
            continue;
        }

        {
            wchar_t result = resultText[0];
            bool isHit = (result == L'X' || result == L'x' || result == L'Х' || result == L'х');
            bool isSunk = (result == L'У' || result == L'у' || result == L'U' || result == L'u' ||
                result == L'К' || result == L'к' || result == L'K' || result == L'k');
            bool isMiss = (result == L'*');

            if (!isHit && !isSunk && !isMiss) {
                wprintf(L"Результат должен быть X (ранил), У (убил) или * (мимо).\n");
                waitEnter();
                continue;
            }

            if (game.marksField[row][col] != '~') {
                wprintf(L"В эту клетку уже стреляли или она обведена после уничтожения корабля.\n");
                waitEnter();
                continue;
            }

            if (isSunk || isHit) {
                game.marksField[row][col] = 'X';
                game.playerHits++;

                if (isSunk) {
                    markAroundSunkShip(game.marksField, row, col);
                    wprintf(L"Корабль потоплен и обведён!\n");
                }
                else {
                    wprintf(L"Попадание!\n");
                }
            }
            else {
                game.marksField[row][col] = '*';
                wprintf(L"Мимо. Теперь ход противника (введи !Буква Строка).\n");
            }
        }

        waitEnter();
    }

    wprintf(L"\nИгра завершена.\n");
    return 0;
}
