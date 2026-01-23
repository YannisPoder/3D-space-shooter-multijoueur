#include "pch.h"
#include "Network.h"
#include <iostream>

enum PacketId
{
	TransformationId = 0,
	SpawnShipId = 1,
	DeleteShipId = 2,
	SpawnMissileId = 3,
	DeleteMissileId = 4
};

enum TransformFlags
{
	MissileFlag = 0,
	ShipFlag = 1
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

void App::SendSpawn(int spawnId, uint32_t entityId)
{
	Network::Package Packet;

	char buffer[sizeof(int) + sizeof(uint32_t)];
	buffer[0] = (char)spawnId;
	memcpy(buffer + sizeof(int), &entityId, sizeof(uint32_t));
	Packet.WriteBody(buffer, sizeof(buffer));
	Packet.WriteHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(Packet, m_localAddr) == false)
		m_message += "\nFailed to send spawn to player.";
}

void App::SendDelete(int deleteId, uint32_t entityId)
{
	Network::Package Packet;

	char buffer[sizeof(int) + sizeof(uint32_t)];
	buffer[0] = (char)deleteId;
	memcpy(buffer + sizeof(int), &entityId, sizeof(uint32_t));
	Packet.WriteBody(buffer, sizeof(buffer));
	Packet.WriteHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(Packet, m_localAddr) == false)
		m_message += "\nFailed to send delete to player.";
}

void App::SendTransform(int transformFlag, cpu_transform transform, uint32_t id)
{
	Rot rot = {};
	rot.dir = transform.dir;
	rot.right = transform.right;
	rot.up = transform.up;
	rot.quat = transform.quat;
	rot.rot = transform.rot;
	XMFLOAT3 pos = transform.pos;
	XMFLOAT3 sca = transform.sca;

	Network::Package Packet;

	char buffer[2 * sizeof(XMFLOAT3) + sizeof(Rot) + sizeof(TransformationId) + sizeof(int) + sizeof(uint32_t)];
	buffer[0] = (char)TransformationId;
	memcpy(buffer + sizeof(TransformationId), &transformFlag, sizeof(int));
	memcpy(buffer + sizeof(TransformationId) + sizeof(int), &id, sizeof(uint32_t));
	memcpy(buffer + sizeof(TransformationId) + sizeof(int) + sizeof(uint32_t), &pos, sizeof(XMFLOAT3));
	memcpy(buffer + sizeof(TransformationId) + sizeof(int) + sizeof(uint32_t) + sizeof(XMFLOAT3), &sca, sizeof(XMFLOAT3));
	memcpy(buffer + sizeof(TransformationId) + sizeof(int) + sizeof(uint32_t) + 2 * sizeof(XMFLOAT3), &rot, sizeof(Rot));
	Packet.WriteBody(buffer, sizeof(buffer));
	Packet.WriteHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(Packet, m_localAddr) == false)
		m_message += "\nFailed to send transform to player.";
}

void App::ReceiveTransform(char* packetReceived)
{
	if (packetReceived[0] != TransformationId)
		return;

	cpu_transform transform;
	transform = ToTransform(packetReceived, transform);

	switch (packetReceived[sizeof(TransformationId)])
	{
	case ShipFlag:
	{
		int receivedPlayerId = (int)packetReceived[2];
		if (m_players.find(receivedPlayerId) != m_players.end())
		{
			m_players[receivedPlayerId].ship->GetEntity()->transform = transform;
		}
		break;
	}
	case MissileFlag:
	{
		int missileId = (int)packetReceived[3];
		if (m_missiles.find(missileId) != m_missiles.end())
		{
			m_missiles[missileId] = transform;
		}
		break;
	}
	default:
		break;
	}
}

void App::ReceiveSpawn(char* packetReceived)
{
	int spawnId;
	memcpy(&spawnId, packetReceived, sizeof(int));
	uint32_t entityId;
	memcpy(&entityId, packetReceived + sizeof(int), sizeof(uint32_t));
	switch (spawnId)
	{
	case SpawnShipId:
	{
		m_players[entityId].ship = new PlayerShip(entityId);
		SendSpawn(SpawnShipId, entityId);
		break;
	}
	case SpawnMissileId:
	{
		int newMissileId = m_missiles.size() + 1;
		m_missiles[newMissileId] = {};
		m_missiles[newMissileId] = m_players[entityId].ship->GetTransform();
		SendSpawn(SpawnMissileId, m_missiles.size() + 1);
		break;
	}
	default:
		break;
	}
}

void App::ReceiveDelete(char* packetReceived)
{
	int deleteId = (int)packetReceived[0];
	uint32_t entityId = (uint32_t)packetReceived[sizeof(int)];

	switch (deleteId)
	{
	case DeleteShipId:
	{
		if (m_players.find(entityId) != m_players.end())
		{
			delete m_players[entityId].ship;
		}
		break;
	}
	case DeleteMissileId:
	{
		if (m_missiles.find(entityId) != m_missiles.end())
		{
			m_missiles.erase(entityId);
		}
		break;
	}
	default:
		break;
	}
}

cpu_transform App::ToTransform(char* packetData, cpu_transform transform)
{
	cpu_transform result = transform;

	if ((int)packetData[0] != TransformationId)
	{
		return {};
	}

	memcpy(&result.pos, packetData + 3, sizeof(XMFLOAT3));
	memcpy(&result.sca, packetData + 3 + sizeof(XMFLOAT3), sizeof(XMFLOAT3));
	memcpy(&result.dir, packetData + 3 + 2 * sizeof(XMFLOAT3), sizeof(Rot));

	return result;
}

void App::UpdatePlayerTransforms(int sourcePlayerId)
{
	for (auto& [id, playerData] : m_players)
	{
		if (id == sourcePlayerId)
			continue;
			
		m_localAddr = playerData.addr;
		SendTransform(ShipFlag, m_players[sourcePlayerId].ship->GetEntity()->transform, sourcePlayerId);
	}
}

void App::UpdateMissiles()
{
	for (auto& [missileId, missileTransform] : m_missiles)
	{
		missileTransform.Move(10.0f * cpuTime.delta);

		// Send back missile update to all players
		for (auto& [id, playerData] : m_players)
		{
			m_localAddr = playerData.addr;
			SendTransform(MissileFlag, missileTransform, missileId);
		}
	}
}

void App::OnStart()
{
	m_font.Create(12);
	WSAStartup(MAKEWORD(2, 2), &m_wsaData);

	m_networkManager = new Network::Manager();

	m_localAddr = Network::Address("0.0.0.0", 1888);
	m_networkManager->Bind(m_localAddr);
}

void App::OnUpdate()
{
	float dt = cpuTime.delta;
	m_networkManager->Update();

	std::pair<Network::Address, Network::Package> received;
	while (m_networkManager->Pull(received))
	{			
		uint32_t playerId = received.second.Header().clientID;
		m_message = "Received packet from player ID: " + std::to_string(playerId);
		m_players[playerId].addr = received.first;
		if (m_players[playerId].ship == nullptr)
			m_players[playerId].ship = new PlayerShip(playerId);

		char* data = received.second.Data();
		ReceiveTransform(data);
		ReceiveSpawn(data);
		ReceiveDelete(data);

		UpdatePlayerTransforms(playerId);

		UpdateMissiles();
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