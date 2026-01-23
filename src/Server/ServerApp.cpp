#include "pch.h"
#include "Network.h"
#include <iostream>

enum PacketId
{
	TransformationId = 1,
	MissileId = 2,
	SpawnShipId = 3
};

enum TransformFlags
{
	PositionFlag = 0,
	RotationFlag = 1,
	ScaleFlag = 2
};

enum MissileFlags
{
	MissileSpawn = 0,
	MissileUpdate = 1,
	MissileDestroy = 2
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

void App::SendTransform(int packetId, cpu_transform transform, int playerId)
{
	Rot rot = {};
	rot.dir = transform.dir;
	rot.right = transform.right;
	rot.up = transform.up;
	rot.quat = transform.quat;
	rot.rot = transform.rot;
	XMFLOAT3 pos = transform.pos;
	XMFLOAT3 sca = transform.sca;

	{
		Network::Package packet;
		char posBuffer[sizeof(XMFLOAT3) + 4];
		posBuffer[0] = (char)packetId;
		posBuffer[1] = (char)PositionFlag;
		posBuffer[2] = (char)playerId;
		posBuffer[3] = 0;  // Padding pour alignement
		memcpy(posBuffer + 4, &pos, sizeof(XMFLOAT3));
		packet.writeBody(posBuffer, sizeof(posBuffer));
		packet.writeHeader(Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_localAddr) == false)
			m_message += "\nFailed to send position to player " + std::to_string(playerId);
	}

	{
		Network::Package packet;
		char rotBuffer[sizeof(Rot) + 4];
		rotBuffer[0] = (char)packetId;
		rotBuffer[1] = (char)RotationFlag;
		rotBuffer[2] = (char)playerId;
		rotBuffer[3] = 0;  // Padding
		memcpy(rotBuffer + 4, &rot, sizeof(Rot));
		packet.writeBody(rotBuffer, sizeof(rotBuffer));
		packet.writeHeader(Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_localAddr) == false)
			m_message += "\nFailed to send rotation to player " + std::to_string(playerId);
	}

	{
		Network::Package packet;
		char scaBuffer[sizeof(XMFLOAT3) + 4];
		scaBuffer[0] = (char)packetId;
		scaBuffer[1] = (char)ScaleFlag;
		scaBuffer[2] = (char)playerId;
		scaBuffer[3] = 0;  // Padding
		memcpy(scaBuffer + 4, &sca, sizeof(XMFLOAT3));
		packet.writeBody(scaBuffer, sizeof(scaBuffer));
		packet.writeHeader(Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_localAddr) == false)
			m_message += "\nFailed to send scale to player " + std::to_string(playerId);
	}
}

void App::SendMissile(int packetId, int missileId, cpu_transform transform)
{
	if (packetId == MissileSpawn)
	{
		Network::Package packet;
		char spawnBuffer[3];
		spawnBuffer[0] = (char)MissileId;
		spawnBuffer[1] = (char)packetId;
		spawnBuffer[2] = (char)missileId;
		packet.writeBody(spawnBuffer, sizeof(spawnBuffer));
		packet.writeHeader(Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_localAddr) == false)
			m_message += "\nFailed to send missile spawn to player ";
		return;
	}

	Rot rot = {};
	rot.dir = transform.dir;
	rot.right = transform.right;
	rot.up = transform.up;
	rot.quat = transform.quat;
	rot.rot = transform.rot;
	XMFLOAT3 pos = transform.pos;
	XMFLOAT3 sca = transform.sca;

	{
		Network::Package packet;
		char posBuffer[sizeof(XMFLOAT3) + 4];
		posBuffer[0] = (char)MissileId;
		posBuffer[1] = (char)packetId;
		posBuffer[2] = (char)PositionFlag;
		posBuffer[3] = (char)missileId;
		memcpy(posBuffer + 4, &pos, sizeof(XMFLOAT3));
		packet.writeBody(posBuffer, sizeof(posBuffer));
		packet.writeHeader(Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_localAddr) == false)
			m_message += "\nFailed to send missile position to player ";
	}

	{
		Network::Package packet;
		char rotBuffer[sizeof(Rot) + 4];
		rotBuffer[0] = (char)MissileId;
		rotBuffer[1] = (char)packetId;
		rotBuffer[2] = (char)RotationFlag;
		rotBuffer[3] = (char)missileId;
		memcpy(rotBuffer + 4, &rot, sizeof(Rot));
		packet.writeBody(rotBuffer, sizeof(rotBuffer));
		packet.writeHeader(Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_localAddr) == false)
			m_message += "\nFailed to send missile rotation to player ";
	}

	{
		Network::Package packet;
		char scaBuffer[sizeof(XMFLOAT3) + 4];
		scaBuffer[0] = (char)MissileId;
		scaBuffer[1] = (char)packetId;
		scaBuffer[2] = (char)ScaleFlag;
		scaBuffer[3] = (char)missileId;
		memcpy(scaBuffer + 4, &sca, sizeof(XMFLOAT3));
		packet.writeBody(scaBuffer, sizeof(scaBuffer));
		packet.writeHeader(Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_localAddr) == false)
			m_message += "\nFailed to send missile scale to player ";
	}
}

