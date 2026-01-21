#include <iostream>
#include "Network.h"

int main()
{
	Sleep(1000);
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	Network::Manager manager;
	sockaddr_in sendAddr;
	if (inet_pton(AF_INET, "127.0.0.1", &sendAddr.sin_addr) <= 0)
		return false;
	sendAddr.sin_family = AF_INET;
	sendAddr.sin_port = htons(1888);

	while(true)
	{
		manager.Update();
		Network::Package package;
		char buffer[15] = "Message test.";
		package.writeBody(buffer, 15);
		package.writeHeader(Network::Package::FLAGS::QUESTION);
		manager.SendPackage(package, sendAddr);
	}

	WSACleanup();

	return 0;
}