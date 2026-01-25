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
    Ship* m_ship = nullptr;
    
    int m_score = 0;
    int m_deaths = 0;

public:
    Player(uint32_t playerId);
    ~Player();

    uint32_t GetId() const { return m_playerId; }
    Ship* GetShip() const { return m_ship; }    
    int GetScore() const { return m_score; }
    int GetDeaths() const { return m_deaths; }

    bool IsAlive() const { return (!(m_ship == nullptr)); }

    Ship* SpawnShip(const SpawnZone& zone);
    Ship* SpawnShipAt(float x, float y, float z);
    void DestroyShip();

    void AddScore(int points) { m_score += points; }
    void AddDeath() { m_deaths++; }
};