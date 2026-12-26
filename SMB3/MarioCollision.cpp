#include "Mario.h"
#include "Goomba.h"
#include "Coin.h"
#include "Brick.h"
#include "Koopa.h"
#include "QuestionBrick.h"
#include "Mushroom.h"
#include "Leaf.h"
#include "ColorPlatform.h"
#include "Flower.h"
#include "FireBullet.h"
#include "Switch.h"
#include "EffectScore.h"
#include "EffectCollision.h"
#include "PlayScene.h"
#include "Collision.h"
#include "Tube.h"
#include "Card.h"
#include "DataBinding.h"

void CMario::OnNoCollision(DWORD dt)
{
	x += vx * dt;
	y += vy * dt;
}

void CMario::OnCollisionWith(LPCOLLISIONEVENT e)
{
	OnCollisionWithBlockingObjects(e);
	OnCollisionWithNonBlockingObjects(e);
}

void CMario::OnCollisionWithBlockingObjects(LPCOLLISIONEVENT e)
{
	if (dynamic_cast<CBrick*>(e->obj))
	{
		CBrick* br = dynamic_cast<CBrick*>(e->obj);
		if (br->GetType() == GOLD_BRICK)
		{
			if (br->GetState() != GBRICK_STATE_TURN_TO_COIN)
			{
				if (e->ny != 0)
				{
					vy = 0;
					if (e->ny > 0)
					{
						if (br->GetItemType() != NO_ITEM && br->GetState() != GBRICK_HAS_ITEM_STATE_IS_HITTED)
						{
							br->SetSpeed(0, -GOLD_BRICK_BOUNCING_SPEED);
							br->SetHitted(true);
							br->SetState(GBRICK_HAS_ITEM_STATE_IS_HITTED);
						}
						else if (br->GetItemType() == NO_ITEM)
						{
							if (level > MARIO_LEVEL_SMALL)
								br->Delete();
							else
							{
								br->SetSpeed(0, -GOLD_BRICK_BOUNCING_SPEED);
								br->SetHitted(true);
							}
						}
					}
					else if (e->ny < 0)
					{
						isOnPlatform = true;
						isLanding = false;
						CountJumpOnEnemies = 0;
					}
				}
				else if (e->nx != 0 && e->obj->IsBlocking())
				{
					vx = 0;
				}
			}
			else
			{
				br->Delete();
				if (CDataBindings::GetInstance()->coin == 99)
				{
					CDataBindings::GetInstance()->coin = 0;
					CDataBindings::GetInstance()->HP++;
				}
				else
					CDataBindings::GetInstance()->coin++;
				CDataBindings::GetInstance()->points += 50;
			}
		}
		else if (e->ny != 0 && e->obj->IsBlocking())
		{
			vy = 0;
			if (e->ny < 0)
			{
				vy = 0;
				isOnPlatform = true;
				isLanding = false;
				CountJumpOnEnemies = 0;
			}
		}
		else if (e->nx != 0 && e->obj->IsBlocking())
		{
			vx = 0;
		}
	}
	else if (e->ny != 0 && e->obj->IsBlocking())
	{
		if (dynamic_cast<CTube*>(e->obj))
		{
			CTube* tube = dynamic_cast<CTube*>(e->obj);
			if (tube->GetType() == LONG_TUBE)
			{
				if (x > tube->GetX() - 7.0f && x < tube->GetX() + 7.0f)
					isAllowToUseTube = true;
				else
					isAllowToUseTube = false;

				vy = 0;
				if (e->ny < 0)
				{
					isOnPlatform = true;
					isLanding = false;
					CountJumpOnEnemies = 0;
					start_y = y + MARIO_BIG_BBOX_HEIGHT / 2;
				}
			}
			else
			{
				vy = 0;
				if (e->ny < 0)
				{
					isOnPlatform = true;
					isLanding = false;
					CountJumpOnEnemies = 0;
				}
			}
		}
		else if (dynamic_cast<CPlatform*>(e->obj))
		{
			CPlatform* plat = dynamic_cast<CPlatform*>(e->obj);
			if (plat->GetType() == PLATFORM_UDW_TUBE)
			{
				if (x > plat->GetX() + 5.5f && x < plat->GetX() + 15.0f)
					isAllowToUseTube = true;
				else
					isAllowToUseTube = false;

				if (e->ny > 0 && isAllowToUseTube && isComboUpAndS)
				{
					start_y = y - MARIO_BIG_BBOX_HEIGHT / 2;
					isTravelUp = true;
					SetState(MARIO_STATE_TRAVELLING);
				}
			}
			else
			{
				vy = 0;
				if (e->ny < 0)
				{
					isOnPlatform = true;
					isLanding = false;
					CountJumpOnEnemies = 0;
				}
			}
		}
		else
		{
			vy = 0;
			if (e->ny < 0)
			{
				isOnPlatform = true;
				isLanding = false;
				CountJumpOnEnemies = 0;
			}
		}
	}
	else if (e->nx != 0 && e->obj->IsBlocking())
	{
		vx = 0;
	}
}

