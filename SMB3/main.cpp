#include <windows.h>
#include <d3d10.h>
#include <d3dx10.h>

#include "debug.h"
#include "Utils.h"
#include "Game.h"
#include "GameObject.h"
#include "AssetIDs.h"

#define WINDOW_CLASS_NAME L"SMB3Window"
#define MAIN_WINDOW_TITLE L"Super Mario Bros. 3"
#define BACKGROUND_COLOR D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f)

LRESULT CALLBACK WinProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}

	return 0;
}

void Update(DWORD dt)
{
	// Scene update will be connected once CScene / CPlayScene are merged on Day 3
}

void Render()
{
	CGame* g = CGame::GetInstance();

	ID3D10Device* pD3DDevice = g->GetDirect3DDevice();
	IDXGISwapChain* pSwapChain = g->GetSwapChain();
	ID3D10RenderTargetView* pRenderTargetView = g->GetRenderTargetView();
	ID3DX10Sprite* spriteHandler = g->GetSpriteHandler();

	if (pD3DDevice == NULL || pSwapChain == NULL || pRenderTargetView == NULL || spriteHandler == NULL)
		return;

	pD3DDevice->ClearRenderTargetView(pRenderTargetView, BACKGROUND_COLOR);

	spriteHandler->Begin(D3DX10_SPRITE_SORT_TEXTURE);

	FLOAT NewBlendFactor[4] = { 0, 0, 0, 0 };
	pD3DDevice->OMSetBlendState(g->GetAlphaBlending(), NewBlendFactor, 0xffffffff);

	// Scene render will be connected once CScene / CPlayScene are merged on Day 3

	spriteHandler->End();
	pSwapChain->Present(1, 0);
}

HWND CreateGameWindow(HINSTANCE hInstance, int nCmdShow, int ScreenWidth, int ScreenHeight)
{
	WNDCLASSEX wc;
	wc.cbSize = sizeof(WNDCLASSEX);

	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.hInstance = hInstance;

	wc.lpfnWndProc = (WNDPROC)WinProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = WINDOW_CLASS_NAME;
	wc.hIconSm = NULL;

	RegisterClassEx(&wc);

	HWND hWnd = CreateWindow(
		WINDOW_CLASS_NAME,
		MAIN_WINDOW_TITLE,
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		ScreenWidth,
		ScreenHeight,
		NULL,
		NULL,	
		hInstance,
		NULL);

	if (!hWnd)
	{
		OutputDebugString(L"[ERROR] CreateWindow failed");
		return NULL;
	}

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	return hWnd;
}

int Run()
{
	MSG msg;
	int done = 0;

	LARGE_INTEGER freq, prevTime, nowTime;
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&prevTime);

	const double minFrameMs = 1000.0 / MAX_FRAME_RATE;
	double accumMs = 0.0;

	while (!done)
	{
		while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT) done = 1;

			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		if (done) break;

		QueryPerformanceCounter(&nowTime);
		double elapsedMs = (double)(nowTime.QuadPart - prevTime.QuadPart) * 1000.0 / (double)freq.QuadPart;

		if (elapsedMs >= minFrameMs - 1.5)
		{
			prevTime = nowTime;
			if (elapsedMs > 33.0) elapsedMs = 33.0;
			accumMs += elapsedMs;

			DWORD dt = (DWORD)accumMs;
			if (dt == 0) dt = 1;
			accumMs -= (double)dt;

			CGame::GetInstance()->ProcessKeyboard();
			Update(dt);
			Render();

			CGame::GetInstance()->SwitchScene();
		}
		else
		{
			double remainingMs = (minFrameMs - 1.5) - elapsedMs;
			if (remainingMs > 2.0)
				Sleep(1);
		}
	}

	return 1;
}

int WINAPI WinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpCmdLine,
	_In_ int nCmdShow
)
{
	HWND hWnd = CreateGameWindow(hInstance, nCmdShow, SCREEN_WIDTH, SCREEN_HEIGHT);
	if (!hWnd) return 0;

	SetDebugWindow(hWnd);

	LPGAME game = CGame::GetInstance();
	game->Init(hWnd, hInstance);
	game->InitKeyboard();

	SetWindowPos(hWnd, 0, 0, 0, SCREEN_WIDTH * 2, SCREEN_HEIGHT * 2, SWP_NOMOVE | SWP_NOOWNERZORDER | SWP_NOZORDER);

	Run();

	return 0;
}
