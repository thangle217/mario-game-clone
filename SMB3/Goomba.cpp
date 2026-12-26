#include <cmath>

#include "Goomba.h"
#include "AssetIDs.h"
#include "Collision.h"
#include "PlayScene.h"
#include "ColorPlatform.h"
#include "Camera.h"
#include "debug.h"
#include "DataBinding.h"

#if defined(__has_include)
#if __has_include("IntroPlayScene.h")
#include "IntroPlayScene.h"
#define SMB3_HAS_INTRO_PLAY_SCENE 1
#endif
#endif

CGoomba::CGoomba(float x, float y, int type) : CGameObject(x, y)
{
	this->vx = -GOOMBA_WALKING_SPEED;
	this->ax = 0;
	this->ay = GOOMBA_GRAVITY;
	this->type = type;
	this->level = 0;
	die_start = 0;
	die_reverse_start = 0;
	fly_start = 0;
	count_step = 0;
	count_step_to_jump = 0;
	isFallOff = 0;
	isDead = false;
	isSpreadWings = false;
	this->SetState(GOOMBA_STATE_WALKING);
	if (this->type == PARA_GOOMBA)
		this->level = PARA_GOOMBA_LEVEL_HAS_WINGS;
	IsWaitable = true;
}

CGoomba::CGoomba(float x, float y) : CGameObject(x, y)
{
	this->vx = -GOOMBA_WALKING_SPEED;
	this->ax = 0;
	this->ay = GOOMBA_GRAVITY;
	this->type = GOOMBA;
	this->level = 0;
	die_start = 0;
	die_reverse_start = 0;
	fly_start = 0;
	count_step = 0;
	count_step_to_jump = 0;
	isFallOff = 0;
	isDead = false;
	isSpreadWings = false;
	this->SetState(GOOMBA_STATE_IDLE);
	if (this->type == PARA_GOOMBA)
		this->level = PARA_GOOMBA_LEVEL_HAS_WINGS;
	IsWaitable = true;
	IsWaiting = false;
}

void CGoomba::GetBoundingBox(float& left, float& top, float& right, float& bottom)
{
	if ((this->type == PARA_GOOMBA && this->level == PARA_GOOMBA_LEVEL_NO_WINGS) || this->type != PARA_GOOMBA)
	{
		if (state == GOOMBA_STATE_DIE)
		{
			left = x - GOOMBA_BBOX_WIDTH / 2;
			top = y - GOOMBA_BBOX_HEIGHT_DIE / 2;
			right = left + GOOMBA_BBOX_WIDTH;
			bottom = top + GOOMBA_BBOX_HEIGHT_DIE;
		}
		else
		{
			left = x - GOOMBA_BBOX_WIDTH / 2;
			top = y - GOOMBA_BBOX_HEIGHT / 2;
			right = left + GOOMBA_BBOX_WIDTH;
			bottom = top + GOOMBA_BBOX_HEIGHT;
		}
	}
	else // Winged Para-Goomba
	{
		if (isSpreadWings)
		{
			left = x - PARA_GOOMBA_SPREAD_WINGS_BBOX_WIDTH / 2;
			top = y - PARA_GOOMBA_SPREAD_WINGS_BBOX_HEIGHT / 2;
			right = left + PARA_GOOMBA_SPREAD_WINGS_BBOX_WIDTH;
			bottom = top + PARA_GOOMBA_SPREAD_WINGS_BBOX_HEIGHT;
		}
		else
		{
			left = x - PARA_GOOMBA_BBOX_WIDTH / 2;
			top = y - PARA_GOOMBA_BBOX_HEIGHT / 2;
			right = left + PARA_GOOMBA_BBOX_WIDTH;
			bottom = top + PARA_GOOMBA_BBOX_HEIGHT;
		}
	}
}

void CGoomba::OnNoCollision(DWORD dt)
{
	x += vx * dt;
	y += vy * dt;
}

