#include "WorldKeyHandler.h"
#include "WorldPlayScene.h"
#include "MarioWorld.h"
#include "RedArrow.h"
#include "AssetIDs.h"
#include "DataBinding.h"
#include "Game.h"
#include "debug.h"

void CWorldMapKeyEvent::OnKeyDown(int KeyCode)
{
	DebugOut(L"[INFO] KeyDown: %d\n", KeyCode);

	// Game Over menu when HP < 0: only allow UP / DOWN / S
	if (CDataBindings::GetInstance()->HP < 0)
	{
		switch (KeyCode)
		{
		case DIK_UP:
			CRedArrow::GetInstance()->SetLevel(0);
			break;

		case DIK_DOWN:
			CRedArrow::GetInstance()->SetLevel(1);
			break;

		case DIK_S:
			if (CRedArrow::GetInstance()->GetLevel() == 0)
			{
				CDataBindings::GetInstance()->RefreshAllData();
				CScene* current_scene = (CScene*)CGame::GetInstance()->GetCurrentScene();

				if (current_scene->GetID() == ID_WORLD)
					CGame::GetInstance()->InitiateSwitchScene(ID_WORLD_SUB);
				else
					CGame::GetInstance()->InitiateSwitchScene(ID_WORLD);
			}
			else if (CRedArrow::GetInstance()->GetLevel() == 1)
			{
				CDataBindings::GetInstance()->RefreshAllData();
				CGame::GetInstance()->InitiateSwitchScene(ID_INTRO);
			}
			break;
		}
		return;
	}

	// Normal World Map movement & stage entry
	LPWORLDPLAYSCENE world_scene = dynamic_cast<LPWORLDPLAYSCENE>(CGame::GetInstance()->GetCurrentScene());
	if (world_scene == NULL) return;

	CMarioWorld* mario = dynamic_cast<CMarioWorld*>(world_scene->GetPlayer());
	if (mario == NULL || mario->GetState() == MARIO_WORLD_STATE_ENTER_ENTRANCE) return;

	switch (KeyCode)
	{
	case DIK_RIGHT:
		if (!mario->GetIsMoving() && !mario->GetBlockDirect().z)
			mario->SetState(MARIO_WORLD_STATE_MOVE_RIGHT);
		break;

	case DIK_LEFT:
		if (!mario->GetIsMoving() && !mario->GetBlockDirect().x)
			mario->SetState(MARIO_WORLD_STATE_MOVE_LEFT);
		break;

	case DIK_UP:
		if (!mario->GetIsMoving() && !mario->GetBlockDirect().y)
			mario->SetState(MARIO_WORLD_STATE_MOVE_UP);
		break;

	case DIK_DOWN:
		if (!mario->GetIsMoving() && !mario->GetBlockDirect().w)
			mario->SetState(MARIO_WORLD_STATE_MOVE_DOWN);
		break;

	case DIK_S:
		if (!mario->GetIsMoving() && mario->GetIsAllowEnter())
			mario->SetState(MARIO_WORLD_STATE_ENTER_ENTRANCE);
		break;
	}
}
