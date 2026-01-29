#pragma once
#include "Network.h"
#include "Messages.h"
#include "PlayerShip.h"
#include <map>
#include <unordered_map>
#include <random>

namespace Network { class Manager; class Dispatcher; }

struct PlayerData
{
    PlayerShip* ship = nullptr;
    Network::Address addr;
    bool isAlive = false;
    bool isConnected = false;
    float isAfkTime = 0.0f;
    std::string name;
	int score = 0;
	int deaths = 0;
};

struct MissileData
{
    uint32_t ownerId = 0;
    float posX = 0, posY = 0, posZ = 0;
    float dirX = 0, dirY = 0, dirZ = 1;
    float speed = 50.0f;
    float lifetime = 0.0f;
};

struct SpawnZone
{
    float minX = -50.0f, maxX = 50.0f;
    float minY = 0.0f, maxY = 0.0f;
    float minZ = -50.0f, maxZ = 50.0f;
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

    void BroadcastShipTransform(uint32_t playerId);
    void BroadcastMissileTransform(uint32_t missileId);
    void BroadcastSpawnShip(uint32_t playerId);
    void BroadcastSpawnMissile(uint32_t missileId);
    void BroadcastDeleteShip(uint32_t playerId);
    void BroadcastDeleteMissile(uint32_t missileId);
    void BroadcastPlayerName(uint32_t playerId);
	void BroadcastPlayerStat(uint32_t playerId);
	void BroadcastStartGame(uint32_t playerId);

    void UpdateMissiles(float dt);
    void CheckCollisions();
    bool IsPlayerNear(float x, float y, float z, float range);
    XMFLOAT3 GetRandomSpawnPosition();

    cpu_mesh* GetMeshShip() { return &m_meshShip; }

private:
    inline static App* s_pApp = nullptr;

    Network::Manager m_networkManager;
    Network::Dispatcher m_dispatcher;

    std::map<uint32_t, PlayerData> m_players;
    std::unordered_map<uint32_t, MissileData> m_missiles;
    uint32_t m_nextMissileId = 1;
    SpawnZone m_spawnZone;

    cpu_mesh m_meshShip;

    float m_missileHitRadius = 1.0f;

    cpu_font m_font;
    std::string m_message;

    std::mt19937 m_rng;
};
