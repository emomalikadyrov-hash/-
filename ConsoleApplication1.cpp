#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <string.h>
#include <stdlib.h>
#include <windows.h>

#define SIZE 10
#define SHIPS_COUNT 10

#define SCR_W 100
#define SCR_H 45

struct Ship
{
    int length, row, col, isHorizontal, hits, sunk;
};

static const char* RU_COLS[SIZE] = {
    "А","Б","В","Г","Д","Е","Ж","З","И","К"
};

static const int SHIP_LENGTHS[SHIPS_COUNT] = {
    1,1,1,1,  2,2,2,  3,3,  4
};

static int reportMove = 0;
static FILE* reportFile = NULL;

static HANDLE gHout = NULL;

/* Строка нижней зоны (ввод/сообщения). Задаётся в drawMainScreen
   и временно переопределяется в setup(). */
static int gMsgTop = 30;

/* ===================== КОНСОЛЬНЫЕ ХЕЛПЕРЫ ===================== */

static void gotoxy(int x, int y)
{
    COORD p;
    p.X = (SHORT)x;
    p.Y = (SHORT)y;
    SetConsoleCursorPosition(gHout, p);
}

static void hideCursor(void)
{
    CONSOLE_CURSOR_INFO ci;
    GetConsoleCursorInfo(gHout, &ci);
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(gHout, &ci);
}

static void showCursor(void)
{
    CONSOLE_CURSOR_INFO ci;
    GetConsoleCursorInfo(gHout, &ci);
    ci.bVisible = TRUE;
    SetConsoleCursorInfo(gHout, &ci);
}

static void setConsoleSize(int w, int h)
{
    SMALL_RECT r;
    COORD sz;
    r.Left = 0; r.Top = 0; r.Right = (SHORT)(w - 1); r.Bottom = (SHORT)(h - 1);
    sz.X = (SHORT)w; sz.Y = (SHORT)h;
    SetConsoleWindowInfo(gHout, TRUE, &r);
    SetConsoleScreenBufferSize(gHout, sz);
}

static void putLine(int x, int y, const char* s)
{
    DWORD written;
    int len = (int)strlen(s);
    int i;
    gotoxy(x, y);
    if (len > 0) WriteConsoleA(gHout, s, (DWORD)len, &written, NULL);
    for (i = len; i < SCR_W; ++i) WriteConsoleA(gHout, " ", 1, &written, NULL);
}

static void clearLine(int y)
{
    putLine(0, y, "");
}

static void msgLine(const char* s)
{
    putLine(0, gMsgTop, s);
    gotoxy((int)strlen(s), gMsgTop);
}

/* ===================== ОТЧЁТ ===================== */

void reportOpen(void)
{
    reportFile = fopen("report.txt", "w");
    if (reportFile)
    {
        fprintf(reportFile, "=== ОТЧЁТ ПО ИГРЕ В МОРСКОЙ БОЙ ===\n");
        fprintf(reportFile, "Флот: 4x1, 3x2, 2x3, 1x4 (всего %d кораблей)\n\n", SHIPS_COUNT);
        fprintf(reportFile, "%-4s %-10s %-10s %s\n", "№", "Кто", "Куда", "Результат");
        fprintf(reportFile, "-----------------------------------------------\n");
        fflush(reportFile);
    }
}

void reportClose(void)
{
    if (reportFile)
    {
        fprintf(reportFile, "\n=== ИТОГ ===\n");
        fprintf(reportFile, "Всего ходов: %d\n", reportMove);
        fclose(reportFile);
        reportFile = NULL;
    }
}

void reportAdd(const char* who, int r, int c, const char* result)
{
    reportMove++;
    if (reportFile)
    {
        fprintf(reportFile, "%-4d %-10s %2d-%-7s %s\n",
            reportMove, who, r + 1, RU_COLS[c], result);
        fflush(reportFile);
    }
}

/* ===================== ПОЛЕ ===================== */

void initBoard(char b[SIZE][SIZE])
{
    int i, j;
    for (i = 0; i < SIZE; ++i)
        for (j = 0; j < SIZE; ++j) b[i][j] = '~';
}

