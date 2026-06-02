#include "Monster.h"
#include "json.hpp"
#include <fstream>
#include <string>
#include "Player.h" 
#include "debug.h"

using json = nlohmann::json;
using namespace std;

extern CPlayer* player; 
extern int ghostKillCount;


CMonster::CMonster(float x, float y, int monsterType, LPTEXTURE tex) : CGameObject(x, y)
{
	this->texture = tex;
	this->type = monsterType;
	this->startX = x;
	this->startY = y;
	this->isDead = false;
	this->nx = 1;
	this->currentFrame = 0;
	this->frameTimer = 0;
	this->patrolRange = 0.0f;

	ifstream f("enemies_map1.json");
	if (f.is_open())
	{
		json j = json::parse(f);

		auto GetFramesByPrefix = [&](const string& prefix) {
			vector<RECT> loadedFrames;
			int i = 1;
			while (true) {
				string frameName1 = prefix + to_string(i) + ".png";

				char buffer[10];
				snprintf(buffer, sizeof(buffer), "%04d", i);
				string frameName2 = prefix + buffer + ".png";

				string frameName = "";
				if (j["frames"].contains(frameName1)) frameName = frameName1;
				else if (j["frames"].contains(frameName2)) frameName = frameName2;
				else break; 

				auto frameData = j["frames"][frameName]["frame"];
				RECT r;
				r.left = frameData["x"];
				r.top = frameData["y"];
				r.right = r.left + (int)frameData["w"];
				r.bottom = r.top + (int)frameData["h"];

				loadedFrames.push_back(r);
				i++;
			}
			return loadedFrames;
			};


		if (type == MONSTER_BLUEBERRY) {
			this->vx = -0.1f;
			this->vy = 0.0f;
			this->patrolRange = 200.0f;
			this->frames = GetFramesByPrefix("blueberry_");
		}
		else if (type == MONSTER_BAT) {
			this->vx = -0.15f;
			this->vy = 0.0f;
			this->patrolRange = 300.0f;
			this->frames = GetFramesByPrefix("bat_");
		}
		else if (type == MONSTER_BULB) {
			this->vx = 0.0f;
			this->vy = 0.0f;
			this->y = -100.0f;
			this->startY = -100.0f;
			this->frames = GetFramesByPrefix("bulb_");
		}
		else if (type == MONSTER_MUSHROOM) {
			this->vx = 0.0f;
			this->vy = 0.0f;
			this->nx = -1; 
			this->state = MONSTER_STATE_IDLE;

			this->idleFrames = GetFramesByPrefix("mushroom_idle_");
			this->attackFrames = GetFramesByPrefix("mushroom_attack_");
		}
		else if (type == MONSTER_FIREMARCHER) {
			this->vx = -0.2f;
			this->vy = 0.0f;
			this->patrolRange = 500.0f;
			this->state = MONSTER_STATE_IDLE; 
			
			this->frames = GetFramesByPrefix("dragon_firemarcher_b_");
			this->attackFrames = GetFramesByPrefix("dragon_firemarcher_b_jumproll_");
		}
		else if (type == MONSTER_GHOST) {
			this->vx = 0.0f;
			this->vy = 0.0f;

			char ghostTypes[] = { 'c', 'd', 'e' };
			int randomIndex = rand() % (sizeof(ghostTypes) / sizeof(ghostTypes[0]));
			char chosenType = ghostTypes[randomIndex];

			string prefix = "mausoleum_ghost_" + string(1, chosenType) + "_";

			ifstream f_boss("boss_enemies_1.json");
			if (f_boss.is_open()) {
				json jBoss = json::parse(f_boss);
				vector<RECT> loadedFrames;
				int i = 1;
				while (true) {
					char buffer[10];
					snprintf(buffer, sizeof(buffer), "%04d", i);
					string frameName = prefix + buffer + ".png";

					if (!jBoss["frames"].contains(frameName)) break;

					auto frameData = jBoss["frames"][frameName]["frame"];
					RECT r;
					r.left = frameData["x"];
					r.top = frameData["y"];
					r.right = r.left + (int)frameData["w"];
					r.bottom = r.top + (int)frameData["h"];
					loadedFrames.push_back(r);
					i++;
				}
				this->frames = loadedFrames;
				f_boss.close();
			}
		}
		else if (type == MONSTER_BOSS2) {
			this->bossHP = 1000;       
			this->bounceCount = 0;
			this->targetBounces = 3 + rand() % 3; 
			this->state = BOSS2_STATE_JUMP;
			this->vx = 0.4f; 
			this->vy = -0.8f; 
			this->nx = -1;

			CGame* game = CGame::GetInstance();

			auto LoadAnim = [&](vector<LPTEXTURE>& vec, wstring name, int count) {
				for (int i = 1; i <= count; i++) {
					wchar_t buffer[10];
					swprintf_s(buffer, 10, L"%04d", i);
					wstring path = wstring(L"Boss2/lg_slime_") + name + L"_" + wstring(buffer) + L".png";

					LPTEXTURE t = game->LoadTexture(path.c_str());
					if (t == NULL) {
						break;
					}
					vec.push_back(t);
				}
			};

			LoadAnim(texJump, L"jump", 8);
			LoadAnim(texAirUp, L"air_up", 4);
			LoadAnim(texPunch, L"punch", 19);
			LoadAnim(texHurt, L"hurt", 5);
			LoadAnim(texDeath, L"death", 5);
			LoadAnim(texAirUpTurn, L"air_up_turn", 3);
		}

		f.close();
	}
}

