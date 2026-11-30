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
#define TOTAL_SHIP_CELLS 20

const wchar_t* colNames[SIZE] = { L"\u0410", L"\u0411", L"\u0412", L"\u0413", L"\u0414", L"\u0415", L"\u0401", L"\u0416", L"\u0417", L"\u0418" };
const wchar_t* colNamesLower[SIZE] = { L"\u0430", L"\u0431", L"\u0432", L"\u0433", L"\u0434", L"\u0435", L"\u0451", L"\u0436", L"\u0437", L"\u0438" };
const wchar_t* colLatin[SIZE] = { L"a", L"b", L"v", L"g", L"d", L"e", L"yo", L"zh", L"z", L"i" };
const wchar_t* colLatinUpper[SIZE] = { L"A", L"B", L"V", L"G", L"D", L"E", L"YO", L"ZH", L"Z", L"I" };

struct Ship {
    int length;
    int row;
    int col;
    bool isHorizontal;
};

void clearScreen(void) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(h, &csbi)) return;
    DWORD cells = (DWORD)csbi.dwSize.X * (DWORD)csbi.dwSize.Y;
    DWORD written;
    COORD home = { 0, 0 };
    FillConsoleOutputCharacterW(h, L' ', cells, home, &written);
    FillConsoleOutputAttribute(h, csbi.wAttributes, cells, home, &written);
    SetConsoleCursorPosition(h, home);
#else
    wprintf(L"\x1b[2J\x1b[H");
#endif
}

void waitEnter(void) {
    wint_t ch;
    while ((ch = getwchar()) != L'\n' && ch != WEOF) {}
    getwchar();
}

void printCell(wchar_t cell) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (cell == '~') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        putwchar(L'\u25A1');
    }
    else if (cell == 'X') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED);
        putwchar(L'\u25A0');
    }
    else if (cell == '*') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN);
        putwchar(L'\u25A0');
    }
    else if (cell == '#') {
        SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_GREEN);
        putwchar(L'\u25A0');
    }
    SetConsoleTextAttribute(h, FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
    if (cell == '~') wprintf(L"\x1b[97m\u25A1\x1b[0m");
    else if (cell == 'X') wprintf(L"\x1b[91m\u25A0\x1b[0m");
    else if (cell == '*') wprintf(L"\x1b[93m\u25A0\x1b[0m");
    else if (cell == '#') wprintf(L"\x1b[92m\u25A0\x1b[0m");
#endif
    putwchar(L' ');
}

int parseColumn(const wchar_t* s) {
    for (int i = 0; i < SIZE; i++) {
        if (wcscmp(s, colNames[i]) == 0 || wcscmp(s, colNamesLower[i]) == 0) return i;
    }
    for (int i = 0; i < SIZE; i++) {
        if (wcscmp(s, colLatin[i]) == 0 || wcscmp(s, colLatinUpper[i]) == 0) return i;
    }
    return -1;
}

void initField(char field[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            field[i][j] = '~';
}

bool canPlaceShip(char field[SIZE][SIZE], struct Ship ship) {
    for (int i = 0; i < ship.length; i++) {
        int r = ship.row + (ship.isHorizontal ? 0 : i);
        int c = ship.col + (ship.isHorizontal ? i : 0);
        if (r < 0 || r >= SIZE || c < 0 || c >= SIZE) return false;
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                int nr = r + dr, nc = c + dc;
                if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE && field[nr][nc] == '#')
                    return false;
            }
        }
    }
    return true;
}

void placeShip(char field[SIZE][SIZE], struct Ship ship) {
    for (int i = 0; i < ship.length; i++) {
        int r = ship.row + (ship.isHorizontal ? 0 : i);
        int c = ship.col + (ship.isHorizontal ? i : 0);
        field[r][c] = '#';
    }
}

void autoPlaceFleet(char field[SIZE][SIZE]) {
    int lengths[10] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    for (int k = 0; k < 10; k++) {
        bool placed = false;
        while (!placed) {
            struct Ship ship;
            ship.length = lengths[k];
            ship.row = rand() % SIZE;
            ship.col = rand() % SIZE;
            ship.isHorizontal = rand() % 2 == 0;
            if (canPlaceShip(field, ship)) {
                placeShip(field, ship);
                placed = true;
            }
        }
    }
}

bool isShipSunk(char field[SIZE][SIZE], int r, int c) {
    int sr = r, sc = c;
    while (sr > 0 && (field[sr - 1][sc] == '#' || field[sr - 1][sc] == 'X')) sr--;
    while (sc > 0 && (field[sr][sc - 1] == '#' || field[sr][sc - 1] == 'X')) sc--;

    if (sc + 1 < SIZE && (field[sr][sc + 1] == '#' || field[sr][sc + 1] == 'X')) {
        while (sc < SIZE && (field[sr][sc] == '#' || field[sr][sc] == 'X')) {
            if (field[sr][sc] == '#') return false;
            sc++;
        }
    }
    else {
        while (sr < SIZE && (field[sr][sc] == '#' || field[sr][sc] == 'X')) {
            if (field[sr][sc] == '#') return false;
            sr++;
        }
    }
    return true;
}

