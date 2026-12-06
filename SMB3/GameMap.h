#pragma once

#include <d3d10.h>
#include <vector>

#include "Textures.h"
#include "Sprites.h"
#include "Utils.h"
#include "AssetIDs.h"
#include "Camera.h"

#define TILE_WIDTH 16
#define TILE_HEIGHT 16

/*
 * Renders a 2D tilemap from a parsed tile matrix and tileset texture.
 */
class CMap
{
	int MapRows, MapCollums, TilesetRows, TilesetCollums;
	int NumberofSprites;
	int start_draw_at_index_y;
	LPTEXTURE Texture_TileSet;
	vector<LPSPRITE> SpritesSplitted;
	int** Map_Matrix;
	CCamera* Cam;

public:
	CMap(int TileSetID, int TotalRowsOfMap, int TotalColumnsOfMap, int TotalRowsOfTileSet, int TotalColumnsOfTileSet, int TotalTiles, int dr_st_y);
	~CMap();

	void ClipSpritesFromTileset();
	void Render();
	void SetMapMatrix(int** map_matrix);
	void isViewable(int& Start_col, int& End_col, int& Start_row, int& End_row);
};