int drawBoardAt(int x, int y, char b[SIZE][SIZE], int hideShips, const char* title)
{
    int i, j, p;
    char line[128];

    p = 0;
    p += snprintf(line + p, sizeof(line) - p, "=== %s ===", title);
    putLine(x, y, line);
    y++;

    p = 0;
    p += snprintf(line + p, sizeof(line) - p, "    ");
    for (j = 0; j < SIZE; ++j)
        p += snprintf(line + p, sizeof(line) - p, "%s ", RU_COLS[j]);
    putLine(x, y, line);
    y++;

    for (i = 0; i < SIZE; ++i)
    {
        p = 0;
        p += snprintf(line + p, sizeof(line) - p, "%2d  ", i + 1);
        for (j = 0; j < SIZE; ++j)
        {
            char c = b[i][j];
            if (hideShips && c == 'O') c = '~';
            p += snprintf(line + p, sizeof(line) - p, "%c ", c);
        }
        putLine(x, y, line);
        y++;
    }
    return y;
}

int inside(int r, int c, int len, int h)
{
    return h ? (r >= 0 && r < SIZE && c >= 0 && c + len - 1 < SIZE)
        : (c >= 0 && c < SIZE && r >= 0 && r + len - 1 < SIZE);
}

int cellFree(char b[SIZE][SIZE], int r, int c)
{
    int dr, dc;
    for (dr = -1; dr <= 1; ++dr)
        for (dc = -1; dc <= 1; ++dc)
        {
            int nr = r + dr, nc = c + dc;
            if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE && b[nr][nc] != '~')
                return 0;
        }
    return 1;
}

int canPlace(char b[SIZE][SIZE], int r, int c, int len, int h)
{
    int i;
    if (!inside(r, c, len, h)) return 0;
    for (i = 0; i < len; ++i)
    {
        int rr = r, cc = c;
        if (h) cc += i; else rr += i;
        if (!cellFree(b, rr, cc)) return 0;
    }
    return 1;
}

void putShip(char b[SIZE][SIZE], struct Ship* s)
{
    int i;
    for (i = 0; i < s->length; ++i)
    {
        int r = s->row, c = s->col;
        if (s->isHorizontal) c += i; else r += i;
        b[r][c] = 'O';
    }
}

int shipHas(struct Ship* s, int r, int c)
{
    int i;
    for (i = 0; i < s->length; ++i)
    {
        int rr = s->row, cc = s->col;
        if (s->isHorizontal) cc += i; else rr += i;
        if (rr == r && cc == c) return 1;
    }
    return 0;
}

/* ===================== ЗАКРЕПЛЁННЫЙ ЭКРАН ===================== */

int drawMainScreen(char myBoard[SIZE][SIZE], char enemyView[SIZE][SIZE],
    int mySunk, int enemySunk, int n)
{
    int y = 0;
    char line[128];

    putLine(0, y++, "=== МОРСКОЙ БОЙ ===");
    snprintf(line, sizeof(line), "Флот: 4x1, 3x2, 2x3, 1x4 (всего %d кораблей).", SHIPS_COUNT);
    putLine(0, y++, line);
    putLine(0, y++, "q — выход. Строки 1..10, столбцы А..К.");

    y = drawBoardAt(0, y, myBoard, 0, "МОЁ ПОЛЕ");
    y = drawBoardAt(0, y, enemyView, 1, "ПОЛЕ ПРОТИВНИКА");

    snprintf(line, sizeof(line),
        "Счёт: моих потоплено %d/%d | противника потоплено %d/%d | ходов: %d",
        mySunk, n, enemySunk, n, reportMove);
    putLine(0, y++, line);

    putLine(0, y++, "=== МЕНЮ ===");
    putLine(0, y++, "  1. Расставить корабли");
    putLine(0, y++, "  2. Противник стрелял");
    putLine(0, y++, "  3. Мой выстрел");
    putLine(0, y++, "  4. Отчёт");
    putLine(0, y++, "  5. Выход");

    gMsgTop = y;
    return y;
}

/* ===================== ВВОД ===================== */

