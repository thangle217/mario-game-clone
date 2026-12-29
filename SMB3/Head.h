#pragma once

#include "GhostObject.h"
#include "ColorPlatform.h"

#define HEAD_BBOX_WIDTH 14
#define HEAD_BBOX_HEIGHT 14

#define HEAD_STATE_MOVE 0
#define HEAD_STATE_IDLE 1

#define FALL_ZONE 7.0f

/*
 * Invisible leading probe used by Red Koopa to detect platform edges and turn around.
 */
class CHead : public CGhostObject
{
	float ay;

public:
	CHead(float x, float y, float koopa_vx, float koopa_grav) : CGhostObject(x, y)
	{
		this->x = x;
		this->y = y;
		this->vx = koopa_vx;
		this->vy = 0;
		this->ay = koopa_grav;
	}

	void Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects);
	void Render();
	void GetBoundingBox(float& left, float& top, float& right, float& bottom);
	void OnNoCollision(DWORD dt);
	void OnCollisionWith(LPCOLLISIONEVENT e);
	void HandleCollisionWithBlockingObjects(LPCOLLISIONEVENT e);
	void HandleCollisionWithColorPlatform(LPCOLLISIONEVENT e, CColorPlatform* color_platf);
	void SetState(int state);
	float GetVy() { return this->vy; }
};
