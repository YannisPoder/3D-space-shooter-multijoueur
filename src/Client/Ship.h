#pragma once

class Ship
{
private:
	uint32_t m_playerId;
	float m_speed;
	float m_health;
	cpu_entity* m_entity;
public:
	Ship(uint32_t playerId);
	~Ship();

	uint32_t GetPlayerId() const { return m_playerId; }
	void SetPlayerId(uint32_t playerId) { m_playerId = playerId; }

	void Forward(float deltaTime);
	void Backward(float deltaTime);
	void AnchorCamera();
	void AddYPR(float yaw, float pitch = 0.0f, float roll = 0.0f);

	XMFLOAT3 GetPosition() const { return m_entity->transform.pos; }
	cpu_entity* GetEntity() const { return m_entity; }
};