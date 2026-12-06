#pragma once

#include <string>
#include <vector>

#include "Game.h"
#include "Textures.h"
#include "Scene.h"
#include "GameObject.h"
#include "GameMap.h"

/*
 * Main gameplay scene that loads tilemaps, assets, and scene objects from script files.
 */
class CPlayScene : public CScene
{
protected:
	LPGAMEOBJECT player;
	CMap* map = nullptr;
	CMap* underworld_map = nullptr;
	ULONGLONG timer_start;
	BOOLEAN IsWait;
	BOOLEAN init;
	int prevHP;

	vector<LPGAMEOBJECT> objects;

	void _ParseSection_MAP_MATRIX(string line, CMap*& map_para);

	void _ParseSection_SPRITES(string line);
	void _ParseSection_ANIMATIONS(string line);

	void _ParseSection_ASSETS(string line);
	void _ParseSection_OBJECTS(string line);

	void LoadAssets(LPCWSTR assetFile);

public:
	static int timer;

	CPlayScene(int id, LPCWSTR filePath);

	virtual void Load();
	virtual void Update(DWORD dt);
	virtual void Render();
	virtual void Unload();

	LPGAMEOBJECT GetPlayer() { return player; }

	void Reload(LPGAMEOBJECT obj);
	void Clear();
	void PurgeDeletedObjects();

	static bool IsGameObjectDeleted(const LPGAMEOBJECT& o);
	void AddObjectToScene(LPGAMEOBJECT game_object);
	int GetTimer() { return timer; }
	BOOLEAN GetWait() { return IsWait; }
	void SetWait(BOOLEAN para) { this->IsWait = para; }
	void SetInit(BOOLEAN para) { this->init = para; }
	void HandleTimerAndWait();
};

typedef CPlayScene* LPPLAYSCENE;
