#include "pch.h"
#include <iostream>
#include <WinSock2.h>
#include <ws2tcpip.h>
#include <queue>
#include <conio.h>
#include <string>
#pragma comment(lib, "Ws2_32.lib")

struct ReceiveQueue
{
	SOCKET socket;
	std::queue<std::pair<sockaddr_in, char*>> receiveQueue;
	LPCRITICAL_SECTION cs;

	ReceiveQueue()
	{
		socket = INVALID_SOCKET;
		cs = nullptr;
	}
};

DWORD WINAPI Receive(LPVOID ptr)
{
	ReceiveQueue* newPtr = (ReceiveQueue*)ptr;

	char* receive = new char[1024];
	while (true)
	{
		sockaddr_in recvAddr;
		int len = sizeof(recvAddr);
		int size = recvfrom(newPtr->socket, receive, 1024, 0, (sockaddr*)&recvAddr, &len);
		if (size > 0)
		{
			EnterCriticalSection(newPtr->cs);
			newPtr->receiveQueue.push(std::pair<sockaddr_in, char*>(recvAddr, receive));
			LeaveCriticalSection(newPtr->cs);

			receive = new char[1024];
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int main()
{
	Sleep(1000);
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == INVALID_SOCKET)
	{
		std::cout << "Error while creating socket : " << WSAGetLastError() << std::endl;
		return 0;
	}

	sockaddr_in sendAddr;
	if (inet_pton(AF_INET, "10.10.137.11", &sendAddr.sin_addr) <= 0)
		return false;
	sendAddr.sin_family = AF_INET;
	sendAddr.sin_port = htons(1888);

	CRITICAL_SECTION cs;
	InitializeCriticalSection(&cs);

	ReceiveQueue context;
	context.socket = s;
	context.cs = &cs;

	HANDLE thread = CreateThread(
		nullptr,
		0,
		Receive,
		&context,
		CREATE_SUSPENDED,
		nullptr
	);

	if (thread == NULL)
		ExitProcess(1);

	ResumeThread(thread);

	while (true)
	{
		std::string buffer;
		std::getline(std::cin, buffer);
		if (sendto(s, buffer.c_str(), strlen(buffer.c_str()) + 1, 0, (sockaddr*)&sendAddr, sizeof(sendAddr)) != strlen(buffer.c_str()) + 1)
			return false;
	}

	closesocket(s);
	WSACleanup();

	return 0;
}