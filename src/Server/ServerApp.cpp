#include "pch.h"
#include "../Network/Network.hpp"

App::App()
{
	s_pApp = this;
	CPU_CALLBACK_START(OnStart);
	CPU_CALLBACK_UPDATE(OnUpdate);
	CPU_CALLBACK_EXIT(OnExit);
	CPU_CALLBACK_RENDER(OnRender);
}

App::~App() { delete m_networkManager; }

void App::OnStart()
{
	m_font.Create(12);
	WSAStartup(MAKEWORD(2, 2), &m_wsaData);

	m_networkManager = new NetWork::Manager();

	sockaddr_in localAddr = {};
	localAddr.sin_addr.s_addr = ADDR_ANY;
	localAddr.sin_family = AF_INET;
	localAddr.sin_port = htons(1888);

	m_networkManager->Bind(localAddr);
}

void App::OnUpdate()
{
	m_networkManager->Update();

	std::pair<sockaddr_in, NetWork::Package> received;
	while (m_networkManager->Pull(received))
	{
		uint32_t playerId = received.second.header().clientID;
		memcpy(&m_players[playerId].position, received.second.data(), sizeof(XMFLOAT3));
		m_players[playerId].addr = received.first;
	}
}

void App::OnExit()
{
	m_players.clear();
	WSACleanup();
}

void App::OnRender(int pass)
{
	if (pass == CPU_PASS_UI_END)
	{
		std::string info = "=== SERVEUR ===\nJoueurs connectes: " + std::to_string(m_players.size());
		cpuDevice.DrawText(&m_font, info.c_str(), 10, 10, CPU_TEXT_LEFT);
	}
}

void App::MyPixelShader(cpu_ps_io& io) { io.color = io.p.color; }
