#include <algorithm>
#include <fstream>
#include <iostream>

#include "AssetIDs.h"
#include "WorldPlayScene.h"
#include "WorldKeyHandler.h"
#include "MarioWorld.h"
#include "Entrance.h"
#include "BlockPoint.h"
#include "GateKeeper.h"
#include "RedArrow.h"
#include "Grass.h"
#include "Utils.h"
#include "Textures.h"
#include "Sprites.h"
#include "Animations.h"
#include "Hud.h"
#include "BlackScreen.h"
#include "DataBinding.h"
#include "PlayScene.h"
#include "GameMap.h"
#include "Camera.h"
#include "debug.h"

using namespace std;

int CWorldPlayScene::initStartHud = 0;
int CWorldPlayScene::initArrowPos = 0;

CWorldPlayScene::CWorldPlayScene(int id, LPCWSTR filePath) :
	CScene(id, filePath)
{
	player = NULL;
	key_handler = new CWorldMapKeyEvent(this);
	initPos = 0;
}

#define SCENE_SECTION_UNKNOWN -1
#define SCENE_SECTION_ASSETS	1
#define SCENE_SECTION_OBJECTS	2
#define SCENE_SECTION_MAP		3

#define ASSETS_SECTION_UNKNOWN		-1
#define ASSETS_SECTION_SPRITES		1
#define ASSETS_SECTION_ANIMATIONS	2

#define MAX_SCENE_LINE 1024

void CWorldPlayScene::_ParseSection_SPRITES(string line)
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

void CWorldPlayScene::_ParseSection_ASSETS(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 1) return;

	wstring path = ToWSTR(tokens[0]);
	LoadAssets(path.c_str());
}

void CWorldPlayScene::_ParseSection_MAP_MATRIX(string line, CMap*& map_para)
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
	DebugOut(L"[INFO] Parse Map Matrix Success: %s \n", path);
}

void CWorldPlayScene::_ParseSection_ANIMATIONS(string line)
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

void CWorldPlayScene::_ParseSection_OBJECTS(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 3) return;

	int object_type = atoi(tokens[0].c_str());
	float x = (float)atof(tokens[1].c_str());
	float y = (float)atof(tokens[2].c_str());

	CGameObject* obj = NULL;

	switch (object_type)
	{
	case OBJECT_TYPE_GRASS:
	{
		int isHelp = tokens.size() >= 4 ? atoi(tokens[3].c_str()) : 0;
		obj = new CGrass(x, y, isHelp);
		break;
	}
	case OBJECT_TYPE_MARIO_AT_WORLD_MAP:
		if (player != NULL)
		{
			DebugOut(L"[ERROR] MARIO object was created before!\n");
			return;
		}
		obj = new CMarioWorld(x, y);
		player = obj;
		DebugOut(L"[INFO] Player object has been created!\n");
		break;

	case OBJECT_TYPE_ENTRANCE:
	{
		if (tokens.size() < 9) return;
		int type = atoi(tokens[3].c_str());
		int scene_id = atoi(tokens[4].c_str());
		float l = (float)atoi(tokens[5].c_str());
		float t = (float)atoi(tokens[6].c_str());
		float r = (float)atoi(tokens[7].c_str());
		float b = (float)atoi(tokens[8].c_str());
		obj = new CEntrance(x, y, type, scene_id, l, t, r, b);
		break;
	}

	case OBJECT_TYPE_BLOCK_POINT:
	{
		if (tokens.size() < 7) return;
		float l = (float)atoi(tokens[3].c_str());
		float t = (float)atoi(tokens[4].c_str());
		float r = (float)atoi(tokens[5].c_str());
		float b = (float)atoi(tokens[6].c_str());
		obj = new CBlockPoint(x, y, l, t, r, b);
		break;
	}

	case OBJECT_TYPE_GATE_KEEPER:
		obj = new CGateKeeper(x, y);
		break;

	default:
		DebugOut(L"[ERROR] Invalid object type: %d\n", object_type);
		return;
	}

	if (obj != NULL)
	{
		obj->SetPosition(x, y);
		objects.insert(objects.begin(), obj);
	}
}

void CWorldPlayScene::LoadAssets(LPCWSTR assetFile)
{
	DebugOut(L"[INFO] Start loading assets from : %s \n", assetFile);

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
		if (line[0] == '[') { section = SCENE_SECTION_UNKNOWN; continue; }

		switch (section)
		{
		case ASSETS_SECTION_SPRITES: _ParseSection_SPRITES(line); break;
		case ASSETS_SECTION_ANIMATIONS: _ParseSection_ANIMATIONS(line); break;
		}
	}

	f.close();
	DebugOut(L"[INFO] Done loading assets from %s\n", assetFile);
}

