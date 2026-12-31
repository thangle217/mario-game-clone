#pragma once
#include "GameObject.h"
#include "Animations.h"
#include "DataBinding.h"

#define ID_GRASS	3150
#define ID_HELP		3151

#define DRAW_TIME	250

class CGrass : public CGameObject
{
	int isHelp; // Shared class for animated grass and blinking HELP sign on World Map
	BOOLEAN untouch_0;
	BOOLEAN untouch_1;
	ULONGLONG untouch_draw_0;
	ULONGLONG untouch_draw_1;

public:
	CGrass(float x, float y, int isHelp) : CGameObject(x, y)
	{
		this->isHelp = isHelp;
		untouch_0 = 0;
		untouch_draw_0 = 0;
		untouch_draw_1 = 0;

		if (isHelp)
		{
			untouch_1 = 1;
			untouch_draw_1 = GetTickCount64();
		}
		else
		{
			untouch_1 = 0;
		}
	}

	void Render()
	{
		HandleHelpDrawState();

		if (untouch_0) return;

		CAnimations* animations = CAnimations::GetInstance();
		if (!isHelp)
		{
			LPANIMATION ani = animations->Get(ID_GRASS);
			if (ani != NULL)
				ani->Render(x, y, true);
		}
		else
		{
			if (CDataBindings::GetInstance()->HP < 0) return;
			LPANIMATION ani = animations->Get(ID_HELP);
			if (ani != NULL)
				ani->Render(x, y, true);
		}
	}

	void GetBoundingBox(float& left, float& top, float& right, float& bottom) {}

	void HandleHelpDrawState()
	{
		if (isHelp && GetTickCount64() - untouch_draw_0 >= DRAW_TIME && untouch_0)
		{
			untouch_0 = 0;
			untouch_1 = 1;
			untouch_draw_0 = 0;
			untouch_draw_1 = GetTickCount64();
		}
		else if (isHelp && GetTickCount64() - untouch_draw_1 >= DRAW_TIME && untouch_1)
		{
			untouch_0 = 1;
			untouch_1 = 0;
			untouch_draw_0 = GetTickCount64();
			untouch_draw_1 = 0;
		}
	}
};
