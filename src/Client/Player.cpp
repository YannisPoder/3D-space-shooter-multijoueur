#include "pch.h"
#include "Player.h"
#include <random>

Player::Player(uint32_t playerId) : m_playerId(playerId)
{
}

Player::~Player()
{
    DestroyShip();
}

Ship* Player::SpawnShip(const SpawnZone& zone)
{
    DestroyShip();

    static std::random_device rd;
    static std::mt19937 gen(rd());
    
    std::uniform_real_distribution<float> distX(zone.minX, zone.maxX);
    std::uniform_real_distribution<float> distY(zone.minY, zone.maxY);
    std::uniform_real_distribution<float> distZ(zone.minZ, zone.maxZ);

    float x = distX(gen);
    float y = distY(gen);
    float z = distZ(gen);

    return SpawnShipAt(x, y, z);
}

Ship* Player::SpawnShipAt(float x, float y, float z)
{
    DestroyShip();

    m_ship = new Ship(m_playerId);
    m_ship->SetPosition(x, y, z);
    m_isAlive = true;

    return m_ship;
}

void Player::DestroyShip()
{
    if (m_ship != nullptr)
    {
        delete m_ship;
        m_ship = nullptr;
        m_isAlive = false;
        m_deaths++;
    }
}