#include "Animation.h"
#include "debug.h"

void CAnimation::Add(int spriteId, DWORD time)
{
	int t = time;
	if (time == 0) t = this->defaultTime;

	LPSPRITE sprite = CSprites::GetInstance()->Get(spriteId);
	if (sprite == NULL)
		DebugOut(L"[ERROR] Sprite ID %d not found!\n", spriteId);

	LPANIMATION_FRAME frame = new CAnimationFrame(sprite, t);

	frames.push_back(frame);
}

void CAnimation::Render(float x, float y, BOOLEAN affectBySW)
{
	if (frames.empty()) return;

	if (affectBySW)
	{
		ULONGLONG now = GetTickCount64();

		if (currentFrame == -1)
		{
			currentFrame = 0;
			lastFrameTime = now;
		}
		else
		{
			DWORD t = frames[currentFrame]->GetTime();
			if (now - lastFrameTime > t)
			{
				// TODO (Day 3 - DataBinding): pause frame advance when CDataBindings::GetInstance()->IsStopWatch || HP < 0
				currentFrame++;
				lastFrameTime = now;
				if (currentFrame == frames.size()) currentFrame = 0;
			}
		}
	}
	else
	{
		ULONGLONG now = GetTickCount64();

		if (currentFrame == -1)
		{
			currentFrame = 0;
			lastFrameTime = now;
		}
		else
		{
			DWORD t = frames[currentFrame]->GetTime();
			if (now - lastFrameTime > t)
			{
				currentFrame++;
				lastFrameTime = now;
				if (currentFrame == frames.size()) currentFrame = 0;
			}
		}
	}

	LPSPRITE sprite = frames[currentFrame]->GetSprite();
	if (sprite != NULL)
		sprite->Draw(x, y);
}