void CGoomba::OnCollisionWith(LPCOLLISIONEVENT e)
{
	if (e->obj->IsBlocking()) HandleCollisionWithBlockingObjects(e);

	if (dynamic_cast<CColorPlatform*>(e->obj))
	{
		CColorPlatform* cl_pf = dynamic_cast<CColorPlatform*>(e->obj);
		OnCollisionWithGhostPlatform(e, cl_pf);
	}
}

void CGoomba::HandleCollisionWithBlockingObjects(LPCOLLISIONEVENT e)
{
	if (e->ny != 0)
	{
		if (type == STICK_WITH_KOOPA)
		{
			vy = 0;
			isFallOff = true;
			return;
		}

		if (e->ny < 0 && this->type > GOOMBA && state == GOOMBA_STATE_READY_TO_FLY)
		{
			vy = 0;
			count_step_to_jump++;
			this->SetState(GOOMBA_STATE_READY_TO_FLY);
		}
		else if (e->ny < 0 && this->type > GOOMBA)
		{
			vy = 0;
			count_step++;
		}
		else
			vy = 0;
	}
	else if (e->nx != 0)
	{
		vx = -vx;
	}
}

void CGoomba::Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	CScene* current_scene = (CScene*)CGame::GetInstance()->GetCurrentScene();

#if defined(SMB3_HAS_INTRO_PLAY_SCENE)
	if (current_scene != NULL && current_scene->GetID() == ID_INTRO)
	{
		CIntroPlayScene* intro_scene = dynamic_cast<CIntroPlayScene*>(current_scene);
		if (intro_scene != NULL && intro_scene->allowGoombaToMove && state != GOOMBA_STATE_DIE)
		{
			UpdateGoombaIntro(dt, coObjects);
			return;
		}
	}
#endif

	if (current_scene != NULL
		&& !CCamera::GetInstance()->isViewable(this)
		&& current_scene->GetID() == ID_MAP_1_1)
		return;

	if (CDataBindings::GetInstance()->IsStopWatch)
		return;

	vy += ay * dt;
	vx += ax * dt;

	UpdateGoombaState();
	CCollision::GetInstance()->Process(this, dt, coObjects);
}

void CGoomba::UpdateGoombaState()
{
	if ((state == GOOMBA_STATE_DIE) && (GetTickCount64() - die_start > GOOMBA_DIE_TIMEOUT))
	{
		isDeleted = true;
		isDead = true;
		return;
	}
	else if ((state == GOOMBA_STATE_DIE_REVERSE) && (GetTickCount64() - die_reverse_start > GOOMBA_DIE_TIMEOUT))
	{
		isDeleted = true;
		isDead = true;
		return;
	}
	else if ((state == GOOMBA_STATE_WALKING) && count_step % 60 == 0
		&& count_step != 0 && this->level == PARA_GOOMBA_LEVEL_HAS_WINGS)
	{
		count_step = 0;
		this->SetState(GOOMBA_STATE_READY_TO_FLY);
	}
	else if ((state == GOOMBA_STATE_READY_TO_FLY) && count_step_to_jump % 3 == 0 && count_step_to_jump != 0)
	{
		count_step_to_jump = 0;
		this->SetState(GOOMBA_STATE_FLYING);
	}
	else if ((state == GOOMBA_STATE_FLYING) && (GetTickCount64() - fly_start > GOOMBA_FLY_TIMEOUT))
	{
		fly_start = 0;
		this->SetState(GOOMBA_STATE_WALKING);
	}
}

void CGoomba::UpdateGoombaIntro(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	vx = -0.02f;
	SetState(GOOMBA_STATE_WALKING);
	CCollision::GetInstance()->Process(this, dt, coObjects);
}