int readRow(int* row)
{
    char buf[32];
    int v;
    msgLine("Строка (1-10): ");
    showCursor();
    if (scanf("%31s", buf) != 1) { hideCursor(); return 0; }
    hideCursor();
    if (buf[0] == 'q' || buf[0] == 'Q' || buf[0] == 'й' || buf[0] == 'Й') return 0;
    if (sscanf(buf, "%d", &v) != 1 || v < 1 || v > SIZE)
    {
        msgLine("Ошибка: число 1..10");
        return -1;
    }
    *row = v - 1;
    return 1;
}

int readCol(int* col)
{
    char buf[32];
    unsigned char b0, b1;
    msgLine("Столбец (А-К): ");
    showCursor();
    if (scanf("%31s", buf) != 1) { hideCursor(); return 0; }
    hideCursor();
    if (buf[0] == 'q' || buf[0] == 'Q') return 0;

    b0 = (unsigned char)buf[0];
    b1 = (unsigned char)buf[1];

    if (b0 >= 'a' && b0 <= 'j') { *col = b0 - 'a'; return 1; }
    if (b0 >= 'A' && b0 <= 'J') { *col = b0 - 'A'; return 1; }

    if (b0 == 0xD0 && b1 != 0)
    {
        if (b1 >= 0xB0 && b1 <= 0xBA) { *col = b1 - 0xB0; return 1; }
        if (b1 >= 0x90 && b1 <= 0x9A) { *col = b1 - 0x90; return 1; }
    }
    if (b0 >= 0xC0 && b0 <= 0xCA && b1 == 0)
    {
        int idx = b0 - 0xC0;
        if (idx == 9) return 0;
        if (idx > 9) idx -= 1;
        *col = idx; return 1;
    }
    if (b0 >= 0xE0 && b0 <= 0xEA && b1 == 0)
    {
        int idx = b0 - 0xE0;
        if (idx == 9) return 0;
        if (idx > 9) idx -= 1;
        *col = idx; return 1;
    }
    msgLine("Ошибка: буква А..К");
    return -1;
}

int readResult(void)
{
    while (1)
    {
        char a[8];
        char ch;
        msgLine("(м)имо / (р)анил / (у)бил : ");
        showCursor();
        if (scanf("%7s", a) != 1) { hideCursor(); return -1; }
        hideCursor();
        ch = a[0];
        if (ch == 'q' || ch == 'Q') return -1;
        if (ch == 'м' || ch == 'М' || ch == 'm' || ch == 'M') return 0;
        if (ch == 'р' || ch == 'Р' || ch == 'r' || ch == 'R') return 1;
        if (ch == 'у' || ch == 'У' || ch == 'u' || ch == 'U') return 2;
        msgLine("Ошибка: м, р или у");
    }
}

/* ===================== РАССТАНОВКА ===================== */
/* Верхняя справка (y=0..2) и «МОЁ ПОЛЕ» (y=3) остаются на месте.
   Ввод идёт сразу под доской (gMsgTop временно = y+1), без пропасти.
   После выхода gMsgTop восстанавливается. */
int setup(char b[SIZE][SIZE], const int* lens, int n, struct Ship s[])
{
    int k, y, yy;
    int savedMsgTop = gMsgTop;
    char line[128];
    initBoard(b);

    for (k = 0; k < n; ++k)
    {
        while (1)
        {
            int r, c, o, rr, cc;
            char ob[8];

            snprintf(line, sizeof(line), "=== РАССТАНОВКА (корабль %d из %d, длина %d) ===",
                k + 1, n, lens[k]);
            putLine(0, 0, line);
            putLine(0, 1, "Флот: 4x1, 3x2, 2x3, 1x4 (всего 10 кораблей).");
            putLine(0, 2, "Строки 1..10, столбцы А..К. Ориентация: h — вправо, v — вниз.");

            y = drawBoardAt(0, 3, b, 0, "МОЁ ПОЛЕ");

            putLine(0, y, "Идёт расстановка. Введите строку, столбец и ориентацию (h/v).");
            gMsgTop = y + 1;

            for (yy = gMsgTop; yy < savedMsgTop; ++yy) clearLine(yy);

            rr = readRow(&r); if (rr == 0) { gMsgTop = savedMsgTop; return 0; }
            if (rr == -1) continue;
            cc = readCol(&c); if (cc == 0) { gMsgTop = savedMsgTop; return 0; }
            if (cc == -1) continue;

            msgLine("Ориентация (h — вправо, v — вниз): ");
            showCursor();
            if (scanf("%7s", ob) != 1) { hideCursor(); gMsgTop = savedMsgTop; return 0; }
            hideCursor();
            o = (ob[0] == 'h' || ob[0] == 'H' || ob[0] == 'г' || ob[0] == 'Г');

            if (!canPlace(b, r, c, lens[k], o))
            {
                msgLine("Ошибка: нельзя поставить здесь.");
                continue;
            }
            s[k].length = lens[k];
            s[k].row = r; s[k].col = c; s[k].isHorizontal = o;
            s[k].hits = 0; s[k].sunk = 0;
            putShip(b, &s[k]);
            break;
        }
    }

    gMsgTop = savedMsgTop;
    return 1;
}

