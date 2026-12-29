#include "Koopa.h"
#include "Collision.h"
#include "Goomba.h"
#include "Mario.h"
#include "PlayScene.h"
#include "EffectScore.h"
#include "EffectCollision.h"
#include "Flower.h"
#include "debug.h"
#include "DataBinding.h"

// Brick.h and QuestionBrick.h currently include Mushroom.h, which lands on Day 7.
#if defined(__has_include)
#if __has_include("Mushroom.h")
#include "Brick.h"
#include "QuestionBrick.h"
#define SMB3_HAS_BRICK_DEPS 1
#endif
#endif

CKoopa::CKoopa(float x, float y, int type) : CGameObject(x, y)
{
	this->ax = 0;
	this->ay = KOOPA_GRAVITY;
	this->type = type;
	this->isGreen = 0;
	this->isBlack = 0;
	this->countBounce = 0;
	this->nxNPC = 0;
	this->die_start = 0;
	this->sleep_start = 0;
	this->reborn_start = 0;
	this->knock_off_start = 0;
	this->KillCount = 0;
	this->isOnPlatform = false;
	this->enableToChangeVx = false;
	this->ghost_head = nullptr;
	this->isBeingHeld = false;
	this->isInitialized = false;
	this->IsWaitable = true;
	this->IsWaiting = false;

	if (type == RED_KOOPA)
	{
		SetState(KOOPA_STATE_WALKING);
		CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
		if (play_scene != NULL)
		{
			float head_x = (vx < 0)
				? (x - KOOPA_BBOX_WIDTH / 2 - 2.5f)
				: (x + KOOPA_BBOX_WIDTH / 2 + 2.5f);
			ghost_head = new CHead(head_x, y, this->vx, this->ay);
			play_scene->AddObjectToScene(ghost_head);
			DebugOut(L"Red Koopa's Ghost Head was created\n");
		}
		enableToChangeVx = true;
	}
	else if (type == GREEN_FLYING_KOOPA)
	{
		SetState(KOOPA_STATE_JUMPING);
	}
	else
	{
		SetState(KOOPA_STATE_WALKING);
	}
}

CKoopa::CKoopa(float x, float y, int isGreen, int isBlack) : CGameObject(x, y)
{
	this->ax = 0;
	this->ay = KOOPA_GRAVITY;
	this->type = GREEN_KOOPA;
	this->isGreen = isGreen;
	this->isBlack = isBlack;
	this->countBounce = 0;
	this->nxNPC = 0;
	this->ghost_head = nullptr;
	this->enableToChangeVx = false;
	this->die_start = 0;
	this->sleep_start = 0;
	this->reborn_start = 0;
	this->knock_off_start = 0;
	this->KillCount = 0;
	this->isOnPlatform = false;
	this->isBeingHeld = false;
	this->isInitialized = false;
	this->IsWaitable = true;
	this->IsWaiting = false;
	SetState(KOOPA_STATE_SLEEP);
}

void CKoopa::GetBoundingBox(float& left, float& top, float& right, float& bottom)
{
	if (state == KOOPA_STATE_SLEEP || state == KOOPA_STATE_DIE
		|| state == KOOPA_STATE_SLIP || state == KOOPA_STATE_REBORN
		|| state == KOOPA_STATE_SLEEP_REVERSE || state == KOOPA_STATE_REBORN_REVERSE
		|| state == KOOPA_STATE_SLIP_REVERSE || state == KOOPA_STATE_SLEEP_REVERSE_SPECIAL
		|| state == KOOPA_STATE_BOUNCING || state == KOOPA_STATE_BEING_HELD
		|| state == KOOPA_STATE_BEING_HELD_REVERSE)
	{
		left = x - KOOPA_BBOX_WIDTH / 2;
		top = y - KOOPA_IN_SHELL_BBOX_HEIGHT / 2;
		right = left + KOOPA_BBOX_WIDTH;
		bottom = top + KOOPA_IN_SHELL_BBOX_HEIGHT;
	}
	else
	{
		left = x - KOOPA_BBOX_WIDTH / 2;
		top = y - KOOPA_BBOX_HEIGHT / 2;
		right = left + KOOPA_BBOX_WIDTH;
		bottom = top + KOOPA_BBOX_HEIGHT;
	}
}

void CKoopa::OnNoCollision(DWORD dt)
{
	x += vx * dt;
	y += vy * dt;
}

