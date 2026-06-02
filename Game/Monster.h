#pragma once
#include "GameObject.h"
#include "Game.h"
#include <vector>

#define MONSTER_BLUEBERRY 1 
#define MONSTER_BAT       2 
#define MONSTER_BULB      3
#define MONSTER_MUSHROOM  4 
#define MONSTER_FIREMARCHER 5
#define MONSTER_GHOST 6
#define MONSTER_BOSS2 7

#define MONSTER_STATE_IDLE   0
#define MONSTER_STATE_ATTACK 1

#define BOSS2_STATE_JUMP 0
#define BOSS2_STATE_AIR_UP 1
#define BOSS2_STATE_PUNCH 2
#define BOSS2_STATE_HURT 3
#define BOSS2_STATE_DEATH 4
#define BOSS2_STATE_AIR_UP_TURN 5

class CMonster : public CGameObject
{
	LPTEXTURE texture;
	float startX, startY;
	float patrolRange;

public:
	int type;
	int nx;
	int state;
	int currentFrame;
	DWORD frameTimer;
	vector<RECT> frames;       
	vector<RECT> idleFrames;   
	vector<RECT> attackFrames;

	int bossHP;
	int bounceCount;
	int targetBounces;
	vector<LPTEXTURE> texJump;
	vector<LPTEXTURE> texAirUp;
	vector<LPTEXTURE> texPunch;
	vector<LPTEXTURE> texHurt;
	vector<LPTEXTURE> texDeath;
	vector<LPTEXTURE> texAirUpTurn;

	bool isDead;

	CMonster(float x, float y, int monsterType, LPTEXTURE tex);

	void Update(DWORD dt) override;
	void Render() override;

	void SetDead() {
		this->isDead = true;
	}

	void GetPosition(float& outX, float& outY) {
		outX = this->x;
		outY = this->y;
	}

	float GetWidth();
	float GetHeight();

	void GetHitBox(float& left, float& top, float& right, float& bottom);
	void GetAttackBox(float& left, float& top, float& right, float& bottom);
};