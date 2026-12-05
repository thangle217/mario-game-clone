#pragma once

#include <Windows.h>
#include <d3d10.h>
#include <d3dx10.h>
#include <unordered_map>
#include <string>

using namespace std;

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

#include "KeyEventHandler.h"

class CTexture;
typedef CTexture* LPTEXTURE;

class CScene;
typedef CScene* LPSCENE;

#define SCREEN_WIDTH 260
#define SCREEN_HEIGHT 256
#define MAP1_1_WIDTH 2816
#define MAP1_1_HEIGHT 352
#define UNDERWORLD_WIDTH	512
#define UNDERWORLD_HEIGHT	192

#define MAX_FRAME_RATE 60
#define KEYBOARD_BUFFER_SIZE 1024
#define KEYBOARD_STATE_SIZE 256

class CGame
{
	static CGame* __instance;
	HWND hWnd = NULL;

	int backBufferWidth = 0;
	int backBufferHeight = 0;

	ID3D10Device* pD3DDevice = NULL;
	IDXGISwapChain* pSwapChain = NULL;
	ID3D10RenderTargetView* pRenderTargetView = NULL;
	ID3D10BlendState* pBlendStateAlpha = NULL;

	LPD3DX10SPRITE spriteObject = NULL;

	LPDIRECTINPUT8 di = NULL;
	LPDIRECTINPUTDEVICE8 didv = NULL;

	BYTE keyStates[KEYBOARD_STATE_SIZE] = { 0 };
	DIDEVICEOBJECTDATA keyEvents[KEYBOARD_BUFFER_SIZE] = { 0 };

	LPKEYEVENTHANDLER keyHandler = NULL;

	float cam_x = 0.0f;
	float cam_y = 0.0f;

	HINSTANCE hInstance = NULL;

	ID3D10SamplerState* pPointSamplerState = NULL;

	unordered_map<int, LPSCENE> scenes;
	int current_scene = -1;
	int next_scene = -1;

	void _ParseSection_SETTINGS(string line);
	void _ParseSection_SCENES(string line);

	int ScreenWidth = -1;
	int ScreenHeight = -1;

public:
	float GetCamX() { return cam_x; }
	float GetCamY() { return cam_y; }
	void Init(HWND hWnd, HINSTANCE hInstance);

	void Draw(float x, float y, LPTEXTURE tex, RECT* rect = NULL, float alpha = 1.0f, int sprite_width = 0, int sprite_height = 0);

	void Draw(float x, float y, LPTEXTURE tex, int l, int t, int r, int b, float alpha = 1.0f, int sprite_width = 0, int sprite_height = 0)
	{
		RECT rect;
		rect.left = l;
		rect.top = t;
		rect.right = r;
		rect.bottom = b;
		this->Draw(x, y, tex, &rect, alpha, sprite_width, sprite_height);
	}

	LPTEXTURE LoadTexture(LPCWSTR texturePath);

	void InitKeyboard();
	int IsKeyDown(int KeyCode);
	void ProcessKeyboard();
	void SetKeyHandler(LPKEYEVENTHANDLER handler) { keyHandler = handler; }

	ID3D10Device* GetDirect3DDevice() { return this->pD3DDevice; }
	IDXGISwapChain* GetSwapChain() { return this->pSwapChain; }
	ID3D10RenderTargetView* GetRenderTargetView() { return this->pRenderTargetView; }

	ID3DX10Sprite* GetSpriteHandler() { return this->spriteObject; }

	ID3D10BlendState* GetAlphaBlending() { return pBlendStateAlpha; };

	int GetBackBufferWidth() { return backBufferWidth; }
	int GetBackBufferHeight() { return backBufferHeight; }

	static CGame* GetInstance();

	void SetPointSamplerState();

	void SetCamPos(float x, float y) { cam_x = x; cam_y = y; }
	void GetCamPos(float& x, float& y) { x = cam_x; y = cam_y; }

	LPSCENE GetCurrentScene()
	{
		auto it = scenes.find(current_scene);
		return (it != scenes.end()) ? it->second : NULL;
	}
	void Load(LPCWSTR gameFile);
	void SwitchScene();
	void InitiateSwitchScene(int scene_id);

	int GetScreenWidth() { return ScreenWidth; }
	int GetScreenHeight() { return ScreenHeight; }

	void _ParseSection_TEXTURES(string line);

	~CGame();
};
typedef CGame* LPGAME;
