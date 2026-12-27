#pragma once

#include "GameObject.h"

/*
 * Base class for invisible sensor/hitbox objects (e.g. Red Koopa edge probe, Racoon tail).
 */
class CGhostObject : public CGameObject
{
public:
	CGhostObject(float x, float y) : CGameObject(x, y) {}

	int IsBlocking() { return 0; }
	int IsCollidable() { return 1; }
};
