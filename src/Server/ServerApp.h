#pragma once
#include <map>

namespace NetWork { class Manager; }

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

private:
	inline static App* s_pApp = nullptr;
	NetWork::Manager* m_networkManager = nullptr;
	std::map<uint32_t, PlayerData> m_players;
	cpu_font m_font;
	WSADATA m_wsaData = {};
};
