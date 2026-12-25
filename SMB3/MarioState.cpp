#include "Mario.h"
#include "Camera.h"
#include "DataBinding.h"

BOOLEAN CMario::CanJump()
{
	if (isSitting) return false;
	if (this->state == MARIO_STATE_DIE
		|| this->state == MARIO_STATE_END_GAME
		|| (this->state == MARIO_STATE_TRAVELLING && isTravelling))
		return false;

	if (isOnPlatform) return true;
	if (!isJumping && vy >= 0.0f && lastOnPlatformTime > 0
		&& (GetTickCount64() - lastOnPlatformTime <= MARIO_COYOTE_TIME))
		return true;

	return false;
}

void CMario::RequestJump()
{
	if (CanJump())
	{
		TriggerJump();
		hasJumpBuffer = false;
	}
	else
	{
		hasJumpBuffer = true;
		jumpBufferStart = GetTickCount64();
	}
}

void CMario::TriggerJump()
{
	if (!CanJump()) return;

	float speed = abs(vx);
	if (isAtMaxSpeed || speed >= 0.20f)
		vy = -MARIO_JUMP_SPEED_SPRINT;
	else if (speed >= 0.15f)
		vy = -MARIO_JUMP_SPEED_RUN;
	else if (speed >= 0.10f)
		vy = -MARIO_JUMP_SPEED_WALK;
	else
		vy = -MARIO_JUMP_SPEED_STAND;

	isJumping = true;
	isLanding = false;
	isOnPlatform = false;
	lastOnPlatformTime = 0;
}

void CMario::SetState(int state)
{
	// DIE is the end state, cannot be changed! 
	//Block thì phải cả 2 ĐK state đang Travel và isTraveling thì mới đúng
	//Đây là 3 State bất khả xâm phạm 0 cho ng chơi tác động vào nữa
	if (this->state == MARIO_STATE_DIE 
		|| this->state == MARIO_STATE_END_GAME 
		||this->state == MARIO_STATE_TRAVELLING && isTravelling) 
		return;

	switch (state)
	{
	case MARIO_STATE_RUNNING_RIGHT:
		if (isSitting) break;
		maxVx = MARIO_RUNNING_MAX_SPEED;
		ax = MARIO_ACCEL_RUN_X;
		nx = 1;
		isRunning = true;
		break;

	case MARIO_STATE_RUNNING_AT_MAX_SPEED_RIGHT: //Ở state này thì mới cho bay
		if (isSitting) break;
		isAtMaxSpeed = true;
		ax = MARIO_ACCEL_RUN_X;
		if (this->level == MARIO_LEVEL_RACOON && SpeedBar == 7)
			canFly = true;
		isRunning = true;
		break;

	case MARIO_STATE_RUNNING_LEFT:
		if (isSitting) break;
		maxVx = -MARIO_RUNNING_MAX_SPEED;
		ax = -MARIO_ACCEL_RUN_X;
		nx = -1;
		isRunning = true;
		break;

	case MARIO_STATE_RUNNING_AT_MAX_SPEED_LEFT:
		if (isSitting) break;
		isAtMaxSpeed = true;
		ax = -MARIO_ACCEL_RUN_X;
		if (this->level == MARIO_LEVEL_RACOON && SpeedBar == 7)
			canFly = true;
		isRunning = true;
		break;

	case MARIO_STATE_WALKING_RIGHT:
		if (isSitting) break;
		if (!isEndGame)
		{
			maxVx = MARIO_WALKING_MAX_SPEED;
			ax = MARIO_ACCEL_WALK_X;
		}
		else
			vx = MARIO_WALKING_SPEED;

		nx = 1;
		isWalking = true;
		break;

	case MARIO_STATE_WALKING_LEFT:
		if (isSitting) break;
		maxVx = -MARIO_WALKING_MAX_SPEED;
		ax = -MARIO_ACCEL_WALK_X;
		nx = -1;
		isWalking = true;
		break;

	case MARIO_STATE_KICKING_RIGHT:
		if (isSitting) break;
		isKicking = true;
		kick_start = GetTickCount64(); //Tính từ khi chạy ctrinh tới bây giờ
		break;

	case MARIO_STATE_KICKING_LEFT:
		if (isSitting) break;
		isKicking = true;
		kick_start = GetTickCount64();
		break;

	case MARIO_STATE_JUMPING:
	case MARIO_STATE_JUMP_AT_MAX_SPEED:
		TriggerJump();
		break;

	case MARIO_RACOON_STATE_LANDING:
	{
		isLanding = true;
		isJumping = false;
		isFlying = false;
		glide_start = GetTickCount64();
		if (vy > MARIO_RACOON_GLIDE_SPEED)
			vy = MARIO_RACOON_GLIDE_SPEED;
		break;
	}

	case MARIO_RACOON_STATE_FLYING:
	{
		if (!isFlying)
		{
			isFlying = true;
			isAtMaxSpeed = true;
			isRunning = false;
			isLanding = false;
			isJumping = false;
			fly_start = GetTickCount64();
			vy = -MARIO_FLYING_SPEED;
		}
		else 
			vy = -MARIO_FLYING_SPEED; //Nếu đang bay thì bơm thêm Vy cho Mario
		break;
	}

	case MARIO_STATE_RELEASE_JUMP: 
		isHoldingJump = false;
		isJumping = false; 
		break;

	case MARIO_STATE_SIT:	//set state ngồi ở Keyboard
		if (!isSitting && isOnPlatform && level != MARIO_LEVEL_SMALL)
		{
			isSitting = true;
			vy = 0.0f;
			y += MARIO_SIT_HEIGHT_ADJUST;
		}
		break;

	case MARIO_STATE_SIT_RELEASE:
		if (isSitting)
		{
			isSitting = false;
			y -= MARIO_SIT_HEIGHT_ADJUST;
		}
		break;

	case MARIO_RACOON_STATE_ATTACK:
	{
		if (isAttacking) break;
		
		attack_start = GetTickCount64();
		isAttacking = true;
		isKicking = false;
		isSitting = false;
	}
	break;

	case MARIO_STATE_IDLE:
		ax = 0.0f;
		isWalking = false;
		isRunning = false;
		isBraking = false;

		break;

	case MARIO_STATE_EVOLVING:
		evolve_start = GetTickCount64();
		isEvolving = true;
		CDataBindings::GetInstance()->IsStopWatch = 1;

		break;

	case MARIO_STATE_HOLDING:
		//nothing special
		break;

	case MARIO_STATE_TRAVELLING:
		isTravelling = true;
		ay = 0;

		if (isTravelDown)
			vy = MARIO_TRAVELLING_SPEED;
		else if (isTravelUp)
			vy = -MARIO_TRAVELLING_SPEED;

		break;

	case MARIO_STATE_DIE:
		vx = 0;
		ax = 0;
		CDataBindings::GetInstance()->HP--;
		CDataBindings::GetInstance()->IsStopWatch = 1;
		//tắt 2 thằng này để có thể chết đứng mà 0 bị rơi 
		vy = 0;  
		ay = 0;
		isDieIdle = true; //bắt đầu chết đứng
		die_idle_start = GetTickCount64();

		//Code Below Neccessary? -> I Found it Yes AND YES IT IS!!! :))
		CCamera::GetInstance()->SetTargetToFollow(nullptr);

		break;

	case MARIO_STATE_END_GAME:
		vx = 0.11f;
		ax =0;
		vy = 0.0f;
		nx = 1;
		isWalking = true;

		break;
	}

	CGameObject::SetState(state);
}