int enemyShot(char b[SIZE][SIZE], struct Ship s[], int n)
{
    int r, c, rr, cc, k;
    struct Ship* hs;
    int res, i;

    rr = readRow(&r); if (rr == 0) return 0; if (rr == -1) return -1;
    cc = readCol(&c); if (cc == 0) return 0; if (cc == -1) return -1;

    if (b[r][c] != '~' && b[r][c] != 'O')
    {
        msgLine("Сюда уже стреляли.");
        return -1;
    }
    hs = NULL;
    for (k = 0; k < n; ++k) if (shipHas(&s[k], r, c)) { hs = &s[k]; break; }

    if (hs == NULL)
    {
        char line[128];
        snprintf(line, sizeof(line), "(%d, %s) — мимо.", r + 1, RU_COLS[c]);
        msgLine(line);
        b[r][c] = '.';
        reportAdd("Противник", r, c, "мимо");
        return 1;
    }
    {
        char line[128];
        snprintf(line, sizeof(line), "(%d, %s) — мой корабль.", r + 1, RU_COLS[c]);
        msgLine(line);
    }
    res = readResult();
    if (res == -1) return 0;
    if (res == 0) { b[r][c] = '.'; reportAdd("Противник", r, c, "мимо"); }
    else if (res == 1) { b[r][c] = 'X'; hs->hits++; reportAdd("Противник", r, c, "ранил"); }
    else
    {
        hs->hits = hs->length; hs->sunk = 1;
        for (i = 0; i < hs->length; ++i)
        {
            int sr = hs->row, sc = hs->col;
            if (hs->isHorizontal) sc += i; else sr += i;
            b[sr][sc] = '*';
        }
        reportAdd("Противник", r, c, "УБИЛ");
    }
    return 1;
}

int myShot(char view[SIZE][SIZE])
{
    int r, c, rr, cc, res;

    rr = readRow(&r); if (rr == 0) return 0; if (rr == -1) return -1;
    cc = readCol(&c); if (cc == 0) return 0; if (cc == -1) return -1;

    if (view[r][c] != '~')
    {
        msgLine("Сюда уже стреляли.");
        return -1;
    }
    res = readResult();
    if (res == -1) return 0;
    if (res == 0) { view[r][c] = '.'; reportAdd("Я", r, c, "мимо"); return 1; }
    if (res == 1) { view[r][c] = 'X'; reportAdd("Я", r, c, "ранил"); return 1; }

    view[r][c] = '*';
    reportAdd("Я", r, c, "УБИЛ");
    msgLine("Остальные клетки (q — конец):");
    while (1)
    {
        char buf[32];
        int er, ec, cr, v;
        msgLine("Клетка: ");
        showCursor();
        if (scanf("%31s", buf) != 1) { hideCursor(); break; }
        hideCursor();
        if (buf[0] == 'q' || buf[0] == 'Q') break;
        if (sscanf(buf, "%d", &v) != 1) continue;
        if (v < 1 || v > SIZE) { msgLine("Плохая строка (1..10)"); continue; }
        er = v - 1;
        cr = readCol(&ec);
        if (cr == 0) break;
        if (cr == -1) continue;
        view[er][ec] = '*';
    }
    return 3;
}

/* ===================== MAIN ===================== */

