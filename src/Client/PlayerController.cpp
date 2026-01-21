#include "pch.h"
#include "PlayerController.h"

PlayerController::PlayerController(Ship* ship, int forward, int backward) 
	: m_playerShip(ship), m_forward(forward), m_backward(backward)
{
}

PlayerController::~PlayerController()
{
}

void PlayerController::Update(float deltaTime)
{
	if (cpuInput.IsKey(m_forward))
	{
		m_playerShip->Forward(deltaTime);
	}
	if (cpuInput.IsKey(m_backward))
	{
		m_playerShip->Backward(deltaTime);
	}
}