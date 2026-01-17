#include <iostream>
#include "Network.hpp"

int main()
{
	NetWork::Manager manager;

	sockaddr_in localAddr;
	localAddr.sin_addr.s_addr = ADDR_ANY;
	localAddr.sin_family = AF_INET;
	localAddr.sin_port = htons(1888);
	NetWork::Address addr(localAddr);

	manager.Bind(addr);

	while (true)
	{
		manager.Update();
		Sleep(100);
	}

	return 0;
}