int main(void)
{
    char myBoard[SIZE][SIZE];
    char enemyView[SIZE][SIZE];
    struct Ship myShips[SHIPS_COUNT];
    int n = SHIPS_COUNT;
    int mySunk = 0, enemySunk = 0;
    int haveSetup = 0, running = 1;

    gHout = GetStdHandle(STD_OUTPUT_HANDLE);

    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "Russian");
    setConsoleSize(SCR_W, SCR_H);
    hideCursor();

    initBoard(myBoard);
    initBoard(enemyView);
    reportOpen();

    drawMainScreen(myBoard, enemyView, mySunk, enemySunk, n);

    while (running)
    {
        int ch = 0;
        msgLine("Выбор: ");
        showCursor();
        if (scanf("%d", &ch) != 1) break;
        hideCursor();

        if (ch == 1)
        {
            if (setup(myBoard, SHIP_LENGTHS, n, myShips))
            {
                haveSetup = 1;
                mySunk = 0; enemySunk = 0;
                initBoard(enemyView);
                drawMainScreen(myBoard, enemyView, mySunk, enemySunk, n);
                msgLine("Корабли расставлены. Enter...");
                showCursor();
                while (getchar() != '\n') {}
                getchar();
                hideCursor();
                drawMainScreen(myBoard, enemyView, mySunk, enemySunk, n);
            }
        }
        else if (ch == 2)
        {
            if (!haveSetup)
            {
                msgLine("Сначала п.1.");
                continue;
            }
            {
                int res = enemyShot(myBoard, myShips, n);
                if (res == 1)
                {
                    int k, cnt = 0;
                    for (k = 0; k < n; ++k) if (myShips[k].sunk) cnt++;
                    mySunk = cnt;
                    drawMainScreen(myBoard, enemyView, mySunk, enemySunk, n);
                    if (mySunk >= n)
                    {
                        msgLine("*** ВЫ ПРОИГРАЛИ *** Enter...");
                        showCursor();
                        while (getchar() != '\n') {}
                        getchar();
                        hideCursor();
                        running = 0;
                    }
                }
            }
        }
        else if (ch == 3)
        {
            if (!haveSetup)
            {
                msgLine("Сначала п.1.");
                continue;
            }
            {
                int res = myShot(enemyView);
                if (res == 3)
                {
                    enemySunk++;
                    drawMainScreen(myBoard, enemyView, mySunk, enemySunk, n);
                    if (enemySunk >= n)
                    {
                        msgLine("*** ВЫ ПОБЕДИЛИ *** Enter...");
                        showCursor();
                        while (getchar() != '\n') {}
                        getchar();
                        hideCursor();
                        running = 0;
                    }
                }
                else
                {
                    drawMainScreen(myBoard, enemyView, mySunk, enemySunk, n);
                }
            }
        }
        else if (ch == 4)
        {
            FILE* f = fopen("report.txt", "r");
            int yy;
            for (yy = gMsgTop; yy < SCR_H; ++yy) putLine(0, yy, "");
            if (!f)
            {
                msgLine("Отчёт не создан.");
            }
            else
            {
                char line[256];
                yy = gMsgTop;
                while (fgets(line, sizeof(line), f) && yy < SCR_H - 2)
                {
                    size_t L = strlen(line);
                    while (L > 0 && (line[L - 1] == '\n' || line[L - 1] == '\r')) line[--L] = '\0';
                    putLine(0, yy++, line);
                }
                fclose(f);
                {
                    char tail[64];
                    snprintf(tail, sizeof(tail), "Enter... (строк отчёта: %d)", yy - gMsgTop);
                    putLine(0, yy, tail);
                }
                showCursor();
                while (getchar() != '\n') {}
                getchar();
                hideCursor();
                for (yy = gMsgTop; yy < SCR_H; ++yy) putLine(0, yy, "");
                drawMainScreen(myBoard, enemyView, mySunk, enemySunk, n);
            }
        }
        else if (ch == 5)
        {
            running = 0;
        }
        else
        {
            msgLine("Нет такого пункта.");
        }
    }

    reportClose();

    {
        int yy;
        for (yy = gMsgTop; yy < SCR_H; ++yy) putLine(0, yy, "");
    }
    {
        char line[128];
        snprintf(line, sizeof(line), "Игра завершена. Отчёт: report.txt (ходов: %d).", reportMove);
        putLine(0, gMsgTop, line);
    }

    return 0;
}