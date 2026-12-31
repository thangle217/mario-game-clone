#include "MarioWorld.h"
#include "PlayScene.h"
#include "Mario.h"
#include "GameObject.h"
#include "Entrance.h"
#include "BlockPoint.h"
#include "BlackScreen.h"
#include "Collision.h"
#include "Game.h"
#include "DataBinding.h"
#include "Hud.h"
#include "debug.h"

void CMarioWorld::Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	if (CDataBindings::GetInstance()->HP < 0)
	{
		CBlackScreen::GetInstance()->SetState(0);
		return;
	}

	if (HasCollidedWithEntrance || HasCollidedWithBlock)
		HandlePositionWithEntranceAndBlock();

	if (state == MARIO_WORLD_STATE_ENTER_ENTRANCE)
	{
		if (Entrance_ID != 0) // Ignore S press when standing on Start entrance
		{
			if (!init)
			{
				CBlackScreen::GetInstance()->SetState(BLACK_SCR_EFF_STATE_DRAW_FROM_0);
				init = 1;
			}
			// Wait until fade-out completes before switching scene
			if (CBlackScreen::GetInstance()->GetAlpha() == 1.0f)
			{
				if (LPPLAYSCENE play_scene = dynamic_cast<LPPLAYSCENE>(CGame::GetInstance()->GetCurrentScene()))
				{
					if (CMario* mario = dynamic_cast<CMario*>(play_scene->GetPlayer()))
						mario->SetIsAtWorld(0);
				}

				int numEtrPass = CDataBindings::GetInstance()->NumEntrancePass;
				if (numEtrPass >= 0 && numEtrPass < 7)
				{
					CDataBindings::GetInstance()->WorldEntrance[numEtrPass].x = x;
					CDataBindings::GetInstance()->WorldEntrance[numEtrPass].y = y;
				}

				CGame::GetInstance()->InitiateSwitchScene(Entrance_ID);
				atW = 0;
			}
		}
		return;
	}

	CCollision::GetInstance()->Process(this, dt, coObjects);
}

void CMarioWorld::HandlePositionWithEntranceAndBlock()
{
	if (vx > 0)
	{
		if (x - Entrance_Position.x >= 0)
		{
			x = Entrance_Position.x;
			vx = 0;
			HasCollidedWithEntrance = false;
			HasCollidedWithBlock = false;
			isMoving = false;
		}
	}
	else if (vx < 0)
	{
		if (x - Entrance_Position.x <= 0)
		{
			x = Entrance_Position.x;
			vx = 0;
			HasCollidedWithEntrance = false;
			HasCollidedWithBlock = false;
			isMoving = false;
		}
	}
	else if (vy > 0)
	{
		if (y - Entrance_Position.y >= 0)
		{
			y = Entrance_Position.y;
			vy = 0;
			HasCollidedWithEntrance = false;
			HasCollidedWithBlock = false;
			isMoving = false;
		}
	}
	else if (vy < 0)
	{
		if (y - Entrance_Position.y <= 0)
		{
			y = Entrance_Position.y;
			vy = 0;
			HasCollidedWithEntrance = false;
			HasCollidedWithBlock = false;
			isMoving = false;
		}
	}
}

void CMarioWorld::Render()
{
	if (CDataBindings::GetInstance()->HP < 0)
		return;

	CAnimations* animations = CAnimations::GetInstance();

	if (CDataBindings::Mario_Level == 1)
		animations->Get(ID_ANI_MARIO_SMALL_AT_WORLD)->Render(x, y, false);
	else if (CDataBindings::Mario_Level == 2)
		animations->Get(ID_ANI_MARIO_BIG_AT_WORLD)->Render(x, y, false);
	else
		animations->Get(ID_ANI_MARIO_RACOON_AT_WORLD)->Render(x, y, false);
}

void CMarioWorld::GetBoundingBox(float& left, float& top, float& right, float& bottom)
{
	left = x - MARIO_WORLD_MAP_BBOX_WIDTH / 2;
	top = y - MARIO_WORLD_MAP_BBOX_HEIGHT / 2;
	right = left + MARIO_WORLD_MAP_BBOX_WIDTH;
	bottom = top + MARIO_WORLD_MAP_BBOX_HEIGHT;
}

