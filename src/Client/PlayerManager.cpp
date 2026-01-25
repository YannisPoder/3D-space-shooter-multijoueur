#include "pch.h"
#include "PlayerManager.h"

PlayerManager::PlayerManager()
{
    // Zone de spawn par défaut
    m_spawnZone = { -50.0f, 50.0f, 0.0f, 0.0f, -50.0f, 50.0f };
}

PlayerManager::~PlayerManager()
{
    for (auto& [id, player] : m_players)
    {
        delete player;
    }
    m_players.clear();
}

Player* PlayerManager::CreatePlayer(uint32_t playerId)
{
    auto it = m_players.find(playerId);
    if (it != m_players.end())
    {
        return it->second;
    }

    Player* player = new Player(playerId);
    m_players[playerId] = player;
    return player;
}

Player* PlayerManager::GetPlayer(uint32_t playerId)
{
    auto it = m_players.find(playerId);
    return (it != m_players.end()) ? it->second : nullptr;
}

Player* PlayerManager::GetLocalPlayer()
{
    return GetPlayer(m_localPlayerId);
}

Ship* PlayerManager::GetLocalShip()
{
    Player* player = GetLocalPlayer();
    return player ? player->GetShip() : nullptr;
}

void PlayerManager::RemovePlayer(uint32_t playerId)
{
    auto it = m_players.find(playerId);
    if (it != m_players.end())
    {
        delete it->second;
        m_players.erase(it);
    }
}

Ship* PlayerManager::SpawnShip(uint32_t playerId)
{
    Player* player = GetPlayer(playerId);
    if (player == nullptr)
    {
        player = CreatePlayer(playerId);
    }
    return player->SpawnShip(m_spawnZone);
}

Ship* PlayerManager::SpawnShipAt(uint32_t playerId, float x, float y, float z)
{
    Player* player = GetPlayer(playerId);
    if (player == nullptr)
    {
        player = CreatePlayer(playerId);
    }
    return player->SpawnShipAt(x, y, z);
}

void PlayerManager::DestroyShip(uint32_t playerId)
{
    Player* player = GetPlayer(playerId);
    if (player != nullptr)
    {
        player->DestroyShip();
    }
}