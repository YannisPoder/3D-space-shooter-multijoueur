#include "pch.h"
#include "Network.h"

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

App::~App() { delete m_networkManager; }

void App::OnStart()
{
	m_font.Create(12);
	m_meshMissile.CreateSphere(0.5f);
	m_materialMissile.ps = MissileShader;
	m_missileSpeed = 10.0f;
	cpuEngine.GetCamera()->transform.pos.z = -5.0f;

	m_playerManager.SetLocalPlayerId(12345);
	playerShip = m_playerManager.CreatePlayer(m_playerManager.GetLocalPlayerId());

	WSAStartup(MAKEWORD(2, 2), &m_wsaData);
	m_networkManager = new Network::Manager();

	if (inet_pton(AF_INET, "127.0.0.1", &m_serverAddr.sin_addr) <= 0)
	{
		m_isConnected = false;
		return;
	}			

	m_serverAddr.sin_family = AF_INET;
	m_serverAddr.sin_port = htons(1888);
	m_isConnected = true;

	Network::Package packet;
	char buffer[1];
	buffer[0] = (char)SpawnShipId;
	packet.writeBody(buffer, sizeof(buffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
	{
		m_isConnected = false;
		return;
	}

	playerShip->AnchorCamera();
}

void App::SendTransform(int packetId, cpu_transform transform)
{
	if (!m_isConnected) return;
	Network::Package packet;

	Rot rot = {};
	rot.dir = transform.dir;
	rot.right = transform.right;
	rot.up = transform.up;
	rot.quat = transform.quat;
	rot.rot = transform.rot;
	XMFLOAT3 pos = transform.pos;
	XMFLOAT3 sca = transform.sca;

	char posBuffer[sizeof(XMFLOAT3) + 2];
	posBuffer[0] = (char)packetId;
	posBuffer[1] = (char)PositionFlag;
	memcpy(posBuffer + 2, &pos, sizeof(XMFLOAT3));
	packet.writeBody(posBuffer, sizeof(posBuffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_isConnected = false;

	char rotBuffer[sizeof(Rot) + 2];
	rotBuffer[0] = (char)packetId;
	rotBuffer[1] = (char)RotationFlag;
	memcpy(rotBuffer + 2, &rot, sizeof(Rot));
	packet.writeBody(rotBuffer, sizeof(rotBuffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_isConnected = false;

	char scaBuffer[sizeof(XMFLOAT3) + 2];
	scaBuffer[0] = (char)TransformationId;
	scaBuffer[1] = (char)ScaleFlag;
	memcpy(scaBuffer + 2, &sca, sizeof(XMFLOAT3));
packet.writeBody(scaBuffer, sizeof(scaBuffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_isConnected = false;
}

void App::SendMissile(int packetId, cpu_transform transform, int missileId)
{
	Network::Package packet;

	switch (packetId)
	{
		case MissileSpawn:
		{
			char spawnBuffer[2];
			spawnBuffer[0] = (char)MissileId;
			spawnBuffer[1] = (char)MissileSpawn;
			packet.writeBody(spawnBuffer, sizeof(spawnBuffer));
			packet.writeHeader(Network::Package::FLAGS::UNSAFE);
			if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
				m_message += "\nFailed to send missile spawn to server ";
			return;
		}
		case MissileUpdate:
			break;
		case MissileDestroy:
			char destroyBuffer[3];
			destroyBuffer[0] = (char)MissileId;
			destroyBuffer[1] = (char)packetId;
			destroyBuffer[2] = (char)missileId;
			packet.writeBody(destroyBuffer, sizeof(destroyBuffer));
			packet.writeHeader(Network::Package::FLAGS::UNSAFE);
			if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
				m_message += "\nFailed to send missile update to player ";
			return;
			break;
	default:
		break;
	}

	Rot rot = {};
	rot.dir = transform.dir;
	rot.right = transform.right;
	rot.up = transform.up;
	rot.quat = transform.quat;
	rot.rot = transform.rot;
	XMFLOAT3 pos = transform.pos;
	XMFLOAT3 sca = transform.sca;

	char posBuffer[sizeof(XMFLOAT3) + 4];
	posBuffer[0] = (char)MissileId;
	posBuffer[1] = (char)packetId;
	posBuffer[2] = (char)PositionFlag;
	posBuffer[3] = (char)missileId;
	memcpy(posBuffer + 4, &pos, sizeof(XMFLOAT3));
	packet.writeBody(posBuffer, sizeof(posBuffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_message += "\nFailed to send missile update to server ";

	char rotBuffer[sizeof(Rot) + 4];
	rotBuffer[0] = (char)MissileId;
	rotBuffer[1] = (char)packetId;
	rotBuffer[2] = (char)RotationFlag;
	rotBuffer[3] = (char)missileId;
	memcpy(rotBuffer + 4, &rot, sizeof(Rot));
	packet.writeBody(rotBuffer, sizeof(rotBuffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_message += "\nFailed to send missile update to server ";

	char scaBuffer[sizeof(XMFLOAT3) + 4];
	scaBuffer[0] = (char)MissileId;
	scaBuffer[1] = (char)packetId;
	scaBuffer[2] = (char)ScaleFlag;
	scaBuffer[3] = (char)missileId;
	memcpy(scaBuffer + 4, &sca, sizeof(XMFLOAT3));
	packet.writeBody(scaBuffer, sizeof(scaBuffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_message += "\nFailed to send missile update to server ";
}

cpu_transform App::ToTransform(char* packetData, cpu_transform transform, int flagOffset, int dataOffset)
{
	cpu_transform result = transform;

	switch ((int)packetData[flagOffset])
	{
	case PositionFlag:
	{
		XMFLOAT3 pos;
		memcpy(&pos, packetData + dataOffset, sizeof(XMFLOAT3));
		result.pos = pos;
		break;
	}
	case RotationFlag:
	{
		Rot rot;
		memcpy(&rot, packetData + dataOffset, sizeof(Rot));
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
		memcpy(&scale, packetData + dataOffset, sizeof(XMFLOAT3));
		result.sca = scale;
		break;
	}
	default:
		break;
	}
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
	if (cpuInput.IsKeyDown(VK_LBUTTON) || cpuInput.IsKey(VK_RBUTTON)) SendMissile(MissileSpawn, playerShip->GetEntity()->transform, 0);

	SendTransform(TransformationId, playerShip->GetEntity()->transform);
	
	if (cpuInput.IsKeyDown(VK_ESCAPE)) cpuEngine.Quit();

	SetCursorPos(cpuEngine.GetWindow()->GetWidth() / 2, cpuEngine.GetWindow()->GetHeight() / 2);
	cpuEngine.GetCursor(pt);

	std::pair<sockaddr_in, Network::Package> received;
	while (m_networkManager->Pull(received))
	{
		switch (received.second.data()[0])
		{
			case TransformationId:
			{
				int receivedPlayerId = (int)received.second.data()[2];
				if (receivedPlayerId == m_playerManager.GetLocalPlayerId())
					break;
				playerShip->GetEntity()->transform = ToTransform(received.second.data(), playerShip->GetEntity()->transform, 1, 4);
				break;
			}
			case MissileId:
			{
				switch (received.second.data()[1])
				{
					case MissileSpawn:
					{
						int missileId = (int)received.second.data()[2];
						cpu_entity* missile = cpuEngine.CreateEntity();
						missile->pMesh = &m_meshMissile;
						missile->pMaterial = &m_materialMissile;
						m_missiles[missileId] = missile;
						break;
					}
					case MissileUpdate:
					{
						int missileId = (int)received.second.data()[3];
						if (m_missiles.find(missileId) != m_missiles.end())
						{
							cpu_transform transform = m_missiles[missileId]->transform;
							transform = ToTransform(received.second.data(), transform, 2, 4);
							m_missiles[missileId]->transform = transform;
						}
						break;
					}
					case MissileDestroy:
					{
						int missileId = (int)received.second.data()[2];
						if (m_missiles.find(missileId) != m_missiles.end())
						{
							cpuEngine.Release(m_missiles[missileId]);
							m_missiles.erase(missileId);
						}
						break;
					}
					default:
						break;
				}
				break;
			}
			default:
				break;
		}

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
		cpuDevice.DrawText(&m_font, info.c_str(), (int)(cpuDevice.GetWidth() * 0.5f), 10, CPU_TEXT_CENTER);
	}
}

void App::MyPixelShader(cpu_ps_io& io) { io.color = io.p.color; }