cpu_transform App::ToTransform(char* packetData, cpu_transform transform)
{
	cpu_transform result = transform;

	switch ((int)packetData[1])
	{
		case PositionFlag:
		{
			XMFLOAT3 pos;
			memcpy(&pos, packetData + 2, sizeof(XMFLOAT3));
			result.pos = pos;
			break;
		}
		case RotationFlag:
		{
			Rot rot;
			memcpy(&rot, packetData + 2, sizeof(Rot));
			result.dir = rot.dir;
			result.right = rot.right;
			result.up = rot.up;
			result.quat = rot.quat;
			result.rot = rot.rot;
			break;
		}
		case ScaleFlag:
		{
			XMFLOAT3 scale;
			memcpy(&scale, packetData + 2, sizeof(XMFLOAT3));
			result.sca = scale;
			break;
		}
		default:
			break;
	}
	return result;
}

void App::UpdatePlayerTransforms(int sourcePlayerId)
{
	for (auto& [id, playerData] : m_players)
	{
		if (id == sourcePlayerId)
			continue;
			
		m_message = "Updating player " + std::to_string(id) + " with transform of player " + std::to_string(sourcePlayerId) + " at pos (" +
			std::to_string(m_players[sourcePlayerId].ship->GetPosition().x) + ", " +
			std::to_string(m_players[sourcePlayerId].ship->GetPosition().y) + ", " +
			std::to_string(m_players[sourcePlayerId].ship->GetPosition().z) + ")";
		m_localAddr = playerData.addr;
		SendTransform(TransformationId, m_players[sourcePlayerId].ship->GetEntity()->transform, sourcePlayerId);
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
			SendMissile(MissileUpdate, missileId, missileTransform);
		}
	}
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
				m_players[playerId].ship->GetEntity()->transform = ToTransform(received.second.data(), m_players[playerId].ship->GetTransform());
				UpdatePlayerTransforms(playerId);
				break;
			}
			case MissileId:
			{
				switch ((int)received.second.data()[1])
				{
				case MissileSpawn:
				{
					cpu_transform missileTransform = m_players[playerId].ship->GetTransform();
					int newMissileId = (int)m_missiles.size();
					m_missiles[newMissileId] = missileTransform;
					
					for (auto& [id, playerData] : m_players)
					{
						m_localAddr = playerData.addr;
						SendMissile(MissileSpawn, newMissileId, missileTransform);
					}
					break;
				}
				case MissileDestroy:
				{
					int missileId = (int)received.second.data()[2];
					m_missiles.erase(missileId);
					
					for (auto& [id, playerData] : m_players)
					{
						m_localAddr = playerData.addr;
						SendMissile(MissileDestroy, missileId, cpu_transform());
					}
					break;
				}
				default:
					break;
				}
				break;
			}
			case SpawnShipId:
			{
				SpawnPlayer(playerId, received.first);
				break;
			}
			default:
				break;
		}		
	}

	UpdateMissiles();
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