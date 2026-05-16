#include "dxlib.h"
#include "const.h"
#include "keyManager.h"
#include "Float2.h"
#include <math.h>

// ---------------------------------------------------------
// 定数定義
// ---------------------------------------------------------
const int BOARD_ROWS = 12; // 盤面の行数
const int BOARD_COLS = 8;  // 盤面の列数

enum {
	RED = 0,
	GREEN = 1,
	BLUE,
	WHITE,
	COLOR_MAX	// 色の数を表す定数
};

int ballColors[] = {
	GetColor(255, 0, 0),    // RED
	GetColor(0, 255, 0),    // GREEN
	GetColor(0, 0, 255),    // BLUE
	GetColor(255, 255, 255) // WHITE
};

// 玉の動作状態
enum {
	MODE_STOP = 0,	// 玉が止まっている状態
	MODE_MOVE = 1,	// 玉が移動している状態
	MODE_LANDED = 2,// 玉が盤面に着地した状態
	MODE_WAIT = 3,	// 玉が次の行動を待っている状態
};

// ---------------------------------------------------------
// 構造体定義
// ---------------------------------------------------------
// ボールの配置データを表す構造体
struct InitBall {
	int row;    // 何行目か (0〜)
	int col;    // 何列目か (0〜)
	int color;  // 色
};

// 発射する弾（ボール）の情報をまとめた構造体
struct Bullet {
	float x;        // X座標
	float y;        // Y座標
	float vx;       // X方向の移動速度
	float vy;       // Y方向の移動速度
	float angle;    // 発射角度
	int colorIndex; // 弾の色番号
	int nextColorIndex; // 次に発射する弾の色番号
	int mode;       // 弾の状態(MODE_STOPなど)
	int shootCount; // 連続発射のカウント
	int hitRow;     
	int hitCol;     
};

// ゲーム全体のレイアウトに関する情報をまとめた構造体
struct GameLayout {
	float circleX;      // 発射台（円）のX座標
	float circleY;      // 発射台（円）のY座標
	float circleRadius; // ボールの半径
	float boardStartX;  // 盤面の描画開始X座標
	float boardStartY;  // 盤面の描画開始Y座標
	float leftWallX;    // 左の壁のX座標
	float rightWallX;   // 右の壁のX座標
};

// ---------------------------------------------------------
// 関数プロトタイプ宣言
// ---------------------------------------------------------
// 盤面の初期化
void InitializeBoard(int board[BOARD_ROWS][BOARD_COLS], Float2 boardPos[BOARD_ROWS][BOARD_COLS], const GameLayout& layout);

void InputProcess(Bullet* pBullet, const GameLayout& layout);
void UpdateBullet(Bullet* pBullet, int board[BOARD_ROWS][BOARD_COLS], Float2 boardPos[BOARD_ROWS][BOARD_COLS], GameLayout* pLayout);
void DrawGame(const Bullet& bullet, int board[BOARD_ROWS][BOARD_COLS], const GameLayout& layout, int bgHandle);
void ShiftBoardDown(Float2 boardPos[BOARD_ROWS][BOARD_COLS], GameLayout* pLayout);

bool IsValidCell(int row, int col);
void GetAdjacent(int row, int col, int adj[6][2]);
void CheckAndRemoveMatches(int board[BOARD_ROWS][BOARD_COLS], int startRow, int startCol);
void DropFloatingBalls(int board[BOARD_ROWS][BOARD_COLS]);

void expired() {
}


