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

App::~App() { delete m_networkManager; }

void App::OnStart()
{
	m_font.Create(12);
	m_meshMissile.CreateSphere(0.5f);
	m_materialMissile.ps = MissileShader;
	m_missileSpeed = 10.0f;
	cpuEngine.GetCamera()->transform.pos.z = -5.0f;

	WSAStartup(MAKEWORD(2, 2), &m_wsaData);
	m_networkManager = new Network::Manager();	

	m_serverAddr = Network::Address("127.0.0.1", 1888);
	m_isConnected = true;

	Network::Package packet;
	char buffer[sizeof(SpawnShipId)];
	buffer[0] = (char)SpawnShipId;
	packet.WriteBody(buffer, sizeof(buffer));
	packet.WriteHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
	{
		m_isConnected = false;
		return;
	}
	
	m_playerManager.SetLocalPlayerId(m_networkManager->GetId());
	playerShip = m_playerManager.CreatePlayer(m_playerManager.GetLocalPlayerId());

	playerShip->AnchorCamera();
}

void App::SendSpawn(int spawnId, uint32_t entityId)
{
	if (!m_isConnected) return;

	Network::Package packet;

	//char buffer[sizeof(int) + sizeof(uint32_t)];
	//memcpy(buffer, &spawnId, sizeof(int));
	//memcpy(buffer + sizeof(int), &entityId, sizeof(uint32_t));
	packet.WriteBody(spawnId);
	packet.WriteBody(entityId);
	packet.WriteHeader(Network::Package::FLAGS::UNSAFE);

	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_message += "\nFailed to send spawn to server.";
}

void App::SendDelete(int deleteId, uint32_t entityId)
{
	if (!m_isConnected) return;
	Network::Package packet;
	char buffer[sizeof(int) + sizeof(uint32_t)];
	char* altBuffer = buffer;
	COPY_N_PROGRESS_DEST(altBuffer, &deleteId, sizeof(int));
	COPY_N_PROGRESS_DEST(altBuffer, &entityId, sizeof(uint32_t));

	packet.WriteBody(buffer, sizeof(buffer));
	packet.WriteHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_message += "\nFailed to send delete to server.";
}

void App::SendTransform(int transformFlag, cpu_transform transform, uint32_t id)
{
	if (!m_isConnected) return;

	Rot rot = {};
	rot.dir = transform.dir;
	rot.right = transform.right;
	rot.up = transform.up;
	rot.quat = transform.quat;
	rot.rot = transform.rot;
	XMFLOAT3 pos = transform.pos;
	XMFLOAT3 sca = transform.sca;

	Network::Package packet;

	char buffer[2 * sizeof(XMFLOAT3) + sizeof(Rot) + sizeof(TransformationId) + sizeof(int) + sizeof(uint32_t)];	
	buffer[0] = (char)TransformationId;
	char* altBuffer = buffer + 1;
	COPY_N_PROGRESS_DEST(altBuffer, &transformFlag, sizeof(int))
	COPY_N_PROGRESS_DEST(altBuffer, &id, sizeof(uint32_t))
	COPY_N_PROGRESS_DEST(altBuffer, &pos, sizeof(XMFLOAT3))
	COPY_N_PROGRESS_DEST(altBuffer, &sca, sizeof(XMFLOAT3))
	COPY_N_PROGRESS_DEST(altBuffer, &rot, sizeof(Rot))

	packet.WriteBody(buffer, sizeof(buffer));
	packet.WriteHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_message += "\nFailed to send transform to server.";
}

void App::ReceiveTransform(Network::Package package)
{
	package.Data();
	char* packetReceived = package.Data();
	if (packetReceived[0] != TransformationId)
		return;

	cpu_transform transform;
	transform = ToTransform(packetReceived, transform);

	switch (packetReceived[sizeof(TransformationId)])
	{
		case ShipFlag:
		{
			uint32_t receivedPlayerId = (uint32_t)packetReceived[2];
			if (m_ships.find(receivedPlayerId) != m_ships.end())
			{
				m_ships[receivedPlayerId]->GetEntity()->transform = transform;
			}
			break;
		}
		case MissileFlag:
		{
			uint32_t missileId = (uint32_t)packetReceived[3];
			if (m_missiles.find(missileId) != m_missiles.end())
			{
				m_missiles[missileId]->transform = transform;
			}
			break;
		}
		default:
			break;
	}
}

