#include <algorithm>
#include <fstream>
#include <iostream>

#include "PlayScene.h"
#include "AssetIDs.h"
#include "Utils.h"
#include "Textures.h"
#include "Sprites.h"
#include "Animations.h"
#include "Camera.h"
#include "debug.h"

using namespace std;

int CPlayScene::timer = 300;

CPlayScene::CPlayScene(int id, LPCWSTR filePath) :
	CScene(id, filePath)
{
	player = NULL;
	// CSampleKeyHandler will be attached once input handler is implemented on Day 5.
	key_handler = NULL;
	timer_start = GetTickCount64();
	IsWait = false;
	init = 0;
	prevHP = 4;
}

#define SCENE_SECTION_UNKNOWN -1
#define SCENE_SECTION_ASSETS 1
#define SCENE_SECTION_OBJECTS 2
#define SCENE_SECTION_MAP 3
#define SCENE_SECTION_UNDERWORLD 4

#define ASSETS_SECTION_UNKNOWN -1
#define ASSETS_SECTION_SPRITES 1
#define ASSETS_SECTION_ANIMATIONS 2

#define MAX_SCENE_LINE 1024

void CPlayScene::_ParseSection_SPRITES(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 6) return;

	int ID = atoi(tokens[0].c_str());
	int l = atoi(tokens[1].c_str());
	int t = atoi(tokens[2].c_str());
	int r = atoi(tokens[3].c_str());
	int b = atoi(tokens[4].c_str());
	int texID = atoi(tokens[5].c_str());

	LPTEXTURE tex = CTextures::GetInstance()->Get(texID);
	if (tex == NULL)
	{
		DebugOut(L"[ERROR] Texture ID %d not found!\n", texID);
		return;
	}

	CSprites::GetInstance()->Add(ID, l, t, r, b, tex);
}

void CPlayScene::_ParseSection_ASSETS(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 1) return;

	wstring path = ToWSTR(tokens[0]);
	LoadAssets(path.c_str());
}

void CPlayScene::_ParseSection_MAP_MATRIX(string line, CMap*& map_para)
{
	int ID = 0, rowMap = 0, columnMap = 0, columnTile = 0, rowTile = 0, totalTiles = 0, dr_st_y = 0;
	LPCWSTR path = ToLPCWSTR(line);
	ifstream f;
	DebugOut(L"[INFO] Start Parse Map From File: %s\n", path);

	f.open(path);
	if (!f.is_open())
	{
		DebugOut(L"[ERROR] Failed to open map file: %s\n", path);
		return;
	}

	f >> ID >> rowMap >> columnMap >> rowTile >> columnTile >> totalTiles >> dr_st_y;
	if (f.fail() || rowMap <= 0 || columnMap <= 0)
	{
		DebugOut(L"[ERROR] Invalid map header in file: %s\n", path);
		f.close();
		return;
	}

	int** TileMapData = new int* [rowMap];
	for (int i = 0; i < rowMap; i++)
	{
		TileMapData[i] = new int[columnMap];
		for (int j = 0; j < columnMap; j++)
			f >> TileMapData[i][j];
	}
	f.close();

	delete map_para;
	map_para = new CMap(ID, rowMap, columnMap, rowTile, columnTile, totalTiles, dr_st_y);
	map_para->ClipSpritesFromTileset();
	map_para->SetMapMatrix(TileMapData);
	DebugOut(L"[INFO] Parse Map Matrix Success: %s\n", path);
}

void CPlayScene::_ParseSection_ANIMATIONS(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 3) return;

	LPANIMATION ani = new CAnimation();

	int ani_id = atoi(tokens[0].c_str());
	for (size_t i = 1; i + 1 < tokens.size(); i += 2)
	{
		int sprite_id = atoi(tokens[i].c_str());
		int frame_time = atoi(tokens[i + 1].c_str());
		ani->Add(sprite_id, frame_time);
	}

	CAnimations::GetInstance()->Add(ani_id, ani);
}

void CPlayScene::_ParseSection_OBJECTS(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 3) return;

	int object_type = atoi(tokens[0].c_str());
	float x = (float)atof(tokens[1].c_str());
	float y = (float)atof(tokens[2].c_str());

	CGameObject* obj = NULL;

	// Concrete entity classes are integrated from Day 4 onward.
	switch (object_type)
	{
	case OBJECT_TYPE_MARIO:
	case OBJECT_TYPE_GOOMBAS:
	case OBJECT_TYPE_BRICK:
	case OBJECT_TYPE_QUESTION_BRICK:
	case OBJECT_TYPE_COIN:
	case OBJECT_TYPE_KOOPAS:
	case OBJECT_TYPE_PLATFORM:
	case OBJECT_TYPE_COLOR_PLATFORM:
	case OBJECT_TYPE_TUBE:
	case OBJECT_TYPE_CARD:
	case OBJECT_TYPE_PORTAL:
		break;
	default:
		DebugOut(L"[ERROR] Invalid object type: %d\n", object_type);
		return;
	}

	if (obj != NULL)
	{
		obj->SetPosition(x, y);
		objects.push_back(obj);
	}
}

