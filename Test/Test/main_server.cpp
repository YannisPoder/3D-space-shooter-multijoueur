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
		std::pair<sockaddr_in, NetWork::Package> pair;
		while (manager.Pull(pair))
		{
			char truc[15];
			memcpy(truc, pair.second.data(), 14);
			truc[14] = '\0';
			std::cout << truc;
		}
		Sleep(100);
	}

	return 0;
}

