#pragma once

#include <d3dx10.h>
#include "GameObject.h"

class CCamera
{
	int Width, Height;
	float posX, posY;
	static CCamera* __Instance;
	LPGAMEOBJECT target_follow;
public:
	CCamera()
	{
		this->Width = 0;
		this->Height = 0;
		this->posX = 0;
		this->posY = 0;
		this->target_follow = NULL;
	};
	CCamera(int width, int height);
	~CCamera();
	static CCamera* GetInstance();
	D3DXVECTOR2 GetCamPos();
	void SetCamPos(float x, float y);
	void SetTargetToFollow(LPGAMEOBJECT obj);
	void Update();
	bool isViewable(LPGAMEOBJECT object);
	void SetCamPosX(float x) { this->posX = x; }
	void SetCamPosY(float y) { this->posY = y; }
};
