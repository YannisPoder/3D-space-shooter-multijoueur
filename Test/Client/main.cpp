#include <iostream>
#include "Network.hpp"
#include <conio.h>

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int main()
{
	Sleep(1000);
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	NetWork::Manager manager;
	sockaddr_in sendAddr;
	if (inet_pton(AF_INET, "127.0.0.1", &sendAddr.sin_addr) <= 0)
		return false;
	sendAddr.sin_family = AF_INET;
	sendAddr.sin_port = htons(1888);
	NetWork::Address addr(sendAddr);

	while (true)
	{
		NetWork::Package package;
		std::string buffer = "Message test.";
		package.writeBody(buffer);
		package.writeHeader(1, NetWork::Package::FLAGS::QUESTION);
		if (manager.SendPackage(package, addr) == false)
			return false;
	}

	WSACleanup();

	return 0;
}