void CMonster::Update(DWORD dt)
{
	if (isDead) {
		if (player != NULL && type != MONSTER_GHOST) {
			float px, py;
			player->GetPosition(px, py); 

			float dx = px - this->startX;
			float dy = py - this->startY;
			float distance = sqrt(dx * dx + dy * dy);

			if (distance > 1100.0f) {
				this->isDead = false;
				this->x = this->startX;
				this->y = this->startY;

				if (type == MONSTER_BULB) {
					this->vy = 0.0f;
				}
				if (type == MONSTER_MUSHROOM) {
					this->state = MONSTER_STATE_IDLE;
					this->currentFrame = 0;
				}
				if (type == MONSTER_FIREMARCHER) {
					this->state = MONSTER_STATE_IDLE;
					this->currentFrame = 0;
					this->vx = -0.2f;
				}
			}
		}
		return;
	}

	if (type == MONSTER_GHOST)
	{
		float targetX = 900.0f;
		float targetY = 600.0f;

		float ghostCenterX;
		if (this->x < targetX) {
			ghostCenterX = this->x + (GetWidth() / 2.0f);
		}
		else {
			ghostCenterX = this->x + 10.0f;
		}

		float ghostCenterY = this->y + (GetHeight() / 2.0f);

		float dx = targetX - ghostCenterX;
		float dy = targetY - ghostCenterY;
		float distance = sqrt(dx * dx + dy * dy);

		float baseSpeed = 0.15f; 

		float speedBoost = ghostKillCount * 0.015f;
		if (speedBoost > 0.4f) speedBoost = 0.4f;

		float currentSpeed = baseSpeed + speedBoost;

		if (distance > 10.0f) {
			this->vx = (dx / distance) * currentSpeed;
			this->vy = (dy / distance) * currentSpeed;
		}
		else {
			this->vx = 0;
			this->vy = 0;
		}

		this->x += this->vx * dt;
		this->y += this->vy * dt;

		this->nx = (this->vx > 0) ? -1 : 1;
	}

	if (type == MONSTER_BOSS2)
	{
		if (state == BOSS2_STATE_DEATH) {
			vx = 0; vy = 0;
			frameTimer += dt;
			if (frameTimer > 100) { 
				frameTimer = 0;
				currentFrame++;
				if (currentFrame >= texDeath.size()) {
					currentFrame = texDeath.size() - 1;
					
				}
			}
			return; 
		}

		if (state != BOSS2_STATE_PUNCH && state != BOSS2_STATE_HURT) {
			vy += 0.0015f * dt;
		}
		x += vx * dt;
		y += vy * dt;

		if (x <= 550.0f && state != BOSS2_STATE_AIR_UP_TURN) {
			x = 550.0f;
			vx = 0.0f;
			state = BOSS2_STATE_AIR_UP_TURN;
			currentFrame = 0;
		}
		else if (x >= 1850.0f && state != BOSS2_STATE_AIR_UP_TURN) { 
			x = 1850.0f; 
			vx = 0.0f;
			state = BOSS2_STATE_AIR_UP_TURN;
			currentFrame = 0;
		}

		float bossBottom = y + 0.0f;

		if (bossBottom >= 988.0f && vy > 0)
		{
			y = 988.0f - 0.0f;
			bounceCount++;

			if (bounceCount >= targetBounces) {
				state = BOSS2_STATE_PUNCH;
				currentFrame = 0;
				bounceCount = 0;
				targetBounces = 3 + rand() % 3;
				vx = 0.0f; vy = 0.0f; 
			}
			else if (bossHP <= 400 && (rand() % 2 == 0)) {
				state = BOSS2_STATE_HURT;
				currentFrame = 0;
				vx = 0.0f; 
				vy = 0.0f;
			}
			else {
				state = BOSS2_STATE_JUMP;
				currentFrame = 0;
				vy = -0.9f;
			}
		}

		int frameDelay = 55;
		if (state == BOSS2_STATE_PUNCH) {
			frameDelay = 35; 
		}
		else if (state == BOSS2_STATE_HURT) {
			frameDelay = 120; 
		}

		frameTimer += dt;
		if (frameTimer > frameDelay) {
			frameTimer = 0;
			currentFrame++;

			if (state == BOSS2_STATE_JUMP && currentFrame >= texJump.size()) {
				state = BOSS2_STATE_AIR_UP; 
				currentFrame = 0;
			}
			else if (state == BOSS2_STATE_AIR_UP && currentFrame >= texAirUp.size()) {
				currentFrame = 0; 
			}
			else if (state == BOSS2_STATE_HURT && currentFrame >= texHurt.size()) {
				state = BOSS2_STATE_JUMP; 
				currentFrame = 0;
				vy = -0.9f;
				vx = (nx == 1) ? -0.4f : 0.4f;
			}
			else if (state == BOSS2_STATE_PUNCH && currentFrame >= texPunch.size()) {
				state = BOSS2_STATE_JUMP; 
				currentFrame = 0;
				vy = -0.9f;
				vx = (nx == 1) ? -0.4f : 0.4f;
			}
			else if (state == BOSS2_STATE_AIR_UP_TURN && currentFrame >= texAirUpTurn.size()) {
				state = BOSS2_STATE_AIR_UP; 
				currentFrame = 0;

				float offsetFlip = 150.0f;

				if (x <= 550.0f) {
					vx = 0.4f; 
					nx = -1;   

				}
				else if (x >= 1850.0f) {
					vx = -0.4f; 
					nx = 1;     

				}
			}
		}
		return;
	}

	if (type == MONSTER_MUSHROOM && player != NULL)
	{
		float px, py;
		player->GetPosition(px, py);

		float mushroomCenter = this->x + GetWidth() / 2.0f;

		if (px < mushroomCenter) {
			this->nx = 1;  
		}
		else {
			this->nx = -1;
		}

		float distance = abs(px - mushroomCenter);

		float attackRange = 200.0f; 
		if (this->nx == 1) {
			attackRange = 300.0f;   
		}
		if (distance < attackRange) {
			if (state != MONSTER_STATE_ATTACK) {
				state = MONSTER_STATE_ATTACK;
				currentFrame = 0;
			}
		}
		else {
			if (state != MONSTER_STATE_IDLE) {
				state = MONSTER_STATE_IDLE;
				currentFrame = 0;
			}
		}
	}

	frameTimer += dt;
	if (frameTimer > 60) {
		currentFrame++;

		int maxFrames = 0;
		if (type == MONSTER_MUSHROOM) {
			maxFrames = (state == MONSTER_STATE_IDLE) ? idleFrames.size() : attackFrames.size();
		}
		else if (type == MONSTER_FIREMARCHER) {
			maxFrames = (state == MONSTER_STATE_IDLE) ? frames.size() : attackFrames.size();
		}
		else {
			maxFrames = frames.size();
		}

		if (currentFrame >= maxFrames) {
			currentFrame = 0;
		}
		frameTimer = 0;
	}

	if (type == MONSTER_BLUEBERRY || type == MONSTER_BAT)
	{
		x += vx * dt;
		if (x < startX - patrolRange) {
			x = startX - patrolRange;
			vx = -vx;
		}
		else if (x > startX + patrolRange) {
			x = startX + patrolRange;
			vx = -vx;
		}

		nx = (vx > 0) ? -1 : 1;
	}
	else if (type == MONSTER_FIREMARCHER)
	{
		if (state == MONSTER_STATE_IDLE)
		{
			x += vx * dt;
			if (x < startX - patrolRange) {
				x = startX - patrolRange;
				vx = -vx;
			}
			else if (x > startX + patrolRange) {
				x = startX + patrolRange;
				vx = -vx;
			}
			nx = (vx > 0) ? 1 : -1;

			if (player != NULL) {
				float px, py;
				player->GetPosition(px, py);
				float distanceX = abs(px - this->x);
				float distanceY = abs(py - this->y);

				if (distanceX < 500.0f && distanceY < 200.0f) {
					state = MONSTER_STATE_ATTACK;
					currentFrame = 0;

					if (px < this->x) {
						nx = -1;
						vx = -0.7f;
					}
					else {
						nx = 1;
						vx = 0.7f;
					}
				}
			}
		}
		else if (state == MONSTER_STATE_ATTACK)
		{
			x += vx * dt;
			
			float camX, camY;
			CGame::GetInstance()->GetCamPos(camX, camY);
			float screenWidth = (float)CGame::GetInstance()->GetBackBufferWidth();

			if (this->x + GetWidth() < camX || this->x > camX + screenWidth) {
				this->SetDead();
			}
		}
	}
	else if (type == MONSTER_BULB)
	{
		vy += 0.0015f * dt; 
		if (vy > 0.4f) vy = 0.4f; 
		y += vy * dt;

		if (y > 1100.0f) {
			y = startY;
			vy = 0.0f;
		}
	}
}

