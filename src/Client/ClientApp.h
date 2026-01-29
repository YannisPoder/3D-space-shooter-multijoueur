#pragma once
#include "Network.h"
#include "Messages.h"
#include "PlayerManager.h"
#include <string>

struct Emitter 
{
	cpu_particle_emitter* emitter;
	float lifetime;
};

struct Planet
{
    cpu_entity* entity;
    cpu_mesh mesh;
    cpu_material material;
    cpu_texture texture;
    std::string name;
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

    void ShowConnectionConsole();
	void Connection();
    void SpawnExplosion(XMFLOAT3 position);
	void SpawnEarth(SpawnZone zone);
    void SpawnMars(SpawnZone zone);
	void SpawnVenus(SpawnZone zone);
	void SpawnMercury(SpawnZone zone);
	void SpawnJupiter(SpawnZone zone);
	void SpawnSaturn(SpawnZone zone);
	void SpawnUranus(SpawnZone zone);
	void SpawnNeptune(SpawnZone zone);
	void SpawnSun(SpawnZone zone);

	bool IsIpAddress(const std::string& ip);
	bool IsPortNumber(const std::string& port);

    static void OnShipTransform(Network::Address addr, Network::Message* msg);
    static void OnMissileTransform(Network::Address addr, Network::Message* msg);
    static void OnSpawnShip(Network::Address addr, Network::Message* msg);
    static void OnSpawnMissile(Network::Address addr, Network::Message* msg);
    static void OnDeleteShip(Network::Address addr, Network::Message* msg);
    static void OnDeleteMissile(Network::Address addr, Network::Message* msg);
    static void OnConnectRequest(Network::Address addr, Network::Message* msg);
    static void OnDisconnectRequest(Network::Address addr, Network::Message* msg);
    static void OnNameMessage(Network::Address addr, Network::Message* msg);
	static void OnStatMessage(Network::Address addr, Network::Message* msg);

    void SendShipTransform();
    void SendFireRequest();
    void SendPlayerName();

    cpu_mesh* GetMeshShip() { return &m_meshShip; }
    cpu_material* GetMaterialShip() { return &m_materialShip; }

    static void MissileShader(cpu_ps_io& io);
    static void ShipShader(cpu_ps_io& io);

private:
    inline static App* s_pApp = nullptr;

    Network::Manager m_networkManager;
    Network::Dispatcher m_dispatcher;
    Network::Address m_serverAddr;
    bool m_isConnected = false;	
    std::string m_serverIp;
    std::string m_serverPort;

    PlayerManager m_playerManager;
    cpu_mesh m_meshShip;
	cpu_material m_materialShip;
	std::vector<Emitter> m_explosions;

    std::unordered_map<uint32_t, cpu_entity*> m_missiles;
    cpu_mesh m_meshMissile;
    cpu_material m_materialMissile;

	std::vector<Planet> m_planets;

    cpu_font m_font;
	cpu_font m_redfont;
    XMFLOAT2 m_lastMousePos = {};
    std::string m_message;
};
