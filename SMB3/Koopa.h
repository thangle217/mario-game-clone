#pragma once

#include "GameObject.h"
#include "ColorPlatform.h"
#include "Head.h"
#include "Goomba.h"

#pragma region KOOPA_TYPE

#define GREEN_KOOPA 1
#define GREEN_FLYING_KOOPA 2
#define RED_KOOPA 3

#pragma endregion

#define KOOPA_GRAVITY 0.001f
#define KOOPA_STEP_ON_GRAVITY 0.001f
#define KOOPA_WALKING_SPEED 0.018f
#define KOOPA_SLIPPING_SPEED 0.15f
#define KOOPA_JUMP_SPEED 0.31f
#define KOOPA_KNOCK_OFF_VELO_X 0.1f
#define KOOPA_KNOCK_OFF_FACTOR_X 1.15f
#define KOOPA_KNOCK_OFF_FACTOR_Y 0.3f

#define KOOPA_BBOX_WIDTH 18
#define KOOPA_BBOX_HEIGHT 23
#define KOOPA_IN_SHELL_BBOX_HEIGHT 15

#define KOOPA_DIE_TIMEOUT 500
#define KOOPA_SLEEP_TIMEOUT 4500
#define KOOPA_REBORN_TIMEOUT 2500
#define KOOPA_KNOCK_OFF_TIMEOUT 500

#define KOOPA_STATE_WALKING 1000
#define KOOPA_STATE_SLEEP 2000
#define KOOPA_STATE_SLEEP_REVERSE 2050
#define KOOPA_STATE_SLEEP_REVERSE_SPECIAL 2077
#define KOOPA_STATE_SLIP 2100
#define KOOPA_STATE_SLIP_REVERSE 2150
#define KOOPA_STATE_DIE 2200
#define KOOPA_STATE_REBORN 2250
#define KOOPA_STATE_REBORN_REVERSE 2300
#define KOOPA_STATE_JUMPING 2350
#define KOOPA_STATE_BEING_HELD 2400
#define KOOPA_STATE_BEING_HELD_REVERSE 2450
#define KOOPA_STATE_BOUNCING 2500

#define ID_ANI_KOOPA_WALKING_LEFT 50000
#define ID_ANI_KOOPA_WALKING_RIGHT 50500
#define ID_ANI_KOOPA_SLEEPING 50005
#define ID_ANI_KOOPA_SLEEPING_REVERSE 50010
#define ID_ANI_KOOPA_SLIPPING 50015
#define ID_ANI_KOOPA_SLIPPING_REVERSE 50020
#define ID_ANI_KOOPA_DIE 50025
#define ID_ANI_KOOPA_REBORN 50030
#define ID_ANI_KOOPA_REBORN_REVERSE 50035
#define ID_ANI_KOOPA_JUMPING_LEFT 60000
#define ID_ANI_KOOPA_JUMPING_RIGHT 60500
#define ID_ANI_BLACK_KOOPA_SHELL 39100
#define ID_ANI_BLACK_KOOPA_DIE 39200

#define ID_ANI_RED_KOOPA_WALKING_LEFT 52000
#define ID_ANI_RED_KOOPA_WALKING_RIGHT 52500
#define ID_ANI_RED_KOOPA_SLEEPING 52005
#define ID_ANI_RED_KOOPA_SLEEPING_REVERSE 52010
#define ID_ANI_RED_KOOPA_SLIPPING 52015
#define ID_ANI_RED_KOOPA_SLIPPING_REVERSE 52020
#define ID_ANI_RED_KOOPA_DIE 52025
#define ID_ANI_RED_KOOPA_REBORN 52030
#define ID_ANI_RED_KOOPA_REBORN_REVERSE 52035

/*
 * Koopa enemy supporting green, red (edge-detecting via CHead), flying, and shell states.
 */
class CKoopa : public CGameObject
{
protected:
	int type;
	int isGreen, isBlack;
	int countBounce;
	int nxNPC;

	float ax;
	float ay;

	ULONGLONG die_start;
	ULONGLONG sleep_start;
	ULONGLONG reborn_start;
	ULONGLONG knock_off_start;
	BOOLEAN isOnPlatform;
	BOOLEAN enableToChangeVx;
	CHead* ghost_head;
	BOOLEAN isBeingHeld;
	BOOLEAN isInitialized;

	void GetBoundingBox(float& left, float& top, float& right, float& bottom);
	void Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects);
	void Render();

	int IsCollidable()
	{
		return state != KOOPA_STATE_DIE;
	}

	int IsBlocking() { return 0; }
	int KillCount;

	void OnNoCollision(DWORD dt);
	void OnCollisionWith(LPCOLLISIONEVENT e);
	void KindOfCollisionWith(LPCOLLISIONEVENT e);
	void OnCollisionWithGoomba(LPCOLLISIONEVENT e);
	void OnCollisionWithKoopa(LPCOLLISIONEVENT e);
	void OnCollisionWithQuesBrick(LPCOLLISIONEVENT e);
	void OnCollisionWithFlower(LPCOLLISIONEVENT e);
	void UpdateKoopaState();
	void HandleCollisionWithBlockingObjects(LPCOLLISIONEVENT e);
	void HandleCollisionWithColorPlatform(LPCOLLISIONEVENT e, CColorPlatform* color_platf);
	void AdjustPositionOnColorPlatform(CColorPlatform* color_platf);

	int GetAniIdGreenKoopa();
	int GetAniIdFlyingKoopa();
	int GetAniIdRedKoopa();

public:
	CKoopa(float x, float y, int type);
	CKoopa(float x, float y, int isGreen, int isBlack);
	virtual void SetState(int state);
	int GetType() { return type; }
	void SetType(int para) { this->type = para; }
	CHead* GetHead() { return this->ghost_head; }
	void SetBeingHeld(BOOLEAN para) { this->isBeingHeld = para; }
	int StateThatEnableToRelease();
	int ConditionsThatEnableToKillAllies();
	void SetNxNPC(int nx) { this->nxNPC = nx; }
	void SetVx(float vx) { this->vx = vx; }
};
