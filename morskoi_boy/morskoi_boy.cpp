#include <iostream>
#include <Windows.h>
#include <string>
#include <io.h>
#include <fcntl.h>

using namespace std;

struct Ship
{
	int length = 2;
	bool isHorizontal = true;
	int row = 4;
	int col = 4;
};
struct ship2
{
	int length = 3;
	bool isHorizontal = false;
	int row = 4;
	int col = 2;
};

struct ship3
{
	int length = 1;
	bool isHorizontal = true;
	int row = 6;
	int col = 4;
};

struct ship4
{
	int length = 4;
	bool isHorizontal = true;
	int row = 2;
	int col = 2;
};

struct ship5
{
	int length = 3;
	bool isHorizontal = true;
	int row = 2;
	int col = 7;
};

struct ship6
{
	int length = 2;
	bool isHorizontal = false;
	int row = 4;
	int col = 8;
};

struct ship7
{
	int length = 2;
	bool isHorizontal = true;
	int row = 8;
	int col = 2;
};

struct ship8
{
	int length = 1;
	bool isHorizontal = true;
	int row = 6;
	int col = 6;
};

struct ship9
{
	int length = 1;
	bool isHorizontal = true;
	int row = 8;
	int col = 6;
};

struct ship10
{
	int length = 1;
	bool isHorizontal = true;
	int row = 10;
	int col = 9;
};

const int SIZE1 = 12;
char arry[SIZE1][SIZE1];
char vrag_arry[SIZE1][SIZE1];

void moe_pole()
{
	for (int i = 0; i < SIZE1; i++)
	{
		for (int i1 = 0; i1 < SIZE1; i1++)
		{
			if (i == 0 || i1 == 0 || i == SIZE1 - 1 || i1 == SIZE1 - 1)
			{
				arry[i][i1] = '#';
				vrag_arry[i][i1] = '#';
			}
			else
			{
				arry[i][i1] = '~';
				vrag_arry[i][i1] = '~';
			}
		}
	}

	Ship korabl;
	for (int k = 0; k < korabl.length; k++)
	{
		if (korabl.isHorizontal == true)
		{
			arry[korabl.row][korabl.col + k] = '*';
		}
		else
		{
			arry[korabl.row + k][korabl.col] = '*';
		}
	}

	ship2 korablik;
	for (int k1 = 0; k1 < korablik.length; k1++)
	{
		if (korablik.isHorizontal == true)
		{
			arry[korablik.row][korablik.col + k1] = '*';
		}
		else
		{
			arry[korablik.row + k1][korablik.col] = '*';
		}
	}

	ship3 korablishe;
	for (int k2 = 0; k2 < korablishe.length; k2++)
	{
		if (korablishe.isHorizontal == true)
		{
			arry[korablishe.row][korablishe.col + k2] = '*';
		}
		else
		{
			arry[korablishe.row + k2][korablishe.col] = '*';
		}
	}

	ship4 k;
	for (int k3 = 0; k3 < k.length; k3++)
	{
		if (k.isHorizontal == true)
		{
			arry[k.row][k.col + k3] = '*';
		}
		else
		{
			arry[k.row + k3][k.col] = '*';
		}
	}

	ship5 ko;
	for (int k4 = 0; k4 < ko.length; k4++)
	{
		if (ko.isHorizontal == true)
		{
			arry[ko.row][ko.col + k4] = '*';
		}
		else
		{
			arry[ko.row + k4][ko.col] = '*';
		}
	}

	ship6 kor;
	for (int k5 = 0; k5 < kor.length; k5++)
	{
		if (kor.isHorizontal == true)
		{
			arry[kor.row][kor.col + k5] = '*';
		}
		else
		{
			arry[kor.row + k5][kor.col] = '*';
		}
	}

	ship7 kora;
	for (int k6 = 0; k6 < kora.length; k6++)
	{
		if (kora.isHorizontal == true)
		{
			arry[kora.row][kora.col + k6] = '*';
		}
		else
		{
			arry[kora.row + k6][kora.col] = '*';
		}
	}

	ship8 korab;
	for (int k7 = 0; k7 < korab.length; k7++)
	{
		if (korab.isHorizontal == true)
		{
			arry[korab.row][korab.col + k7] = '*';
		}
		else
		{
			arry[korab.row + k7][korab.col] = '*';
		}
	}

	ship9 korb;
	for (int k7 = 0; k7 < korb.length; k7++)
	{
		if (korb.isHorizontal == true)
		{
			arry[korb.row][korb.col + k7] = '*';
		}
		else
		{
			arry[korb.row + k7][korb.col] = '*';
		}
	}

	ship10 korbl;
	for (int k6 = 0; k6 < korbl.length; k6++)
	{
		if (korbl.isHorizontal == true)
		{
			arry[korbl.row][korbl.col + k6] = '*';
		}
		else
		{
			arry[korbl.row + k6][korbl.col] = '*';
		}
	}
}