void CPlayScene::LoadAssets(LPCWSTR assetFile)
{
	DebugOut(L"[INFO] Start loading assets from : %s\n", assetFile);

	ifstream f;
	f.open(assetFile);
	if (!f.is_open())
	{
		DebugOut(L"[ERROR] Failed to open asset file: %s\n", assetFile);
		return;
	}

	int section = ASSETS_SECTION_UNKNOWN;
	char str[MAX_SCENE_LINE];
	while (f.getline(str, MAX_SCENE_LINE))
	{
		string line(str);
		if (line.empty() || line[0] == '#') continue;

		if (line == "[SPRITES]") { section = ASSETS_SECTION_SPRITES; continue; }
		if (line == "[ANIMATIONS]") { section = ASSETS_SECTION_ANIMATIONS; continue; }
		if (line[0] == '[') { section = ASSETS_SECTION_UNKNOWN; continue; }

		switch (section)
		{
		case ASSETS_SECTION_SPRITES: _ParseSection_SPRITES(line); break;
		case ASSETS_SECTION_ANIMATIONS: _ParseSection_ANIMATIONS(line); break;
		}
	}

	f.close();
	DebugOut(L"[INFO] Done loading assets from %s\n", assetFile);
}

void CPlayScene::Load()
{
	DebugOut(L"[INFO] Start loading scene from : %s\n", sceneFilePath);

	ifstream f;
	f.open(sceneFilePath);
	if (!f.is_open())
	{
		DebugOut(L"[ERROR] Failed to open scene file: %s\n", sceneFilePath);
		return;
	}

	int section = SCENE_SECTION_UNKNOWN;
	char str[MAX_SCENE_LINE];
	while (f.getline(str, MAX_SCENE_LINE))
	{
		string line(str);
		if (line.empty() || line[0] == '#') continue;

		if (line == "[ASSETS]") { section = SCENE_SECTION_ASSETS; continue; }
		if (line == "[OBJECTS]") { section = SCENE_SECTION_OBJECTS; continue; }
		if (line == "[MAP]") { section = SCENE_SECTION_MAP; continue; }
		if (line == "[UNDERWORLD]") { section = SCENE_SECTION_UNDERWORLD; continue; }
		if (line[0] == '[') { section = SCENE_SECTION_UNKNOWN; continue; }

		switch (section)
		{
		case SCENE_SECTION_ASSETS: _ParseSection_ASSETS(line); break;
		case SCENE_SECTION_OBJECTS: _ParseSection_OBJECTS(line); break;
		case SCENE_SECTION_MAP: _ParseSection_MAP_MATRIX(line, this->map); break;
		case SCENE_SECTION_UNDERWORLD: _ParseSection_MAP_MATRIX(line, this->underworld_map); break;
		}
	}

	f.close();
	DebugOut(L"[INFO] Done loading scene %s\n", sceneFilePath);
}

void CPlayScene::Update(DWORD dt)
{
	HandleTimerAndWait();

	vector<LPGAMEOBJECT> coObjects;
	for (size_t i = 1; i < objects.size(); i++)
	{
		coObjects.push_back(objects[i]);
	}

	for (size_t i = 0; i < objects.size(); i++)
	{
		objects[i]->Update(dt, &coObjects);
	}

	if (player == NULL)
	{
		CCamera::GetInstance()->Update();
		PurgeDeletedObjects();
		return;
	}

	if (!init)
		Reload(player);

	CCamera::GetInstance()->Update();

	if (player->GetX() <= 0)
		player->SetPosition(0, player->GetY());
	else if (player->GetX() >= MAP1_1_WIDTH - 10.0f)
		player->SetPosition(MAP1_1_WIDTH - 10.0f, player->GetY());

	PurgeDeletedObjects();
}

void CPlayScene::Render()
{
	// Render main overworld tilemap by default until Mario underworld state is added on Day 4.
	if (map != NULL)
		map->Render();

	for (size_t i = 0; i < objects.size(); i++)
	{
		if (CCamera::GetInstance()->isViewable(objects[i]))
			objects[i]->Render();
	}
}

void CPlayScene::Clear()
{
	for (LPGAMEOBJECT obj : objects)
	{
		delete obj;
	}
	objects.clear();
}

void CPlayScene::Unload()
{
	Clear();
	player = NULL;

	delete map;
	map = nullptr;

	delete underworld_map;
	underworld_map = nullptr;

	init = 0;
	DebugOut(L"[INFO] Scene %d unloaded!\n", id);
}

void CPlayScene::Reload(LPGAMEOBJECT obj)
{
	CCamera::GetInstance()->SetTargetToFollow(obj);
	timer = 300;
	init = 1;
}

bool CPlayScene::IsGameObjectDeleted(const LPGAMEOBJECT& o) { return o == NULL; }

void CPlayScene::PurgeDeletedObjects()
{
	for (size_t i = 0; i < objects.size(); i++)
	{
		LPGAMEOBJECT o = objects[i];
		if (o->IsDeleted())
		{
			delete o;
			objects[i] = NULL;
		}
	}

	objects.erase(
		std::remove_if(objects.begin(), objects.end(), CPlayScene::IsGameObjectDeleted),
		objects.end());
}

void CPlayScene::AddObjectToScene(LPGAMEOBJECT game_object)
{
	this->objects.push_back(game_object);
}

void CPlayScene::HandleTimerAndWait()
{
	if (IsWait)
	{
		for (size_t i = 0; i < objects.size(); i++)
			objects[i]->SetWait(1);
		return;
	}
	else
	{
		for (size_t i = 0; i < objects.size(); i++)
			objects[i]->SetWait(0);
	}

	if (GetTickCount64() - timer_start >= 1000)
	{
		if (timer == 0) return;
		timer--;
		timer_start = GetTickCount64();
	}
}
