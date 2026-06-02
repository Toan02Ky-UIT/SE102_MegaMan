#include <Windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#include <d3d10.h>
#include "debug.h"
#include "Game.h"
#include "Player.h"
#include "Brick.h"
#include "Monster.h"
#include "Bullet.h"
#include "Effect.h"
#include <fstream>
#include <vector>
#include <sstream>
#include <string>
#include <algorithm>
using namespace std;

#define WINDOW_CLASS_NAME L"SampleWindow"
#define MAIN_WINDOW_TITLE L"Cuphead"
#define WINDOW_ICON_PATH L"mario.ico"

#define BACKGROUND_COLOR D3DXCOLOR(200.0f/255, 200.0f/255, 255.0f/255,0.0f)
#define SCREEN_WIDTH 1920
#define SCREEN_HEIGHT 1080

ID3DX10Font* font = NULL;

float camX = 0.0f;
float camY = 0.0f;

#define TEXTURE_PATH_BKG L"background.jpg"
CTexture* texBkg = NULL;

CTexture* texPlayer = NULL;
CPlayer* player = NULL;
int playerHP = 3;

CTexture* texBrick = NULL;
vector<CBrick*> bricks;
#define BRICK_WIDTH 64.0f

CTexture* texMonster = NULL;
vector<CMonster*> monsters;

CTexture* texBullet = NULL;
vector<CBullet*> bullets; 
bool isAutoShooting = false; 
DWORD shootTimer = 0;
DWORD shootTimeReserve = 0;

vector<CEffect*> effects;

CTexture* texBBox = NULL;
bool isDebugBBox = false; 

struct CTileLayer {
	int width;  
	int height; 
	vector<vector<int>> matrix;
};
vector<CTileLayer> mapLayers;
int TILE_SIZE = 32;

#include "json.hpp" 
using json = nlohmann::json;


CTexture* texMapSprite = NULL;
CTexture* texMeadow = NULL;
CTexture* texDarkForest = NULL;

CTexture* texBossBkg = NULL;
CTexture* texGhost = NULL;
int currentLevel = 1;
DWORD ghostSpawnTimer = 0;

CTexture* texBoss2Bg2 = NULL;
CTexture* texBoss2Bg3 = NULL;

int ghostKillCount = 0;           
float currentSpawnRate = 4000.0f; 

int gameState = 0;
DWORD stateTimer = 0; 

CTexture* texGameOver = NULL;
CTexture* texStageClear = NULL;
CTexture* texHeart = NULL;

DWORD dashCooldownTimer = 0;

bool isVictoryFrozen = false;
DWORD victoryTimer = 0;

CTexture* texBottle = NULL;

void LoadMapFromJSON(string filepath)
{
	ifstream f(filepath);
	if (!f.is_open()) {
		return;
	}

	json data = json::parse(f);

	float mapOffsetX = 0.0f;
	float mapOffsetY = 0.0f;
	if (currentLevel == 3) {
		mapOffsetX = (1920.0f - 1477.0f) / 2.0f; 
		mapOffsetY = 1080.0f - 960.0f;           
	}

	function<void(json&)> ParseLayer = [&](json& layer)
		{
			if (layer["type"] == "tilelayer")
			{
				CTileLayer newLayer;
				newLayer.width = layer["width"];
				newLayer.height = layer["height"];
				auto& tileData = layer["data"];

				int idx = 0;
				for (int r = 0; r < newLayer.height; r++) {
					vector<int> row;
					for (int c = 0; c < newLayer.width; c++) {
						row.push_back(tileData[idx++]);
					}
					newLayer.matrix.push_back(row);
				}
				mapLayers.push_back(newLayer);
			}
			else if (layer["type"] == "objectgroup")
			{
				string layerName = layer.value("name", "");
				for (auto& obj : layer["objects"])
				{
					float x = obj["x"];
					float y = obj["y"];
					float w = obj.value("width", 0.0f);
					float h = obj.value("height", 0.0f);

					x += mapOffsetX;
					y += mapOffsetY;

					if (obj.contains("gid")) {
						y = y - h;
					}

					if (layerName == "Land" || layerName == "Collisions")
					{
						bricks.push_back(new CBrick(x, y, w, h, NULL));
					}
					else if (layerName == "Monster")
					{
						string objType = obj.value("type", "");
						if (objType == "" && obj.contains("class")) objType = obj["class"];

						if (objType == "5") {
							monsters.push_back(new CMonster(x, y, MONSTER_FIREMARCHER, texMonster));
						}
						else if (objType == "4") {
							monsters.push_back(new CMonster(x, y, MONSTER_MUSHROOM, texMonster));
						}
						else if (objType == "3") {
							monsters.push_back(new CMonster(x, y, MONSTER_BULB, texMonster));
						}
						else if (objType == "2" || (objType == "" && y > 500)) {
							monsters.push_back(new CMonster(x, y, MONSTER_BLUEBERRY, texMonster));
						}
						else {
							monsters.push_back(new CMonster(x, y, MONSTER_BAT, texMonster));
						}
					}
				}
			}
			else if (layer["type"] == "group")
			{
				for (auto& subLayer : layer["layers"]) {
					ParseLayer(subLayer);
				}
			}
		};

	for (auto& layer : data["layers"]) {
		ParseLayer(layer);
	}

	f.close();
}

