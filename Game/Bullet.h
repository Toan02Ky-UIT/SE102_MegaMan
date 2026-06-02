#pragma once
#include "GameObject.h"
class CBullet : public CGameObject {
	LPTEXTURE texture;
	int nx;                   
	int currentFrame;         
	DWORD frameTimer;         
	std::vector<RECT> frames;
public:
	CBullet(float x, float y, float vx, LPTEXTURE tex);
	void Update(DWORD dt) override;
	void Render() override;
	int GetNx() { return nx; }
};