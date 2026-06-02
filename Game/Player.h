#pragma once
#include "GameObject.h"
#include "Game.h" 
#include <vector>

#define STATE_IDLE 0
#define STATE_RUN  1
#define STATE_JUMP 2
#define STATE_HIT   3 
#define STATE_PARRY 4
#define STATE_DUCK 5
#define STATE_SHOOT_IDLE 6
#define STATE_SHOOT_RUN  7
#define STATE_SHOOT_DUCK 8

class CPlayer : public CGameObject
{
	LPTEXTURE playerTexture;
public:
	int nx;
	int jumpCount;
	int lives;               
	bool isInvincible;       
	DWORD invincibleTimer;

	int state;
	int currentFrame;
	DWORD frameTimer;

	bool isHit;
	bool isParrying;
	bool isDucking;

	bool hasParried;
	int hitStopTimer;

	bool isShooting;   
	int shootCooldownTimer;


	vector<RECT> idleFrames;
	vector<RECT> runFrames;
	vector<RECT> jumpFrames;
	vector<RECT> hitFrames;
	vector<RECT> parryFrames;
	vector<RECT> duckFrames;
	vector<RECT> shootIdleFrames;
	vector<RECT> shootRunFrames;
	vector<RECT> shootDuckFrames;


	static constexpr float GROUND_Y = 750.0f;

	CPlayer(LPTEXTURE tex);
	void Update(DWORD dt) override;
	void Render() override;
	void Jump(); 
	void ResetJump() { this->jumpCount = 0; this->hasParried = false;}
	void TakeDamage();
	void GetPosition(float& x, float& y) { x = this->x; y = this->y; };
	void GetHandPosition(float& handX, float& handY, float bulletWidth);
};
