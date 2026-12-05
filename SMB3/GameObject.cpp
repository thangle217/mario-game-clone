#include <algorithm>

#include "debug.h"
#include "Game.h"
#include "GameObject.h"
#include "Camera.h"

CGameObject::CGameObject()
{
	x = y = 0;
	vx = vy = 0;
	nx = 1;
	state = -1;
	isDeleted = false;
	IsWaitable = 0;
	IsWaiting = 0;
}

void CGameObject::RenderBoundingBox()
{
	// Enabled once CTextures (Graphics pipeline) is merged on Day 2
}

CGameObject::~CGameObject()
{
}
