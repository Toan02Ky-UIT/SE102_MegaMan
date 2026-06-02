#pragma once
#include "GameObject.h"
#include "Game.h"

#pragma once
#include "GameObject.h"

class CBrick : public CGameObject
{
	float width, height;
	LPTEXTURE texture; 
public:
	CBrick(float x, float y, float w, float h, LPTEXTURE tex);

	float GetWidth() { return width; }
	float GetHeight() { return height; }

	void Render() override;
	void Update(DWORD dt) override {}
};
