#include "Player.h"
#include <windows.h>
#include <fstream>
#include "json.hpp"

using json = nlohmann::json;
using namespace std;

CPlayer::CPlayer(LPTEXTURE tex) : CGameObject(100.0f, 130.0f)
{
	this->playerTexture = tex;
	this->nx = 1;
	this->jumpCount = 0;

	this->state = STATE_IDLE;
	this->currentFrame = 0;
	this->frameTimer = 0;

	this->isHit = false;
	this->isParrying = false;
	this->isDucking = false;

	this->hasParried = false;
	this->hitStopTimer = 0;

	this->isShooting = false;
	this->shootCooldownTimer = 0;


	ifstream f("player.json");
	if (f.is_open())
	{
		json j = json::parse(f);

		auto LoadPrefix = [&](vector<RECT>& vec, string prefix, int count) {
			for (int i = 1; i <= count; i++) {
				string name = prefix + to_string(i) + ".png";
				if (j["frames"].contains(name)) {
					auto frameData = j["frames"][name]["frame"];
					RECT r;
					r.left = frameData["x"];
					r.top = frameData["y"];
					r.right = r.left + (int)frameData["w"];
					r.bottom = r.top + (int)frameData["h"];
					vec.push_back(r);
				}
			}
			};

		auto LoadExact = [&](vector<RECT>& vec, vector<string> names) {
			for (const string& name : names) {
				if (j["frames"].contains(name)) {
					auto frameData = j["frames"][name]["frame"];
					RECT r;
					r.left = frameData["x"];
					r.top = frameData["y"];
					r.right = r.left + (int)frameData["w"];
					r.bottom = r.top + (int)frameData["h"];
					vec.push_back(r);
				}
			}
			};

		LoadPrefix(idleFrames, "stand_", 5);
		LoadPrefix(runFrames, "run_", 16);
		LoadPrefix(jumpFrames, "jump_", 8);
		LoadPrefix(hitFrames, "hit_", 6);
		LoadPrefix(parryFrames, "parry_", 8);
		LoadPrefix(duckFrames, "duck_loop_", 5);
		LoadPrefix(shootRunFrames, "run_shoot_", 16);

		LoadExact(shootIdleFrames, {
			"shoot_straight_1.png", "shoot_straight_2.png", "shoot_straight_3.png",
			"shoot_straight_boil_1.png", "shoot_straight_boil_2.png", "shoot_straight_boil_3.png"
			});

		LoadExact(shootDuckFrames, {
			"duck_shoot_1.png", "duck_shoot_2.png", "duck_shoot_3.png",
			"duck_shoot_boil_1.png", "duck_shoot_boil_2.png", "duck_shoot_boil_3.png"
			});

		f.close();
	}

	this->lives = 3;             
	this->isInvincible = false;  
	this->invincibleTimer = 0;
}

void CPlayer::Update(DWORD dt)
{
	if (isInvincible == true)
	{
		invincibleTimer += dt;
		if (invincibleTimer > 2000) 
		{
			isInvincible = false; 
			invincibleTimer = 0;
		}
	}
	if (hitStopTimer > 0)
	{
		hitStopTimer -= dt;
		if (hitStopTimer < 0) hitStopTimer = 0;
		return; 
	}

	if (shootCooldownTimer > 0) {
		shootCooldownTimer -= dt;
		if (shootCooldownTimer < 0) shootCooldownTimer = 0;
	}

	int newState;


	if (this->isHit == true) newState = STATE_HIT;
	else if (this->isParrying == true) newState = STATE_PARRY;
	else {
		if (this->vy != 0.0f) {
			newState = STATE_JUMP; 
		}
		else if (this->isDucking == true) {
			newState = (this->isShooting == true) ? STATE_SHOOT_DUCK : STATE_DUCK;
		}
		else if (this->vx != 0.0f) {
			newState = (this->isShooting == true) ? STATE_SHOOT_RUN : STATE_RUN;
		}
		else {
			newState = (this->isShooting == true) ? STATE_SHOOT_IDLE : STATE_IDLE;
		}
	}

	if (this->state != newState)
	{
		this->state = newState;
		this->currentFrame = 0;
		this->frameTimer = 0;
	}

	frameTimer += dt;

	DWORD frameTimeLimit = (state == STATE_IDLE) ? 90 : 60;

	if (frameTimer > frameTimeLimit)
	{
		currentFrame++;
		frameTimer = 0;

		if (state == STATE_HIT && currentFrame >= (int)hitFrames.size()) {
			isHit = false; 
			currentFrame = 0;
		}
		else if (state == STATE_PARRY && currentFrame >= (int)parryFrames.size()) {
			isParrying = false; 
			currentFrame = 0;
		}
		else if (state == STATE_IDLE && currentFrame >= (int)idleFrames.size()) currentFrame = 0;
		else if (state == STATE_RUN && currentFrame >= (int)runFrames.size()) currentFrame = 0;
		else if (state == STATE_JUMP && currentFrame >= (int)jumpFrames.size()) currentFrame = 0;
		else if (state == STATE_DUCK && currentFrame >= (int)duckFrames.size()) currentFrame = 0;
		else if (state == STATE_SHOOT_IDLE && currentFrame >= (int)shootIdleFrames.size()) currentFrame = 3;
		else if (state == STATE_SHOOT_RUN && currentFrame >= (int)shootRunFrames.size()) currentFrame = 0;
		else if (state == STATE_SHOOT_DUCK && currentFrame >= (int)shootDuckFrames.size()) currentFrame = 3;

	}



	this->vy += 0.003f * dt;

	if (this->vy > 1.2f) { 
		this->vy = 1.2f;
	}

	CGameObject::Update(dt);


	float left_wall = 30.0f;

	if (x < left_wall)
	{
		x = left_wall; 
	}
	/*
	if (y >= CPlayer::GROUND_Y + 170.0f)
	{
		y = CPlayer::GROUND_Y + 170.0f;
		vy = 0.0f;
		this->jumpCount = 0;
		this->ResetJump();         
		this->isParrying = false;
	}
	*/
}

