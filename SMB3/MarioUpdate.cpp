#include "Mario.h"
#include "PlayScene.h"
#include "BlackScreen.h"
#include "DataBinding.h"

void CMario::Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	DWORD physDt = (dt > MARIO_MAX_PHYSICS_DT) ? MARIO_MAX_PHYSICS_DT : dt;
	if (isOnPlatform)
		lastOnPlatformTime = GetTickCount64();

	//DEAD_ZONE
	if (isAtMainWorld && y > 350)
		SetState(MARIO_STATE_DIE);

	if (GetTickCount64() - die_idle_start > 900 && isDieIdle) //Make sure only 1 time
	{
		isDieIdle = false;
		isDieJump = true;
		vy = -MARIO_JUMP_DEFLECT_SPEED;
		ay = MARIO_GRAVITY_NOT_ON_PLATFORM;
		die_idle_start = 0;
		die_time_out = GetTickCount64();
	}
	//If: Lấy Timer ở PlayScene == 0 và ReachEndPos => bấm giờ để tắt màn cũng như chuyển scene
	//Sau đó 
	CPlayScene* play_scene = (CPlayScene*)CGame::GetInstance()->GetCurrentScene();

	if (state == MARIO_STATE_DIE && !isDieIdle || isReachEndPos && play_scene->GetTimer() == 0)
	{
		if (GetTickCount64() - die_time_out > 1500 && isDieJump && !init)
		{
			//tắt Cam chứ 0 thì nó bị lệch xuống dưới
			//Hết chết nhảy -> chuyển scene về WORLD
			isDieJump = false;
			//DebugOut(L"CamX, CamY: %f, %f\n", CCamera::GetInstance()->GetCamPos().x, CCamera::GetInstance()->GetCamPos().y);
			CBlackScreen::GetInstance()->SetState(BLACK_SCR_EFF_STATE_DRAW_FROM_0);
			init = 1;
		}
		else if (state != MARIO_STATE_DIE && !initWaitEnd)
		{
			//prob here
			initWaitEnd = true;
			isWaitEndGame = true;
			wait_end_game = GetTickCount64();
		}

		if (isWaitEndGame && GetTickCount64() - wait_end_game >= 1500)
		{
			isWaitEndGame = false;
			CBlackScreen::GetInstance()->SetState(BLACK_SCR_EFF_STATE_DRAW_FROM_0);
		}

		if (CBlackScreen::GetInstance()->GetAlpha() == 1.0f)
		{
			isAtWorld = 1;
			isAtMainWorld = 0;
			isTrulyDied = true;
			isTrulyEnd = true;
			CDataBindings::GetInstance()->IsStopWatch = 0;
			CGame::GetInstance()->InitiateSwitchScene(ID_WORLD);

			if (isEndGame)
			{
				CDataBindings::GetInstance()->WorldEntrance[CDataBindings::NumEntrancePass].isPassed = 1;
				CDataBindings::NumEntrancePass++;
				CDataBindings::Mario_Level = this->level;
				//End game rồi thì mới tính là pass (Obiviously!)
			}
			return;
		}
	}
	//DebugOut(L"CamX, CamY: %f, %f\n", CCamera::GetInstance()->GetCamPos().x, CCamera::GetInstance()->GetCamPos().y);
	//DebugOutTitle(L"St, atMW, atW: %d, %d, %d", state, isAtMainWorld, isAtWorld);
	//DebugOutTitle(L"waitEnd, InitWait: %d, %d", isWaitEndGame, initWaitEnd);
	//DebugOutTitle(L"CardType: %d", TypeOfCardCollected);
	
	if (isEvolving)
	{
		vx = 0;
		vy = 0;
	}
	else if (state == MARIO_STATE_DIE || state == MARIO_STATE_TRAVELLING || isEndGame)
	{
		if (isEndGame)
			ay = MARIO_GRAVITY_FALL;
		vy += ay * physDt;
		vx += ax * physDt;
	}
	else
	{
		if (hasJumpBuffer)
		{
			if (GetTickCount64() - jumpBufferStart > MARIO_JUMP_BUFFER_TIME)
				hasJumpBuffer = false;
			else if (CanJump())
			{
				TriggerJump();
				hasJumpBuffer = false;
			}
		}
		UpdateSpeedBar(physDt);
		UpdateHorizontalPhysics(physDt);
		UpdateVerticalPhysics(physDt);
	}

	if (isTravelDown)
		HandleTravellingDown();
	else if (isTravelUp)
		HandleTravellingUp();

	if (this->x >= 3000.0f && !isWaitEndGame)
	{
		isReachEndPos = true;
		wait_end_game = GetTickCount64();
		vx = 0;
		vy = 0;
		ay = 0;
		return; //ngưng update
	}

	UpdateTime();
	UpdateMarioState();
	HandleUntouchableDrawState(); //đặt đây thì hợp lý hơn
	isOnPlatform = false;	
	CCollision::GetInstance()->Process(this, physDt, coObjects);
	if (isAttacking && !isInitialized)
	{
		tail = new CTail(x, y, MARIO_BIG_BBOX_WIDTH, nx, vx);
		CPlayScene* current_scene = (CPlayScene*)CGame::GetInstance()->GetCurrentScene();
		current_scene->AddObjectToScene(tail);
		isInitialized = true;
		DebugOut(L"Tail was created successfully!\n");
	}

	if (!isHolding)
		ghost_koopa = NULL;
	//if (ghost_koopa)
		//DebugOutTitle(L"x, y, st: %f, %f, %d", ghost_koopa->GetX(), ghost_koopa->GetY(), ghost_koopa->GetState());
	//DebugOutTitle(L"SpeedBar, prevVx, vx, MS: %d, %f, %f, %d", SpeedBar, prevVx, vx, isAtMaxSpeed);
	//DebugOutTitle(L"st, canfly: %d, %d", state, canFly);
}

