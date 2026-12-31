#include "WorldKeyHandler.h"
#include "WorldPlayScene.h"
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
		// Temporary selection state until CRedArrow is integrated in Merge #2 (feat/worldmap-player-npc)
		static int gameOverSelection = 0;

		switch (KeyCode)
		{
		case DIK_UP:
			gameOverSelection = 0;
			// TODO (Merge #2 - feat/worldmap-player-npc): CRedArrow::GetInstance()->SetLevel(0);
			break;

		case DIK_DOWN:
			gameOverSelection = 1;
			// TODO (Merge #2 - feat/worldmap-player-npc): CRedArrow::GetInstance()->SetLevel(1);
			break;

		case DIK_S:
			// TODO (Merge #2 - feat/worldmap-player-npc): read CRedArrow::GetInstance()->GetLevel()
			if (gameOverSelection == 0)
			{
				CDataBindings::GetInstance()->RefreshAllData();
				CScene* current_scene = (CScene*)CGame::GetInstance()->GetCurrentScene();

				if (current_scene->GetID() == ID_WORLD)
					CGame::GetInstance()->InitiateSwitchScene(ID_WORLD_SUB);
				else
					CGame::GetInstance()->InitiateSwitchScene(ID_WORLD);
			}
			else if (gameOverSelection == 1)
			{
				CDataBindings::GetInstance()->RefreshAllData();
				CGame::GetInstance()->InitiateSwitchScene(ID_INTRO);
			}
			break;
		}
		return;
	}

	// Normal World Map movement & stage entry
	// TODO (Merge #2 - feat/worldmap-player-npc):
	// Wire CMarioWorld* mario = (CMarioWorld*)((LPWORLDPLAYSCENE)CGame::GetInstance()->GetCurrentScene())->GetPlayer();
	// Block input when mario->GetState() == MARIO_WORLD_STATE_ENTER_ENTRANCE
	switch (KeyCode)
	{
	case DIK_RIGHT:
		// TODO (Merge #2): if (!mario->GetIsMoving() && !mario->GetBlockDirect().z) mario->SetState(MARIO_WORLD_STATE_MOVE_RIGHT);
		break;

	case DIK_LEFT:
		// TODO (Merge #2): if (!mario->GetIsMoving() && !mario->GetBlockDirect().x) mario->SetState(MARIO_WORLD_STATE_MOVE_LEFT);
		break;

	case DIK_UP:
		// TODO (Merge #2): if (!mario->GetIsMoving() && !mario->GetBlockDirect().y) mario->SetState(MARIO_WORLD_STATE_MOVE_UP);
		break;

	case DIK_DOWN:
		// TODO (Merge #2): if (!mario->GetIsMoving() && !mario->GetBlockDirect().w) mario->SetState(MARIO_WORLD_STATE_MOVE_DOWN);
		break;

	case DIK_S:
		// TODO (Merge #2): if (!mario->GetIsMoving() && mario->GetIsAllowEnter()) mario->SetState(MARIO_WORLD_STATE_ENTER_ENTRANCE);
		break;
	}
}