void CKoopa::OnCollisionWith(LPCOLLISIONEVENT e)
{
	KindOfCollisionWith(e);
	if (!e->obj->IsBlocking())
		return;

	HandleCollisionWithBlockingObjects(e);
}

void CKoopa::KindOfCollisionWith(LPCOLLISIONEVENT e)
{
	if (dynamic_cast<CColorPlatform*>(e->obj))
	{
		CColorPlatform* cl_pf = dynamic_cast<CColorPlatform*>(e->obj);
		HandleCollisionWithColorPlatform(e, cl_pf);
	}

#ifdef SMB3_HAS_BRICK_DEPS
	if (dynamic_cast<CQuestionBrick*>(e->obj) && e->obj->GetState() != QBRICK_STATE_HITTED)
		this->OnCollisionWithQuesBrick(e);
#endif

	if (!ConditionsThatEnableToKillAllies()) return;

	if (dynamic_cast<CGoomba*>(e->obj))
		this->OnCollisionWithGoomba(e);
	if (dynamic_cast<CKoopa*>(e->obj))
		this->OnCollisionWithKoopa(e);
	if (dynamic_cast<CFlower*>(e->obj))
		this->OnCollisionWithFlower(e);
}

void CKoopa::HandleCollisionWithBlockingObjects(LPCOLLISIONEVENT e)
{
	if (isBlack && countBounce < 2)
	{
		if (e->ny < 0)
			SetState(KOOPA_STATE_BOUNCING);
		return;
	}
	else if (isBlack)
	{
		vy = 0;
		isOnPlatform = true;
		return;
	}

	if (e->ny == -1)
	{
		if (state == KOOPA_STATE_SLEEP_REVERSE)
			state = KOOPA_STATE_SLEEP_REVERSE_SPECIAL;

		if (type != GREEN_FLYING_KOOPA)
		{
			vy = 0;
			isOnPlatform = true;
		}
		else
		{
			this->SetState(KOOPA_STATE_JUMPING);
		}

		if (state == KOOPA_STATE_SLEEP || state == KOOPA_STATE_SLEEP_REVERSE_SPECIAL)
			vx = 0;
	}
	else if (e->ny == 1)
	{
		if (type == GREEN_FLYING_KOOPA)
			SetState(KOOPA_STATE_JUMPING);
	}
	else if (e->nx != 0)
	{
		vx = -vx;

#ifdef SMB3_HAS_BRICK_DEPS
		if (dynamic_cast<CBrick*>(e->obj))
		{
			CBrick* br = dynamic_cast<CBrick*>(e->obj);
			if (br->GetType() == GOLD_BRICK)
			{
				if (this->state == KOOPA_STATE_SLIP || this->state == KOOPA_STATE_SLIP_REVERSE)
				{
					if (br->GetItemType() == NO_ITEM)
					{
						br->SetState(GBRICK_STATE_IS_DESTROYED);
					}
					else
					{
						br->SetSpeed(0, -GOLD_BRICK_BOUNCING_SPEED);
						br->SetHitted(true);
						br->SetState(GBRICK_HAS_ITEM_STATE_IS_HITTED);
					}
				}
			}
		}
#endif

		if (type == RED_KOOPA && ghost_head != nullptr)
		{
			ghost_head->SetSpeed(this->vx, 0);
			if (vx > 0)
				ghost_head->SetPosition(x + KOOPA_BBOX_WIDTH / 2 + 5.0f, y);
			else
				ghost_head->SetPosition(x - KOOPA_BBOX_WIDTH / 2 - 5.0f, y);
		}
	}
}

void CKoopa::Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	CScene* current_scene = CGame::GetInstance()->GetCurrentScene();
	if (current_scene == NULL) return;

	if (!CCamera::GetInstance()->isViewable(this)
		&& current_scene->GetID() == ID_MAP_1_1)
		return;

	if (CDataBindings::GetInstance()->IsStopWatch)
		return;

	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(current_scene);
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;

	if (current_scene->GetID() == ID_MAP_1_1 && isBeingHeld && mario != NULL)
	{
		vx = vy = 0;
		float offset_x = (mario->GetMarioNormalX() > 0) ? 11.5f : -11.5f;
		float offset_y = (mario->GetLevel() > MARIO_LEVEL_SMALL) ? 1.5f : -1.5f;
		this->SetPosition(mario->GetX() + offset_x, mario->GetY() + offset_y);
	}

	isOnPlatform = false;

	vx += ax * dt;
	vy += ay * dt;

	UpdateKoopaState();
	CCollision::GetInstance()->Process(this, dt, coObjects);
}