void CGoomba::Render()
{
	CScene* current_scene = (CScene*)CGame::GetInstance()->GetCurrentScene();

	if (current_scene != NULL
		&& !CCamera::GetInstance()->isViewable(this)
		&& current_scene->GetID() == ID_MAP_1_1)
		return;
	if (IsWaiting && IsWaitable)
		return;

	int aniId;
	if (type == GOOMBA)
	{
		aniId = ID_ANI_GOOMBA_WALKING;
		if (state == GOOMBA_STATE_DIE)
			aniId = ID_ANI_GOOMBA_DIE;
		if (state == GOOMBA_STATE_DIE_REVERSE)
			aniId = ID_ANI_GOOMBA_DIE_REVERSE;
		if (state == GOOMBA_STATE_IDLE)
			aniId = ID_ANI_GOOMBA_IDLE;
	}
	else
	{
		aniId = ID_ANI_PARA_GOOMBA_HAS_WINGS_WALKING;
		if (state == GOOMBA_STATE_WALKING && level == PARA_GOOMBA_LEVEL_NO_WINGS)
			aniId = ID_ANI_PARA_GOOMBA_NO_WINGS_WALKING;
		if (state == GOOMBA_STATE_DIE)
			aniId = ID_ANI_PARA_GOOMBA_DIE;
		if (state == GOOMBA_STATE_DIE_REVERSE)
			aniId = ID_ANI_PARA_GOOMBA_DIE_REVERSE;
		if (state == GOOMBA_STATE_READY_TO_FLY)
			aniId = ID_ANI_PARA_GOOMBA_READY_TO_FLY;
		if (state == GOOMBA_STATE_FLYING)
			aniId = ID_ANI_PARA_GOOMBA_FLYING;
	}

	CAnimations::GetInstance()->Get(aniId)->Render(x, y, true);
}

void CGoomba::SetState(int state)
{
	if (this->state == GOOMBA_STATE_DIE || this->state == GOOMBA_STATE_DIE_REVERSE)
		return;

	LPGAMEOBJECT mario = NULL;
	if (CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene()))
		mario = play_scene->GetPlayer();

	switch (state)
	{
	case GOOMBA_STATE_DIE:
		die_start = GetTickCount64();
		y += (GOOMBA_BBOX_HEIGHT - GOOMBA_BBOX_HEIGHT_DIE) / 2;
		vx = 0;
		vy = 0;
		ay = 0;
		break;

	case GOOMBA_STATE_DIE_REVERSE:
		die_reverse_start = GetTickCount64();
		if (mario != NULL)
		{
			if (this->x > mario->GetX())
				vx = fabsf(vx) * GOOMBA_DIE_REVERSE_FACTOR_X;
			else if (this->x <= mario->GetX() && this->vx < 0)
				vx = vx * GOOMBA_DIE_REVERSE_FACTOR_X;
			else
				vx = -vx * GOOMBA_DIE_REVERSE_FACTOR_X;
		}
		else
		{
			vx = -vx * GOOMBA_DIE_REVERSE_FACTOR_X;
		}
		vy = -GOOMBA_DIE_REVERSE_FACTOR_Y;
		break;

	case GOOMBA_STATE_WALKING:
		break;

	case GOOMBA_STATE_READY_TO_FLY:
		vy = -GOOMBA_READY_TO_FLY_SPEED;
		break;

	case GOOMBA_STATE_FLYING:
		fly_start = GetTickCount64();
		vy = -GOOMBA_FLYING_SPEED;
		break;

	case GOOMBA_STATE_IDLE:
		vx = 0.0f;
		ax = 0.0f;
		break;
	}

	CGameObject::SetState(state);
}

void CGoomba::OnCollisionWithGhostPlatform(LPCOLLISIONEVENT e, CColorPlatform* cl_pf)
{
	this->y = cl_pf->GetY() - cl_pf->GetCellHeight() / 2 - GOOMBA_BBOX_HEIGHT / 2;
	vy = 0;
}

void CGoomba::SnappingToAnEdge()
{
}