void vistel()
{
	wstring bukva;
	int vistrel;
	int x;
	int y;
	while (1)
	{
		printf("куда стрелять по горизонтали? буква от а до к \n");

		wcin >> bukva;

		if (bukva == L"А" || bukva == L"а") {
			y = 1;
		}
		else if (bukva == L"Б" || bukva == L"б") {
			y = 2;
		}
		else if (bukva == L"В" || bukva == L"в") {
			y = 3;
		}
		else if (bukva == L"Г" || bukva == L"г") {
			y = 4;
		}
		else if (bukva == L"Д" || bukva == L"д") {
			y = 5;
		}
		else if (bukva == L"Е" || bukva == L"е") {
			y = 6;
		}
		else if (bukva == L"Ж" || bukva == L"ж") {
			y = 7;
		}
		else if (bukva == L"З" || bukva == L"з") {
			y = 8;
		}
		else if (bukva == L"И" || bukva == L"и") {
			y = 9;
		}
		else if (bukva == L"К" || bukva == L"к") {
			y = 10;
		}
		else {
			y = 0;
		}

		printf("куда стрелять? по вертикали от 1 до 10 \n");
		wcin >> x;
		printf("попал? да - 1\n");
		wcin >> vistrel;

		if (vistrel == 1)
		{
			vrag_arry[x][y] = 'X';
		}
		else
		{
			vrag_arry[x][y] = '@';
		}
		printf("\n");
		break;
	}
}

void hod_vraga()
{
	wstring bukva;
	int x, y;

	while (1)
	{
		printf("Куда выстрелил противник по горизонтали? (буква от а до к)\n");

		wcin >> bukva;

		if (bukva == L"А" || bukva == L"а") {
			y = 1;
		}
		else if (bukva == L"Б" || bukva == L"б") {
			y = 2;
		}
		else if (bukva == L"В" || bukva == L"в") {
			y = 3;
		}
		else if (bukva == L"Г" || bukva == L"г") {
			y = 4;
		}
		else if (bukva == L"Д" || bukva == L"д") {
			y = 5;
		}
		else if (bukva == L"Е" || bukva == L"е") {
			y = 6;
		}
		else if (bukva == L"Ж" || bukva == L"ж") {
			y = 7;
		}
		else if (bukva == L"З" || bukva == L"з") {
			y = 8;
		}
		else if (bukva == L"И" || bukva == L"и")
		{
			y = 9;
		}
		else if (bukva == L"К" || bukva == L"к")
		{
			y = 10;
		}
		else
		{
			y = 0;
		}

		printf("Куда выстрелил противник по вертикали? (от 1 до 10)\n");
		wcin >> x;

		if (x < 1 || x > 10 || y == 0) {
			printf("Ошибка ввода! Попробуйте снова.\n");
			continue;
		}

		if (arry[x][y] == '*') {
			printf("Противник ПОПАЛ!\n");
			arry[x][y] = 'X';
		}
		else if (arry[x][y] == '~')
		{
			printf("Противник ПРОМАХНУЛСЯ!\n");
			arry[x][y] = '@';
		}
		else
		{
			printf("Сюда уже стреляли!\n");
			continue;
		}
		printf("\n");
		break;
	}
}