void CKoopa::UpdateKoopaState()
{
	if (isGreen || isBlack)
		return;

	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;

	// Red Koopa turns around when its edge probe drops beyond FALL_ZONE.
	if (type == RED_KOOPA && ghost_head != nullptr)
	{
		enableToChangeVx = (state != KOOPA_STATE_SLIP && state != KOOPA_STATE_SLIP_REVERSE);

		if (enableToChangeVx)
		{
			if (ghost_head->GetY() - this->y > FALL_ZONE && state != KOOPA_STATE_SLEEP_REVERSE)
			{
				this->vx = -vx;
				ghost_head->SetSpeed(vx, 0);
				if (this->vx < 0)
					ghost_head->SetPosition(x - KOOPA_BBOX_WIDTH / 2 - 5.0f, this->y);
				else
					ghost_head->SetPosition(x + KOOPA_BBOX_WIDTH / 2 + 5.0f, this->y);
			}
		}
	}

	if ((state == KOOPA_STATE_DIE) && (GetTickCount64() - die_start > KOOPA_DIE_TIMEOUT))
	{
		isDeleted = true;
		if (type == RED_KOOPA && ghost_head != nullptr)
			ghost_head->Delete();
		return;
	}
	else if ((state == KOOPA_STATE_SLEEP || state == KOOPA_STATE_BEING_HELD)
		&& GetTickCount64() - sleep_start >= KOOPA_SLEEP_TIMEOUT)
	{
		sleep_start = 0;
		SetState(KOOPA_STATE_REBORN);
	}
	else if ((state == KOOPA_STATE_SLEEP_REVERSE
		|| state == KOOPA_STATE_SLEEP_REVERSE_SPECIAL
		|| state == KOOPA_STATE_BEING_HELD_REVERSE)
		&& GetTickCount64() - sleep_start >= KOOPA_SLEEP_TIMEOUT)
	{
		sleep_start = 0;
		SetState(KOOPA_STATE_REBORN_REVERSE);
	}
	else if ((state == KOOPA_STATE_REBORN || state == KOOPA_STATE_REBORN_REVERSE)
		&& GetTickCount64() - reborn_start >= KOOPA_REBORN_TIMEOUT)
	{
		reborn_start = 0;
		if (isBeingHeld && mario != NULL)
		{
			mario->SetIsHoldingKoopa(false);
			if (mario->GetLevel() > MARIO_LEVEL_BIG)
			{
				mario->SetState(MARIO_STATE_EVOLVING);
				mario->SetEvolvingBackWard(true);
				if (play_scene != NULL)
				{
					CEffectCollision* eff = new CEffectCollision(x, y, GetTickCount64(), EFF_COL_TYPE_SMOKE_EVOLVE);
					play_scene->AddObjectToScene(eff);
				}
				CDataBindings::GetInstance()->IsStopWatch = 1;
			}
			else if (mario->GetLevel() > MARIO_LEVEL_SMALL)
			{
				mario->SetState(MARIO_STATE_EVOLVING);
				mario->SetEvolvingBackWard(true);
				CDataBindings::GetInstance()->IsStopWatch = 1;
			}
			else
			{
				mario->SetState(MARIO_STATE_DIE);
			}
		}
		SetState(KOOPA_STATE_WALKING);
		isBeingHeld = false;
	}
}

void CKoopa::Render()
{
	CScene* current_scene = CGame::GetInstance()->GetCurrentScene();
	if (current_scene == NULL) return;

	if (!CCamera::GetInstance()->isViewable(this)
		&& current_scene->GetID() == ID_MAP_1_1)
		return;

	if (IsWaiting && IsWaitable)
		return;

	int aniId = 0;
	if (type == GREEN_KOOPA)
		aniId = GetAniIdGreenKoopa();
	else if (type == GREEN_FLYING_KOOPA)
		aniId = GetAniIdFlyingKoopa();
	else
		aniId = GetAniIdRedKoopa();

	LPANIMATION ani = CAnimations::GetInstance()->Get(aniId);
	if (ani != NULL)
		ani->Render(x, y, true);
}

