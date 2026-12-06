#pragma once
//====================================================================//
// Class này dùng để liên kết dữ liệu giữa 2 màn chơi là 1-1 và WORLD
// Lưu trữ các dữ liệu static (tồn tại trong suốt quá trình chạy game)
// vào class này để dễ quản lý cũng như Refresh
//====================================================================//

#define CARD_UNDRAW_TIME	200

struct Entrance
{
	int ID;
	int isPassed;
	float BlockDirectL, BlockDirectT, BlockDirectR, BlockDirectB;
	float x, y;
};

struct Card
{
	int type;
	int aniID;
	int isAllowToRender;
	int draw;
	int undraw;
	int isInitUndraw;
	int NoFlashAnymore;
	unsigned long long int undraw_time;
	unsigned long long int draw_time;
};

class CDataBindings
{
	static CDataBindings* __DBInstance;
public:
	static Entrance WorldEntrance[7];
	static Card cardCollected[3];
	static int NumEntrancePass;
	static int numCardCollected;
	static int HP;
	static int coin;
	static int points;
	static int TypeOfCardCollected;
	static int IsStopWatch;
	static int IsCanPlay;
	static int timer;
	static int Mario_Level;

	CDataBindings() {};
	~CDataBindings() {};
	static CDataBindings* GetInstance();

	void SetTypeCardAndAniID(int para, int type);

	void HandleCardDrawState(Card& card_para);

	void SetAllowToRenderCard() { cardCollected[numCardCollected].isAllowToRender = 1; }

	void RefreshAllData();
};
