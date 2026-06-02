#include "GameObject.h"

CGameObject::CGameObject(float x, float y)
{
    this->x = x;
    this->y = y;
    this->vx = 0.0f;
    this->vy = 0.0f;
}

void CGameObject::Update(DWORD dt)
{
    x += vx * dt;
    y += vy * dt;
}