void CWorldPlayScene::Load()
{
	DebugOut(L"[INFO] Start loading scene from : %s \n", sceneFilePath);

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
		if (line[0] == '[') { section = SCENE_SECTION_UNKNOWN; continue; }

		switch (section)
		{
		case SCENE_SECTION_ASSETS:
			_ParseSection_ASSETS(line);
			break;
		case SCENE_SECTION_OBJECTS:
			_ParseSection_OBJECTS(line);
			break;
		case SCENE_SECTION_MAP:
			_ParseSection_MAP_MATRIX(line, this->world_map);
			break;
		}
	}

	f.close();
	DebugOut(L"[INFO] Done loading scene %s\n", sceneFilePath);
}

void CWorldPlayScene::Update(DWORD dt)
{
	CPlayScene::timer = 0;

	if (!initStartHud)
	{
		CHud::Hud_Start_Draw_Time = GetTickCount64();
		CHud::isAllowToRenderHudStart = 1;
		CHud::isStarting = 1;
		initStartHud = 1;
	}

	if (GetTickCount64() - CHud::Hud_Start_Draw_Time > 1500 && CHud::isStarting)
	{
		CHud::isAllowToRenderHudStart = 0;
		CHud::isStarting = 0;
		CDataBindings::IsCanPlay = 1;
	}

	if (!initArrowPos)
	{
		CRedArrow::GetInstance()->Update();
		initArrowPos = 1;
	}

	if (CDataBindings::GetInstance()->HP < 0)
		return;

	CBlackScreen::GetInstance()->Update();

	if (CMarioWorld* mario_world = dynamic_cast<CMarioWorld*>(player))
	{
		mario_world->SetAtW(1);
		InitializePositionAtWorld(mario_world);
	}

	vector<LPGAMEOBJECT> coObjects;
	for (size_t i = 1; i < objects.size(); i++)
	{
		coObjects.push_back(objects[i]);
	}

	for (size_t i = 0; i < objects.size(); i++)
	{
		objects[i]->Update(dt, &coObjects);
	}

	if (player == NULL) return;

	PurgeDeletedObjects();
}

void CWorldPlayScene::Render()
{
	if (world_map != nullptr)
		world_map->Render();

	for (size_t i = 0; i < objects.size(); i++)
		objects[i]->Render();

	int current_HP = CDataBindings::GetInstance()->HP;

	CHud::GetInstance()->Render();
	if (current_HP >= 0)
	{
		CBlackScreen::GetInstance()->Render();
	}
	if (current_HP < 0)
	{
		CRedArrow::GetInstance()->Render();
	}
}

void CWorldPlayScene::Unload()
{
	for (size_t i = 0; i < objects.size(); i++)
		delete objects[i];

	objects.clear();
	delete world_map;
	world_map = nullptr;
	player = NULL;
	initPos = 0;
	initArrowPos = 0;

	DebugOut(L"[INFO] Scene %d unloaded!\n", id);
}

void CWorldPlayScene::Clear()
{
	for (auto it = objects.begin(); it != objects.end(); it++)
	{
		delete (*it);
	}
	objects.clear();
}

bool CWorldPlayScene::IsGameObjectDeleted(const LPGAMEOBJECT& o) { return o == NULL; }

void CWorldPlayScene::PurgeDeletedObjects()
{
	for (auto it = objects.begin(); it != objects.end(); it++)
	{
		LPGAMEOBJECT o = *it;
		if (o->IsDeleted())
		{
			delete o;
			*it = NULL;
		}
	}

	objects.erase(
		std::remove_if(objects.begin(), objects.end(), CWorldPlayScene::IsGameObjectDeleted),
		objects.end());
}

void CWorldPlayScene::InitializePositionAtWorld(LPGAMEOBJECT mario)
{
	if (mario == NULL) return;

	if (CDataBindings::GetInstance()->NumEntrancePass != 0 && !initPos)
	{
		float x = CDataBindings::GetInstance()->WorldEntrance[CDataBindings::GetInstance()->NumEntrancePass - 1].x;
		float y = CDataBindings::GetInstance()->WorldEntrance[CDataBindings::GetInstance()->NumEntrancePass - 1].y;
		mario->SetPosition(x, y);
		initPos = 1;
	}
}
