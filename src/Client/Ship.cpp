#include "pch.h"
#include "Ship.h"

Ship::Ship(uint32_t playerId)
	: m_playerId(playerId)
{
	m_speed = 5.0f;
	m_health = 100.0f;
	m_entity = cpuEngine.CreateEntity();
	m_entity->pMesh = new cpu_mesh();
	m_entity->pMesh->CreateSphere(0.2f);
}

Ship::~Ship()
{
}

void Ship::Forward(float deltaTime)
{
	m_entity->transform.Move(m_speed * deltaTime);
}

void Ship::Backward(float deltaTime)
{
	m_entity->transform.Move(-m_speed * deltaTime);
}

void Ship::AnchorCamera()
{
	cpu_camera* pCamera = cpuEngine.GetCamera();
	pCamera->transform.pos = m_entity->transform.pos;
	float distanceBehind = 3.0f;
	pCamera->transform.pos.x = m_entity->transform.pos.x - m_entity->transform.dir.x * distanceBehind;
	pCamera->transform.pos.y = m_entity->transform.pos.y - m_entity->transform.dir.y * distanceBehind;
	pCamera->transform.pos.z = m_entity->transform.pos.z - m_entity->transform.dir.z * distanceBehind;
	pCamera->transform.LookTo(m_entity->transform.dir);
	pCamera->transform.AddYPR(0.0f, -0.2f, 0.0f);
}

void Ship::AddYPR(float yaw, float pitch, float roll)
{
	m_entity->transform.AddYPR(yaw, pitch, roll);
	m_entity->transform.up = XMFLOAT3(0, 1, 0);
}