void ResetGame()
{
	mciSendString(L"stop sfx_shoot", NULL, 0, NULL);
	mciSendString(L"seek sfx_shoot to start", NULL, 0, NULL);
	OutputDebugString(L"[INFO] GAME OVER! CHOI LAI TU DAU...\n");
	currentLevel = 1;

	ghostKillCount = 0;
	currentSpawnRate = 5000.0f;

	playerHP = 3;
	shootTimeReserve = 0;
	isAutoShooting = false;

	for (size_t i = 0; i < monsters.size(); i++) delete monsters[i];
	monsters.clear();
	for (size_t i = 0; i < bricks.size(); i++) delete bricks[i];
	bricks.clear();
	for (size_t i = 0; i < bullets.size(); i++) delete bullets[i];
	bullets.clear();
	for (size_t i = 0; i < effects.size(); i++) delete effects[i];
	effects.clear();
	mapLayers.clear();

	LoadMapFromJSON("map1_2.json");

	player->SetPosition(50.0f, 500.0f);
	player->SetVy(0.0f);
	player->ResetJump();
	player->isParrying = false;
}

void LoadResources()
{
	CGame* game = CGame::GetInstance();
	srand(GetTickCount64());
	texBkg = game->LoadTexture(TEXTURE_PATH_BKG);

	texPlayer = game->LoadTexture(L"player.png");
	player = new CPlayer(texPlayer);


	for (int i = 0; i < 10; i++)
	{
		float bx = 200.0f + (i * BRICK_WIDTH);
		float by = 600.0f; 

		CBrick* b = new CBrick(bx, by, BRICK_WIDTH, 32.0f, NULL);
	}


	texBullet = game->LoadTexture(L"effect.png");

	texMonster = game->LoadTexture(L"enemies_map1.png");

	texBBox = game->LoadTexture(L"bbox.png"); 

	texMeadow = game->LoadTexture(L"lv1-1_mg_meadow-loop.png");
	texMapSprite = game->LoadTexture(L"map_sprite.png");
	texDarkForest = game->LoadTexture(L"lv1-1_bgfardark-forest-loop.png");

	texBossBkg = game->LoadTexture(L"boss_stage_1.png");
	texGhost = game->LoadTexture(L"boss_enemies_1.png");

	texBoss2Bg2 = game->LoadTexture(L"boss_stage_2_2.png"); 
	texBoss2Bg3 = game->LoadTexture(L"boss_stage_2_3.png");

	texGameOver = game->LoadTexture(L"gameover.png");
	texStageClear = game->LoadTexture(L"stageclear.png");

	texHeart = game->LoadTexture(L"heart.png");

	texBottle = game->LoadTexture(L"Binh_hoa.png");

	mciSendString(L"open bgm.mp3 type mpegvideo alias bgm", NULL, 0, NULL);

	mciSendString(L"setaudio bgm volume to 300", NULL, 0, NULL);
	
	mciSendString(L"play bgm repeat", NULL, 0, NULL);

	mciSendString(L"open shoot.mp3 type mpegvideo alias sfx_shoot", NULL, 0, NULL);

	mciSendString(L"open jump.mp3 type mpegvideo alias sfx_jump", NULL, 0, NULL);
	mciSendString(L"open parry.mp3 type mpegvideo alias sfx_parry", NULL, 0, NULL);

	D3DX10_FONT_DESCW fd;
	ZeroMemory(&fd, sizeof(fd));
	fd.Height = 35; 
	fd.Width = 0;
	fd.Weight = FW_BOLD; 
	fd.MipLevels = 1;
	fd.Italic = FALSE;
	fd.CharSet = DEFAULT_CHARSET;
	fd.OutputPrecision = OUT_DEFAULT_PRECIS;
	fd.Quality = DEFAULT_QUALITY;
	fd.PitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
	wcscpy_s(fd.FaceName, L"Arial"); 
	D3DX10CreateFontIndirect(game->GetDirect3DDevice(), &fd, &font);

	LoadMapFromJSON("map1_2.json");
}

