#include "pch.h"
#include "PlayerManager.h"

PlayerManager::PlayerManager()
	: m_localPlayerId(0)
{
}

PlayerManager::~PlayerManager()
{
	for (auto& pair : m_players)
	{
		delete pair.second;
	}
	m_players.clear();
}

Ship* PlayerManager::CreatePlayer(uint32_t playerId)
{
	if (m_players.find(playerId) != m_players.end())
	{
		return m_players[playerId];
	}

	Ship* ship = new Ship(playerId);
	m_players[playerId] = ship;
	return ship;
}

Ship* PlayerManager::GetPlayer(uint32_t playerId)
{
	auto it = m_players.find(playerId);
	return (it != m_players.end()) ? it->second : nullptr;
}

Ship* PlayerManager::GetLocalPlayer()
{
	return GetPlayer(m_localPlayerId);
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