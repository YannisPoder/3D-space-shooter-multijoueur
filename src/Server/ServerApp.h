#pragma once
#include <map>

namespace Network
{
	class Manager;
}


struct PlayerData
{
	XMFLOAT3 position;
	sockaddr_in addr;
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
	static void MyPixelShader(cpu_ps_io& io);

	void MovePlayer(uint32_t playerId, int direction);

	PlayerShip* GetPlayerShip(uint32_t playerId);

private:
	inline static App* s_pApp = nullptr;
	Network::Manager* m_networkManager;
	sockaddr_in m_localAddr;
	sockaddr_in m_userAddr;
	std::map<uint32_t, PlayerData> m_players;
	std::map<uint32_t, PlayerShip*> m_playerShips;
	cpu_font m_font;
	WSADATA m_wsaData = {};

	std::string m_message;
};