void CMario::OnCollisionWithNonBlockingObjects(LPCOLLISIONEVENT e)
{
	if (dynamic_cast<CColorPlatform*>(e->obj))
		OnCollisionWithColorPlatform(e);
	if (dynamic_cast<CGoomba*>(e->obj))
		OnCollisionWithGoomba(e);
	if (dynamic_cast<CKoopa*>(e->obj))
		OnCollisionWithKoopa(e);
	if (dynamic_cast<CQuestionBrick*>(e->obj) && e->obj->GetState() != QBRICK_STATE_HITTED)
		OnCollisionWithQuesBrick(e);
	if (dynamic_cast<CMushroom*>(e->obj))
		OnCollisionWithMushroom(e);
	if (dynamic_cast<CLeaf*>(e->obj))
		OnCollisionWithLeaf(e);
	if (dynamic_cast<CFlower*>(e->obj))
		OnCollisionWithFlower(e);
	if (dynamic_cast<CFireBullet*>(e->obj))
		OnCollisionWithFireBullet(e);
	if (dynamic_cast<CCoin*>(e->obj))
		OnCollisionWithCoin(e);
	if (dynamic_cast<CSwitch*>(e->obj))
		OnCollisionWithSwitch(e);
	if (dynamic_cast<CCard*>(e->obj))
		OnCollisionWithCard(e);
}

void CMario::OnCollisionWithColorPlatform(LPCOLLISIONEVENT e)
{
	if (e->ny < 0)
	{
		if (isEndGame)
		{
			CColorPlatform* cl_pf = dynamic_cast<CColorPlatform*>(e->obj);
			HandleCollisionWithColorPlatform(e, cl_pf);
			CountJumpOnEnemies = 0;
			isOnPlatform = true;
			isLanding = false;
			SetState(MARIO_STATE_WALKING_RIGHT);
			return;
		}
		CColorPlatform* cl_pf = dynamic_cast<CColorPlatform*>(e->obj);
		HandleCollisionWithColorPlatform(e, cl_pf);
		CountJumpOnEnemies = 0;
		isOnPlatform = true;
		isLanding = false;
	}
}

void CMario::HandleCollisionWithColorPlatform(LPCOLLISIONEVENT e, CColorPlatform* color_platf)
{
	if (this->level != MARIO_LEVEL_SMALL)
	{
		if (!isSitting)
		{
			if (this->y + MARIO_BIG_BBOX_HEIGHT / 2 + color_platf->GetCellHeight() / 2 > color_platf->GetY())
			{
				this->y = color_platf->GetY() - color_platf->GetCellHeight() / 2 - MARIO_BIG_BBOX_HEIGHT / 2;
				vy = 0;
			}
		}
		else
		{
			if (this->y + MARIO_BIG_BBOX_HEIGHT / 2 + 3.5 > color_platf->GetY())
			{
				this->y = color_platf->GetY() - MARIO_BIG_BBOX_HEIGHT / 2 - 3.5f;
				vy = 0;
			}
		}
	}
	else
	{
		if (this->y + MARIO_SMALL_BBOX_HEIGHT / 2 + color_platf->GetCellHeight() / 2 > color_platf->GetY())
		{
			this->y = color_platf->GetY() - color_platf->GetCellHeight() / 2 - MARIO_SMALL_BBOX_HEIGHT / 2;
			vy = 0;
		}
	}
}

