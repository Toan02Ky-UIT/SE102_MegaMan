#include "Brick.h"

CBrick::CBrick(float x, float y, float w, float h, LPTEXTURE tex) : CGameObject(x, y)
{
	this->width = w;
	this->height = h;
	this->texture = tex;
}

void CBrick::Render()
{
	if (this->texture != NULL)
	{
		CGame* g = CGame::GetInstance();
		g->Draw(this->x, this->y, this->texture, NULL, 1.0f);
	}
}