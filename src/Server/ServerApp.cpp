#include "pch.h"
#include "Network.hpp"

App::App()
{
	s_pApp = this;
	CPU_CALLBACK_START(OnStart);
	CPU_CALLBACK_UPDATE(OnUpdate);
	CPU_CALLBACK_EXIT(OnExit);
	CPU_CALLBACK_RENDER(OnRender);
}

App::~App() {}

void App::OnStart()
{
	m_font.Create(12);
	WSAStartup(MAKEWORD(2, 2), &m_wsaData);

	m_networkManager = new Network::Manager();

	m_localAddr.sin_addr.s_addr = ADDR_ANY;
	m_localAddr.sin_family = AF_INET;
	m_localAddr.sin_port = htons(1888);

	m_networkManager->Bind(m_localAddr);
}

void App::MovePlayer(uint32_t playerId, int direction)
{
	m_playerShips[playerId]->m_entity->transform.Move(direction * 5.f * cpuTime.delta);
}

void App::OnUpdate()
{
	m_networkManager->Update();

	std::pair<sockaddr_in, Network::Package> received;
	while (m_networkManager->Pull(received))
	{			
		uint32_t playerId = received.second.header().clientID;
		m_players[playerId].addr = received.first;
		if (m_playerShips.find(playerId) == m_playerShips.end())
			m_playerShips[playerId] = new PlayerShip(playerId);

		if (received.second.size() == sizeof(int))
		{
			MovePlayer(playerId, *(int*)received.second.data());
			m_message = "Player " + std::to_string(playerId) + " moved.";
		}			

		if (received.second.size() == sizeof(XMFLOAT2))
		{
			XMFLOAT2 mouseDelta = *(XMFLOAT2*)received.second.data();
			m_playerShips[playerId]->AddYPR(mouseDelta.x, mouseDelta.y);
			m_message += "Player " + std::to_string(playerId) + " rotated.";
		}

		m_players[playerId].position = m_playerShips[playerId]->GetPosition();		
		
		m_message += "\nPlayer " + std::to_string(playerId) + " position: (" +
			std::to_string(m_players[playerId].position.x) + ", " +
			std::to_string(m_players[playerId].position.y) + ", " +
			std::to_string(m_players[playerId].position.z) + ")";

		Network::Package pos;
		m_localAddr = m_players[playerId].addr;
		pos.writeBody(m_players[playerId].position);
		pos.writeHeader(playerId, Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(pos, m_localAddr) == false)
			m_message += "\nFailed to send position update to player " + std::to_string(playerId);

		Network::Package rot;
		m_localAddr = m_players[playerId].addr;
		rot.writeBody(m_playerShips[playerId]->GetTransform());
		rot.writeHeader(playerId, Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(pos, m_localAddr) == false)
			m_message += "\nFailed to send transform update to player " + std::to_string(playerId);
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
		info += "\n\nDernier message recu:\n" + m_message;
		cpuDevice.DrawText(&m_font, info.c_str(), 10, 10, CPU_TEXT_LEFT);
	}
}

void App::MyPixelShader(cpu_ps_io& io) { io.color = io.p.color; }