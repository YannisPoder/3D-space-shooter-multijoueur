#pragma once

class PlayerShip
{
private:
	uint32_t m_playerId;
	float m_speed;
	float m_health;
	float m_maxHealth;
	cpu_entity* m_entity;
	sockaddr_in m_addr;

public:
	PlayerShip(uint32_t playerId);
	~PlayerShip();

	void Forward(float deltaTime);
	void Backward(float deltaTime);
	void AddYPR(float yaw, float pitch = 0.0f, float roll = 0.0f);

	void SetPosition(float x, float y, float z);
	void SetRotation(float quatX, float quatY, float quatZ, float quatW);
	XMFLOAT3 GetPosition() const { return m_entity->transform.pos; }
	XMFLOAT4 GetRotation() const;
	cpu_transform GetTransform() const { return m_entity->transform; }

	uint32_t GetPlayerId() const { return m_playerId; }
	void SetADDR(sockaddr_in& address) { m_addr = address; }

	cpu_entity* GetEntity() const { return m_entity; }
};