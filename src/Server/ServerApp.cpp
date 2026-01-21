#include "pch.h"
#include "Network.h"

enum PacketId
{
	TransformationId = 1,
	MissileSpawnId = 2,
	MissileUpdateId = 3,
	SpawnShipId = 4
};

App::App()
{
	s_pApp = this;
	CPU_CALLBACK_START(OnStart);
	CPU_CALLBACK_UPDATE(OnUpdate);
	CPU_CALLBACK_EXIT(OnExit);
	CPU_CALLBACK_RENDER(OnRender);
}

App::~App() {}

bool App::IsPlayerNear(XMFLOAT3& position, float range)
{
	for (auto& [id, playerData] : m_players)
	{
		XMFLOAT3 playerPos = playerData.ship->GetPosition();
		float distSq = (playerPos.x - position.x) * (playerPos.x - position.x) +
			(playerPos.y - position.y) * (playerPos.y - position.y) +
			(playerPos.z - position.z) * (playerPos.z - position.z);
		if (distSq <= range * range)
			return true;
	}
	return false;
}

void App::SpawnPlayer(uint32_t playerId, sockaddr_in& addr)
{
	XMFLOAT3 spawnPos = XMFLOAT3(rand() % 50, 0.0f, rand() % 50);

	while (IsPlayerNear(spawnPos, 5.f))
	{
		spawnPos.x = rand() % 50;
		spawnPos.z = rand() % 50;
	}

	PlayerData data;
	data.addr = addr;
	data.ship = new PlayerShip(playerId);
	data.ship->GetEntity()->transform.pos = spawnPos;
	m_players[playerId] = data;
}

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

void App::OnUpdate()
{
	float dt = cpuTime.delta;
	m_networkManager->Update();

	std::pair<sockaddr_in, Network::Package> received;
	while (m_networkManager->Pull(received))
	{			
		uint32_t playerId = received.second.header().clientID;
		m_players[playerId].addr = received.first;
		if (m_players[playerId].ship == nullptr)
			m_players[playerId].ship = new PlayerShip(playerId);

		switch ((int)received.second.data()[0])
		{
			case TransformationId:
			{
				cpu_transform newTransform = *(cpu_transform*)(received.second.data() + 1);
				m_players[playerId].ship->m_entity->transform = newTransform;
				m_message = "Player " + std::to_string(playerId) + " transform updated.";

				// Send back updated transform
				Network::Package trans;
				char buffer[sizeof(cpu_transform) + 1];
				buffer[0] = (char)TransformationId;
				memcpy(buffer + 1, &m_players[playerId].ship->GetEntity()->transform, sizeof(cpu_transform) + 1);
				m_localAddr = m_players[playerId].addr;
				trans.writeBody(m_players[playerId].ship->GetTransform());
				trans.writeHeader(Network::Package::FLAGS::UNSAFE);
				if (m_networkManager->SendPackage(trans, m_localAddr) == false)
					m_message += "\nFailed to send transform update to player " + std::to_string(playerId);
				break;
			}
			case MissileSpawnId:
			{
				cpu_transform missileTransform = m_players[playerId].ship->GetTransform();
				m_message = "Player " + std::to_string(playerId) + " spawned a missile at position (" +
					std::to_string(missileTransform.pos.x) + ", " +
					std::to_string(missileTransform.pos.y) + ", " +
					std::to_string(missileTransform.pos.z) + ").";
				m_missiles.push_back(new cpu_transform());
				*m_missiles.back() = missileTransform;
				break;
			}
			case SpawnShipId:
			{
				SpawnPlayer(playerId, received.first);
				m_message = "Player " + std::to_string(playerId) + " spawned.";
				break;
			}
		default:
			break;
		}		
	}

	for (int i = 0; i < m_missiles.size(); ++i)
	{
		m_missiles[i]->Move(10.0f * dt);

		// Send back missile update to all players
		for (auto& [id, playerData] : m_players)
		{
			Network::Package missileUpdate;
			char buffer[sizeof(cpu_transform) + 2];
			buffer[0] = (char)MissileUpdateId;
			buffer[1] = (char)i; // Use index as missile ID
			memcpy(buffer + 2, m_missiles[i], sizeof(cpu_transform));
			missileUpdate.writeBody(buffer, sizeof(buffer));
			missileUpdate.writeHeader(Network::Package::FLAGS::UNSAFE);
			m_localAddr = playerData.addr;
			if (m_networkManager->SendPackage(missileUpdate, m_localAddr) == false)
				m_message += "\nFailed to send missile update to player " + std::to_string(id);
		}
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