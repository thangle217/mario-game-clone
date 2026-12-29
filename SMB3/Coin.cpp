#include "Coin.h"
#include "PlayScene.h"
#include "Mario.h"
#include "Collision.h"
#include "debug.h"
#include "Camera.h"
#include "DataBinding.h"

void CCoin::Render()
{
	if (!CCamera::GetInstance()->isViewable(this)) return;
	if (IsWaiting && IsWaitable) return;

	CAnimations* animations = CAnimations::GetInstance();
	LPANIMATION ani = animations->Get(ID_ANI_COIN);
	if (ani != NULL)
		ani->Render(x, y, false);

	//RenderBoundingBox();
}

void CCoin::GetBoundingBox(float& l, float& t, float& r, float& b)
{
	l = x - COIN_BBOX_WIDTH / 2;
	t = y - COIN_BBOX_HEIGHT / 2;
	r = l + COIN_BBOX_WIDTH;
	b = t + COIN_BBOX_HEIGHT;
}

void CCoin::Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	if (this->type == COIN_TYPE_FLY)
		HandleFlyingCoin();

	CGameObject::Update(dt, coObjects);
	CCollision::GetInstance()->Process(this, dt, coObjects);
}

void CCoin::HandleFlyingCoin()
{
	LPPLAYSCENE play_scene = dynamic_cast<LPPLAYSCENE>(CGame::GetInstance()->GetCurrentScene());
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;
	if (y <= minY)
	{
		vy = COIN_FLY_SPEED;
	}
	if (y > currentY)
	{
		y = currentY;
		vy = 0;
		this->Delete();
		if (mario != NULL)
			mario->SpawnScore(this, 0, 0); //only give 100
		CDataBindings::GetInstance()->coin++;
	}
}

void CCoin::OnNoCollision(DWORD dt)
{
	if (this->type == COIN_TYPE_FLY)
		y += vy * dt;
}