void CMario::UpdateMarioState()
{
	if (isOnPlatform && vy >= 0.0f)
		isJumping = false;
}

void CMario::UpdateHorizontalPhysics(DWORD dt)
{
	int effectiveInput = isSitting ? 0 : moveInput;

	float targetMaxSpeed = MARIO_WALKING_MAX_SPEED;
	if (isAtMaxSpeed)
		targetMaxSpeed = MARIO_SPRINT_MAX_SPEED;
	else if (isHoldingRun)
		targetMaxSpeed = MARIO_RUNNING_MAX_SPEED;

	if (isOnPlatform)
	{
		if (effectiveInput != 0)
		{
			nx = effectiveInput;
			if (vx * effectiveInput < -0.001f)
			{
				isBraking = true;
				ax = effectiveInput * MARIO_SKID_DECEL_X;
				vx += ax * dt;
				if ((effectiveInput > 0 && vx > 0.0f) || (effectiveInput < 0 && vx < 0.0f))
				{
					vx = 0.0f;
					isBraking = false;
				}
			}
			else
			{
				isBraking = false;
				float accel = isHoldingRun ? MARIO_ACCEL_RUN_X : MARIO_ACCEL_WALK_X;
				if (abs(vx) <= targetMaxSpeed)
				{
					ax = effectiveInput * accel;
					vx += ax * dt;
					if (abs(vx) > targetMaxSpeed)
						vx = effectiveInput * targetMaxSpeed;
				}
				else
				{
					float decel = MARIO_FRICTION_X * dt;
					if (vx > 0.0f)
					{
						vx -= decel;
						if (vx < targetMaxSpeed) vx = targetMaxSpeed;
					}
					else
					{
						vx += decel;
						if (vx > -targetMaxSpeed) vx = -targetMaxSpeed;
					}
					ax = 0.0f;
				}
			}
		}
		else
		{
			isBraking = false;
			ax = 0.0f;
			float frictionStep = MARIO_FRICTION_X * dt;
			if (abs(vx) <= frictionStep)
				vx = 0.0f;
			else if (vx > 0.0f)
				vx -= frictionStep;
			else
				vx += frictionStep;
		}
	}
	else
	{
		isBraking = false;
		if (effectiveInput != 0)
		{
			nx = effectiveInput;
			ax = effectiveInput * MARIO_ACCEL_AIR_X;
			if (vx * effectiveInput < 0.0f || abs(vx) < targetMaxSpeed)
			{
				vx += ax * dt;
				if (vx * effectiveInput > 0.0f && abs(vx) > targetMaxSpeed)
					vx = effectiveInput * targetMaxSpeed;
			}
		}
		else
		{
			ax = 0.0f;
		}
	}

	maxVx = (nx >= 0) ? targetMaxSpeed : -targetMaxSpeed;
	isWalking = (abs(vx) > 0.001f && !isHoldingRun);
	isRunning = (isHoldingRun && abs(vx) > 0.001f);
}

