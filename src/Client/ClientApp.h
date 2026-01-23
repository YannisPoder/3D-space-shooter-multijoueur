#pragma once
#include "Network.h"

namespace Network { class Manager; }
class PlayerManager;

struct Rot
{
	XMFLOAT3 dir;
	XMFLOAT3 right;
	XMFLOAT3 up;
	XMFLOAT4 quat;
	XMFLOAT4X4 rot;
};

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

	void SendTransform(int transformFlag, cpu_transform transform, uint32_t entityId);
	void SendSpawn(int spawnId, uint32_t entityId);
	void SendDelete(int deleteId, uint32_t entityId);
	void ReceiveTransform(Network::Package package);
	void ReceiveSpawn(Network::Package package);
	void ReceiveDelete(Network::Package package);
	cpu_transform ToTransform(char* packetData, cpu_transform transform);

	static void MissileShader(cpu_ps_io& io);
	static void MyPixelShader(cpu_ps_io& io);

private:
	inline static App* s_pApp = nullptr;

	Network::Manager* m_networkManager;
	Network::Address m_serverAddr;
	WSADATA m_wsaData;
	bool m_isConnected = false;

	PlayerManager m_playerManager;
	Ship* playerShip = nullptr;

	std::map<uint32_t, Ship*> m_ships;
	std::map<uint32_t, cpu_entity*> m_missiles;
	cpu_mesh m_meshMissile;
	cpu_material m_materialMissile;
	float m_missileSpeed = 10.0f;
	cpu_font m_font;
	XMFLOAT2 pt = {};

	std::string m_message;
};