void CMonster::Render()
{
	if (isDead) return;

	RECT currentRect = { 0, 0, 0, 0 };
	float offsetX = 0.0f;

	if (type == MONSTER_BOSS2) {
		LPTEXTURE currentTex = NULL;
		if (state == BOSS2_STATE_JUMP && currentFrame < texJump.size()) currentTex = texJump[currentFrame];
		else if (state == BOSS2_STATE_AIR_UP && currentFrame < texAirUp.size()) currentTex = texAirUp[currentFrame];
		else if (state == BOSS2_STATE_PUNCH && currentFrame < texPunch.size()) currentTex = texPunch[currentFrame];
		else if (state == BOSS2_STATE_HURT && currentFrame < texHurt.size()) currentTex = texHurt[currentFrame];
		else if (state == BOSS2_STATE_DEATH && currentFrame < texDeath.size()) currentTex = texDeath[currentFrame];
		else if (state == BOSS2_STATE_AIR_UP_TURN && currentFrame < texAirUpTurn.size()) currentTex = texAirUpTurn[currentFrame];

		CGame* game = CGame::GetInstance();
		float drawY = y - 400.0f;
		float drawX = x;

		float bodyOffset = 500.0f;

		if (this->nx == 1) {
			drawX = x - bodyOffset; 
		}
		else {
			drawX = x - (800.0f - bodyOffset);
		}

		if (currentTex != NULL) {
			game->Draw(drawX, drawY, currentTex, NULL, 1.0f, this->nx);
		}
		else {
			static LPTEXTURE placeholder = NULL;
			if (placeholder == NULL) placeholder = game->LoadTexture(L"bbox.png");
				game->DrawHitBox(drawX, drawY, placeholder, 800.0f, 800.0f);
		}
		return;
	}

	if (type == MONSTER_MUSHROOM)
	{
		if (state == MONSTER_STATE_IDLE) {
			currentRect = idleFrames[currentFrame];
		}
		else if (state == MONSTER_STATE_ATTACK) {
			currentRect = attackFrames[currentFrame];
		}

		if (nx == -1) {
			float frameWidth = (float)(currentRect.right - currentRect.left);
			offsetX = frameWidth - 200.0f;
		}
	}
	else if (type == MONSTER_FIREMARCHER)
	{
		if (state == MONSTER_STATE_IDLE) {
			currentRect = frames[currentFrame];
		}
		else if (state == MONSTER_STATE_ATTACK) {
			currentRect = attackFrames[currentFrame];
		}
	}
	else
	{
		currentRect = frames[currentFrame];
	}

	CGame* g = CGame::GetInstance();
	g->Draw(this->x + offsetX, this->y, this->texture, &currentRect, 1.0f, this->nx);
}