void CMario::OnCollisionWithGoomba(LPCOLLISIONEVENT e)
{
	CGoomba* goomba = dynamic_cast<CGoomba*>(e->obj);
	if (e->ny < 0)
		HandleCollisionUpperDirectionWithGoomba(goomba);
	else
		HandleCollisionOtherDirectionWithGoomba(e, goomba);
}

void CMario::HandleCollisionUpperDirectionWithGoomba(CGoomba* goomba)
{
	if (goomba->GetState() != GOOMBA_STATE_DIE && goomba->GetState() != GOOMBA_STATE_DIE_REVERSE)
	{
		if (goomba->GetType() == PARA_GOOMBA && goomba->GetLevel() == PARA_GOOMBA_LEVEL_HAS_WINGS)
		{
			goomba->SetLevel(PARA_GOOMBA_LEVEL_NO_WINGS);
			CountJumpOnEnemies++;
			SpawnScore(goomba, 0, 0);
			vy = -MARIO_JUMP_DEFLECT_SPEED;
		}
		else if (goomba->GetType() == PARA_GOOMBA && goomba->GetLevel() == PARA_GOOMBA_LEVEL_NO_WINGS)
		{
			goomba->SetState(GOOMBA_STATE_DIE);
			CountJumpOnEnemies++;
			SpawnScore(goomba, 0, 0);
			vy = -MARIO_JUMP_DEFLECT_SPEED;
		}
		else
		{
			goomba->SetState(GOOMBA_STATE_DIE);
			CountJumpOnEnemies++;
			SpawnScore(goomba, 0, 0);
			vy = -MARIO_JUMP_DEFLECT_SPEED;
		}
	}
}

void CMario::HandleCollisionOtherDirectionWithGoomba(LPCOLLISIONEVENT e, CGoomba* goomba)
{
	if (untouchable == 0)
	{
		if (goomba->GetState() != GOOMBA_STATE_DIE && goomba->GetState() != GOOMBA_STATE_DIE_REVERSE)
		{
			if (isHolding && e->nx != this->nx)
			{
				isHolding = false;
				goomba->SetState(GOOMBA_STATE_DIE_REVERSE);
				SpawnScore(goomba, 0, 0);
				ghost_koopa->SetBeingHeld(false);
				isHolding = false;
				ghost_koopa->SetState(KOOPA_STATE_DIE);
				if (e->nx > 0)
				{
					ghost_koopa->SetSpeed(0.01f, -0.031f);
				}
				else
				{
					ghost_koopa->SetSpeed(-0.01f, -0.031f);
				}
				this->SetState(MARIO_STATE_IDLE);
			}
			else
			{
				if (level > MARIO_LEVEL_BIG)
				{
					this->isEvolveBackward = true;
					this->SetState(MARIO_STATE_EVOLVING);
					SpawnEffect(e, this, EFF_COL_TYPE_SMOKE_EVOLVE);
					StartUntouchable();
				}
				else if (level > MARIO_LEVEL_SMALL)
				{
					this->isEvolveBackward = true;
					this->SetState(MARIO_STATE_EVOLVING);
					StartUntouchable();
				}
				else
					SetState(MARIO_STATE_DIE);
			}
		}
	}
}

void CMario::OnCollisionWithCoin(LPCOLLISIONEVENT e)
{
	e->obj->Delete();
	if (CDataBindings::GetInstance()->coin == 99)
	{
		CDataBindings::GetInstance()->coin = 0;
		CDataBindings::GetInstance()->HP++;
	}
	else
		CDataBindings::GetInstance()->coin++;
	CDataBindings::GetInstance()->points += 50;
}

void CMario::OnCollisionWithKoopa(LPCOLLISIONEVENT e)
{
	CKoopa* koopa = dynamic_cast<CKoopa*>(e->obj);
	if (e->ny < 0)
		HandleCollisionUpperDirectionWithKoopa(koopa);
	else
		HandleCollisionOtherDirectionWithKoopa(e, koopa);
}

