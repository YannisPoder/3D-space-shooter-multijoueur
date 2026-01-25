#pragma once
#include "Player.h"
#include <unordered_map>

class PlayerManager
{
private:
    std::unordered_map<uint32_t, Player*> m_players;
    uint32_t m_localPlayerId = 0;
    SpawnZone m_spawnZone;

public:
    PlayerManager();
    ~PlayerManager();

    void SetLocalPlayerId(uint32_t id) { m_localPlayerId = id; }
    void SetSpawnZone(const SpawnZone& zone) { m_spawnZone = zone; }

    uint32_t GetLocalPlayerId() const { return m_localPlayerId; }
    const SpawnZone& GetSpawnZone() const { return m_spawnZone; }
    Player* GetLocalPlayer();
    Player* GetPlayer(uint32_t playerId);
    Ship* GetLocalShip();
    const std::unordered_map<uint32_t, Player*>& GetAllPlayers() const { return m_players; }

    Player* CreatePlayer(uint32_t playerId);
    void RemovePlayer(uint32_t playerId);

    Ship* SpawnShip(uint32_t playerId);
    Ship* SpawnShipAt(uint32_t playerId, float x, float y, float z);
    void DestroyShip(uint32_t playerId);
};