void Update(DWORD dt)
{
	if (dt > 100) dt = 100;


	if (isVictoryFrozen == true) {
		if (victoryTimer > dt) {
			victoryTimer -= dt;
		}
		else {
			PostQuitMessage(0);
			return;
		}

		return;
	}

	for (size_t i = 0; i < monsters.size(); i++) {
		if (currentLevel == 3 && monsters[i]->type == 7) {
			if (monsters[i]->state == 4) { 
				if (monsters[i]->currentFrame >= 4) {
					monsters[i]->currentFrame = 4; 

					if (isVictoryFrozen == false) {
						isVictoryFrozen = true;
						victoryTimer = 2000; 
					}
				}
			}
		}
	}


	if (GetAsyncKeyState('3') & 0x8000) {
		if (currentLevel != 3 && gameState == 0) {
			gameState = 1;
			stateTimer = 0;

			shootTimeReserve = 999000; 
		}
	}

	if (dashCooldownTimer > 0) {
		if (dashCooldownTimer > dt) dashCooldownTimer -= dt;
		else dashCooldownTimer = 0;
	}

	if ((GetAsyncKeyState('C') & 0x8000) && dashCooldownTimer == 0)
	{
		if (currentLevel == 3 && shootTimeReserve >= 5000)
		{
			float px, py;
			player->GetPosition(px, py); 

			float old_px = px;
			float old_py = py;

			float dashDistance = 450.0f; 

			if (player->nx == 1) {
				px += dashDistance; 
			}
			else {
				px -= dashDistance; 
			}

			if (px < 0.0f) px = 0.0f; 
			if (px > 1450.0f) px = 1450.0f; 

			player->SetPosition(px, py);
			shootTimeReserve -= 15000; 

			dashCooldownTimer = 10000;

		}
	}

	if (gameState > 0)
	{
		if (stateTimer > dt) {
			stateTimer -= dt; 
		}
		else {
			if (gameState == 1) {
				currentLevel = 3;
				for (size_t i = 0; i < monsters.size(); i++) delete monsters[i];
				monsters.clear();
				for (size_t i = 0; i < bricks.size(); i++) delete bricks[i];
				bricks.clear();
				for (size_t i = 0; i < bullets.size(); i++) delete bullets[i];
				bullets.clear();
				effects.clear(); 
				mapLayers.clear();
				LoadMapFromJSON("boss2.json");
				monsters.push_back(new CMonster(800.0f, 0.0f, 7, NULL));
				player->SetPosition(100.0f + 221.0f, 500.0f);

				gameState = 0; 
			}
			else if (gameState == 2) {
				ResetGame(); 
				gameState = 0;
			}
		}
		return; 
	}

	static bool isF3Locked = false;
	if (GetAsyncKeyState(VK_F3) & 0x8000)
	{
		if (isF3Locked == false)
		{
			isF3Locked = true;
			isDebugBBox = !isDebugBBox;
			DebugOut(L"[INFO] isDebugBBox set to %d\n", isDebugBBox);
		}
	}
	else
	{
		isF3Locked = false;
	}

	if (GetAsyncKeyState(VK_DOWN) & 0x8000)
	{
		player->isDucking = true;
		player->SetVx(0.0f);
	}
	else
	{
		player->isDucking = false;

		if (GetAsyncKeyState(VK_RIGHT) & 0x8000)
		{
			player->SetVx(0.5f);
			player->nx = 1;
		}
		else if (GetAsyncKeyState(VK_LEFT) & 0x8000)
		{
			player->SetVx(-0.5f);
			player->nx = -1;
		}
		else
		{
			player->SetVx(0.0f);
		}

		static bool isSpaceLocked = false;

		if (GetAsyncKeyState(VK_UP) & 0x8000)
		{
			if (isSpaceLocked == false)
			{
				player->Jump();
				isSpaceLocked = true;
				
				mciSendString(L"play sfx_jump from 0", NULL, 0, NULL);
			}
		}
		else
		{
			isSpaceLocked = false;
		}
	}



	player->Update(dt);



	CGame* g = CGame::GetInstance();
	float px, py;
	player->GetPosition(px, py);


	if (py > 1500.0f)
	{
		ResetGame();

	}

	float playerWidth = 45.0f;
	float playerHeight = 120.0f;

	float player_left = px + (150.0f - playerWidth) / 2.0f;
	float player_right = player_left + playerWidth;
	float player_top = py - playerHeight;
	float player_bottom = py;

	float vx = player->GetVx();
	float vy = player->GetVy();

	float prev_px = px - (vx * dt);
	float prev_py = py - (vy * dt);
	float prev_player_left = prev_px + (150.0f - playerWidth) / 2.0f;
	float prev_player_right = prev_player_left + playerWidth;
	float prev_player_bottom = prev_py;

	if (player->GetVy() > 0)
	{
		for (size_t i = 0; i < bricks.size(); i++)
		{
			float bx = bricks[i]->GetX();
			float by = bricks[i]->GetY();

			float bWidth = bricks[i]->GetWidth();
			float bHeight = bricks[i]->GetHeight();

			float brick_left = bx;
			float brick_right = bx + bWidth;
			float brick_top = by;
			float brick_bottom = by + bHeight;

			if (player_right > brick_left && player_left < brick_right &&
				player_bottom > brick_top && player_top < brick_bottom)
			{
				if (vy > 0 && prev_player_bottom <= brick_top)
				{
					player->SetPosition(px, brick_top);
					player->SetVy(0.0f);
					player->ResetJump();
					player->isParrying = false;

					player->GetPosition(px, py);
					player_bottom = py;
				}
				else if (vx > 0 && prev_player_right <= brick_left)
				{
					float new_px = brick_left - playerWidth - (150.0f - playerWidth) / 2.0f;
					player->SetPosition(new_px, py);

					player->GetPosition(px, py);
					player_right = px + (150.0f - playerWidth) / 2.0f + playerWidth;
				}
				else if (vx < 0 && prev_player_left >= brick_right)
				{
					float new_px = brick_right - (150.0f - playerWidth) / 2.0f;
					player->SetPosition(new_px, py);

					player->GetPosition(px, py);
					player_left = px + (150.0f - playerWidth) / 2.0f;
				}
			}
		}
	}

	for (size_t i = 0; i < monsters.size(); i++)
	{
		monsters[i]->Update(dt);
	}


	static bool isAttackLocked = false;

	if (GetAsyncKeyState(0x5A) & 0x8000)
	{
		if (isAttackLocked == false)
		{
			isAttackLocked = true;
			if (player->GetVy() != 0.0f && player->hasParried == false)
			{
				player->isParrying = true;
				player->currentFrame = 0;
				player->hasParried = true;

			}
		}
	}
	else
	{
		isAttackLocked = false;
	}

	if (player->isParrying == true)
	{
		float rangeX = 55.0f;
		float rangeDown = 70.0f;
		float rangeUp = 5.0f;

		float base_x = px + (150.0f - playerWidth) / 2.0f;
		float base_y = py - playerHeight;

		float attackLeft = base_x - rangeX;
		float attackRight = base_x + playerWidth + rangeX;

		float attackTop = base_y - rangeUp;
		float attackBottom = py + rangeDown;

		for (size_t i = 0; i < monsters.size(); i++)
		{
			if (monsters[i]->isDead == true) continue;

			float m_left, m_top, m_right, m_bottom;
			monsters[i]->GetHitBox(m_left, m_top, m_right, m_bottom);



			if (attackLeft < m_right && attackRight > m_left &&
				attackTop < m_bottom && attackBottom > m_top)
			{
				player->SetVy(-0.3f);
				player->hitStopTimer = 250;
				float parryX = px + 150.0f;
				effects.push_back(new CEffect(parryX, py, STATE_EFFECT_PARRY, texBullet));
				player->ResetJump();

				mciSendString(L"play sfx_parry from 0", NULL, 0, NULL);

				if (currentLevel == 3 && monsters[i]->type == 7) {
					monsters[i]->bossHP -= 50;   
					shootTimeReserve += 3000;   

						if (monsters[i]->bossHP <= 0 && monsters[i]->state != 4) {
							monsters[i]->state = 4;
							monsters[i]->currentFrame = 0;
						}
				}
				else {
					monsters[i]->SetDead();
					shootTimeReserve += 3000;
					if (currentLevel == 2 && monsters[i]->type == 6)
					{
						ghostKillCount++; 
						currentSpawnRate = 4000.0f - (ghostKillCount * 300.0f);
						if (currentSpawnRate < 400.0f) currentSpawnRate = 400.0f;
					}
				}
					player->isParrying = false;
					player->hasParried = true;
					player->hitStopTimer = 250;

					break;
			}
		}
	}

	for (size_t i = 0; i < monsters.size(); i++) {
		if (monsters[i]->isDead == true) continue;

		if (player->isInvincible == true) continue;


		float m_left, m_top, m_right, m_bottom;
		monsters[i]->GetHitBox(m_left, m_top, m_right, m_bottom);

		float a_l, a_t, a_r, a_b;
		monsters[i]->GetAttackBox(a_l, a_t, a_r, a_b);

		bool hitBody = (player_right > m_left && player_left < m_right && player_bottom > m_top && player_top < m_bottom);
		bool hitArm = (a_r > a_l && player_right > a_l && player_left < a_r && player_bottom > a_t && player_top < a_b);

		if (hitBody || hitArm)
		{
			player->TakeDamage();
			playerHP--;

			if (playerHP <= 0)
			{
				ResetGame(); 
			}
			break;
		}
	}

	static bool isXLocked = false;

	if (GetAsyncKeyState(0x58) & 0x8000)
	{
		if (isXLocked == false)
		{
			isXLocked = true;

			if (currentLevel != 2)
			{
				if (isAutoShooting == false && shootTimeReserve > 0) {
					isAutoShooting = true;
				}
				else {
					isAutoShooting = false;
				}
			}
		}
	}
	else
	{
		isXLocked = false;
	}

	if (currentLevel == 2) {
		isAutoShooting = false;
	}

	player->isShooting = (isAutoShooting == true && player->GetVy() == 0.0f);

	static bool isSoundPlaying = false;
	if (player->isShooting == true && isSoundPlaying == false)
	{
		mciSendString(L"play sfx_shoot repeat", NULL, 0, NULL);
		isSoundPlaying = true;
	}
	else if (player->isShooting == false && isSoundPlaying == true)
	{
		mciSendString(L"stop sfx_shoot", NULL, 0, NULL);
		mciSendString(L"seek sfx_shoot to start", NULL, 0, NULL);
		isSoundPlaying = false;
	}

	if (isAutoShooting == true && player->GetVy() == 0.0f)
	{
		if (shootTimeReserve > dt) {
			shootTimeReserve -= dt; 
		}
		else {
			shootTimeReserve = 0;  
			isAutoShooting = false; 
		}
		if (player->shootCooldownTimer == 0)
		{
			
			float bulletWidth = 150.0f;
			float handX, handY;

			player->GetHandPosition(handX, handY, bulletWidth);

			float bulletVx = 1.0f * player->nx;
			CBullet* newBullet = new CBullet(handX, handY, bulletVx, texBullet);

			float flashX, flashY;

			flashY = handY + 35.0f;
			if (player->nx == 1)
			{
				if (player->state == STATE_SHOOT_RUN) {
					flashX = handX + 95.0f;
				}
				else if (player->state == STATE_SHOOT_DUCK) {
					flashX = handX + 10.0f;
				}
				else {
					flashX = handX + 25.0f;
				}
			}
			else
			{
				float baseLeftX = handX + bulletWidth;

				if (player->state == STATE_SHOOT_RUN) {
					flashX = baseLeftX - 145.0f;
				}
				else if (player->state == STATE_SHOOT_DUCK) {
					flashX = baseLeftX - 140.0f;
				}
				else {
					flashX = baseLeftX - 85.0f;
				}
			}

			effects.push_back(new CEffect(flashX, flashY, STATE_EFFECT_SHOOT, texBullet, player->nx));
			bullets.push_back(newBullet);

			

			player->shootCooldownTimer = 100;
		}
	}

	for (size_t i = 0; i < bullets.size(); i++)
	{
		bullets[i]->Update(dt);

		float bx = bullets[i]->GetX();
		float by = bullets[i]->GetY();

		if (bx < px - 800.0f || bx > px + 800.0f)
		{
			bullets.erase(bullets.begin() + i);
			i--;
			continue;
		}

		bool isBulletHit = false;
		float bulletWidth = 150.0f;
		float bulletHeight = 40.0f;

		for (size_t j = 0; j < monsters.size(); j++)
		{
			if (monsters[j]->isDead == true) continue;

			
			float m_left, m_top, m_right, m_bottom;
			monsters[j]->GetHitBox(m_left, m_top, m_right, m_bottom);

			float b_left = bx;
			float b_right = bx + bulletWidth;
			if (bullets[i]->GetNx() == -1) {
				b_left = bx - bulletWidth;
				b_right = bx;
			}

			if (b_left < m_right && b_right > m_left && by < m_bottom && by + bulletHeight > m_top)
			{
				float hitX = (bullets[i]->GetNx() == 1) ? m_left : m_right;

				float hitY = m_top + ((m_bottom - m_top) / 2.0f);

				if (currentLevel == 3 && monsters[j]->type == 7) { 
					hitY = m_top + 150.0f;
				}

				effects.push_back(new CEffect(hitX, hitY, STATE_EFFECT_HIT, texBullet));
				bullets[i]->SetPosition(-1000.0f, -1000.0f); 
				isBulletHit = true;

				if (currentLevel == 3 && monsters[j]->type == 7)
				{
					monsters[j]->bossHP -= 2;
					if (monsters[j]->bossHP <= 0 && monsters[j]->state != 4) {
						monsters[j]->state = 4;
						monsters[j]->currentFrame = 0;
					}
				}
				else
				{
					monsters[j]->SetDead();
					if (currentLevel == 2 && monsters[j]->type == 6) 
					{
						ghostKillCount++;
						currentSpawnRate = 4000.0f - (ghostKillCount * 300.0f);
						if (currentSpawnRate < 400.0f) currentSpawnRate = 400.0f;
					}
				}
				break; 
			}
		}
		if (isBulletHit == true)
		{
			bullets.erase(bullets.begin() + i);
			i--;
		}
	}

	for (size_t i = 0; i < effects.size(); i++) {
		effects[i]->Update(dt);

		if (effects[i]->isFinished == true) {
			delete effects[i];
			effects.erase(effects.begin() + i);
			i--;
		}
	}

	float mapWidth = 0.0f;
	float mapHeight = 1080.0f; 
	if (currentLevel == 1 && mapLayers.size() > 0) {
		mapWidth = mapLayers[0].width * TILE_SIZE;
	}
	else if (currentLevel == 2) {
		mapWidth = 1762.0f; 
		mapHeight = 1038.0f; 
	}

	int screenWidth = g->GetBackBufferWidth();
	int screenHeight = g->GetBackBufferHeight();

	float cx = 0.0f;
	float cy = 0.0f;

	if (currentLevel == 1)
	{
		cx = px - (g->GetBackBufferWidth() / 2);
		if (cx < 0) cx = 0;
		if (mapWidth > g->GetBackBufferWidth()) {
			float maxCamX = mapWidth - g->GetBackBufferWidth();
			if (cx > maxCamX) cx = maxCamX;
		}
	}
	else if (currentLevel == 2)
	{
		cx = 0.0f;
		cy = 0.0f;

		if (px < 260.0f) player->SetPosition(260.0f, py);
		if (px > 1460.0f) player->SetPosition(1460.0f, py);
	}
	else if (currentLevel == 3)
	{
		cx = 0.0f;
		cy = 0.0f;

		if (px < 50.0f) player->SetPosition(50.0f, py);
		if (px > 1550.0f) player->SetPosition(1550.0f, py);
	}

	g->SetCamPos(cx, cy);
	camX = cx;
	camY = cy;

	if (currentLevel == 1 && mapWidth > 0 && px > mapWidth - 50.0f)
	{
		OutputDebugString(L"[INFO] CHUYEN SANG BOSS MAP!\n");
		currentLevel = 2;

		for (size_t i = 0; i < monsters.size(); i++) delete monsters[i];
		monsters.clear();

		for (size_t i = 0; i < bricks.size(); i++) delete bricks[i];
		bricks.clear();

		for (size_t i = 0; i < bullets.size(); i++) delete bullets[i];
		bullets.clear();

		for (size_t i = 0; i < effects.size(); i++) delete effects[i];
		effects.clear();

		mapLayers.clear();

		LoadMapFromJSON("boss1.json");

		player->SetPosition(800.0f, 600.0f);
		player->SetVy(0.0f);


	}

	if (currentLevel == 2 && ghostKillCount >= 15 && gameState == 0)
	{
		gameState = 1;   
		stateTimer = 3000;
		OutputDebugString(L"[INFO] QUA MAN! CHUYEN SANG MAP 3!\n");
	}
	

	if (currentLevel == 2)
	{
		ghostSpawnTimer += dt;
		if (ghostSpawnTimer >= currentSpawnRate)
		{
			ghostSpawnTimer = 0; 

			float startX = 0.0f;
			float startY = 200.0f + (rand() % 450); 

			int side = rand() % 2; 
			if (side == 0) {
				startX = -100.0f; 
			} else {
				startX = 1850.0f; 
			}

			monsters.push_back(new CMonster(startX, startY, 6, texGhost));
		}

		float altarX = 900.0f; 
		float altarY = 600.0f;

		for (size_t i = 0; i < monsters.size(); i++)
		{
			if (monsters[i]->type == 6) 
			{
				float mx, my;
				monsters[i]->GetPosition(mx, my);


				float ghostCenterX;
				if (mx < altarX) {
					ghostCenterX = mx + (monsters[i]->GetWidth() / 2.0f);
				}
				else {
					ghostCenterX = mx + 10.0f; 
				}

				float ghostCenterY = my + (monsters[i]->GetHeight() / 2.0f);

				if (abs(ghostCenterX - altarX) < 10.0f && abs(ghostCenterY - altarY) < 10.0f)
				{
					OutputDebugString(L"[INFO] MA DA CHAM VAO BE DA! GAME OVER!\n");
					gameState = 2;      
					stateTimer = 3000;
					break;
				}
			}
		}
	}
}