float CMonster::GetWidth() {
	if (type == MONSTER_BOSS2) return 800.0f;
	if (type == MONSTER_FIREMARCHER && state == MONSTER_STATE_ATTACK && attackFrames.size() > 0)
		return (float)(attackFrames[currentFrame].right - attackFrames[currentFrame].left);
	if (type == MONSTER_MUSHROOM) {
		if (state == MONSTER_STATE_IDLE && idleFrames.size() > 0)
			return (float)(idleFrames[currentFrame].right - idleFrames[currentFrame].left);
		if (state == MONSTER_STATE_ATTACK && attackFrames.size() > 0)
			return (float)(attackFrames[currentFrame].right - attackFrames[currentFrame].left);
		return 40.0f; 
	}

	if (frames.size() == 0) return 40.0f;
	return (float)(frames[currentFrame].right - frames[currentFrame].left);
}

float CMonster::GetHeight() {
	if (type == MONSTER_BOSS2) return 800.0f;
	if (type == MONSTER_FIREMARCHER && state == MONSTER_STATE_ATTACK && attackFrames.size() > 0)
		return (float)(attackFrames[currentFrame].bottom - attackFrames[currentFrame].top);
	if (type == MONSTER_MUSHROOM) {
		if (state == MONSTER_STATE_IDLE && idleFrames.size() > 0)
			return (float)(idleFrames[currentFrame].bottom - idleFrames[currentFrame].top);
		if (state == MONSTER_STATE_ATTACK && attackFrames.size() > 0)
			return (float)(attackFrames[currentFrame].bottom - attackFrames[currentFrame].top);
		return 40.0f; 
	}

	if (frames.size() == 0) return 40.0f;
	return (float)(frames[currentFrame].bottom - frames[currentFrame].top);
}