void CMario::HandleCollisionUpperDirectionWithKoopa(CKoopa* koopa)
{
	if (koopa->GetState() != KOOPA_STATE_DIE)
	{
		if (koopa->GetType() == GREEN_FLYING_KOOPA)
		{
			koopa->SetType(GREEN_KOOPA);
			koopa->SetState(KOOPA_STATE_WALKING);
			CountJumpOnEnemies++;
			SpawnScore(koopa, 0, 0);
			vy = -MARIO_JUMP_DEFLECT_SPEED;
		}
		else
		{
			if (koopa->GetState() == KOOPA_STATE_SLIP)
			{
				koopa->SetState(KOOPA_STATE_SLEEP);
				CountJumpOnEnemies++;
				SpawnScore(koopa, 0, 0);
				vy = -MARIO_JUMP_DEFLECT_SPEED;
			}
			else if (koopa->GetState() == KOOPA_STATE_SLIP_REVERSE)
			{
				koopa->SetState(KOOPA_STATE_SLEEP_REVERSE_SPECIAL);
				CountJumpOnEnemies++;
				SpawnScore(koopa, 0, 0);
				vy = -MARIO_JUMP_DEFLECT_SPEED;
			}
			else if (koopa->GetState() == KOOPA_STATE_SLEEP)
			{
				CountJumpOnEnemies++;
				SpawnScore(koopa, 0, 0);
				koopa->SetState(KOOPA_STATE_SLIP);
			}
			else if (koopa->GetState() == KOOPA_STATE_SLEEP_REVERSE
				|| koopa->GetState() == KOOPA_STATE_SLEEP_REVERSE_SPECIAL
				|| koopa->GetState() == KOOPA_STATE_REBORN_REVERSE)
			{
				if (this->nx > 0)
				{
					koopa->SetState(KOOPA_STATE_SLIP_REVERSE);
				}
				else if (this->nx < 0)
				{
					koopa->SetState(KOOPA_STATE_SLIP_REVERSE);
				}
			}
			else
			{
				koopa->SetState(KOOPA_STATE_SLEEP);
				CountJumpOnEnemies++;
				SpawnScore(koopa, 0, 0);
				vy = -MARIO_JUMP_DEFLECT_SPEED;
			}
		}
	}
}