void Render()
{
	CGame* g = CGame::GetInstance();

	ID3D10Device* pD3DDevice = g->GetDirect3DDevice();
	IDXGISwapChain* pSwapChain = g->GetSwapChain();
	ID3D10RenderTargetView* pRenderTargetView = g->GetRenderTargetView();
	ID3DX10Sprite* spriteHandler = g->GetSpriteHandler();

	if (pD3DDevice != NULL)
	{
		pD3DDevice->ClearRenderTargetView(pRenderTargetView, BACKGROUND_COLOR);
		spriteHandler->Begin(D3DX10_SPRITE_SORT_TEXTURE);

		FLOAT NewBlendFactor[4] = { 0,0,0,0 };
		pD3DDevice->OMSetBlendState(g->GetAlphaBlending(), NewBlendFactor, 0xffffffff);

		float texBkgWidth = 1010.0f;
		float texBkgHeight = 687.0f;

		int screenWidth = g->GetBackBufferWidth();
		int screenHeight = g->GetBackBufferHeight();
		float scaleBkg = (float)screenHeight / texBkgHeight;

		float camX, camY;
		g->GetCamPos(camX, camY);

		float scaledTexWidth = texBkgWidth * scaleBkg;

		int startTile = (int)(camX / scaledTexWidth);
		if (camX < 0) startTile -= 1; 

		float drawX = startTile * scaledTexWidth;

		float endX = camX + (screenWidth * 3);

		float yPos = (float)screenHeight / 2.0f;

		

		int TILESET_COLUMNS = 64;
		int FIRST_GID = 385;

		int startCol = (int)(camX / TILE_SIZE);
		int endCol = startCol + (screenWidth / TILE_SIZE) + 2;

		if (currentLevel == 1)
		{
			for (size_t i = 0; i < mapLayers.size(); i++)
			{
				auto& matrix = mapLayers[i].matrix;
				int layerCols = mapLayers[i].width;
				int layerRows = mapLayers[i].height;

				for (int r = 0; r < layerRows; r++)
				{
					for (int c = startCol; c <= endCol; c++)
					{
						if (c >= 0 && c < layerCols && r < matrix.size() && c < matrix[r].size())
						{
							int tileID = matrix[r][c];

							if (tileID > 0)
							{
								CTexture* currentTexture = NULL;
								int localID = 0;
								int columns = 64;

								if (tileID >= 4481) continue;

								else if (tileID >= 385) {
									currentTexture = texMapSprite;
									localID = tileID - 385;
								}
								else if (tileID >= 1) {
									currentTexture = texMeadow;
									localID = tileID - 1;
								}

								if (currentTexture != NULL)
								{
									int tCol = localID % columns;
									int tRow = localID / columns;

									RECT rect;
									rect.left = tCol * TILE_SIZE;
									rect.top = tRow * TILE_SIZE;
									rect.right = rect.left + TILE_SIZE;
									rect.bottom = rect.top + TILE_SIZE;

									float drawTileX = c * TILE_SIZE;
									float drawTileY = r * TILE_SIZE;

									g->Draw(drawTileX, drawTileY, currentTexture, &rect);
								}
							}
						}
					}
				}
			}
		}
		else if (currentLevel == 2)
		{
			
			RECT bossRect = { 0, 0, 1762, 1038 };

			float drawX = camX + 852.0f;
			float drawY = camY + 477.0f;

			g->Draw(drawX, drawY, texBossBkg, &bossRect);
		}
		else if (currentLevel == 3)
		{
			float mapOffsetX = 221.0f;
			float mapOffsetY = 120.0f;

			RECT bg2Rect = { 0, 0, 1458, 601 };
			float drawBg2X = camX + mapOffsetX + 1.0f + 600.0f;
			float drawBg2Y = camY + mapOffsetY + 3.0f + 180.0f;
			g->Draw(drawBg2X, drawBg2Y, texBoss2Bg2, &bg2Rect);

			RECT bg3Rect = { 0, 0, 1477, 880 };
			float drawBg3X = camX + mapOffsetX - 5.0f + 610.0f;
			float drawBg3Y = camY + mapOffsetY + 31.0f + 320.0f;
			g->Draw(drawBg3X, drawBg3Y, texBoss2Bg3, &bg3Rect);
		}


		for (size_t i = 0; i < bricks.size(); i++)
		{
			bricks[i]->Render();
		}

		for (size_t i = 0; i < monsters.size(); i++)
		{
			monsters[i]->Render();
		}

		for (int i = 0; i < (int)bullets.size(); i++)
		{
			bullets[i]->Render();
		}

		for (size_t i = 0; i < effects.size(); i++) {
			effects[i]->Render();
		}

		player->Render();

		if (currentLevel == 2)
		{
			g->Draw(835.0f, 520.0f, texBottle, NULL);
		}

		for (int i = 0; i < playerHP; i++)
		{
			g->Draw(camX + 50.0f + (i * 75.0f), camY + 50.0f, texHeart, NULL);
		}

		if (font != NULL)
		{
			int secondsLeft = shootTimeReserve / 1000;
			wstring timeText = L"SKILL X: " + to_wstring(secondsLeft) + L"s";
			RECT rectX = { 50, 110, 400, 160 };

			D3DXCOLOR colorX = (secondsLeft > 0) ? D3DXCOLOR(1.0f, 0.8f, 0.0f, 1.0f) : D3DXCOLOR(0.7f, 0.7f, 0.7f, 1.0f);
			font->DrawTextW(NULL, timeText.c_str(), -1, &rectX, DT_LEFT, colorX);

			if (currentLevel == 2)
			{
				wstring killText = L"GHOSTS: " + to_wstring(ghostKillCount) + L" / 15";
				RECT rectKill = { 50, 150, 400, 200 };
				font->DrawTextW(NULL, killText.c_str(), -1, &rectKill, DT_LEFT, D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f));
			}
			else if (currentLevel == 3)
			{
				int dashSeconds = dashCooldownTimer / 1000;
				wstring dashText = (dashSeconds > 0) ? (L"SKILL C: COOLDOWN " + to_wstring(dashSeconds) + L"s") : L"SKILL C: READY";
				RECT rectC = { 50, 150, 400, 200 };

				D3DXCOLOR colorC = (dashSeconds > 0) ? D3DXCOLOR(1.0f, 0.3f, 0.3f, 1.0f) : D3DXCOLOR(0.2f, 1.0f, 0.2f, 1.0f);
				font->DrawTextW(NULL, dashText.c_str(), -1, &rectC, DT_LEFT, colorC);
			}
		}

		if (gameState == 1 && texStageClear != NULL) {
			g->Draw(camX + 960.0f, camY + 540.0f, texStageClear, NULL);
		}
		else if (gameState == 2 && texGameOver != NULL) {
			g->Draw(camX + 960.0f, camY + 540.0f, texGameOver, NULL);
		}


		if (isDebugBBox == true)
		{
			float px, py;
			player->GetPosition(px, py);

			float playerWidth = 45.0f;
			float playerHeight = 120.0f;

			float hitboxX = px + (150.0f - playerWidth) / 2.0f;

			float hitboxY = py - playerHeight;

			float offsetY = 0.0f;

			g->DrawHitBox(hitboxX, hitboxY + offsetY, texBBox, playerWidth, playerHeight);

			for (size_t i = 0; i < monsters.size(); i++)
			{
				if (monsters[i]->isDead) continue;

				float m_left, m_top, m_right, m_bottom;
				monsters[i]->GetHitBox(m_left, m_top, m_right, m_bottom);
				g->DrawHitBox(m_left, m_top, texBBox, m_right - m_left, m_bottom - m_top);

				float a_l, a_t, a_r, a_b;
				monsters[i]->GetAttackBox(a_l, a_t, a_r, a_b);
				if (a_r > a_l) {
					g->DrawHitBox(a_l, a_t, texBBox, a_r - a_l, a_b - a_t);
				}
			}

			for (size_t i = 0; i < bullets.size(); i++)
			{
				float bulletWidth = 150.0f;
				float bulletHeight = 40.0f;
				g->DrawHitBox(bullets[i]->GetX(), bullets[i]->GetY(), texBBox, bulletWidth, bulletHeight);
			}


		}


		spriteHandler->End();
		

		

		pSwapChain->Present(0, 0);
	}
}