// =========================================================
// メイン関数
// =========================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	SetGraphMode(WINDOW_WIDTH, WINDOW_HEIGHT, 32);
	ChangeWindowMode(true);
	if (DxLib_Init() == -1) return -1;
	SetDrawScreen(DX_SCREEN_BACK);

	// システム初期化
	initKeyManager();

	// --- 変数の初期化 ---
	GameLayout layout;
	layout.circleRadius = 17.5f;
	layout.circleX = WINDOW_WIDTH / 2.0f;
	layout.circleY = WINDOW_HEIGHT / 1.2f;
	layout.boardStartX = WINDOW_WIDTH / 2.0f - (BOARD_COLS * layout.circleRadius * 2) / 2.0f + layout.circleRadius;
	layout.boardStartY = 67.0f;
	layout.leftWallX = layout.boardStartX - layout.circleRadius;
	layout.rightWallX = layout.boardStartX + (BOARD_COLS - 1) * layout.circleRadius * 2 + layout.circleRadius;

	// 盤面データ
	int board[BOARD_ROWS][BOARD_COLS];
	Float2 boardPos[BOARD_ROWS][BOARD_COLS];
	InitializeBoard(board, boardPos, layout);

	// 弾データ
	Bullet bullet;
	bullet.x = layout.circleX;
	bullet.y = layout.circleY;
	bullet.vx = 0.0f;
	bullet.vy = 0.0f;
	//角度変更
	bullet.angle = -3.141592f / 2.0f;
	bullet.colorIndex = GetRand(COLOR_MAX - 1);
	bullet.nextColorIndex = GetRand(COLOR_MAX - 1);
	bullet.mode = MODE_STOP;
	bullet.shootCount = 0;
	bullet.hitRow = -1; // 初期化
	bullet.hitCol = -1; // 初期化

	// 画像読み込み
	int buckground_01 = LoadGraph("data/stage1.png");

	// --- メインループ ---
	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		// システム更新
		updateKeyState();

		// 1. 入力処理
		InputProcess(&bullet, layout);

		// 2. 更新処理
		UpdateBullet(&bullet, board, boardPos, &layout);

		// 3. 描画処理
		clsDx();
		ClearDrawScreen();

		DrawGame(bullet, board, layout, buckground_01);

		ScreenFlip();
	}

	DxLib_End();
	return 0;
}


// =========================================================
// 各関数の実装
// =========================================================

void InitializeBoard(int board[BOARD_ROWS][BOARD_COLS], Float2 boardPos[BOARD_ROWS][BOARD_COLS], const GameLayout& layout)
{
	for (int row = 0; row < BOARD_ROWS; ++row) {
		int colsInRow = (row % 2 == 1) ? BOARD_COLS - 1 : BOARD_COLS;
		for (int col = 0; col < BOARD_COLS; ++col) {
			board[row][col] = -1;
			if (col < colsInRow) {
				float offsetX = (row % 2 == 1) ? layout.circleRadius : 0.0f;
				boardPos[row][col].x = layout.boardStartX + col * (layout.circleRadius * 2) + offsetX;
				boardPos[row][col].y = layout.boardStartY + row * (layout.circleRadius * 1.8f);
			}
		}
	}

	InitBall initialBalls[] = {
		{ 0, 0, 0 }, { 0, 1, 1 }, { 0, 2, 2 }, { 0, 3, 3 }, { 0, 4, 0 }, { 0 , 1, 3 },
		{ 1, 0, 1 }, { 1, 1, 2 }, { 1, 2, 3 }, { 2, 0, 0 }, { 2, 1, 1 },
		{ 3, 0, 2 }, { 3, 1, 3 }, { 4, 0, 0 }, { 4, 1, 1 }, { 4, 2, 2 },
	};
	int numBalls = sizeof(initialBalls) / sizeof(InitBall);
	for (int i = 0; i < numBalls; ++i) {
		int r = initialBalls[i].row;
		int c = initialBalls[i].col;
		if (r >= 0 && r < BOARD_ROWS && c >= 0 && c < BOARD_COLS) {
			board[r][c] = initialBalls[i].color;
		}
	}
}

void InputProcess(Bullet* pBullet, const GameLayout& layout)
{
	if (CheckHitKey(KEY_INPUT_LEFT)) {
		pBullet->angle -= 0.05f;
		if (pBullet->angle < -3.141592f / 1.2f) pBullet->angle = -3.141592f / 1.2f;
	}
	if (CheckHitKey(KEY_INPUT_RIGHT)) {
		pBullet->angle += 0.05f;
		if (pBullet->angle > -3.141592f / 5.8f) pBullet->angle = -3.141592f / 5.8f;
	}
	if (CheckHitKey(KEY_INPUT_UP)) {
		pBullet->angle = -3.141592f / 2.0f;
	}

	if (pBullet->mode == MODE_STOP) {
		if (pushHitKey(KEY_INPUT_SPACE)) {
			pBullet->mode = MODE_MOVE;

			pBullet->x = layout.circleX + cos(pBullet->angle) * layout.circleRadius;
			pBullet->y = layout.circleY + sin(pBullet->angle) * layout.circleRadius;

			float speed = 10.0f;
			pBullet->vx = cos(pBullet->angle) * speed;
			pBullet->vy = sin(pBullet->angle) * speed;
		}
	}
}