void CMario::HandleCollisionOtherDirectionWithKoopa(LPCOLLISIONEVENT e, CKoopa* koopa)
{
	if (untouchable == 0)
	{
		if (koopa->GetState() != KOOPA_STATE_DIE)
		{
			if (isAllowToHoldKoopa && KoopaStateThatAllowToHold(koopa))
			{
				this->SetState(MARIO_STATE_HOLDING);
				this->isHolding = true;
				ghost_koopa = koopa;
				if (koopa->GetState() == KOOPA_STATE_SLEEP || koopa->GetState() == KOOPA_STATE_REBORN)
					koopa->SetState(KOOPA_STATE_BEING_HELD);
				else if (koopa->GetState() == KOOPA_STATE_SLEEP_REVERSE || koopa->GetState() == KOOPA_STATE_REBORN_REVERSE
					|| koopa->GetState() == KOOPA_STATE_SLEEP_REVERSE_SPECIAL)
					koopa->SetState(KOOPA_STATE_BEING_HELD_REVERSE);
				if (nx > 0)
				{
					if (level > MARIO_LEVEL_SMALL)
						koopa->SetPosition(this->x + 11.5f, this->y + 1.5f);
					else
						koopa->SetPosition(this->x + 11.5f, this->y - 1.5f);
				}
				else
				{
					if (level > MARIO_LEVEL_SMALL)
						koopa->SetPosition(this->x - 11.5f, this->y + 1.5f);
					else
						koopa->SetPosition(this->x - 11.5f, this->y - 1.5f);
				}
			}
			else if (isHolding && e->nx != this->nx)
			{
				koopa->SetState(KOOPA_STATE_DIE);
				SpawnScore(koopa, 0, 0);
				ghost_koopa->SetState(KOOPA_STATE_DIE);
				ghost_koopa->Delete();
				this->SetState(MARIO_STATE_IDLE);
				isHolding = false;
			}
			else
			{
				if (koopa->GetState() == KOOPA_STATE_WALKING ||
					koopa->GetState() == KOOPA_STATE_SLIP ||
					koopa->GetState() == KOOPA_STATE_SLIP_REVERSE ||
					koopa->GetState() == KOOPA_STATE_JUMPING)
				{
					if (level > MARIO_LEVEL_BIG)
					{
						this->isEvolveBackward = true;
						this->SetState(MARIO_STATE_EVOLVING);
						SpawnEffect(e, this, EFF_COL_TYPE_SMOKE_EVOLVE);
						StartUntouchable();
					}
					else if (level > MARIO_LEVEL_SMALL)
					{
						this->isEvolveBackward = true;
						isHolding = false;
						this->SetState(MARIO_STATE_EVOLVING);
						StartUntouchable();
					}
					else
						SetState(MARIO_STATE_DIE);
				}
				else if (koopa->GetState() == KOOPA_STATE_SLEEP_REVERSE
					|| koopa->GetState() == KOOPA_STATE_REBORN_REVERSE
					|| koopa->GetState() == KOOPA_STATE_SLEEP_REVERSE_SPECIAL)
				{
					if (nx > 0)
						this->SetState(MARIO_STATE_KICKING_RIGHT);
					else
						this->SetState(MARIO_STATE_KICKING_LEFT);
					koopa->SetState(KOOPA_STATE_SLIP_REVERSE);
				}
				else
				{
					if (nx > 0)
						this->SetState(MARIO_STATE_KICKING_RIGHT);
					else
						this->SetState(MARIO_STATE_KICKING_LEFT);
					koopa->SetState(KOOPA_STATE_SLIP);
				}
			}
		}
	}
}

void CMario::OnCollisionWithQuesBrick(LPCOLLISIONEVENT e)
{
	CQuestionBrick* qb = dynamic_cast<CQuestionBrick*>(e->obj);

	if (e->ny == 1)
		qb->SetState(QBRICK_STATE_HITTED);
}

void CMario::OnCollisionWithMushroom(LPCOLLISIONEVENT e)
{
	CMushroom* mr = dynamic_cast<CMushroom*>(e->obj);
	if (mr->GetType() == RED_MUSHROOM)
	{
		if (mr->GetState() != MUSHROOM_STATE_IN_THE_BRICK)
		{
			SpawnScore(mr, 0, 0);
			mr->Delete();
			y -= (MARIO_BIG_BBOX_HEIGHT - MARIO_SMALL_BBOX_HEIGHT) / 2;
			this->isEvolveForward = true;
			this->SetState(MARIO_STATE_EVOLVING);
			isAteItem = true;
		}
	}
	else
	{
		if (mr->GetState() != MUSHROOM_STATE_IN_THE_BRICK)
		{
			CDataBindings::GetInstance()->HP++;
			SpawnScore(mr, 0, 0);
			mr->Delete();
		}
	}
}

void CMario::OnCollisionWithLeaf(LPCOLLISIONEVENT e)
{
	CLeaf* leaf = dynamic_cast<CLeaf*>(e->obj);
	if (this->level == MARIO_LEVEL_SMALL)
	{
		this->isEvolveForward = true;
		this->SetState(MARIO_STATE_EVOLVING);
	}
	else if (this->level == MARIO_LEVEL_BIG)
	{
		this->isEvolveForward = true;
		this->SetState(MARIO_STATE_EVOLVING);
		SpawnEffect(e, leaf, EFF_COL_TYPE_SMOKE_EVOLVE);
	}
	SpawnScore(leaf, 0, 0);
	leaf->Delete();
}