void CMonster::GetHitBox(float& left, float& top, float& right, float& bottom)
{
	if (type == MONSTER_BOSS2) {
		float hitboxCenterX = x;

		if (nx == 1) {
			hitboxCenterX -= 450.0f;
		}
		else {
			hitboxCenterX += -300.0f;
		}

		left = hitboxCenterX - 90.0f;
		right = hitboxCenterX + 90.0f;

		if (nx == 1) right += 100.0f;
		else left -= 100.0f;

		top = y - 450.0f;

		if (state == BOSS2_STATE_JUMP || state == BOSS2_STATE_AIR_UP || state == BOSS2_STATE_AIR_UP_TURN) {
			bottom = y - 150.0f;
		}
		else {
			bottom = y + 350.0f;
		}

		if (state == BOSS2_STATE_PUNCH || state == BOSS2_STATE_HURT) {
			if (nx == 1) left += 40.0f;
		}
		return;
	}

	left = x;
	top = y;
	right = x + GetWidth();
	bottom = y + GetHeight();

	if (type == MONSTER_MUSHROOM)
	{
		float bodyHeight = 110.0f;

		left = x + 30.0f;
		right = x + 110.0f;

		top = y + GetHeight() - bodyHeight;
		bottom = y + GetHeight();
	}
}

void CMonster::GetAttackBox(float& left, float& top, float& right, float& bottom)
{
	left = top = right = bottom = 0.0f;

	if (type == MONSTER_MUSHROOM && state == MONSTER_STATE_ATTACK)
	{
		if (currentFrame >= 7 && currentFrame <= 11)
		{
			float damageRange = 200.0f;

			if (this->nx == 1) 
			{
				left = this->x - damageRange;
				right = this->x;
			}
			else 
			{
				left = this->x + GetWidth();
				right = this->x + GetWidth() + damageRange;
			}

			top = this->y;
			bottom = this->y + GetHeight();
		}
	}
	if (type == MONSTER_BOSS2 && state == BOSS2_STATE_PUNCH) {
		if (currentFrame >= 15 && currentFrame <= 18) {

			float hitboxCenterX = x;
			if (nx == 1) hitboxCenterX -= 450.0f;
			else hitboxCenterX -= 300.0f;

			top = y - 550.0f;
			bottom = y + 0.0f;

			if (nx == 1) {
				left = hitboxCenterX - 440.0f;
				right = hitboxCenterX - 90.0f;
			}
			else {
				left = hitboxCenterX + 90.0f;
				right = hitboxCenterX + 550.0f;
			}
		}
	}
}
