#pragma once
#include "GameObject.h"
#include <vector>

#define STATE_EFFECT_PARRY 1
#define STATE_EFFECT_SHOOT 2
#define STATE_EFFECT_HIT   3

class CEffect : public CGameObject {
	LPTEXTURE texture;
	int nx; 

public:
	int state;
	int currentFrame;
	DWORD frameTimer;
	bool isFinished;

	vector<RECT> parryFrames;
	vector<RECT> shootFrames;
	vector<RECT> hitFrames;

	CEffect(float x, float y, int initialState, LPTEXTURE tex, int direction = 1);

	void Update(DWORD dt) override;
	void Render() override;
};