void CPlayer::Render()
{
	if (this->isInvincible == true)
	{
		if (GetTickCount64() % 200 < 100)
		{
			return;
		}
	}
	CGame* g = CGame::GetInstance();
	RECT currentRect = { 0, 0, 0, 0 };

	if (state == STATE_IDLE) {
		currentRect = idleFrames[currentFrame];
	}
	else if (state == STATE_RUN) {
		currentRect = runFrames[currentFrame];
	}
	else if (state == STATE_JUMP) {
		currentRect = jumpFrames[currentFrame];
	}
	else if (state == STATE_HIT) {
		currentRect = hitFrames[currentFrame];
	}
	else if (state == STATE_PARRY) {
		currentRect = parryFrames[currentFrame];
	}
	else if (state == STATE_DUCK) {
		currentRect = duckFrames[currentFrame];
	}
	else if (state == STATE_SHOOT_IDLE) {
		currentRect = shootIdleFrames[currentFrame];
	}
	else if (state == STATE_SHOOT_RUN) {
		currentRect = shootRunFrames[currentFrame];
	}
	else if (state == STATE_SHOOT_DUCK) {
		currentRect = shootDuckFrames[currentFrame];
	}

	float frameWidth = (float)(currentRect.right - currentRect.left);
	float frameHeight = (float)(currentRect.bottom - currentRect.top);

	float BBoxWidth = 150.0f;

	float drawX = this->x + (BBoxWidth - frameWidth) / 2.0f;

	float drawY = this->y - frameHeight;


	float offsetX = 0.0f;
	float offsetY = 0.0f;

	if (state == STATE_DUCK)
	{
		offsetY = -35.0f;
	}
	else if (state == STATE_JUMP)
	{
		offsetY = -40.0f;
	}
	else if (state == STATE_IDLE)
	{
		if (currentFrame == 0) {
			offsetY = 0.0f;
		}
		else if (currentFrame == 1) {
			offsetY = 0.0f;  
		}
		else if (currentFrame == 2) {
			offsetY = 0.0f;     
		}
		else if (currentFrame == 3) {
			offsetY = -2.0f;
		}
		else if (currentFrame == 4) {
			offsetY = -5.0f;
		}
	}
	else if (state == STATE_SHOOT_IDLE)
	{
		if (this->nx == 1) {
			if (this->currentFrame < 3) {
				offsetX = 20.0f;
			}
			else {
				offsetX = 35.0f;
				offsetY = 8.0f;
			}
		}
		else {
			offsetX = 0.0f;
			offsetY = 8.0f;
		}
	}
	else if (state == STATE_SHOOT_DUCK)
	{
		offsetY = -35.0f;

		if (this->nx == 1) {
			if (this->currentFrame == 0) {
				offsetX = 10.0f;
			}
			else if (this->currentFrame == 1) {
				offsetX = 5.0f;
			}
			else if (this->currentFrame == 2) {
				offsetX = -15.0f;
			}
			else {
				offsetX = 20.0f;
				offsetY = -37.0f;
			}
			
		}
		else {
			offsetX = 0.0f;  
		}
	}

	drawX += offsetX;
	drawY += offsetY;

	g->Draw(drawX, drawY, this->playerTexture, &currentRect, 1.0f, this->nx);
}

void CPlayer::Jump()
{
	if (this->jumpCount == 0)
	{
		this->vy = -1.5f;
		this->jumpCount = 1;
	}
}

void CPlayer::TakeDamage()
{
	if (isInvincible == true) return; 


	if (this->lives == 0)
	{
		this->lives = 3;                  
		this->SetPosition(50.0f, 500.0f);
		this->SetVy(0.0f);
	}
	else
	{
		this->isHit = true;
		this->currentFrame = 0;

		this->isInvincible = true;
		this->invincibleTimer = 0;
		this->SetVy(-0.8f); 
	}
}



void CPlayer::GetHandPosition(float& handX, float& handY, float bulletWidth)
{
	float standingHandY = -150.0f;  
	float duckingHandY = -105.0f;   

	float handExtendX = 130.0f;

	if (this->state == STATE_SHOOT_RUN || this->state == STATE_RUN || this->vx != 0.0f) {
		handExtendX = 80.0f;
		standingHandY = -140.0f; 
	}

	if (this->isDucking == true) {
		handY = this->y + duckingHandY;
	}
	else {
		handY = this->y + standingHandY;
	}

	if (this->nx == 1)
	{
		handX = this->x + handExtendX;
	}
	else
	{
		float leftHandX = this->x + (190.0f - handExtendX);
		handX = leftHandX - bulletWidth;
	}
}