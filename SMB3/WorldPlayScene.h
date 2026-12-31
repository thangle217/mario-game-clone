#pragma once

#include <string>
#include <vector>

#include "Game.h"
#include "Textures.h"
#include "Scene.h"
#include "GameObject.h"
#include "GameMap.h"

/*
 * World 1 map scene: loads World_1 tilemap, WorldMap1 assets/objects, HUD, and transitions.
 */
class CWorldPlayScene : public CScene
{
protected:
	LPGAMEOBJECT player;
	CMap* world_map = nullptr;
	BOOLEAN initPos;

	vector<LPGAMEOBJECT> objects;

	void _ParseSection_MAP_MATRIX(string line, CMap*& map_para);

	void _ParseSection_SPRITES(string line);
	void _ParseSection_ANIMATIONS(string line);

	void _ParseSection_ASSETS(string line);
	void _ParseSection_OBJECTS(string line);

	void LoadAssets(LPCWSTR assetFile);

	void InitializePositionAtWorld(LPGAMEOBJECT mario);

public:
	static int initStartHud;
	static int initArrowPos;

	CWorldPlayScene(int id, LPCWSTR filePath);

	virtual void Load();
	virtual void Update(DWORD dt);
	virtual void Render();
	virtual void Unload();

	LPGAMEOBJECT GetPlayer() { return player; }

	void Clear();
	void PurgeDeletedObjects();

	static bool IsGameObjectDeleted(const LPGAMEOBJECT& o);
};

typedef CWorldPlayScene* LPWORLDPLAYSCENE;