void markAroundSunkShip(char field[SIZE][SIZE], int r, int c) {
    int sr = r, sc = c;
    while (sr > 0 && field[sr - 1][sc] == 'X') sr--;
    while (sc > 0 && field[sr][sc - 1] == 'X') sc--;

    int len = 1;
    bool horiz = false;
    if (sc + 1 < SIZE && field[sr][sc + 1] == 'X') {
        horiz = true;
        while (sc + len < SIZE && field[sr][sc + len] == 'X') len++;
    }
    else {
        while (sr + len < SIZE && field[sr + len][sc] == 'X') len++;
    }

    for (int i = 0; i < len; i++) {
        int cr = sr + (horiz ? 0 : i);
        int cc = sc + (horiz ? i : 0);
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                int nr = cr + dr, nc = cc + dc;
                if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE && field[nr][nc] == '~') {
                    field[nr][nc] = '*';
                }
            }
        }
    }
}

void printFields(char playerField[SIZE][SIZE], char marksField[SIZE][SIZE]) {
    wprintf(L"\n   \u041f\u043e\u043b\u0435 \u043e\u0442\u043c\u0435\u0442\u043e\u043a (\u0432\u044b\u0441\u0442\u0440\u0435\u043b\u044b \u043f\u043e \u0432\u0440\u0430\u0433\u0443)\n   ");
    for (int j = 0; j < SIZE; j++) wprintf(L"%s ", colNames[j]);
    wprintf(L"\n");
    for (int i = 0; i < SIZE; i++) {
        wprintf(L"%2d|", i + 1);
        for (int j = 0; j < SIZE; j++) printCell(marksField[i][j]);
        wprintf(L"|\n");
    }

    wprintf(L"\n   \u0422\u0432\u043e\u0451 \u043f\u043e\u043b\u0435\n   ");
    for (int j = 0; j < SIZE; j++) wprintf(L"%s ", colNames[j]);
    wprintf(L"\n");
    for (int i = 0; i < SIZE; i++) {
        wprintf(L"%2d|", i + 1);
        for (int j = 0; j < SIZE; j++) printCell(playerField[i][j]);
        wprintf(L"|\n");
    }
}