void UpdateBullet(Bullet* pBullet, int board[BOARD_ROWS][BOARD_COLS], Float2 boardPos[BOARD_ROWS][BOARD_COLS], GameLayout* pLayout)
{
	switch (pBullet->mode)
	{
	case MODE_MOVE:
	{
		pBullet->x += pBullet->vx;
		pBullet->y += pBullet->vy;

		if (pBullet->x < pLayout->leftWallX || pBullet->x > pLayout->rightWallX) {
			pBullet->vx = -pBullet->vx;
			if (pBullet->x < pLayout->leftWallX) pBullet->x = pLayout->leftWallX;
			if (pBullet->x > pLayout->rightWallX) pBullet->x = pLayout->rightWallX;
		}

		bool isHit = false;

		if (pBullet->y <= pLayout->boardStartY - pLayout->circleRadius) {
			isHit = true;
		}

		for (int row = 0; row < BOARD_ROWS; ++row) {
			int colsInRow = (row % 2 == 1) ? BOARD_COLS - 1 : BOARD_COLS;
			for (int col = 0; col < colsInRow; ++col) {
				if (board[row][col] != -1) {
					float dx = pBullet->x - boardPos[row][col].x;
					float dy = pBullet->y - boardPos[row][col].y;
					float dist = sqrtf(dx * dx + dy * dy);

					if (dist <= pLayout->circleRadius * 2.0f - 2.0f) {
						isHit = true;
						break;
					}
				}
			}
			if (isHit) break;
		}

		if (isHit) {
			float minDistance = 99999.0f;
			int hitRow = -1;
			int hitCol = -1;

			for (int row = 0; row < BOARD_ROWS; ++row) {
				int colsInRow = (row % 2 == 1) ? BOARD_COLS - 1 : BOARD_COLS;
				for (int col = 0; col < colsInRow; ++col) {
					if (board[row][col] == -1) {
						float dx = pBullet->x - boardPos[row][col].x;
						float dy = pBullet->y - boardPos[row][col].y;
						float dist = sqrtf(dx * dx + dy * dy);

						if (dist < minDistance) {
							minDistance = dist;
							hitRow = row;
							hitCol = col;
						}
					}
				}
			}

			if (hitRow != -1 && hitCol != -1) {
				board[hitRow][hitCol] = pBullet->colorIndex;
				pBullet->x = boardPos[hitRow][hitCol].x;
				pBullet->y = boardPos[hitRow][hitCol].y;
				//着地した座標を保存
				pBullet->hitRow = hitRow;
				pBullet->hitCol = hitCol;
			}

			pBullet->mode = MODE_LANDED;
		}
		break;
	}
	case MODE_LANDED:
		if (pBullet->hitRow != -1 && pBullet->hitCol != -1) {
			CheckAndRemoveMatches(board, pBullet->hitRow, pBullet->hitCol);
		}
		pBullet->mode = MODE_WAIT;
		break;
	case MODE_WAIT:
		pBullet->shootCount++;
		if (7 <= pBullet->shootCount)
		{
			ShiftBoardDown(boardPos, pLayout);
			pBullet->shootCount = 0;
		}
		pBullet->colorIndex = pBullet->nextColorIndex;
		pBullet->nextColorIndex = GetRand(COLOR_MAX - 1);
		pBullet->mode = MODE_STOP;
		break;
	}
}

