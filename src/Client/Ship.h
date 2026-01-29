#pragma once

class Ship
{
private:
	uint32_t m_ownerId;
	float m_speed = 5.0f;
	cpu_entity* m_entity;
	cpu_mesh m_mesh;
	cpu_particle_emitter* m_trailEmitter = nullptr;

public:
	Ship(uint32_t ownerId);
	~Ship();

	uint32_t GetOwnerId() const { return m_ownerId; }

	void SetPosition(float x, float y, float z);
	void SetRotation(float quatX, float quatY, float quatZ, float quatW);
	XMFLOAT3 GetPosition() const { return m_entity->transform.pos; }
	XMFLOAT4 GetRotation() const { return m_entity->transform.quat; }

	void Forward(float deltaTime);
	void Backward(float deltaTime);
	void AddYPR(float yaw, float pitch = 0.0f, float roll = 0.0f);

	void AnchorCamera();
	void AnchorEmitter();
	void ConstrictShip();

	cpu_entity* GetEntity() const { return m_entity; }
};