void CKoopa::SetState(int state)
{
	CScene* current_scene = CGame::GetInstance()->GetCurrentScene();
	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(current_scene);
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;

	switch (state)
	{
	case KOOPA_STATE_SLEEP:
		vx = 0;
		isOnPlatform = true;
		sleep_start = GetTickCount64();
		y -= (KOOPA_BBOX_HEIGHT - KOOPA_IN_SHELL_BBOX_HEIGHT) / 2;
		break;

	case KOOPA_STATE_SLEEP_REVERSE:
		if (mario != NULL && this->x <= mario->GetX())
			vx = -KOOPA_KNOCK_OFF_VELO_X * KOOPA_KNOCK_OFF_FACTOR_X;
		else
			vx = KOOPA_KNOCK_OFF_VELO_X * KOOPA_KNOCK_OFF_FACTOR_X;

		if (type == RED_KOOPA && ghost_head != nullptr)
			ghost_head->SetState(HEAD_STATE_IDLE);

		vy = -KOOPA_KNOCK_OFF_FACTOR_Y;
		isOnPlatform = true;
		sleep_start = GetTickCount64();
		break;

	case KOOPA_STATE_SLEEP_REVERSE_SPECIAL:
		if (type == RED_KOOPA && ghost_head != nullptr)
		{
			if (vx < 0)
				ghost_head->SetPosition(x - KOOPA_BBOX_WIDTH / 2 - 5.0f, y);
			else
				ghost_head->SetPosition(x + KOOPA_BBOX_WIDTH / 2 + 5.0f, y);
		}
		vx = 0;
		isOnPlatform = true;
		sleep_start = GetTickCount64();
		break;

	case KOOPA_STATE_REBORN:
		reborn_start = GetTickCount64();
		break;

	case KOOPA_STATE_REBORN_REVERSE:
		vx = 0;
		reborn_start = GetTickCount64();
		y -= (KOOPA_BBOX_HEIGHT - KOOPA_IN_SHELL_BBOX_HEIGHT) / 2;
		isOnPlatform = true;
		break;

	case KOOPA_STATE_DIE:
		die_start = GetTickCount64();
		ay = KOOPA_GRAVITY;
		if (!isBeingHeld)
		{
			if (this->nx > 0)
				vx = -vx * KOOPA_KNOCK_OFF_FACTOR_X;
			else
				vx = vx * KOOPA_KNOCK_OFF_FACTOR_X;
		}
		vy = -KOOPA_KNOCK_OFF_FACTOR_Y;
		break;

	case KOOPA_STATE_SLIP:
		ay = KOOPA_GRAVITY;
		if (current_scene != NULL && current_scene->GetID() == ID_MAP_1_1 && mario != NULL)
			vx = (mario->GetMarioNormalX() > 0) ? KOOPA_SLIPPING_SPEED : -KOOPA_SLIPPING_SPEED;
		else
			vx = (nxNPC > 0) ? 0.1f : -0.1f;

		vy = 0;
		y -= (KOOPA_BBOX_HEIGHT - KOOPA_IN_SHELL_BBOX_HEIGHT) / 2;
		break;

	case KOOPA_STATE_SLIP_REVERSE:
		ay = KOOPA_GRAVITY;
		if (mario != NULL && mario->GetMarioNormalX() <= 0)
			vx = -KOOPA_SLIPPING_SPEED;
		else
			vx = KOOPA_SLIPPING_SPEED;

		vy = 0;
		y -= (KOOPA_BBOX_HEIGHT - KOOPA_IN_SHELL_BBOX_HEIGHT) / 2;
		break;

	case KOOPA_STATE_WALKING:
		ay = KOOPA_GRAVITY;
		if (mario == NULL)
		{
			vx = KOOPA_WALKING_SPEED;
		}
		else if (this->x > mario->GetX())
		{
			vx = -KOOPA_WALKING_SPEED;
			if (type == RED_KOOPA && ghost_head != nullptr)
			{
				ghost_head->SetPosition(x - KOOPA_BBOX_WIDTH / 2 - 5.0f, y);
				ghost_head->SetSpeed(this->vx, 0);
			}
		}
		else
		{
			vx = KOOPA_WALKING_SPEED;
			if (type == RED_KOOPA && ghost_head != nullptr)
			{
				ghost_head->SetSpeed(this->vx, 0);
				ghost_head->SetPosition(x + KOOPA_BBOX_WIDTH / 2 + 5.0f, y);
			}
		}

		y -= (KOOPA_BBOX_HEIGHT - KOOPA_IN_SHELL_BBOX_HEIGHT) / 2;
		break;

	case KOOPA_STATE_JUMPING:
		vy = -KOOPA_JUMP_SPEED;
		vx = -KOOPA_WALKING_SPEED;
		break;

	case KOOPA_STATE_BEING_HELD:
	case KOOPA_STATE_BEING_HELD_REVERSE:
		ay = 0;
		vy = 0;
		vx = 0;
		isBeingHeld = true;
		break;

	case KOOPA_STATE_BOUNCING:
		if (countBounce == 0)
		{
			vy = -0.3f;
			countBounce++;
		}
		else if (countBounce == 1)
		{
			vy = -0.15f;
			countBounce++;
		}
		else
		{
			vy = 0.0f;
		}
		break;
	}

	CGameObject::SetState(state);
}

