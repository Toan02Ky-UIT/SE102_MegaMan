#include "Effect.h"
#include "Game.h"
#include <fstream>
#include "json.hpp"

using json = nlohmann::json;
using namespace std;

extern int currentLevel;

static vector<RECT> shared_parry_frames;
static vector<RECT> shared_shoot_frames;
static vector<RECT> shared_hit_frames;
static bool is_effect_json_loaded = false;

CEffect::CEffect(float x, float y, int initialState, LPTEXTURE tex, int direction) : CGameObject(x, y) {
	this->texture = tex;
	this->nx = direction;

	this->state = initialState; 

	this->currentFrame = 0;
	this->frameTimer = 0;
	this->isFinished = false;

	if (is_effect_json_loaded == false)
	{
		ifstream f("effect.json");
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

			LoadPrefix(shared_parry_frames, "parry_effect_", 5);
			LoadPrefix(shared_shoot_frames, "peashooter_effect_", 4);
			LoadPrefix(shared_hit_frames, "peashooter_death_", 6);
			f.close();
		}
		is_effect_json_loaded = true;
	}

	this->parryFrames = shared_parry_frames;
	this->shootFrames = shared_shoot_frames;
	this->hitFrames = shared_hit_frames;
}

void CEffect::Update(DWORD dt) {
	if (isFinished) return;

	frameTimer += dt;

	DWORD timePerFrame = 40;

	if (state == STATE_EFFECT_HIT) {
		timePerFrame = 80; 
	}
	else if (state == STATE_EFFECT_SHOOT) {
		timePerFrame = 20; 
	}
	else if (state == STATE_EFFECT_PARRY) {
		timePerFrame = 80; 
	}

	if (frameTimer > timePerFrame)
	{
		currentFrame++;

		frameTimer = 0;

		if (state == STATE_EFFECT_PARRY && currentFrame >= parryFrames.size()) {
			isFinished = true;
			currentFrame = 0;
		}
		else if (state == STATE_EFFECT_SHOOT && currentFrame >= shootFrames.size()) {
			isFinished = true;
			currentFrame = 0;
		}
		else if (state == STATE_EFFECT_HIT && currentFrame >= hitFrames.size()) {
			isFinished = true;
			currentFrame = 0;
		}

	}
}

void CEffect::Render() {
	if (isFinished) return;

	RECT currentRect = { 0, 0, 0, 0 };

	if (state == STATE_EFFECT_PARRY) {
		currentRect = parryFrames[currentFrame];
	}
	else if (state == STATE_EFFECT_SHOOT) {
		currentRect = shootFrames[currentFrame];
	}
	else if (state == STATE_EFFECT_HIT) {
		currentRect = hitFrames[currentFrame];
	}

	float frameWidth = (float)(currentRect.right - currentRect.left);
	float frameHeight = (float)(currentRect.bottom - currentRect.top);

	float drawX, drawY;

	if (currentLevel == 1)
	{
		float frameWidth = (float)(currentRect.right - currentRect.left);
		float frameHeight = (float)(currentRect.bottom - currentRect.top);
		drawX = x - frameWidth / 2.0f;
		drawY = y - frameHeight / 2.0f;
	}
	else
	{
		float cx, cy;
		CGame::GetInstance()->GetCamPos(cx, cy);

		drawX = x - cx - frameWidth / 2.0f;
		drawY = y - cy - frameHeight / 2.0f;
	}

	CGame::GetInstance()->Draw(drawX, drawY, this->texture, &currentRect, 1.0f, this->nx);
}


