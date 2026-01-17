#include <iostream>
#include "Network.hpp"

int main()
{
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	NetWork::Manager manager;

	sockaddr_in localAddr;
	localAddr.sin_addr.s_addr = ADDR_ANY;
	localAddr.sin_family = AF_INET;
	localAddr.sin_port = htons(1888);

	manager.Bind(localAddr);

	while (true)
	{
		manager.Update();
		Sleep(100);
	}

	return 0;
}

