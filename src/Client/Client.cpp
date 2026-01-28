#include "pch.h"
#include <iostream>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int cmdShow)
{
	CPU_RUN(1024, 576, false);
	return 0;
}
