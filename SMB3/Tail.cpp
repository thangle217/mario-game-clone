#include "Tail.h"
#include "Collision.h"
#include "Goomba.h"
#include "Koopa.h"
#include "Mario.h"
#include "Flower.h"
#include "PlayScene.h"
#include "EffectCollision.h"

// Brick.h currently includes Mushroom.h, which lands on Day 7.
#if defined(__has_include)
#if __has_include("Mushroom.h")
#include "Brick.h"
#define SMB3_HAS_BRICK_DEPS 1
#endif
#endif

CTail::CTail(float Mario_posX, float Mario_posY, int MARIO_BBOX_WIDTH, int nx, float mario_vx)
	: CGhostObject(Mario_posX, Mario_posY + 5.0f)
{
	if (nx > 0)
	{
		if (mario_vx > 0)
		{
			this->x = Mario_posX + MARIO_BBOX_WIDTH / 2 - 3.0f;
			this->vx = TAIL_SPEED_X_MARIO_MOVE;
		}
		else
		{
			this->x = Mario_posX - MARIO_BBOX_WIDTH / 2 - 8.0f;
			this->vx = TAIL_SPEED_X_MARIO_IDLE;
		}
	}
	else
	{
		if (mario_vx < 0)
		{
			this->x = Mario_posX + MARIO_BBOX_WIDTH / 2 + 3.0f;
			this->vx = -TAIL_SPEED_X_MARIO_MOVE;
		}
		else
		{
			this->x = Mario_posX + MARIO_BBOX_WIDTH / 2 + 8.0f;
			this->vx = -TAIL_SPEED_X_MARIO_IDLE;
		}
	}

	this->y = Mario_posY + 5.0f;
}

void CTail::Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	CCollision::GetInstance()->Process(this, dt, coObjects);
}

void CTail::Render()
{
	// RenderBoundingBox();
}

void CTail::OnNoCollision(DWORD dt)
{
	x += vx * dt;
	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
	if (play_scene == NULL) return;

	CMario* mario = dynamic_cast<CMario*>(play_scene->GetPlayer());
	if (mario != NULL)
		this->y = mario->GetY() + 5.0f;
}

void CTail::OnCollisionWith(LPCOLLISIONEVENT e)
{
	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
	if (play_scene == NULL) return;

	CMario* mario = dynamic_cast<CMario*>(play_scene->GetPlayer());
	if (mario == NULL || !mario->GetIsAttacking()) return;

	if (dynamic_cast<CGoomba*>(e->obj))
		OnCollisionWithGoomba(e);
	if (dynamic_cast<CKoopa*>(e->obj))
		OnCollisionWithKoopa(e);
	if (dynamic_cast<CFlower*>(e->obj))
		OnCollisionWithFlower(e);
#ifdef SMB3_HAS_BRICK_DEPS
	if (dynamic_cast<CBrick*>(e->obj))
		OnCollisionWithGoldBrick(e);
#endif
}

void CTail::OnCollisionWithGoomba(LPCOLLISIONEVENT e)
{
	CGoomba* goomba = dynamic_cast<CGoomba*>(e->obj);
	if (goomba == NULL) return;

	goomba->SetState(GOOMBA_STATE_DIE_REVERSE);

	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;
	if (mario != NULL)
	{
		mario->SpawnScore(goomba, 0, 0);
		mario->SpawnEffect(e, this, EFF_COL_TYPE_NORMAL);
	}
}

void CTail::OnCollisionWithKoopa(LPCOLLISIONEVENT e)
{
	CKoopa* koopa = dynamic_cast<CKoopa*>(e->obj);
	if (koopa == NULL) return;

	if (koopa->GetType() == GREEN_FLYING_KOOPA)
		koopa->SetType(GREEN_KOOPA);

	koopa->SetState(KOOPA_STATE_SLEEP_REVERSE);

	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;
	if (mario != NULL)
		mario->SpawnEffect(e, this, EFF_COL_TYPE_NORMAL);
}

void CTail::OnCollisionWithFlower(LPCOLLISIONEVENT e)
{
	CFlower* flower = dynamic_cast<CFlower*>(e->obj);
	if (flower == NULL) return;

	flower->SetState(FLOWER_STATE_DIE);

	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;
	if (mario != NULL)
	{
		mario->SpawnScore(e->obj, 0, 0);
		mario->SpawnEffect(e, this, EFF_COL_TYPE_NORMAL);
	}
}

void CTail::OnCollisionWithGoldBrick(LPCOLLISIONEVENT e)
{
#ifdef SMB3_HAS_BRICK_DEPS
	CBrick* br = dynamic_cast<CBrick*>(e->obj);
	if (br == NULL || br->GetType() != GOLD_BRICK) return;

	if (br->GetItemType() != NO_ITEM && br->GetState() != GBRICK_HAS_ITEM_STATE_IS_HITTED)
	{
		br->SetSpeed(0, -GOLD_BRICK_BOUNCING_SPEED);
		br->SetHitted(true);
		br->SetState(GBRICK_HAS_ITEM_STATE_IS_HITTED);
	}
	else if (br->GetItemType() == NO_ITEM)
	{
		br->SetState(GBRICK_STATE_IS_DESTROYED);
	}
#endif
}

void CTail::GetBoundingBox(float& l, float& t, float& r, float& b)
{
	l = x - TAIL_BBOX_WIDTH / 2;
	t = y - TAIL_BBOX_HEIGHT / 2;
	r = l + TAIL_BBOX_WIDTH;
	b = t + TAIL_BBOX_HEIGHT;
}
