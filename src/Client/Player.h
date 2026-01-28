#pragma once
#include "Ship.h"

struct SpawnZone
{
    float minX = -50.0f, maxX = 50.0f;
    float minY = 0.0f, maxY = 0.0f;
    float minZ = -50.0f, maxZ = 50.0f;
};

class Player
{
private:
    uint32_t m_playerId;
	std::string m_name;
    Ship* m_ship = nullptr;
    
    int m_score = 0;
    int m_deaths = 0;

public:
    Player(uint32_t playerId);
    ~Player();

	void SetName(const std::string& name) { m_name = name; }

    uint32_t GetId() const { return m_playerId; }
    Ship* GetShip() const { return m_ship; }    
    int GetScore() const { return m_score; }
    int GetDeaths() const { return m_deaths; }
    std::string GetName() const { return m_name; }

    bool IsAlive() const { return (!(m_ship == nullptr)); }

    Ship* SpawnShip(const SpawnZone& zone);
    Ship* SpawnShipAt(float x, float y, float z);
    void DestroyShip();

	void SetScore(int score) { m_score = score; }
	void SetDeaths(int deaths) { m_deaths = deaths; }
    void AddScore(int points) { m_score += points; }
    void AddDeath() { m_deaths++; }
};