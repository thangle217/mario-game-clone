#include "GameMap.h"
#include "Utils.h"
#include "Game.h"
#include "Scene.h"
#include "debug.h"

CMap::CMap(int Tileset_Id, int Map_Rows, int Map_Collums, int Tileset_Rows, int Tileset_Collums, int num_sprites, int dr_st_y)
{
	Texture_TileSet = CTextures::GetInstance()->Get(Tileset_Id);
	this->MapRows = Map_Rows;
	this->MapCollums = Map_Collums;
	this->TilesetRows = Tileset_Rows;
	this->TilesetCollums = Tileset_Collums;
	this->NumberofSprites = num_sprites;
	this->start_draw_at_index_y = dr_st_y;
	this->Cam = CCamera::GetInstance();
	Map_Matrix = NULL;
}

CMap::~CMap()
{
	for (LPSPRITE sprite : SpritesSplitted)
	{
		delete sprite;
	}
	SpritesSplitted.clear();

	if (Map_Matrix != NULL)
	{
		for (int i = 0; i < MapRows; i++)
		{
			delete[] Map_Matrix[i];
		}
		delete[] Map_Matrix;
		Map_Matrix = NULL;
	}
}

void CMap::isViewable(int& Start_col, int& End_col, int& Start_row, int& End_row)
{
	Start_col = static_cast<int>(Cam->GetCamPos().x / TILE_WIDTH);
	End_col = static_cast<int>((Cam->GetCamPos().x + SCREEN_WIDTH) / TILE_WIDTH) + 2;
	Start_row = static_cast<int>(Cam->GetCamPos().y / TILE_HEIGHT);
	End_row = static_cast<int>((Cam->GetCamPos().y + SCREEN_HEIGHT) / TILE_HEIGHT) + 2;

	if (Start_col < 0) Start_col = 0;
	if (End_col > MapCollums) End_col = MapCollums;
	if (Start_row < 0) Start_row = 0;
	if (End_row > MapRows) End_row = MapRows;
}

void CMap::ClipSpritesFromTileset()
{
	if (Texture_TileSet == NULL || TilesetCollums <= 0)
	{
		DebugOut(L"[ERROR] Cannot clip tileset sprites: invalid texture or column count\n");
		return;
	}

	DebugOut(L"[INFO] Start clipping tilemap sprites\n");
	for (int TileNum = 0; TileNum < NumberofSprites; TileNum++)
	{
		int left = (TileNum % TilesetCollums) * TILE_WIDTH;
		int top = (TileNum / TilesetCollums) * TILE_HEIGHT;
		// Subtract 1px on right/bottom to match inclusive CSprite UV bounds and prevent tile bleeding.
		int right = left + TILE_WIDTH - 1;
		int bottom = top + TILE_HEIGHT - 1;

		LPSPRITE sprite = new CSprite(TileNum, left, top, right, bottom, Texture_TileSet);
		this->SpritesSplitted.push_back(sprite);
	}
	DebugOut(L"[INFO] Clipped %d tilemap sprites successfully\n", NumberofSprites);
}

void CMap::Render()
{
	if (Map_Matrix == NULL || SpritesSplitted.empty())
		return;

	CScene* current_scene = (CScene*)CGame::GetInstance()->GetCurrentScene();
	if (current_scene == NULL)
		return;

	int scene_id = current_scene->GetID();
	if (scene_id == ID_MAP_1_1)
	{
		int Viewable_Col_start = 0;
		int Viewable_Col_end = 0;
		int startRow = 0;
		int endRow = 0;

		isViewable(Viewable_Col_start, Viewable_Col_end, startRow, endRow);
		for (int CurrentRow = 0; CurrentRow < MapRows; CurrentRow++)
		{
			for (int CurrentColumn = Viewable_Col_start; CurrentColumn < Viewable_Col_end; CurrentColumn++)
			{
				int Sprite_ID = Map_Matrix[CurrentRow][CurrentColumn];
				if (Sprite_ID < 0 || Sprite_ID >= static_cast<int>(SpritesSplitted.size()))
					continue;

				float Draw_X = static_cast<float>(CurrentColumn * TILE_WIDTH);
				float Draw_Y = static_cast<float>((CurrentRow + start_draw_at_index_y) * TILE_HEIGHT);
				SpritesSplitted[Sprite_ID]->Draw(Draw_X, Draw_Y);
			}
		}
	}
	else if (scene_id == ID_WORLD || scene_id == ID_WORLD_SUB)
	{
		for (int CurrentRow = 0; CurrentRow < MapRows; CurrentRow++)
		{
			for (int CurrentColumn = 0; CurrentColumn < MapCollums; CurrentColumn++)
			{
				int Sprite_ID = Map_Matrix[CurrentRow][CurrentColumn];
				if (Sprite_ID < 0 || Sprite_ID >= static_cast<int>(SpritesSplitted.size()))
					continue;

				float Draw_X = static_cast<float>(CurrentColumn * TILE_WIDTH);
				float Draw_Y = static_cast<float>(CurrentRow * TILE_HEIGHT);
				SpritesSplitted[Sprite_ID]->Draw(Draw_X, Draw_Y);
			}
		}
	}
}

void CMap::SetMapMatrix(int** map_mat)
{
	Map_Matrix = map_mat;
}
