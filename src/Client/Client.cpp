#include "pch.h"
#include <iostream>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int cmdShow)
{
	/*AllocConsole();

	FILE* f;
	freopen_s(&f, "CONOUT$", "w", stdout);
	freopen_s(&f, "CONIN$", "r", stdin);
	printf("Console allocated.\n");
	std::string test;
	std::cout << "IP Adress: " << "\n";
	std::cin >> test;*/

	CPU_RUN(1024, 576);
	return 0;
}
