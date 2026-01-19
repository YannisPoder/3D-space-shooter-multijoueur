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
	playerShip->AnchorCamera();
}

void App::SendPositionUpdate()
{
	if (!m_isConnected) return;
	Network::Package packet;
	packet.writeBody(playerShip->GetPosition());
	packet.writeHeader(m_playerManager.GetLocalPlayerId(), Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_isConnected = false;
}

void App::SendKeyStateUpdate(int dir)
{
	if (!m_isConnected) return;
	Network::Package packet;
	packet.writeBody(dir);
	packet.writeHeader(m_playerManager.GetLocalPlayerId(), Network::Package::FLAGS::UNSAFE);
	if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
		m_isConnected = false;
}

void App::SendMouseUpdate()
{
	if (!m_isConnected) return;
	XMFLOAT2 mousePos;
	cpuEngine.GetCursor(mousePos);
	if (mousePos.x != pt.x || mousePos.y != pt.y) {
		XMFLOAT2 delta = { (mousePos.x - pt.x) * 0.001f , (mousePos.y - pt.y) * 0.001f };
		Network::Package packet;
		packet.writeBody(delta);
		packet.writeHeader(m_playerManager.GetLocalPlayerId(), Network::Package::FLAGS::UNSAFE);
		if (m_networkManager->SendPackage(packet, m_serverAddr) == false)
			m_isConnected = false;
	}
}

void App::SpawnMissileWithMouse()
{
	cpu_ray ray;
	cpuEngine.GetCursorRay(ray);

	cpu_entity* pMissile = cpuEngine.CreateEntity();
	pMissile->pMesh = &m_meshMissile;
	pMissile->transform.SetScaling(0.2f);
	pMissile->transform.pos = playerShip->GetPosition();
	pMissile->transform.LookTo(ray.dir);
	pMissile->transform.Move(1.5f);
	pMissile->pMaterial = &m_materialMissile;
	m_missiles.push_back(pMissile);
}

void App::MissileShader(cpu_ps_io& io) { io.color.x = io.p.color.x; }

void App::OnUpdate()
{
	float dt = cpuTime.delta;
	if (m_networkManager) m_networkManager->Update();

	SendMouseUpdate();

	for (auto* pMissile : m_missiles)
	{
		pMissile->transform.Move(dt * m_missileSpeed);
		if (pMissile->lifetime > 10.0f) cpuEngine.Release(pMissile);
	}

	if (cpuInput.IsKey(VK_UP)) SendKeyStateUpdate(1);
	if (cpuInput.IsKey(VK_DOWN)) SendKeyStateUpdate(-1);
	if (cpuInput.IsKeyDown(VK_LBUTTON) || cpuInput.IsKey(VK_RBUTTON)) SpawnMissileWithMouse();

	for (auto it = m_missiles.begin(); it != m_missiles.end(); )
		(*it)->dead ? it = m_missiles.erase(it) : ++it;
	
	if (cpuInput.IsKeyDown(VK_ESCAPE)) cpuEngine.Quit();

	SetCursorPos(cpuEngine.GetWindow()->GetWidth() / 2, cpuEngine.GetWindow()->GetHeight() / 2);
	cpuEngine.GetCursor(pt);

	std::pair<sockaddr_in, Network::Package> received;
	while (m_networkManager->Pull(received))
	{
		if (received.second.header().clientID == m_playerManager.GetLocalPlayerId())
		{
			if (received.second.size() == sizeof(XMFLOAT3))
			{
				XMFLOAT3 newPos = *(XMFLOAT3*)received.second.data();
				playerShip->GetEntity()->transform.pos = newPos;
			}

			if (received.second.size() == sizeof(cpu_transform))
			{
				cpu_transform newTransform = *(cpu_transform*)received.second.data();
				playerShip->GetEntity()->transform = newTransform;
			}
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
		cpuDevice.DrawText(&m_font, info.c_str(), (int)(cpuDevice.GetWidth() * 0.5f), 10, CPU_TEXT_CENTER);
	}
}

void App::MyPixelShader(cpu_ps_io& io) { io.color = io.p.color; }
