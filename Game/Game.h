#pragma once
#include <Windows.h>
#include <d3d10.h>
#include <d3dx10.h>

#include "Texture.h"

#define MAX_FRAME_RATE 60

class CGame
{
	static CGame* __instance;
	HWND hWnd;									

	int backBufferWidth = 0;					
	int backBufferHeight = 0;

	ID3D10Device* pD3DDevice = NULL;
	IDXGISwapChain* pSwapChain = NULL;
	ID3D10RenderTargetView* pRenderTargetView = NULL;
	ID3D10BlendState* pBlendStateAlpha = NULL;			

	ID3DX10Sprite* spriteObject = NULL;				
	float cam_x = 0.0f;
	float cam_y = 0.0f;

public:
	void Init(HWND hWnd);

	void Draw(float x, float y, LPTEXTURE tex, RECT* rect = NULL, float scale = 1.0f, int direction = 1);

	void Draw(float x, float y, LPTEXTURE tex, int l, int t, int r, int b)
	{
		RECT rect;
		rect.left = l;
		rect.top = t;
		rect.right = r;
		rect.bottom = b;
		this->Draw(x, y, tex, &rect);
	}

	LPTEXTURE LoadTexture(LPCWSTR texturePath);

	ID3D10Device* GetDirect3DDevice() { return this->pD3DDevice; }
	IDXGISwapChain* GetSwapChain() { return this->pSwapChain; }
	ID3D10RenderTargetView* GetRenderTargetView() { return this->pRenderTargetView; }
	ID3DX10Sprite* GetSpriteHandler() { return this->spriteObject; }
	ID3D10BlendState* GetAlphaBlending() { return pBlendStateAlpha; };

	int GetBackBufferWidth() { return backBufferWidth; }
	int GetBackBufferHeight() { return backBufferHeight; }

	void SetCamPos(float x, float y) { cam_x = x; cam_y = y; }
	void GetCamPos(float& x, float& y) { x = cam_x; y = cam_y; }

	void DrawHitBox(float x, float y, LPTEXTURE tex, float width, float height);


	static CGame* GetInstance();

	~CGame();
};