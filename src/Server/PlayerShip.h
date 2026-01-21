#pragma once

class PlayerShip
{
public:
	cpu_entity* m_entity;

private:
	sockaddr_in m_addr;
	uint32_t m_playerId;
	float m_speed;
	float m_health;
	
public:
	PlayerShip(uint32_t playerId);
	~PlayerShip();	

	void Forward(float deltaTime);
	void Backward(float deltaTime);
	void AddYPR(float yaw, float pitch = 0.0f, float roll = 0.0f);

	void SetADDR(sockaddr_in& address) { m_addr = address; }
	
	uint32_t GetPlayerId() const { return m_playerId; }
	XMFLOAT3 GetPosition() const { return m_entity->transform.pos; }
	cpu_transform GetTransform() const { return m_entity->transform; }
	cpu_entity* GetEntity() const { return m_entity; }
};