bool hasShips(char field[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            if (field[i][j] == '#') return true;
    return false;
}

int countHits(char field[SIZE][SIZE]) {
    int cnt = 0;
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            if (field[i][j] == 'X') cnt++;
    return cnt;
}

int main() {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);
#endif
    setlocale(LC_ALL, "");
    srand((unsigned int)time(NULL));

    char playerField[SIZE][SIZE];
    char marksField[SIZE][SIZE];
    initField(playerField);
    initField(marksField);
    autoPlaceFleet(playerField);

    while (true) {
        clearScreen();
        printFields(playerField, marksField);

        if (countHits(marksField) >= TOTAL_SHIP_CELLS) {
            wprintf(L"\n\u041f\u043e\u0431\u0435\u0434\u0430! \u0412\u0441\u0435 20 \u043f\u0430\u043b\u0443\u0431 \u043f\u0440\u043e\u0442\u0438\u0432\u043d\u0438\u043a\u0430 \u043e\u0442\u043c\u0435\u0447\u0435\u043d\u044b!\n");
            break;
        }
        if (!hasShips(playerField)) {
            wprintf(L"\n\u041f\u043e\u0440\u0430\u0436\u0435\u043d\u0438\u0435! \u0412\u0435\u0441\u044c \u0442\u0432\u043e\u0439 \u0444\u043b\u043e\u0442 \u0443\u043d\u0438\u0447\u0442\u043e\u0436\u0435\u043d.\n");
            break;
        }

        wprintf(L"\n\u0412\u0432\u043e\u0434 \u0445\u043e\u0434\u0430:\n"
            L" 1) \u0422\u0432\u043e\u0439 \u0432\u044b\u0441\u0442\u0440\u0435\u043b: \u0411\u0443\u043a\u0432\u0430 \u0421\u0442\u0440\u043e\u043a\u0430 \u0420\u0435\u0437\u0443\u043b\u044c\u0442\u0430\u0442 (X - \u0440\u0430\u043d\u0438\u043b, \u0423 - \u0443\u0431\u0438\u043b, * - \u043c\u0438\u043c\u043e). \u041f\u0440\u0438\u043c\u0435\u0440: \u0411 3 X\n"
            L" 2) \u0412\u044b\u0441\u0442\u0440\u0435\u043b \u043f\u043e \u0442\u0435\u0431\u0435: !\u0411\u0443\u043a\u0432\u0430 \u0421\u0442\u0440\u043e\u043a\u0430. \u041f\u0440\u0438\u043c\u0435\u0440: !\u0411 3\n> ");

        wchar_t cmd[16];
        int rowNum;
        if (wscanf(L"%15s %d", cmd, &rowNum) != 2) {
            wprintf(L"\u041d\u0435\u043f\u0440\u0430\u0432\u0438\u043b\u044c\u043d\u044b\u0439 \u0432\u0432\u043e\u0434! \u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
            waitEnter();
            continue;
        }

        bool isEnemyMove = false;
        wchar_t* colStr = cmd;
        if (cmd[0] == L'!') {
            isEnemyMove = true;
            colStr = cmd + 1;
        }

        int c = parseColumn(colStr);
        int r = rowNum - 1;
        if (c < 0 || r < 0 || r >= SIZE) {
            wprintf(L"\u041d\u0435\u043f\u0440\u0430\u0432\u0438\u043b\u044c\u043d\u044b\u0435 \u043a\u043e\u043e\u0440\u0434\u0438\u043d\u0430\u0442\u044b! \u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
            waitEnter();
            continue;
        }

        if (isEnemyMove) {
            if (playerField[r][c] == 'X' || playerField[r][c] == '*') {
                wprintf(L"\u0421\u044e\u0434\u0430 \u0443\u0436\u0435 \u0441\u0442\u0440\u0435\u043b\u044f\u043b\u0438! \u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
                waitEnter();
                continue;
            }
            if (playerField[r][c] == '#') {
                playerField[r][c] = 'X';
                if (isShipSunk(playerField, r, c)) {
                    markAroundSunkShip(playerField, r, c);
                    wprintf(L"\u0421\u043a\u0430\u0436\u0438 \u0441\u043e\u043f\u0435\u0440\u043d\u0438\u043a\u0443: \u0423\u0411\u0418\u041b! (%s, %d)\n", colNames[c], r + 1);
                }
                else {
                    wprintf(L"\u0421\u043a\u0430\u0436\u0438 \u0441\u043e\u043f\u0435\u0440\u043d\u0438\u043a\u0443: \u0420\u0410\u041d\u0418\u041b! (%s, %d)\n", colNames[c], r + 1);
                }
            }
            else {
                playerField[r][c] = '*';
                wprintf(L"\u0421\u043a\u0430\u0436\u0438 \u0441\u043e\u043f\u0435\u0440\u043d\u0438\u043a\u0443: \u041c\u0418\u041c\u041e (%s, %d). \u0422\u0432\u043e\u0439 \u0445\u043e\u0434!\n", colNames[c], r + 1);
            }
            wprintf(L"\u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
            waitEnter();
            continue;
        }
        wchar_t resultStr[16];
        if (wscanf(L"%15s", resultStr) != 1) {
            wprintf(L"\u0423\u043a\u0430\u0436\u0438 \u0440\u0435\u0437\u0443\u043b\u044c\u0442\u0430\u0442 (X, \u0423 \u0438\u043b\u0438 *)! \u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
            waitEnter();
            continue;
        }
        wchar_t rc = resultStr[0];
        bool isHit = (rc == L'X' || rc == L'x' || rc == L'\u0425' || rc == L'\u0445');
        bool isSunk = (rc == L'\u0423' || rc == L'\u0443' || rc == L'U' || rc == L'u' || rc == L'K' || rc == L'k' || rc == L'\u041a' || rc == L'\u043a');
        bool isMiss = (rc == L'*');
        if (!isHit && !isSunk && !isMiss) {
            wprintf(L"\u0420\u0435\u0437\u0443\u043b\u044c\u0442\u0430\u0442 \u0434\u043e\u043b\u0436\u0435\u043d \u0431\u044b\u0442\u044c X (\u0440\u0430\u043d\u0438\u043b), \u0423 (\u0443\u0431\u0438\u043b) \u0438\u043b\u0438 * (\u043c\u0438\u043c\u043e)!\n\u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
            waitEnter();
            continue;
        }
        if (marksField[r][c] != '~') {
            wprintf(L"\u0421\u044e\u0434\u0430 \u0443\u0436\u0435 \u043e\u0442\u043c\u0435\u0447\u0435\u043d\u043e! \u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
            waitEnter();
            continue;
        }
        if (isSunk) {
            marksField[r][c] = 'X';
            markAroundSunkShip(marksField, r, c);
            wprintf(L"\u041a\u043e\u0440\u0430\u0431\u043b\u044c \u043f\u043e\u0442\u043e\u043f\u043b\u0435\u043d \u0438 \u043e\u0431\u0432\u0435\u0434\u0451\u043d! \u0421\u0442\u0440\u0435\u043b\u044f\u0439 \u0441\u043d\u043e\u0432\u0430.\n");
        }
        else if (isHit) {
            marksField[r][c] = 'X';
            wprintf(L"\u041f\u043e\u043f\u0430\u043b! \u0421\u0442\u0440\u0435\u043b\u044f\u0439 \u0441\u043d\u043e\u0432\u0430.\n");
        }
        else {
            marksField[r][c] = '*';
            wprintf(L"\u041c\u0438\u043c\u043e. \u0422\u0435\u043f\u0435\u0440\u044c \u0445\u043e\u0434 \u0441\u043e\u043f\u0435\u0440\u043d\u0438\u043a\u0430 (\u0432\u0432\u0435\u0434\u0438 !\u0411\u0443\u043a\u0432\u0430 \u0421\u0442\u0440\u043e\u043a\u0430).\n");
        }
        wprintf(L"\u041d\u0430\u0436\u043c\u0438\u0442\u0435 Enter...");
        waitEnter();
    }
    return 0;
}