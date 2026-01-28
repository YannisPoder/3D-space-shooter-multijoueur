#include "pch.h"
#include "PlayerShip.h"

PlayerShip::PlayerShip(uint32_t playerId)
    : m_playerId(playerId)
    , m_speed(5.0f)
    , m_health(100.0f)
    , m_maxHealth(100.0f)
    , m_entity(nullptr)
{
    m_entity = cpuEngine.CreateEntity();
    m_entity->pMesh = new cpu_mesh();
    m_entity->pMesh->CreateSphere(0.15f);
}

PlayerShip::~PlayerShip()
{
    if (m_entity != nullptr)
    {
        cpuEngine.Release(m_entity);
        m_entity = nullptr;
    }
}

void PlayerShip::Forward(float deltaTime)
{
    m_entity->transform.Move(m_speed * deltaTime);
}

void PlayerShip::Backward(float deltaTime)
{
    m_entity->transform.Move(-m_speed * deltaTime);
}

void PlayerShip::AddYPR(float yaw, float pitch, float roll)
{
    m_entity->transform.AddYPR(yaw, pitch, roll);
    m_entity->transform.up = XMFLOAT3(0, 1, 0);
}

void PlayerShip::SetPosition(float x, float y, float z)
{
    m_entity->transform.pos = XMFLOAT3(x, y, z);
}

void PlayerShip::SetRotation(float quatX, float quatY, float quatZ, float quatW)
{
    m_entity->transform.quat = XMFLOAT4(quatX, quatY, quatZ, quatW);
}

XMFLOAT4 PlayerShip::GetRotation() const
{
    return m_entity->transform.quat;
}