void CMario::UpdateVerticalPhysics(DWORD dt)
{
	if (isOnPlatform)
		isLanding = false;

	if (isFlying)
	{
		ay = MARIO_GRAVITY_JUMP_HOLD;
		vy += ay * dt;
		if (vy > MARIO_RACOON_GLIDE_SPEED)
			vy = MARIO_RACOON_GLIDE_SPEED;
	}
	else if (isLanding)
	{
		ay = MARIO_GRAVITY_JUMP_HOLD;
		vy += ay * dt;
		if (vy > MARIO_RACOON_GLIDE_SPEED)
			vy = MARIO_RACOON_GLIDE_SPEED;
		if (GetTickCount64() - glide_start >= MARIO_RACOON_GLIDE_TIME)
			isLanding = false;
	}
	else
	{
		ay = (vy < 0.0f && isHoldingJump) ? MARIO_GRAVITY_JUMP_HOLD : MARIO_GRAVITY_FALL;
		vy += ay * dt;
		if (isOnPlatform && vy >= 0.0f && vy < MARIO_GROUND_STICK_VY)
			vy = MARIO_GROUND_STICK_VY;
		if (vy > MARIO_MAX_FALL_SPEED)
			vy = MARIO_MAX_FALL_SPEED;
	}
}

void CMario::HandleUntouchableDrawState()
{
	//when untouchable, there are 2 states of drawing: Draw & NOT draw

	//0 vẽ
	if (untouchable && GetTickCount64() - untouch_draw_0 >= UNTOUCH_DRAW_TIME && untouch_0)
	{
		untouch_0 = 0;
		untouch_1 = 1;
		untouch_draw_0 = 0;
		untouch_draw_1 = GetTickCount64();
	} //vẽ
	else if (untouchable && GetTickCount64() - untouch_draw_1 >= UNTOUCH_DRAW_TIME && untouch_1)
	{
		untouch_0 = 1;
		untouch_1 = 0;
		untouch_draw_0 = GetTickCount64();
		untouch_draw_1 = 0;
	}
}

void CMario::UpdateTime()
{
	// reset untouchable timer if untouchable time has passed
	if (GetTickCount64() - untouchable_start > MARIO_UNTOUCHABLE_TIME)
	{
		untouchable_start = 0;
		untouchable = 0;
	}

	if (GetTickCount64() - shaking_start > SHAKING_TIME)
	{
		shaking_start = 0;
		Shaking = false;
	}

	if (GetTickCount64() - fly_start > FLYING_TIME && isFlying)
	{
		fly_start = 0;
		vy = 0;
		isFlying = false;
		canFly = false;
		isAtMaxSpeed = false; 
		pMeter = 0.0f;
		SpeedBar = 0;
	}

	if (GetTickCount64() - evolve_start >= MARIO_EVOLVE_TIME && isEvolving)
	{
		//Tiến hoá có 2 loại: tiến hoá lên và tiến hoá lùi
		if (isEvolveForward)
		{
			if (this->level == MARIO_LEVEL_SMALL)
				this->SetLevel(MARIO_LEVEL_BIG);
			else
				this->SetLevel(MARIO_LEVEL_RACOON);
		}
		else //Tiến hoá ngược
		{
			if (this->level == MARIO_LEVEL_RACOON)
				this->SetLevel(MARIO_LEVEL_BIG);
			else if (this->level == MARIO_LEVEL_BIG)
				this->SetLevel(MARIO_LEVEL_SMALL);
		}
		isEvolving = false;
		isEvolveForward = false;
		isEvolveBackward = false;
		isAteItem = false;
		evolve_start = 0;
		CDataBindings::GetInstance()->IsStopWatch = 0;
	}

	if (isKicking && GetTickCount64() - kick_start >= MARIO_KICK_TIME)
	{
		isKicking = false;
		kick_start = 0;
	}

	if (isAttacking && GetTickCount64() - attack_start >= MARIO_RACOON_ATTACK_TIME)
	{
		attack_start = 0;
		isAttacking = false;
		isInitialized = false;
		tail->Delete();
		DebugOut(L"Delete Tail Success\n");
	}
}

void CMario::UpdateSpeedBar(DWORD dt)
{
	if (isFlying)
	{
		pMeter = MARIO_PMETER_MAX;
		SpeedBar = 7;
		isAtMaxSpeed = true;
		canFly = true;
		return;
	}

	if (isOnPlatform && isHoldingRun && moveInput != 0 && !isBraking && !isSitting && abs(vx) >= MARIO_PMETER_RUN_THRESHOLD)
	{
		pMeter += MARIO_PMETER_CHARGE_RATE * dt;
		if (pMeter > MARIO_PMETER_MAX)
			pMeter = MARIO_PMETER_MAX;
	}
	else if (!isOnPlatform && isAtMaxSpeed)
	{
		pMeter = MARIO_PMETER_MAX;
	}
	else
	{
		pMeter -= MARIO_PMETER_DECAY_RATE * dt;
		if (pMeter < 0.0f)
			pMeter = 0.0f;
	}

	SpeedBar = (int)pMeter;
	isAtMaxSpeed = (SpeedBar >= 7);
	canFly = (isAtMaxSpeed && level == MARIO_LEVEL_RACOON);
}