#include "pch.h"

PlayerShip::PlayerShip(uint32_t playerId)
	: m_playerId(playerId)
{
	m_speed = 5.0f;
	m_health = 100.0f;
	m_entity = cpuEngine.CreateEntity();
	m_entity->pMesh = new cpu_mesh();
	m_entity->pMesh->CreateSphere(0.2f);
}

PlayerShip::~PlayerShip()
{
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