void CMario::OnCollisionWithFlower(LPCOLLISIONEVENT e)
{
	if (!untouchable)
	{
		if (isHolding && e->nx != this->nx)
		{
			e->obj->SetState(FLOWER_STATE_DIE);
			SpawnScore(e->obj, 0, 0);
			ghost_koopa->SetBeingHeld(false);
			isHolding = false;
			ghost_koopa->SetState(KOOPA_STATE_DIE);
			if (e->nx > 0)
			{
				ghost_koopa->SetSpeed(0.01f, -0.031f);
			}
			else
			{
				ghost_koopa->SetSpeed(-0.01f, -0.031f);
			}
			this->SetState(MARIO_STATE_IDLE);
		}
		else if (level > MARIO_LEVEL_BIG)
		{
			this->isEvolveBackward = true;
			this->SetState(MARIO_STATE_EVOLVING);
			SpawnEffect(e, this, EFF_COL_TYPE_SMOKE_EVOLVE);
			StartUntouchable();
		}
		else if (level > MARIO_LEVEL_SMALL)
		{
			this->isEvolveBackward = true;
			this->SetState(MARIO_STATE_EVOLVING);
			StartUntouchable();
		}
		else
			SetState(MARIO_STATE_DIE);
	}
}

void CMario::OnCollisionWithFireBullet(LPCOLLISIONEVENT e)
{
	if (!untouchable)
	{
		if (level > MARIO_LEVEL_BIG)
		{
			this->isEvolveBackward = true;
			this->SetState(MARIO_STATE_EVOLVING);
			SpawnEffect(e, this, EFF_COL_TYPE_SMOKE_EVOLVE);
			StartUntouchable();
		}
		else if (level > MARIO_LEVEL_SMALL)
		{
			this->isEvolveBackward = true;
			this->SetState(MARIO_STATE_EVOLVING);
			StartUntouchable();
		}
		else
			SetState(MARIO_STATE_DIE);
	}
}

void CMario::OnCollisionWithSwitch(LPCOLLISIONEVENT e)
{
	if (e->ny < 0)
		if (e->obj->GetState() == SWITCH_STATE_NORMAL)
		{
			e->obj->SetState(SWITCH_STATE_HITTED);
			this->isHitSwitch = true;
			Shaking = true;
			shaking_start = GetTickCount64();
		}
}

void CMario::OnCollisionWithCard(LPCOLLISIONEVENT e)
{
	if (HasCollectCard) return;

	CCard* card = dynamic_cast<CCard*>(e->obj);
	CDataBindings::GetInstance()->TypeOfCardCollected = card->GetType();
	HasCollectCard = true;
	if (CDataBindings::GetInstance()->TypeOfCardCollected == CARD_STATE_MUSHROOM)
		CDataBindings::GetInstance()->points += 1350;
	else if (CDataBindings::GetInstance()->TypeOfCardCollected == CARD_STATE_STAR)
		CDataBindings::GetInstance()->points += 1450;
	else
		CDataBindings::GetInstance()->points += 1500;
	e->obj->SetState(CARD_STATE_BE_COLLECTED);
	isEndGame = true;
	CEffectScore* eff = new CEffectScore(COURSE_CLEAR_X, COURSE_CLEAR_Y, 0, COURSE_CLEAR_TEXT);
	CPlayScene* current_scene = (CPlayScene*)CGame::GetInstance()->GetCurrentScene();
	current_scene->AddObjectToScene(eff);
	this->SetState(MARIO_STATE_END_GAME);
}

void CMario::HandleReleaseKoopa()
{
	ghost_koopa->SetBeingHeld(false);
	isHolding = false;

	if (nx < 0)
		this->SetState(MARIO_STATE_KICKING_LEFT);
	else
		this->SetState(MARIO_STATE_KICKING_RIGHT);

	if (ghost_koopa->GetState() == KOOPA_STATE_BEING_HELD || ghost_koopa->GetState() == KOOPA_STATE_REBORN)
		ghost_koopa->SetState(KOOPA_STATE_SLIP);
	else if (ghost_koopa->GetState() == KOOPA_STATE_BEING_HELD_REVERSE || ghost_koopa->GetState() == KOOPA_STATE_REBORN_REVERSE)
		ghost_koopa->SetState(KOOPA_STATE_SLIP_REVERSE);

	ghost_koopa = NULL;
}
