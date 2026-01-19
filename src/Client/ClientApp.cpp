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
	m_networkManager = new NetWork::Manager();

	m_serverAddr = {};
	inet_pton(AF_INET, "127.0.0.1", &m_serverAddr.sin_addr);
	m_serverAddr.sin_family = AF_INET;
	m_serverAddr.sin_port = htons(1888);
	m_isConnected = true;
}

void App::SendPositionUpdate()
{
	if (!m_isConnected) return;
	NetWork::Package packet;
	packet.writeBody(playerShip->GetPosition());
	packet.writeHeader(m_playerManager.GetLocalPlayerId(), NetWork::Package::FLAGS::UNSAFE);
	m_networkManager->SendPackage(packet, m_serverAddr);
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

	XMFLOAT2 pt_new;
	cpuEngine.GetCursor(pt_new);
	if (pt_new.x != pt.x || pt_new.y != pt.y)
		playerShip->AddYPR((pt_new.x - pt.x) * 0.001f, (pt_new.y - pt.y) * 0.001f);

	for (auto* pMissile : m_missiles)
	{
		pMissile->transform.Move(dt * m_missileSpeed);
		if (pMissile->lifetime > 10.0f) cpuEngine.Release(pMissile);
	}

	if (cpuInput.IsKey(VK_UP)) { playerShip->Forward(dt); SendPositionUpdate(); }
	if (cpuInput.IsKey(VK_DOWN)) { playerShip->Backward(dt); SendPositionUpdate(); }
	if (cpuInput.IsKeyDown(VK_LBUTTON) || cpuInput.IsKey(VK_RBUTTON)) SpawnMissileWithMouse();

	for (auto it = m_missiles.begin(); it != m_missiles.end(); )
		(*it)->dead ? it = m_missiles.erase(it) : ++it;

	playerShip->AnchorCamera();
	if (cpuInput.IsKeyDown(VK_ESCAPE)) cpuEngine.Quit();

	SetCursorPos(cpuEngine.GetWindow()->GetWidth() / 2, cpuEngine.GetWindow()->GetHeight() / 2);
	cpuEngine.GetCursor(pt);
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
		cpuDevice.DrawText(&m_font, info.c_str(), (int)(cpuDevice.GetWidth() * 0.5f), 10, CPU_TEXT_CENTER);
	}
}

void App::MyPixelShader(cpu_ps_io& io) { io.color = io.p.color; }
