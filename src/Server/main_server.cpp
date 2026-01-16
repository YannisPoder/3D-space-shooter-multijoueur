#include "pch.h"
#include <iostream>
#include <WinSock2.h>
#include <ws2tcpip.h>
#include <queue>
#include <unordered_map>
#include <map>
#pragma comment(lib, "Ws2_32.lib")

struct receiveContext
{
	SOCKET socket;
	std::queue<std::pair<sockaddr_in, std::string>> receiveQueue;
	LPCRITICAL_SECTION cs;

	receiveContext()
	{
		socket = INVALID_SOCKET;
		cs = nullptr;
	}
};

struct Address
{
	char ip[23];
	int port;

	Address(sockaddr_in& addr)
	{
		inet_ntop(AF_INET, &addr.sin_addr, ip, INET_ADDRSTRLEN);
		port = htons(addr.sin_port);
	}

	sockaddr_in ToSockAddrIn() const
	{
		sockaddr_in addr;
		inet_pton(AF_INET, ip, &addr.sin_addr);
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		return addr;
	}
};

bool operator==(const Address& a, const Address& b)
{
	return strcmp(a.ip, b.ip) == 0;
}

bool operator==(const sockaddr_in& a, const sockaddr_in& b)
{
	return a.sin_addr.s_addr == b.sin_addr.s_addr;
}	

struct Server
{
	receiveContext receive;
	std::queue<std::string> chat;
	std::vector<Address> clients;
	Server() = default;

	void Update()
	{ 
		EnterCriticalSection(receive.cs);
			while (receive.receiveQueue.empty() == false)
			{
				std::pair<sockaddr_in, std::string> pair = receive.receiveQueue.front();
				receive.receiveQueue.pop();

				Address addr = Address(pair.first);

				if (std::find(clients.begin(), clients.end(), addr) == clients.end())
					clients.emplace_back(addr);

				std::string msg = std::string(addr.ip) + ' ' + pair.second + '\n';
				chat.push(msg);
				std::cout << msg;
				for (auto it = clients.begin(); it != clients.end();)
				{
					sockaddr_in itAddr = it->ToSockAddrIn();
					if (*it == addr)
					{
						++it;
						continue;
					}

					int value = sendto(receive.socket, msg.c_str(), msg.size(), 0, (sockaddr*)&itAddr, sizeof(itAddr));
					if (value <= 0)
						it = clients.erase(it);
					else
						++it;
				}
			}
		LeaveCriticalSection(receive.cs);
	}
};


DWORD WINAPI Receive(LPVOID ptr)
{
	Server* newPtr = (Server*)ptr;

	char receive[1024 + 1];
	while (true)
	{
		sockaddr_in recvAddr;
		int len = sizeof(recvAddr);
		int size = recvfrom(newPtr->receive.socket, receive, 1024, 0, (sockaddr*)&recvAddr, &len);
		if (size > 0)
		{
			receive[size] = '\0';

			EnterCriticalSection(newPtr->receive.cs);
			newPtr->receive.receiveQueue.push(std::pair<sockaddr_in, std::string>(recvAddr,receive));
			LeaveCriticalSection(newPtr->receive.cs);
		}
	}
	return 0;
}

int main()
{
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == INVALID_SOCKET)
	{
		std::cout << "Error while creating socket : " << WSAGetLastError() << std::endl;
		return 0;
	}

	sockaddr_in localAddr;
	localAddr.sin_addr.s_addr = ADDR_ANY;
	localAddr.sin_family = AF_INET;
	localAddr.sin_port = htons(1888);

	if (bind(s, (sockaddr*)&localAddr, sizeof(localAddr)) != 0)
		return false;

	CRITICAL_SECTION cs;
	InitializeCriticalSection(&cs);

	receiveContext context;
	context.socket = s;
	context.cs = &cs;

	Server server;
	server.receive = context;

	HANDLE thread = CreateThread(
		nullptr,
		0,
		Receive,
		&server,
		CREATE_SUSPENDED,
		nullptr
	);

	if (thread == NULL)
		ExitProcess(1);

	ResumeThread(thread);

	while (true)
	{
		server.Update();
		Sleep(100);
	}

	CloseHandle(thread);
	closesocket(s);
	WSACleanup();

	return 0;
}