void CKoopa::OnCollisionWithGoomba(LPCOLLISIONEVENT e)
{
	if (isGreen) return;

	CGoomba* goomba = dynamic_cast<CGoomba*>(e->obj);
	if (goomba == NULL || goomba->GetState() == GOOMBA_STATE_DIE_REVERSE) return;

	goomba->SetState(GOOMBA_STATE_DIE_REVERSE);
	KillCount += 1;

	CPlayScene* play_scene = dynamic_cast<CPlayScene*>(CGame::GetInstance()->GetCurrentScene());
	CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;
	if (mario != NULL)
		mario->SpawnScore(goomba, 1, KillCount);
}

void CKoopa::OnCollisionWithKoopa(LPCOLLISIONEVENT e)
{
	CScene* current_scene = CGame::GetInstance()->GetCurrentScene();
	CKoopa* koopa = dynamic_cast<CKoopa*>(e->obj);
	if (koopa == NULL || koopa->GetState() == KOOPA_STATE_DIE) return;

	koopa->SetState(KOOPA_STATE_DIE);

	if (current_scene != NULL && current_scene->GetID() == ID_MAP_1_1)
	{
		KillCount++;
		CPlayScene* play_scene = dynamic_cast<CPlayScene*>(current_scene);
		CMario* mario = (play_scene != NULL) ? dynamic_cast<CMario*>(play_scene->GetPlayer()) : NULL;
		if (mario != NULL)
			mario->SpawnScore(koopa, 1, KillCount);
	}
}

void CKoopa::OnCollisionWithQuesBrick(LPCOLLISIONEVENT e)
{
#ifdef SMB3_HAS_BRICK_DEPS
	if (state != KOOPA_STATE_SLIP && state != KOOPA_STATE_SLIP_REVERSE) return;

	CQuestionBrick* qb = dynamic_cast<CQuestionBrick*>(e->obj);
	if (qb != NULL && qb->GetState() != QBRICK_STATE_HITTED)
		qb->SetState(QBRICK_STATE_HITTED);
#endif
}

void CKoopa::OnCollisionWithFlower(LPCOLLISIONEVENT e)
{
	if (e->obj->GetState() != FLOWER_STATE_DIE)
		e->obj->SetState(FLOWER_STATE_DIE);
}

int CKoopa::GetAniIdGreenKoopa()
{
	if (isBlack)
		return (state != KOOPA_STATE_DIE) ? ID_ANI_BLACK_KOOPA_SHELL : ID_ANI_BLACK_KOOPA_DIE;

	if (state == KOOPA_STATE_WALKING && this->vx > 0)
		return ID_ANI_KOOPA_WALKING_RIGHT;
	else if (state == KOOPA_STATE_WALKING && this->vx < 0)
		return ID_ANI_KOOPA_WALKING_LEFT;
	else if (state == KOOPA_STATE_SLEEP || state == KOOPA_STATE_BEING_HELD)
		return ID_ANI_KOOPA_SLEEPING;
	else if (state == KOOPA_STATE_SLEEP_REVERSE
		|| state == KOOPA_STATE_SLEEP_REVERSE_SPECIAL
		|| state == KOOPA_STATE_BEING_HELD_REVERSE)
		return ID_ANI_KOOPA_SLEEPING_REVERSE;
	else if (state == KOOPA_STATE_SLIP)
		return ID_ANI_KOOPA_SLIPPING;
	else if (state == KOOPA_STATE_SLIP_REVERSE)
		return ID_ANI_KOOPA_SLIPPING_REVERSE;
	else if (state == KOOPA_STATE_REBORN)
		return ID_ANI_KOOPA_REBORN;
	else if (state == KOOPA_STATE_REBORN_REVERSE)
		return ID_ANI_KOOPA_REBORN_REVERSE;
	else
		return ID_ANI_KOOPA_DIE;
}

