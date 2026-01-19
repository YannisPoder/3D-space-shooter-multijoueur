#pragma once
#include "Ship.h"
#include <unordered_map>

class PlayerManager
{
private:
	std::unordered_map<uint32_t, Ship*> m_players;
	uint32_t m_localPlayerId;

public:
	PlayerManager();
	~PlayerManager();

	void SetLocalPlayerId(uint32_t id) { m_localPlayerId = id; }
	uint32_t GetLocalPlayerId() const { return m_localPlayerId; }

	Ship* CreatePlayer(uint32_t playerId);
	Ship* GetPlayer(uint32_t playerId);
	Ship* GetLocalPlayer();
	void RemovePlayer(uint32_t playerId);

	const std::unordered_map<uint32_t, Ship*>& GetAllPlayers() const { return m_players; }
};