void DrawGame(const Bullet& bullet, int board[BOARD_ROWS][BOARD_COLS], const GameLayout& layout, int bgHandle)
{
	DrawGraph(0, 0, bgHandle, TRUE);

	for (int row = 0; row < BOARD_ROWS; ++row) {
		int colsInRow = (row % 2 == 1) ? BOARD_COLS - 1 : BOARD_COLS;
		for (int col = 0; col < colsInRow; ++col) {
			float offsetX = (row % 2 == 1) ? layout.circleRadius : 0.0f;
			float x = layout.boardStartX + col * (layout.circleRadius * 2) + offsetX;
			float y = layout.boardStartY + row * (layout.circleRadius * 1.8f);

			DrawCircle((int)x, (int)y, (int)layout.circleRadius, GetColor(128, 128, 128), FALSE);

			if (board[row][col] != -1) {
				DrawCircle((int)x, (int)y, (int)layout.circleRadius, ballColors[board[row][col]], TRUE);
			}
		}
	}

	DrawLine((int)layout.circleX, (int)layout.circleY,
		(int)(layout.circleX + cos(bullet.angle) * 50),
		(int)(layout.circleY + sin(bullet.angle) * 50),
		GetColor(0, 255, 0));

	if (bullet.mode == MODE_STOP || bullet.mode == MODE_MOVE) {
		float drawX = (bullet.mode == MODE_STOP) ? layout.circleX : bullet.x;
		float drawY = (bullet.mode == MODE_STOP) ? layout.circleY : bullet.y;
		DrawCircle((int)drawX, (int)drawY, (int)layout.circleRadius, ballColors[bullet.colorIndex], TRUE);
	}

	DrawCircle(WINDOW_WIDTH - 450, 450, (int)layout.circleRadius, ballColors[bullet.nextColorIndex], TRUE);
	DrawFormatString(WINDOW_WIDTH - 500, 450, GetColor(255, 255, 255), "NEXT");

	DrawLine(0, 400, WINDOW_WIDTH, 400, GetColor(255, 255, 255));
	DrawLine(WINDOW_WIDTH / 2 - 150, 50, WINDOW_WIDTH / 2 - 150, WINDOW_HEIGHT, GetColor(255, 255, 255));
	DrawLine(WINDOW_WIDTH / 2 + 144, 50, WINDOW_WIDTH / 2 + 144, WINDOW_HEIGHT, GetColor(255, 255, 255));

	DrawFormatString(0, 0, GetColor(255, 255, 255), "Bullet X: %.1f Y: %.1f", bullet.x, bullet.y);
	DrawFormatString(0, 20, GetColor(255, 255, 255), "Shoot Count: %d / 7", bullet.shootCount);   
}
//================================================================
//
//================================================================
void ShiftBoardDown(Float2 boardPos[BOARD_ROWS][BOARD_COLS], GameLayout* pLayout)
{
	pLayout->boardStartY += (pLayout->circleRadius * 1.8f);

	for (int row = 0; row < BOARD_ROWS; ++row) {
		int colsInRow = (row % 2 == 1) ? BOARD_COLS - 1 : BOARD_COLS;
		for (int col = 0; col < BOARD_COLS; ++col) {
			if (col < colsInRow) {
				float offsetX = (row % 2 == 1) ? pLayout->circleRadius : 0.0f;
				boardPos[row][col].x = pLayout->boardStartX + col * (pLayout->circleRadius * 2) + offsetX;
				boardPos[row][col].y = pLayout->boardStartY + row * (pLayout->circleRadius * 1.8f);
			}
		}
	}
}

//=========================================================
//盤面の移動処理を行う関数 
// =========================================================
// マスが盤面の範囲内にあるかをチェックする関数
bool IsValidCell(int row, int col) {
	if (row < 0 || row >= BOARD_ROWS) return false;
	int colsInRow = (row % 2 == 1) ? BOARD_COLS - 1 : BOARD_COLS;
	if (col < 0 || col >= colsInRow) return false;
	return true;
}
 

// 六角形配置における「周り6方向のマス」の座標を取得する関数
void GetAdjacent(int row, int col, int adj[6][2]) {
	adj[0][0] = row;     adj[0][1] = col - 1; // 左
	adj[1][0] = row;     adj[1][1] = col + 1; // 右

	// 偶数段と奇数段で、上下の斜めマスの計算方法が変わる
	if (row % 2 == 0) {
		adj[2][0] = row - 1; adj[2][1] = col - 1; // 左上
		adj[3][0] = row - 1; adj[3][1] = col;     // 右上
		adj[4][0] = row + 1; adj[4][1] = col - 1; // 左下
		adj[5][0] = row + 1; adj[5][1] = col;     // 右下
	}
	else {
		adj[2][0] = row - 1; adj[2][1] = col;     // 左上
		adj[3][0] = row - 1; adj[3][1] = col + 1; // 右上
		adj[4][0] = row + 1; adj[4][1] = col;     // 左下
		adj[5][0] = row + 1; adj[5][1] = col + 1; // 右下
	}
}

