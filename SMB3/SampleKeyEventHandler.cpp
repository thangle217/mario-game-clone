#include "SampleKeyEventHandler.h"
#include "debug.h"
#include "Game.h"
#include "Mario.h"
#include "PlayScene.h"

int CKeyEventHandler::wait = 0;

void CSampleKeyHandler::OnKeyDown(int KeyCode)
{
	CPlayScene* current_scene = (CPlayScene*)CGame::GetInstance()->GetCurrentScene();
	if (current_scene == NULL) return;

	if (KeyCode == DIK_W)
	{
		if (!wait)
		{
			current_scene->SetWait(true);
			wait = 1;
		}
		else
		{
			current_scene->SetWait(false);
			wait = 0;
		}
		return;
	}

	CMario* mario = (CMario*)current_scene->GetPlayer();
	if (mario == NULL) return;

	DebugOut(L"[INFO] KeyDown: %d\n", KeyCode);
	switch (KeyCode)
	{
	case DIK_D:
		mario->SetState(MARIO_STATE_DIE);
		break;

	case DIK_DOWN:
		if (!mario->GetIsAllowToUseTube())
			mario->SetState(MARIO_STATE_SIT);
		else
		{
			mario->SetIsTravelDown(true);
			mario->SetState(MARIO_STATE_TRAVELLING);
		}
		break;

	case DIK_UP:
		mario->SetCombo(true);
		break;

	case DIK_A:
		if (mario->GetIsAttacking()) break;
		if (mario->GetLevel() == MARIO_LEVEL_RACOON)
			mario->SetState(MARIO_RACOON_STATE_ATTACK);
		break;

	case DIK_S:
		if (mario->GetCanFly() && mario->GetLevel() == MARIO_LEVEL_RACOON)
			mario->SetState(MARIO_RACOON_STATE_FLYING);
		else if (mario->CanJump())
			mario->RequestJump();
		else if (mario->GetLevel() == MARIO_LEVEL_RACOON && !mario->GetIsFlying() && mario->GetVy() > 0.0f)
		{
			mario->SetState(MARIO_RACOON_STATE_LANDING);
		}
		else
			mario->RequestJump();
		break;

	case DIK_T:
		mario->SetIsAtMainWorld(false);
		mario->SetPosition(130, 495);
		break;

	case DIK_B:
		mario->SetIsAtMainWorld(true);
		mario->SetPosition(2248, 60);
		break;

	case DIK_1:
		mario->SetLevel(MARIO_LEVEL_SMALL);
		break;

	case DIK_2:
		mario->SetLevel(MARIO_LEVEL_BIG);
		break;

	case DIK_3:
		mario->SetLevel(MARIO_LEVEL_RACOON);
		break;
	}
}

void CSampleKeyHandler::OnKeyUp(int KeyCode)
{
	CPlayScene* current_scene = (CPlayScene*)CGame::GetInstance()->GetCurrentScene();
	if (current_scene == NULL) return;

	CMario* mario = (CMario*)current_scene->GetPlayer();
	if (mario == NULL) return;

	DebugOut(L"[INFO] KeyUp: %d\n", KeyCode);
	switch (KeyCode)
	{
	case DIK_S:
		mario->SetHoldingJump(false);
		if (!mario->GetIsTravelling())
			mario->SetState(MARIO_STATE_RELEASE_JUMP);
		break;

	case DIK_A:
		mario->SetHoldingRun(false);
		mario->SetHoldKoopa(false);
		if (mario->GetIsHolding())
		{
			mario->HandleReleaseKoopa();
		}
		break;

	case DIK_DOWN:
		if (!mario->GetIsTravelling())
			mario->SetState(MARIO_STATE_SIT_RELEASE);
		break;

	case DIK_UP:
		mario->SetCombo(false);
		break;
	}
}

void CSampleKeyHandler::KeyState(BYTE* states)
{
	CPlayScene* current_scene = (CPlayScene*)CGame::GetInstance()->GetCurrentScene();
	if (current_scene == NULL) return;

	CMario* mario = (CMario*)current_scene->GetPlayer();
	if (mario == NULL) return;

	CGame* game = CGame::GetInstance();

	int dir = 0;
	if (game->IsKeyDown(DIK_RIGHT)) dir += 1;
	if (game->IsKeyDown(DIK_LEFT)) dir -= 1;

	mario->SetMoveInput(dir);
	mario->SetHoldingRun(game->IsKeyDown(DIK_A));
	mario->SetHoldingJump(game->IsKeyDown(DIK_S));
	mario->SetHoldKoopa(game->IsKeyDown(DIK_A));
}
