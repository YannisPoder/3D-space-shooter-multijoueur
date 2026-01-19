#pragma once
class Missile
{
private:
	float m_speed;
	std::list<cpu_entity*> m_missiles;
public:
	Missile();
	~Missile();
	void SpawnMissile(cpu_ray ray);
};