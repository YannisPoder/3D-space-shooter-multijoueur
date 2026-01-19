#include "pch.h"
#include <iostream>
#include "../Network/Network.hpp"
#include "ClientSession.h"

struct Server
{
	NetWork::Manager* manager;
	std::vector<ClientSession> clients;

	Server() : manager(nullptr) {}

	void Init()
	{
		manager = new NetWork::Manager();

		sockaddr_in localAddr;
		localAddr.sin_addr.s_addr = ADDR_ANY;
		localAddr.sin_family = AF_INET;
		localAddr.sin_port = htons(1888);
		manager->Bind(localAddr);

		std::cout << "Serveur demarre sur le port 1888..." << std::endl;
	}

	ClientSession* FindClient(const sockaddr_in& addr)
	{
		for (auto& c : clients)
		{
			if (c.MatchesAddress(addr))
				return &c;
		}
		return nullptr;
	}

	void Update()
	{
		manager->Update();

		std::pair<sockaddr_in, NetWork::Package> received;
		while (manager->Pull(received))
		{
			sockaddr_in& clientAddr = received.first;
			NetWork::Package& packet = received.second;

			// Nouveau client
			ClientSession* session = FindClient(clientAddr);
			if (!session)
			{
				clients.emplace_back(clientAddr);
				session = &clients.back();

				char ip[INET_ADDRSTRLEN];
				inet_ntop(AF_INET, &clientAddr.sin_addr, ip, INET_ADDRSTRLEN);
				std::cout << "Nouveau client [" << session->GetGUID() << "]: " 
				          << ip << ":" << ntohs(clientAddr.sin_port) << std::endl;
			}

			// Relayer aux autres clients
			for (auto& c : clients)
			{
				if (!c.MatchesAddress(clientAddr))
				{
					sockaddr_in addr = c.GetAddress();
					manager->SendPackage(packet, addr);
				}
			}
		}
	}

	~Server()
	{
		delete manager;
	}
};

int main()
{
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	try
	{
		Server server;
		server.Init();

		while (true)
		{
			server.Update();
			Sleep(16);
		}
	}
	catch (const char* error)
	{
		std::cout << "Erreur: " << error << std::endl;
	}

	WSACleanup();
	return 0;
}