LRESULT CALLBACK WinProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message) {
	case WM_DESTROY: PostQuitMessage(0); break;
	default: return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

HWND CreateGameWindow(HINSTANCE hInstance, int nCmdShow, int ScreenWidth, int ScreenHeight) {
	WNDCLASSEX wc;
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.hInstance = hInstance;
	wc.lpfnWndProc = (WNDPROC)WinProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hIcon = (HICON)LoadImage(hInstance, WINDOW_ICON_PATH, IMAGE_ICON, 0, 0, LR_LOADFROMFILE);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = WINDOW_CLASS_NAME;
	wc.hIconSm = NULL;
	RegisterClassEx(&wc);

	HWND hWnd = CreateWindow(WINDOW_CLASS_NAME, MAIN_WINDOW_TITLE, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, ScreenWidth, ScreenHeight, NULL, NULL, hInstance, NULL);
	if (!hWnd) return 0;
	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	SetDebugWindow(hWnd);
	return hWnd;
}

int Run() {
	MSG msg;
	int done = 0;
	ULONGLONG frameStart = GetTickCount64();
	ULONGLONG tickPerFrame = 1000 / MAX_FRAME_RATE;

	while (!done) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT) done = 1;
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		ULONGLONG now = GetTickCount64();
		ULONGLONG dt = now - frameStart;
		if (dt >= tickPerFrame) {
			frameStart = now;
			Update((DWORD)dt);
			Render();
		}
		else Sleep((DWORD)(tickPerFrame - dt));
	}
	return 1;
}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow) {
	HWND hWnd = CreateGameWindow(hInstance, nCmdShow, SCREEN_WIDTH, SCREEN_HEIGHT);
	CGame* game = CGame::GetInstance();
	game->Init(hWnd);
	LoadResources();
	SetWindowPos(hWnd, 0, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SWP_NOMOVE | SWP_NOOWNERZORDER | SWP_NOZORDER);
	Run();
	return 0;
}