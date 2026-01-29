#include "pch.h"
#include "Ship.h"

Ship::Ship(uint32_t ownerId)
    : m_ownerId(ownerId)
{
    m_entity = cpuEngine.CreateEntity();
    m_entity->pMesh = cpuApp.GetMeshShip();
    m_entity->pMaterial = cpuApp.GetMaterialShip();
    m_entity->transform.Scale(0.25f);
}
 
Ship::~Ship()
{
    cpuEngine.Release(m_entity);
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
    pCamera->transform.pos.y = m_entity->transform.pos.y - m_entity->transform.dir.y * distanceBehind - .5f;
    pCamera->transform.pos.z = m_entity->transform.pos.z - m_entity->transform.dir.z * distanceBehind;
    
    pCamera->transform.LookTo(m_entity->transform.dir);
    pCamera->transform.AddYPR(0.0f, -0.2f, 0.0f);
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