void CMarioWorld::OnNoCollision(DWORD dt)
{
	x += vx * dt;
	y += vy * dt;
}

void CMarioWorld::OnCollisionWith(LPCOLLISIONEVENT e)
{
	if (dynamic_cast<CBlockPoint*>(e->obj))
		OnCollisionWithBlockPoint(e);
	if (dynamic_cast<CEntrance*>(e->obj))
		OnCollisionWithEntrance(e);
}

void CMarioWorld::OnCollisionWithBlockPoint(LPCOLLISIONEVENT e)
{
	CBlockPoint* blockPoint = dynamic_cast<CBlockPoint*>(e->obj);
	isAllowToPlayThatEntrance = false;
	isMoving = false;
	HasCollidedWithBlock = true;
	Entrance_Position.x = blockPoint->GetX();
	Entrance_Position.y = blockPoint->GetY();
	Direct_Been_Blocked = blockPoint->GetBlockDirect();
}

void CMarioWorld::OnCollisionWithEntrance(LPCOLLISIONEVENT e)
{
	CEntrance* entr = dynamic_cast<CEntrance*>(e->obj);
	Entrance_ID = entr->GetSceneID();
	Entrance_Position.x = entr->GetX();
	Entrance_Position.y = entr->GetY();
	HasCollidedWithEntrance = true;

	SetEntranceData(entr);

	if (IsAllowToEnterEntrance(entr))
		isAllowToPlayThatEntrance = true;
	else
		isAllowToPlayThatEntrance = false;

	Direct_Been_Blocked = entr->GetBlockDirect();
}

void CMarioWorld::SetEntranceData(CEntrance* entr)
{
	int numEtrPass = CDataBindings::GetInstance()->NumEntrancePass;
	if (numEtrPass < 0 || numEtrPass >= 7) return;

	CDataBindings::GetInstance()->WorldEntrance[numEtrPass].ID = entr->GetType();
	CDataBindings::GetInstance()->WorldEntrance[numEtrPass].BlockDirectL = entr->GetBlockDirect().x;
	CDataBindings::GetInstance()->WorldEntrance[numEtrPass].BlockDirectT = entr->GetBlockDirect().y;
	CDataBindings::GetInstance()->WorldEntrance[numEtrPass].BlockDirectR = entr->GetBlockDirect().z;
	CDataBindings::GetInstance()->WorldEntrance[numEtrPass].BlockDirectB = entr->GetBlockDirect().w;
}

bool CMarioWorld::IsAllowToEnterEntrance(CEntrance* entr_para)
{
	if (!entr_para->GetType()) return false;

	int numEtrPass = CDataBindings::GetInstance()->NumEntrancePass;
	if (numEtrPass > 7) numEtrPass = 7;

	for (int i = 0; i < numEtrPass; i++)
	{
		if (entr_para->GetType() == CDataBindings::GetInstance()->WorldEntrance[i].ID
			&& CDataBindings::GetInstance()->WorldEntrance[i].isPassed)
			return false;
	}
	return true;
}

void CMarioWorld::SetState(int state)
{
	if (!CDataBindings::GetInstance()->IsCanPlay) return;

	switch (state)
	{
	case MARIO_WORLD_STATE_MOVE_RIGHT:
		isMoving = true;
		vx = 0.09f;
		vy = 0;
		break;

	case MARIO_WORLD_STATE_MOVE_LEFT:
		isMoving = true;
		vx = -0.09f;
		vy = 0;
		break;

	case MARIO_WORLD_STATE_MOVE_UP:
		isMoving = true;
		vy = -0.09f;
		vx = 0;
		break;

	case MARIO_WORLD_STATE_MOVE_DOWN:
		isMoving = true;
		vy = 0.09f;
		vx = 0;
		break;

	case MARIO_WORLD_STATE_ENTER_ENTRANCE:
		break;
	}
	CGameObject::SetState(state);
}

bool CMarioWorld::IsPassedThisEntrance(int entr_type)
{
	for (size_t i = 0; i < EntranceHasPassed.size(); i++)
		if (entr_type == EntranceHasPassed[i])
			return true;
	return false;
}
