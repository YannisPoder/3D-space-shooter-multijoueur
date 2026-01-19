#pragma once
#include <vector>

namespace NetWork { class Manager; }
class Player;
class PlayerManager;

class App
{
public:
	App();
	virtual ~App();
	static App& GetInstance() { return *s_pApp; }

	void OnStart();
	void OnUpdate();
	void OnExit();
	void OnRender(int pass);
	void SendPositionUpdate();
	void SpawnMissileWithMouse();
	static void MissileShader(cpu_ps_io& io);
	static void MyPixelShader(cpu_ps_io& io);

private:
	inline static App* s_pApp = nullptr;

	NetWork::Manager* m_networkManager = nullptr;
	sockaddr_in m_serverAddr = {};
	WSADATA m_wsaData = {};
	bool m_isConnected = false;

	PlayerManager m_playerManager;
	Player* playerShip = nullptr;

	std::vector<cpu_entity*> m_missiles;
	cpu_mesh m_meshMissile;
	cpu_material m_materialMissile;
	float m_missileSpeed = 10.0f;
	cpu_font m_font;
	XMFLOAT2 pt = {};
};
