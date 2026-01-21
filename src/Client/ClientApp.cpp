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

	//SendSpawnShipRequest();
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
	m_message = CPU_STR(playerShip->GetEntity()->transform.pos.x) + ", " +
		CPU_STR(playerShip->GetEntity()->transform.pos.y) + ", " +
		CPU_STR(playerShip->GetEntity()->transform.pos.z);
}

void App::SendTransformUpdate()
{
	if (!m_isConnected) return;
	Network::Package packet;
	char buffer[sizeof(cpu_transform)+1];
	buffer[0] = (char)TransformationId;
	memcpy(buffer + 1, &playerShip->GetEntity()->transform, sizeof(cpu_transform) + 1);
	packet.writeBody(buffer, sizeof(buffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_isConnected = false;
}

void App::SendSpawnMissile()
{
	if (!m_isConnected) return;
	Network::Package packet;
	char buffer[1];
	buffer[0] = (char)MissileSpawnId;
	packet.writeBody(buffer, sizeof(buffer));
	packet.writeHeader(Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_isConnected = false;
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
	if (cpuInput.IsKeyDown(VK_LBUTTON) || cpuInput.IsKey(VK_RBUTTON)) SendSpawnMissile();

	SendTransformUpdate();
	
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
				cpu_transform newTransform = *(cpu_transform*)(received.second.data() + 1);
				playerShip->GetEntity()->transform = newTransform;
				break;
			}
			case MissileUpdateId:
			{
				if (!m_missiles.contains(received.second.data()[1]))
				{
					m_missiles[received.second.data()[1]] = cpuEngine.CreateEntity();
					m_missiles[received.second.data()[1]]->pMesh = &m_meshMissile;
					m_missiles[received.second.data()[1]]->pMaterial = &m_materialMissile;
				}				
				m_missiles[received.second.data()[1]]->transform = *(cpu_transform*)(received.second.data() + 2);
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