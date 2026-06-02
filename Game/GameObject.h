#pragma once

#include <Windows.h>
#include <d3dx9.h>
#include <vector>

#include "Sprites.h"


using namespace std;

class CGameObject
{
protected:
	float x;
	float y;
	float vx;
	float vy;
public:
	CGameObject(float x, float y);

	void SetPosition(float x, float y) { this->x = x, this->y = y; }
	float GetX() { return x; }
	float GetY() { return y; }
	float GetVx() { return vx; }
	float GetVy() { return vy; }
	void SetVy(float vy) { this->vy = vy; }

	void SetSpeed(float vx, float vy) { this->vx = vx; this->vy = vy; }

	void SetVx(float vx) { this->vx = vx; }

	virtual void Update(DWORD dt);
	virtual void Render() = 0;
};