void App::ReceiveSpawn(Network::Package package)
{
	char* packetReceived = package.Data();
	int spawnId = (int)packetReceived[0];
	uint32_t entityId = (uint32_t)packetReceived[sizeof(int)];
	switch (spawnId)
	{
		case SpawnShipId:
		{
			Ship* newShip = m_playerManager.CreatePlayer(entityId);
			m_ships[entityId] = newShip;
			break;
		}
		case SpawnMissileId:
		{
			m_message += "\nMissile spawned with ID: " + CPU_STR(entityId);
			cpu_entity* missileEntity = cpuEngine.CreateEntity();
			missileEntity->pMesh = &m_meshMissile;
			missileEntity->pMaterial = &m_materialMissile;
			m_missiles[entityId] = missileEntity;
			break;
		}		
		default:
			break;
	}
}

void App::ReceiveDelete(Network::Package package)
{
	char* packetReceived = package.Data();
	int deleteId = (int)packetReceived[0];
	uint32_t entityId = (uint32_t)packetReceived[sizeof(int)];

	switch (deleteId)
	{
		case DeleteShipId:
		{
			if (m_ships.find(entityId) != m_ships.end())
			{
				delete m_ships[entityId];
				m_ships.erase(entityId);
			}
			break;
		}
		case DeleteMissileId:
		{
			if (m_missiles.find(entityId) != m_missiles.end())
			{
				cpuEngine.Release(m_missiles[entityId]);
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

	if ((int)packetData[0]!=TransformationId)
	{
		return {};
	}

	memcpy(&result.pos, packetData + 3, sizeof(XMFLOAT3));
	memcpy(&result.sca, packetData + 3 + sizeof(XMFLOAT3), sizeof(XMFLOAT3));
	memcpy(&result.dir, packetData + 3 + 2 * sizeof(XMFLOAT3), sizeof(Rot));

	return result;
}

void App::MissileShader(cpu_ps_io& io) { io.color.x = io.p.color.x; }

void App::OnUpdate()
{
	float dt = cpuTime.delta;
	if (m_networkManager) m_networkManager->Update();

	XMFLOAT2 mousePos;
	cpuEngine.GetCursor(mousePos);
	playerShip->AddYPR((mousePos.x - pt.x) * 0.01f, (mousePos.y - pt.y) * 0.01f, 0.0f);

	if (cpuInput.IsKey(VK_UP)) playerShip->Forward(dt);
	if (cpuInput.IsKey(VK_DOWN)) playerShip->Backward(dt);
	if (cpuInput.IsKeyDown(VK_LBUTTON) || cpuInput.IsKey(VK_RBUTTON)) 
		SendSpawn(SpawnMissileId, m_playerManager.GetLocalPlayerId());

	SendTransform(ShipFlag, playerShip->GetEntity()->transform, m_playerManager.GetLocalPlayerId());
	
	if (cpuInput.IsKeyDown(VK_ESCAPE)) cpuEngine.Quit();

	SetCursorPos(cpuEngine.GetWindow()->GetWidth() / 2, cpuEngine.GetWindow()->GetHeight() / 2);
	cpuEngine.GetCursor(pt);

	std::pair<Network::Address, Network::Package> received;
	while (m_networkManager->Pull(received))
	{
		ReceiveTransform(received.second);
		ReceiveSpawn(received.second);
		ReceiveDelete(received.second);

		playerShip->AnchorCamera();
	}	
}

void App::OnExit()
{
	m_missiles.clear();
	WSACleanup();
}

void App::OnRender(int pass)
{
	if (pass == CPU_PASS_UI_END)
	{
		std::string info = CPU_STR(cpuTime.fps) + " fps | " + CPU_STR(m_missiles.size()) + " missiles ";
		info += m_isConnected ? "[ONLINE]" : "[OFFLINE]";
		info += "\n" "Position: (" + CPU_STR(playerShip->GetPosition().x) + ", " +
			CPU_STR(playerShip->GetPosition().y) + ", " +
			CPU_STR(playerShip->GetPosition().z) + ")";
		info = m_message + "\n\n" + info;
		info += "\n" + CPU_STR(playerShip->GetPlayerId());
		cpuDevice.DrawText(&m_font, info.c_str(), (int)(cpuDevice.GetWidth() * 0.5f), 10, CPU_TEXT_CENTER);
	}
}

void App::MyPixelShader(cpu_ps_io& io) { io.color = io.p.color; }