void vivod()
{
	printf(" \n\n            ===МОЕ ПОЛЕ===                                   ===ЧУЖОЕ ПОЛЕ=== \n\n");
	printf("      А  Б  В  Г  Д  Е  Ж  З  И  К                       А  Б  В  Г  Д  Е  Ж  З  И  К\n");
	for (int i = 0; i < SIZE1; i++)
	{
		if (i > 0 && i < SIZE1 - 1)
		{
			printf("%2d", i);
		}
		else
		{
			printf("  ");
		}
		for (int i1 = 0; i1 < SIZE1; i1++)
		{
			if (i == 0 && i1 == 0)
			{
				printf(" ╔═");
			}
			else if (i == 0 && i1 == SIZE1 - 1)
			{
				printf("═╗ ");
			}
			else if (i == SIZE1 - 1 && i1 == 0)
			{
				printf(" ╚═");
			}
			else if (i == SIZE1 - 1 && i1 == SIZE1 - 1)
			{
				printf("═╝ ");
			}
			else if (i == 0 || i == SIZE1 - 1)
			{
				printf("═══");
			}
			else if (i1 == SIZE1 - 1 || i1 == 0)
			{
				printf(" ║ ");
			}
			else
			{
				if (arry[i][i1] == '*')
				{
					printf("\033[94m %c \033[0m", arry[i][i1]);
				}
				else if (arry[i][i1] == 'X')
				{
					printf("\033[91m %c \033[0m", arry[i][i1]);
				}
				else if (arry[i][i1] == '@')
				{
					printf("\033[92m %c \033[0m", arry[i][i1]);
				}
				else if (arry[i][i1] == '~')
				{
					printf("\033[96m %c \033[0m", arry[i][i1]);
				}
			}
		}
		printf("             ");

			if (i > 0 && i < SIZE1 - 1)
			{
				printf("%2d", i);
			}
			else
			{
				printf("  ");
			}
			for (int i1 = 0; i1 < SIZE1; i1++)
			{
				if (i == 0 && i1 == 0)
				{
					printf(" ╔═");
				}
				else if (i == 0 && i1 == SIZE1 - 1)
				{
					printf("═╗ ");
				}
				else if (i == SIZE1 - 1 && i1 == 0)
				{
					printf(" ╚═");
				}
				else if (i == SIZE1 - 1 && i1 == SIZE1 - 1)
				{
					printf("═╝ ");
				}
				else if (i == 0 || i == SIZE1 - 1)
				{
					printf("═══");
				}
				else if (i1 == SIZE1 - 1 || i1 == 0)
				{
					printf(" ║ ");
				}
				else
				{
					if (vrag_arry[i][i1] == '*')
					{
						printf("\033[94m %c \033[0m", vrag_arry[i][i1]);
					}
					else if (vrag_arry[i][i1] == 'X')
					{
						printf("\033[91m %c \033[0m", vrag_arry[i][i1]);
					}
					else if (vrag_arry[i][i1] == '@')
					{
						printf("\033[92m %c \033[0m", vrag_arry[i][i1]);
					}
					else if(vrag_arry[i][i1] == '~')
					{
						printf("\033[96m %c \033[0m", vrag_arry[i][i1]);
					}
				}
			}
			printf("\n");
		}
	printf("\n");
}

int main()
{
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD dwMode = 0;
	GetConsoleMode(hOut, &dwMode);
	SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
	SetConsoleCP(65001);
	SetConsoleOutputCP(65001);
	_setmode(_fileno(stdin), _O_U16TEXT);

	printf("                                    === *********** ===\n                                    === МОРСКОЙ БОЙ ===\n                                    === *********** === \n \n");
	moe_pole();
	vivod();
	while (1)
	{
		hod_vraga();
		system("cls");
		vivod();
		printf("\n");
		printf("\n");
		vistel();
		system("cls");
		vivod();
	}

	return 0;
}