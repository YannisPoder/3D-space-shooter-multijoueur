#pragma once
#include "Ship.h"

class PlayerController
{
private:
	int m_forward;
	int m_backward;
	Ship* m_playerShip;
public:
	PlayerController(Ship* ship, int forward, int backward);
	~PlayerController();
	void Update(float deltaTime);
};