// 同じ色の玉が3つ以上繋がっているか調べ、繋がっていれば消す関数
void CheckAndRemoveMatches(int board[BOARD_ROWS][BOARD_COLS], int startRow, int startCol) {
	if (!IsValidCell(startRow, startCol) || board[startRow][startCol] == -1) return;

	int targetColor = board[startRow][startCol];
	bool visited[BOARD_ROWS][BOARD_COLS] = { false };

	// 探索用のリスト（ここに次々と周りのマスを入れて調べていく）
	int stack[BOARD_ROWS * BOARD_COLS][2];
	int stackSize = 0;

	// 繋がっていると判定されたマスの記録リスト
	int connected[BOARD_ROWS * BOARD_COLS][2];
	int connectCount = 0;

	// スタート地点を登録
	stack[stackSize][0] = startRow;
	stack[stackSize][1] = startCol;
	stackSize++;
	visited[startRow][startCol] = true;

	// 周りのマスを次々と調べていく
	while (stackSize > 0) {
		stackSize--;
		int r = stack[stackSize][0];
		int c = stack[stackSize][1];

		connected[connectCount][0] = r;
		connected[connectCount][1] = c;
		connectCount++;

		int adj[6][2];
		GetAdjacent(r, c, adj);
		for (int i = 0; i < 6; i++) {
			int nr = adj[i][0];
			int nc = adj[i][1];
			// 範囲内で、まだ調べていなくて、同じ色ならリストに追加
			if (IsValidCell(nr, nc) && !visited[nr][nc] && board[nr][nc] == targetColor) {
				visited[nr][nc] = true;
				stack[stackSize][0] = nr;
				stack[stackSize][1] = nc;
				stackSize++;
			}
		}
	}

	// もし3つ以上繋がっていたら、すべて消去（-1）にする
	if (connectCount >= 3) {
		for (int i = 0; i < connectCount; i++) {
			int r = connected[i][0];
			int c = connected[i][1];
			board[r][c] = -1;
		}

		// 繋がっていた玉が消えたので、「宙に浮いた玉」がないかチェックして落とす
		DropFloatingBalls(board);
	}
}

// 天井に繋がっていない（宙に浮いた）玉をすべて落とす（消去する）関数
void DropFloatingBalls(int board[BOARD_ROWS][BOARD_COLS]) {
	bool connectedToCeiling[BOARD_ROWS][BOARD_COLS] = { false };

	int stack[BOARD_ROWS * BOARD_COLS][2];
	int stackSize = 0;

	// まず、天井（一番上の段: row=0）にある玉をすべてリストに登録する
	for (int col = 0; col < BOARD_COLS; col++) {
		if (board[0][col] != -1) {
			stack[stackSize][0] = 0;
			stack[stackSize][1] = col;
			stackSize++;
			connectedToCeiling[0][col] = true;
		}
	}

	// 天井から繋がっている玉を次々と探して「繋がっているよ」とマークをつける
	while (stackSize > 0) {
		stackSize--;
		int r = stack[stackSize][0];
		int c = stack[stackSize][1];

		int adj[6][2];
		GetAdjacent(r, c, adj);
		for (int i = 0; i < 6; i++) {
			int nr = adj[i][0];
			int nc = adj[i][1];
			if (IsValidCell(nr, nc) && !connectedToCeiling[nr][nc] && board[nr][nc] != -1) {
				connectedToCeiling[nr][nc] = true;
				stack[stackSize][0] = nr;
				stack[stackSize][1] = nc;
				stackSize++;
			}
		}
	}

	// 盤面全体をチェックし、「玉があるのに天井に繋がっていない」ものを消去（落下）する
	for (int r = 0; r < BOARD_ROWS; r++) {
		int colsInRow = (r % 2 == 1) ? BOARD_COLS - 1 : BOARD_COLS;
		for (int c = 0; c < colsInRow; c++) {
			if (board[r][c] != -1 && !connectedToCeiling[r][c]) {
				board[r][c] = -1; // 今回はアニメーションを作らず、盤面から消滅させることで「落下」とします
			}
		}
	}
}