int CKoopa::GetAniIdFlyingKoopa()
{
	return (vx > 0) ? ID_ANI_KOOPA_JUMPING_RIGHT : ID_ANI_KOOPA_JUMPING_LEFT;
}

int CKoopa::GetAniIdRedKoopa()
{
	if (state == KOOPA_STATE_WALKING && this->vx > 0)
		return ID_ANI_RED_KOOPA_WALKING_RIGHT;
	else if (state == KOOPA_STATE_WALKING && this->vx < 0)
		return ID_ANI_RED_KOOPA_WALKING_LEFT;
	else if (state == KOOPA_STATE_SLEEP || state == KOOPA_STATE_BEING_HELD)
		return ID_ANI_RED_KOOPA_SLEEPING;
	else if (state == KOOPA_STATE_SLEEP_REVERSE
		|| state == KOOPA_STATE_SLEEP_REVERSE_SPECIAL
		|| state == KOOPA_STATE_BEING_HELD_REVERSE)
		return ID_ANI_RED_KOOPA_SLEEPING_REVERSE;
	else if (state == KOOPA_STATE_SLIP)
		return ID_ANI_RED_KOOPA_SLIPPING;
	else if (state == KOOPA_STATE_SLIP_REVERSE)
		return ID_ANI_RED_KOOPA_SLIPPING_REVERSE;
	else if (state == KOOPA_STATE_REBORN)
		return ID_ANI_RED_KOOPA_REBORN;
	else if (state == KOOPA_STATE_REBORN_REVERSE)
		return ID_ANI_RED_KOOPA_REBORN_REVERSE;
	else
		return ID_ANI_RED_KOOPA_DIE;
}

void CKoopa::HandleCollisionWithColorPlatform(LPCOLLISIONEVENT e, CColorPlatform* color_platf)
{
	if (e->ny != -1) return;

	if (state == KOOPA_STATE_SLEEP_REVERSE && this->type == RED_KOOPA)
		this->SetState(KOOPA_STATE_SLEEP_REVERSE_SPECIAL);

	if (this->type == GREEN_FLYING_KOOPA)
		SetState(KOOPA_STATE_JUMPING);

	AdjustPositionOnColorPlatform(color_platf);
}

void CKoopa::AdjustPositionOnColorPlatform(CColorPlatform* color_platf)
{
	if (this->state == KOOPA_STATE_JUMPING) return;

	if (state == KOOPA_STATE_SLEEP || state == KOOPA_STATE_SLIP || state == KOOPA_STATE_REBORN
		|| state == KOOPA_STATE_SLEEP_REVERSE || state == KOOPA_STATE_REBORN_REVERSE
		|| state == KOOPA_STATE_SLIP_REVERSE || state == KOOPA_STATE_SLEEP_REVERSE_SPECIAL)
	{
		if (this->y + KOOPA_BBOX_HEIGHT / 2 + color_platf->GetCellHeight() / 2 > color_platf->GetY())
		{
			this->y = color_platf->GetY() - color_platf->GetCellHeight() / 2 - KOOPA_BBOX_HEIGHT / 2 + 2.5f;
			vy = 0;
		}
	}
	else
	{
		if (this->y + static_cast<float>(KOOPA_BBOX_HEIGHT / 2) + static_cast<float>(color_platf->GetCellHeight() / 2) + 1.5f > color_platf->GetY())
		{
			this->y = color_platf->GetY() - color_platf->GetCellHeight() / 2 - static_cast<float>(KOOPA_BBOX_HEIGHT / 2) - 1.5f;
			vy = 0;
		}
	}
}

int CKoopa::StateThatEnableToRelease()
{
	return (state == KOOPA_STATE_BEING_HELD
		|| state == KOOPA_STATE_BEING_HELD_REVERSE
		|| state == KOOPA_STATE_REBORN
		|| state == KOOPA_STATE_REBORN_REVERSE);
}

int CKoopa::ConditionsThatEnableToKillAllies()
{
	return (state == KOOPA_STATE_SLIP || state == KOOPA_STATE_SLIP_REVERSE);
}
