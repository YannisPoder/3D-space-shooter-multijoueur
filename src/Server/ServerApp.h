#pragma once
#include <map>
#include "Network.h"

namespace Network
{
	class Manager;
}


struct PlayerData
{
	PlayerShip* ship;
	Network::Address addr;
};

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
	void ReceiveTransform(char* packetReceived);
	void ReceiveSpawn(char* packetReceived);
	void ReceiveDelete(char* packetReceived);

	bool IsPlayerNear(XMFLOAT3& position, float range);
	void SpawnPlayer(uint32_t playerId, sockaddr_in& addr);
	
	cpu_transform ToTransform(char* packetData, cpu_transform transform);
	void UpdatePlayerTransforms(int playerId);
	void UpdateMissiles();

	static void MyPixelShader(cpu_ps_io& io);

private:
	inline static App* s_pApp = nullptr;
	Network::Manager* m_networkManager;
	Network::Address m_localAddr;
	Network::Address m_userAddr;
	std::map<uint32_t, PlayerData> m_players;
	std::map<uint32_t, cpu_transform> m_missiles;
	cpu_font m_font;
	WSADATA m_wsaData = {};

	std::string m_message;
};
