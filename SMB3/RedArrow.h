#pragma once
#include "Animations.h"

#define ID_ANI_RED_ARROW	100003

class CRedArrow
{
	float x, y;
	int level; // 0 = Continue / 1-Player, 1 = End / 2-Player
public:
	static CRedArrow* __RedArrowInstance;
	static CRedArrow* GetInstance();
	CRedArrow(float x, float y)
	{
		this->x = x;
		this->y = y;
		this->level = 0;
	};
	int GetLevel() { return this->level; }
	void SetLevel(int para);
	void Update();
	void Render();
};
