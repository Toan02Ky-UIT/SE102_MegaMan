#include "Bullet.h"
#include "Game.h"
#include <fstream>
#include "json.hpp"

using json = nlohmann::json;
using namespace std;

static vector<RECT> shared_bullet_frames;
static bool is_bullet_json_loaded = false;

CBullet::CBullet(float x, float y, float vx, LPTEXTURE tex) : CGameObject(x, y) {
	this->vx = vx;
	this->texture = tex;

	this->nx = (vx > 0) ? 1 : -1;

	this->currentFrame = 0;
	this->frameTimer = 0;

	if (is_bullet_json_loaded == false)
	{
		ifstream f("effect.json");
		if (f.is_open())
		{
			json j = json::parse(f);
			for (int i = 1; i <= 6; i++) {
				string name = "peashooter_" + to_string(i) + ".png";
				if (j["frames"].contains(name)) {
					auto frameData = j["frames"][name]["frame"];
					RECT r;
					r.left = frameData["x"];
					r.top = frameData["y"];
					r.right = r.left + (int)frameData["w"];
					r.bottom = r.top + (int)frameData["h"];
					shared_bullet_frames.push_back(r);
				}
			}
			f.close();
		}
		is_bullet_json_loaded = true;
	}

	this->frames = shared_bullet_frames;
}
void CBullet::Update(DWORD dt) {
	x += vx * dt;

	frameTimer += dt;
	if (frameTimer > 50) {
		currentFrame++;
		if (currentFrame >= frames.size()) currentFrame = 0;
		frameTimer = 0;
	}
}
void CBullet::Render() {
	CGame::GetInstance()->Draw(this->x, this->y, this->texture, &frames[currentFrame], 1.0f, this->nx);
}