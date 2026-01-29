#include "pch.h"
#include "Ship.h"

Ship::Ship(uint32_t ownerId)
    : m_ownerId(ownerId)
{
    m_entity = cpuEngine.CreateEntity();
    m_entity->pMesh = cpuApp.GetMeshShip();
    m_entity->pMaterial = cpuApp.GetMaterialShip();
    m_entity->transform.Scale(0.25f);
	m_trailEmitter = cpuEngine.CreateParticleEmitter();
    m_trailEmitter->pos = m_entity->transform.pos;
    m_trailEmitter->density = 100.0f;
    m_trailEmitter->colorMin = cpu::ToColor(255, 255, 255);
    m_trailEmitter->colorMax = cpu::ToColor(0, 0, 200);
    m_trailEmitter->speedMin = 1.0f;
    m_trailEmitter->speedMax = 3.0f;
    m_trailEmitter->durationMin = 0.5f;
	m_trailEmitter->durationMax = 1.0f;
}
 
Ship::~Ship()
{
    cpuEngine.Release(m_entity);
	cpuEngine.Release(m_trailEmitter);
}

void Ship::SetPosition(float x, float y, float z)
{
    m_entity->transform.pos = XMFLOAT3(x, y, z);
}

void Ship::SetRotation(float quatX, float quatY, float quatZ, float quatW)
{
    m_entity->transform.quat = XMFLOAT4(quatX, quatY, quatZ, quatW);
	m_entity->transform.SetRotationFromQuaternion();
}

void Ship::Forward(float deltaTime)
{
    m_entity->transform.Move(m_speed * deltaTime);

    ConstrictShip();
}

void Ship::Backward(float deltaTime)
{
    m_entity->transform.Move(-m_speed * deltaTime);

    ConstrictShip();
}

void Ship::AnchorCamera()
{
    cpu_camera* pCamera = cpuEngine.GetCamera();
    float distanceBehind = 3.0f;
    
    pCamera->transform.pos.x = m_entity->transform.pos.x - m_entity->transform.dir.x * distanceBehind;
    pCamera->transform.pos.y = m_entity->transform.pos.y - m_entity->transform.dir.y * distanceBehind;
    pCamera->transform.pos.z = m_entity->transform.pos.z - m_entity->transform.dir.z * distanceBehind;
    
    pCamera->transform.LookTo(m_entity->transform.dir);
    pCamera->transform.AddYPR(0.0f, -0.2f, 0.0f);
}

void Ship::AnchorEmitter()
{
    XMFLOAT3 backwardDir = m_entity->transform.dir;
    backwardDir.x = -backwardDir.x;
    backwardDir.y = -backwardDir.y;
    backwardDir.z = -backwardDir.z;
    m_trailEmitter->pos = m_entity->transform.pos;
    m_trailEmitter->dir = backwardDir;
}

void Ship::ConstrictShip()
{
    XMFLOAT3 pos = m_entity->transform.pos;

    pos.x = std::clamp(pos.x, BORDER_MINUS, BORDER_PLUS);
    pos.y = std::clamp(pos.y, BORDER_MINUS, BORDER_PLUS);
    pos.z = std::clamp(pos.z, BORDER_MINUS, BORDER_PLUS);

    m_entity->transform.SetPosition(pos.x, pos.y, pos.z);
}

void Ship::AddYPR(float yaw, float pitch, float roll)
{
    m_entity->transform.AddYPR(yaw, pitch, roll);
    m_entity->transform.up = XMFLOAT3(0, 1, 0);
}