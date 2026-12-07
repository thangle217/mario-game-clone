#include <Windows.h>
#include <cstring>

#include "DataBinding.h"
#include "PlayScene.h"

// Card constants fallback until Card.h is integrated on Day 7.
#ifndef CARD_STATE_MUSHROOM
#define CARD_STATE_MUSHROOM			1
#define CARD_STATE_STAR				2
#define CARD_STATE_FLOWER			3
#define ID_ANI_STATIC_CARD_MUSHROOM	91200
#define ID_ANI_STATIC_CARD_STAR		91201
#define ID_ANI_STATIC_CARD_FLOWER	91202
#endif

CDataBindings* CDataBindings::__DBInstance = nullptr;

Entrance CDataBindings::WorldEntrance[7] = { { -1, 0, 0, 0, 0, 0, 0, 0 } };
int CDataBindings::NumEntrancePass = 0;
Card CDataBindings::cardCollected[3] = { { 0, 0, 0, 0, 0, 0, 0, 0, 0 } };
int CDataBindings::numCardCollected = 0;
int CDataBindings::HP = 4;
int CDataBindings::coin = 0;
int CDataBindings::points = 0;
int CDataBindings::TypeOfCardCollected = 0;
int CDataBindings::IsStopWatch = 0;
int CDataBindings::IsCanPlay = 0;
int CDataBindings::timer = 300;
int CDataBindings::Mario_Level = 1; // Small

CDataBindings* CDataBindings::GetInstance()
{
	if (!__DBInstance)
		__DBInstance = new CDataBindings();
	return __DBInstance;
}

void CDataBindings::SetTypeCardAndAniID(int para, int type)
{
	cardCollected[para].type = type;

	if (cardCollected[para].type == CARD_STATE_MUSHROOM)
		cardCollected[para].aniID = ID_ANI_STATIC_CARD_MUSHROOM;
	else if (cardCollected[para].type == CARD_STATE_STAR)
		cardCollected[para].aniID = ID_ANI_STATIC_CARD_STAR;
	else if (cardCollected[para].type == CARD_STATE_FLOWER)
		cardCollected[para].aniID = ID_ANI_STATIC_CARD_FLOWER;
}

void CDataBindings::HandleCardDrawState(Card& card_para)
{
	if (GetTickCount64() - card_para.undraw_time >= CARD_UNDRAW_TIME && card_para.undraw)
	{
		card_para.undraw = 0;
		card_para.draw = 1;
		card_para.undraw_time = 0;
		card_para.draw_time = GetTickCount64();
	}
	else if (GetTickCount64() - card_para.draw_time >= CARD_UNDRAW_TIME && card_para.draw)
	{
		card_para.undraw = 1;
		card_para.draw = 0;
		card_para.undraw_time = GetTickCount64();
		card_para.draw_time = 0;
	}
}

void CDataBindings::RefreshAllData()
{
	memset(WorldEntrance, 0, sizeof(WorldEntrance));
	memset(cardCollected, 0, sizeof(cardCollected));
	CDataBindings::NumEntrancePass = 0;
	CDataBindings::numCardCollected = 0;
	CDataBindings::HP = 4;
	CDataBindings::coin = 0;
	CDataBindings::points = 0;
	CDataBindings::TypeOfCardCollected = 0;
	CDataBindings::IsStopWatch = 0;
	CDataBindings::IsCanPlay = 0;
	CDataBindings::timer = 300;
	CDataBindings::Mario_Level = 1;
	CPlayScene::timer = 300;

	// HUD & WorldPlayScene reset flags will be connected on Days 8-9:
	// CWorldPlayScene::initStartHud = 0;
	// CHud::isStarting = 0;
	// CHud::Hud_Start_Draw_Time = 0;
}
