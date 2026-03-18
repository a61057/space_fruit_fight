#include <easyx/graphics.h>
#include <conio.h>
#include <time.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
#include <windows.h>
#include <fstream>
#include <cmath>
#include <string>
#include <vector>

using namespace std;

// 游戏常量
const int WIDTH = 800;
const int HEIGHT = 700;
const int BASKET_WIDTH = 70;
const int BASKET_HEIGHT = 20;
const int BASKET_Y = HEIGHT - 60;
const int FRUIT_SIZE = 20;
const int MAX_FRUITS = 30;
const int MAX_BULLETS = 20;
const int MAX_HEALTH = 100;
const int MAX_PARTICLES = 100;
const int MAX_PROPS = 10;

// 预计算的 sin 值查找表 (用于子弹角度，-0.2 到 0.2 范围)
const float SIN_TABLE[3] = { -0.198669f, 0.0f, 0.198669f };

// 游戏模式
enum GameMode {
	MODE_ENDLESS,    // 无尽模式
	MODE_LEVEL,     // 关卡模式
	MODE_STORY      // 剧情模式
};

// 游戏状态
enum GameState {
	MENU,
	MODE_SELECT,    // 模式选择
	DIFFICULTY_SELECT, // 难度选择
	PLAYING,
	PAUSED,
	GAMEOVER,
	HELP,
	HIGH_SCORES,
	EXIT_CONFIRM    // 退出确认
};

// 水果类型
enum FruitType {
	FRUIT_GOOD = 0,
	FRUIT_BAD,
	FRUIT_SUPER,
	FRUIT_BOMB,
	FRUIT_GOLD,
	FRUIT_LIGHTNING,
	FRUIT_SLOW,
	FRUIT_MISSILE    // 新增导弹类型
};

// 道具类型
enum PropType {
	PROP_TRIPLE,
	PROP_PIERCE,
	PROP_INVINCIBLE
};

// 粒子结构
struct Particle {
	int x, y;
	float vx, vy;
	int life;
	int maxLife;
	COLORREF color;
	bool active;
	int size;
};

// 道具结构
struct Prop {
	int x, y;
	int type;
	bool active;
	int speed;
	float rotation;
	float scale;
};

// 水果结构
struct Fruit {
	int x, y;
	int type;
	bool active;
	int speed;
	float rotation;
	float scale;
	int pulseTimer;
};

// 子弹结构
struct Bullet {
	int x, y;
	bool active;
	int speed;
	bool pierce;
	float angle;
	COLORREF color;
};

// 关卡结构
struct Level {
	int targetScore;
	int spawnRateBase;
	int badProbBase;
	float speedMultiplier;
	COLORREF bgColor;
	string name;
};

class FruitGame {
private:
	GameState state;
	int menuSelection;
	int pauseSelection;
	int exitSelection;
	int difficultySelection;
	
	int basketX;
	int score;
	int health;
	Fruit fruits[MAX_FRUITS];
	Bullet bullets[MAX_BULLETS];
	Particle particles[MAX_PARTICLES];
	Prop props[MAX_PROPS];
	bool gameOver;
	int frameCount;
	int activeFruitCount;
	int activeBulletCount;
	int activeParticleCount;
	int activePropCount;
	int combo;
	int shootCooldown;
	IMAGE background;
	
	// 美化变量
	float basketGlow;
	int screenShake;
	float comboScale;
	COLORREF bgGradient[2];
	float titleFloat;
	int starfield[100][2];
	unsigned char starBrightness[100];
	
	// 游戏模式
	GameMode gameMode;
	int modeSelection;
	
	// 剧情模式
	int storyProgress;
	bool storyActive;
	int storyTextTimer;
	char storyText[200];
	
	// 难度与关卡
	int difficulty;
	int scoreForNextDifficulty;
	int propEffectTimer[3];
	int originalBulletSpeed;
	float fruitSpeedFactor;

	// 最高分（按模式分类）
	int highScores[3][10]; // 历史最高分记录（[模式][排名]）
	int highScoreCounts[3]; // 各模式的记录数量
	int modeHighScores[3]; // 各模式的最高分
	
	// 关卡系统
	int currentLevel;
	int levelTarget;
	bool levelComplete;
	int levelCompleteTimer;
	vector<Level> levelData;
	
public:
	FruitGame() {
		state = MENU;
		menuSelection = 0;
		pauseSelection = 0;
		exitSelection = 0;
		difficultySelection = 0;
		
		basketX = (WIDTH - BASKET_WIDTH) / 2;
		score = 0;
		health = MAX_HEALTH;
		gameOver = false;
		frameCount = 0;
		activeFruitCount = 0;
		activeBulletCount = 0;
		activeParticleCount = 0;
		activePropCount = 0;
		combo = 0;
		shootCooldown = 0;
		
		// 初始化美化变量
		basketGlow = 0.0f;
		screenShake = 0;
		comboScale = 1.0f;
		titleFloat = 0.0f;
		bgGradient[0] = RGB(10, 10, 30);
		bgGradient[1] = RGB(30, 20, 50);
		
		// 初始化游戏模式
		gameMode = MODE_ENDLESS;
		modeSelection = 0;
		
		// 初始化剧情模式
		storyProgress = 0;
		storyActive = false;
		storyTextTimer = 0;
		storyText[0] = '\0';
		
		// 初始化星星
		for (int i = 0; i < 100; i++) {
			starfield[i][0] = rand() % WIDTH;
			starfield[i][1] = rand() % HEIGHT;
			starBrightness[i] = 100 + rand() % 156;
		}
		
		// 初始化关卡数据
		initLevels();
		currentLevel = 1;
		levelComplete = false;
		levelCompleteTimer = 0;
		levelTarget = getCurrentLevelData().targetScore;
		
		difficulty = 1;
		scoreForNextDifficulty = 200;
		for (int i = 0; i < 3; i++) propEffectTimer[i] = 0;
		originalBulletSpeed = 8;
		fruitSpeedFactor = 1.0f;
		
		// 初始化最高分
		for (int m = 0; m < 3; m++) {
			modeHighScores[m] = 0;
			highScoreCounts[m] = 0;
			for (int i = 0; i < 10; i++) highScores[m][i] = 0;
		}
		loadHighScore();
		
		for (int i = 0; i < MAX_FRUITS; i++) {
			fruits[i].active = false;
			fruits[i].rotation = 0.0f;
			fruits[i].scale = 1.0f;
			fruits[i].pulseTimer = 0;
		}
		for (int i = 0; i < MAX_BULLETS; i++) {
			bullets[i].active = false;
			bullets[i].pierce = false;
			bullets[i].color = CYAN;
		}
		for (int i = 0; i < MAX_PARTICLES; i++) particles[i].active = false;
		for (int i = 0; i < MAX_PROPS; i++) {
			props[i].active = false;
			props[i].rotation = 0.0f;
			props[i].scale = 1.0f;
		}
		
		srand((unsigned int)time(NULL));
		
		// 加载背景图片
		loadimage(&background, _T("background.jpg"), WIDTH, HEIGHT, true);
		if (background.getwidth() == 0) {
			createGradientBackground();
		}
	}
	
	void initLevels() {
		levelData.clear();
		// 关卡模式的关卡设计（降低难度）
		levelData.push_back({ 100, 25, 15, 0.9f, RGB(30, 30, 50), "新手村" });
		levelData.push_back({ 300, 28, 18, 0.95f, RGB(40, 20, 50), "果园" });
		levelData.push_back({ 600, 32, 22, 1.0f, RGB(50, 20, 40), "丛林" });
		levelData.push_back({ 1000, 36, 26, 1.05f, RGB(60, 30, 30), "火山" });
		levelData.push_back({ 1500, 40, 30, 1.1f, RGB(20, 20, 70), "冰原" });
		levelData.push_back({ 2100, 44, 34, 1.15f, RGB(70, 40, 20), "沙漠" });
		levelData.push_back({ 2800, 48, 38, 1.2f, RGB(30, 60, 40), "绿洲" });
		levelData.push_back({ 3600, 52, 42, 1.25f, RGB(50, 20, 60), "太空" });
		levelData.push_back({ 4500, 56, 46, 1.3f, RGB(20, 50, 70), "月球" });
		levelData.push_back({ 5500, 60, 50, 1.35f, RGB(80, 20, 30), "最终 boss" });
	}
	
	Level getCurrentLevelData() {
		int index = min(currentLevel - 1, (int)levelData.size() - 1);
		if (currentLevel > (int)levelData.size()) {
			// 无限关卡：基于最后一个关卡递增（降低难度增长）
			Level base = levelData.back();
			int extra = currentLevel - (int)levelData.size();
			base.targetScore += extra * 200;
			base.spawnRateBase = min(65, base.spawnRateBase + extra); // 降低增长
			base.badProbBase = min(55, base.badProbBase + extra); // 降低增长
			base.speedMultiplier += extra * 0.03f; // 降低增长
			return base;
		}
		return levelData[index];
	}
	
	void nextLevel() {
		currentLevel++;
		levelComplete = false;
		levelCompleteTimer = 0;
		// 奖励：恢复20%生命
		health = min(health + MAX_HEALTH / 5, MAX_HEALTH);
		// 更新目标分数
		levelTarget = getCurrentLevelData().targetScore;
		// 特效
		spawnParticle(WIDTH / 2, HEIGHT / 2, RGB(255, 255, 0), 30);
		
		// 剧情模式的关卡对话
		if (gameMode == MODE_STORY) {
			storyActive = true;
			storyTextTimer = 180; // 3秒
			switch (currentLevel) {
				case 1:
					strcpy(storyText, "欢迎来到太空水果大战！准备开始你的冒险吧！");
					break;
				case 2:
					strcpy(storyText, "果园里的水果变得异常活跃...");
					break;
				case 3:
					strcpy(storyText, "丛林中似乎有什么在等待着你...");
					break;
				case 4:
					strcpy(storyText, "火山地带的水果散发着危险的气息...");
					break;
				case 5:
					strcpy(storyText, "冰原的寒冷让水果变得更加坚硬...");
					break;
				case 6:
					strcpy(storyText, "沙漠的高温让水果变得更加多汁...");
					break;
				case 7:
					strcpy(storyText, "绿洲的水源让水果变得更加新鲜...");
					break;
				case 8:
					strcpy(storyText, "太空的失重让水果漂浮起来...");
					break;
				case 9:
					strcpy(storyText, "月球的低重力让水果缓慢下落...");
					break;
				case 10:
					strcpy(storyText, "最终的挑战即将来临，准备好面对 boss 了吗？");
					break;
				default:
					strcpy(storyText, "继续你的冒险，挑战更高的分数！");
					break;
			}
		}
	}
	
	void checkLevelComplete() {
		if (!levelComplete && score >= levelTarget) {
			levelComplete = true;
			levelCompleteTimer = 60; // 显示1秒动画
			
			// 关卡模式的胜利条件
			if (gameMode == MODE_LEVEL && currentLevel >= (int)levelData.size()) {
				// 通关所有关卡
				state = GAMEOVER;
				// 特殊的通关消息
				// 这里可以添加通关动画或消息
			}
		}
	}
	
	void updateLevelComplete() {
		if (levelCompleteTimer > 0) {
			levelCompleteTimer--;
			if (levelCompleteTimer == 0) {
				nextLevel();
			}
		}
	}
	
	void createGradientBackground() {
		IMAGE grad(WIDTH, HEIGHT);
		DWORD* pBuf = GetImageBuffer(&grad);
		for (int y = 0; y < HEIGHT; y++) {
			float ratio = (float)y / HEIGHT;
			int r = (int)((GetRValue(bgGradient[0]) * (1 - ratio) + GetRValue(bgGradient[1]) * ratio));
			int g = (int)((GetGValue(bgGradient[0]) * (1 - ratio) + GetGValue(bgGradient[1]) * ratio));
			int b = (int)((GetBValue(bgGradient[0]) * (1 - ratio) + GetBValue(bgGradient[1]) * ratio));
			COLORREF color = RGB(r, g, b);
			for (int x = 0; x < WIDTH; x++) {
				pBuf[y * WIDTH + x] = color;
			}
		}
		background = grad;
	}
	
	void resetGame() {
		basketX = (WIDTH - BASKET_WIDTH) / 2;
		score = 0;
		health = MAX_HEALTH;
		gameOver = false;
		frameCount = 0;
		activeFruitCount = 0;
		activeBulletCount = 0;
		activeParticleCount = 0;
		activePropCount = 0;
		combo = 0;
		shootCooldown = 0;
		
		// 重置关卡
		currentLevel = 1;
		levelComplete = false;
		levelCompleteTimer = 0;
		levelTarget = getCurrentLevelData().targetScore;
		
		// 保持游戏模式
		modeSelection = 0;
		
		difficulty = 1;
		scoreForNextDifficulty = 200;
		for (int i = 0; i < 3; i++) propEffectTimer[i] = 0;
		fruitSpeedFactor = 1.0f;
		// 保留历史最高分记录
		loadHighScore();
		
		for (int i = 0; i < MAX_FRUITS; i++) {
			fruits[i].active = false;
			fruits[i].rotation = 0.0f;
			fruits[i].scale = 1.0f;
		}
		for (int i = 0; i < MAX_BULLETS; i++) {
			bullets[i].active = false;
			bullets[i].pierce = false;
		}
		for (int i = 0; i < MAX_PARTICLES; i++) particles[i].active = false;
		for (int i = 0; i < MAX_PROPS; i++) {
			props[i].active = false;
			props[i].rotation = 0.0f;
			props[i].scale = 1.0f;
		}
	}
	
	void loadHighScore() {
		ifstream file("highscore.dat", ios::binary);
		if (file.is_open()) {
			// 读取各模式的最高分
			for (int m = 0; m < 3; m++) {
				file.read((char*)&modeHighScores[m], sizeof(int));
				file.read((char*)&highScoreCounts[m], sizeof(int));
				if (highScoreCounts[m] > 10) highScoreCounts[m] = 10;
				file.read((char*)highScores[m], sizeof(int) * highScoreCounts[m]);
			}
			file.close();
		}
		else {
			// 初始化所有模式的分数
			for (int m = 0; m < 3; m++) {
				modeHighScores[m] = 0;
				highScoreCounts[m] = 0;
				for (int i = 0; i < 10; i++) highScores[m][i] = 0;
			}
		}
	}
	
	void saveHighScore() {
		if (score > 0) {
			int mode = gameMode;
			
			// 添加新分数到对应模式的历史记录
			if (highScoreCounts[mode] < 10) {
				highScores[mode][highScoreCounts[mode]++] = score;
			} else if (score > highScores[mode][9]) {
				highScores[mode][9] = score;
			}
			
			// 排序历史记录（从高到低）
			for (int i = 0; i < highScoreCounts[mode] - 1; i++) {
				for (int j = i + 1; j < highScoreCounts[mode]; j++) {
					if (highScores[mode][i] < highScores[mode][j]) {
						int temp = highScores[mode][i];
						highScores[mode][i] = highScores[mode][j];
						highScores[mode][j] = temp;
					}
				}
			}
			
			// 更新对应模式的最高分
			if (score > modeHighScores[mode]) {
				modeHighScores[mode] = score;
			}
			
			// 保存到文件
			ofstream file("highscore.dat", ios::binary);
			if (file.is_open()) {
				// 保存各模式的分数
				for (int m = 0; m < 3; m++) {
					file.write((char*)&modeHighScores[m], sizeof(int));
					file.write((char*)&highScoreCounts[m], sizeof(int));
					file.write((char*)highScores[m], sizeof(int) * highScoreCounts[m]);
				}
				file.close();
			}
		}
	}
	
	void updateDifficulty() {
		if (score >= scoreForNextDifficulty && difficulty < 5) {
			difficulty++;
			scoreForNextDifficulty += 300;
			screenShake = 5;
			spawnParticle(WIDTH / 2, HEIGHT / 2, RGB(255, 255, 255), 20, 2.0f);
		}
	}
	
	void spawnParticle(int x, int y, COLORREF color, int count = 1, float scale = 1.0f) {
		for (int c = 0; c < count; c++) {
			for (int i = 0; i < MAX_PARTICLES; i++) {
				if (!particles[i].active) {
					float angle = (rand() % 360) * 3.14159f / 180.0f;
					float speed = (rand() % 5 + 2) * scale;
					particles[i].x = x;
					particles[i].y = y;
					particles[i].vx = cos(angle) * speed;
					particles[i].vy = sin(angle) * speed;
					particles[i].life = 20 + rand() % 20;
					particles[i].maxLife = particles[i].life;
					particles[i].color = color;
					particles[i].active = true;
					particles[i].size = 2 + rand() % 3;
					activeParticleCount++;
					break;
				}
			}
		}
	}
	
	void spawnProp(int x, int y) {
		if (activePropCount >= MAX_PROPS) return;
		for (int i = 0; i < MAX_PROPS; i++) {
			if (!props[i].active) {
				props[i].x = x;
				props[i].y = y;
				props[i].type = rand() % 3;
				props[i].speed = 3;
				props[i].active = true;
				props[i].rotation = 0.0f;
				props[i].scale = 1.0f;
				activePropCount++;
				break;
			}
		}
	}
	
	void spawnFruit() {
		Level lev = getCurrentLevelData();
		int spawnRate = lev.spawnRateBase + difficulty * 2; // 降低生成率增长
		int spawnInterval = max(2, 5 - difficulty / 3); // 增加生成间隔
		
		// 根据游戏模式调整生成频率
		if (gameMode == MODE_ENDLESS) {
			spawnInterval = max(2, 4 - difficulty / 3); // 无尽模式稍快
		} else if (gameMode == MODE_STORY) {
			spawnInterval = max(3, 6 - difficulty / 3); // 剧情模式更慢
		}
		
		if (frameCount % spawnInterval == 0 && activeFruitCount < MAX_FRUITS) {
			if (rand() % 100 < spawnRate) {
				for (int i = 0; i < MAX_FRUITS; i++) {
					if (!fruits[i].active) {
						fruits[i].x = rand() % (WIDTH - FRUIT_SIZE);
						fruits[i].y = 0;
						fruits[i].rotation = 0.0f;
						fruits[i].scale = 1.0f;
						fruits[i].pulseTimer = 0;
						
						int r = rand() % 100;
						int badProb = lev.badProbBase + difficulty * 3;
						int superProb = 10;
						int bombProb = 10 - difficulty;
						int goldProb = 5;
						int lightningProb = 5;
						int missileProb = 5;   // 新增导弹概率
						
						// 根据游戏模式调整概率
						if (gameMode == MODE_ENDLESS) {
							badProb += 5; // 无尽模式更多坏水果
							missileProb += 3; // 更多导弹
						} else if (gameMode == MODE_STORY) {
							superProb += 5; // 剧情模式更多好道具
							goldProb += 3;
						}
						
						// 重新计算阈值
						int threshold1 = 50 - difficulty * 3;
						int threshold2 = threshold1 + badProb;
						int threshold3 = threshold2 + superProb;
						int threshold4 = threshold3 + bombProb;
						int threshold5 = threshold4 + goldProb;
						int threshold6 = threshold5 + lightningProb;
						int threshold7 = threshold6 + missileProb;  // 新增导弹阈值
						
						if (r < threshold1) {
							fruits[i].type = FRUIT_GOOD;
							fruits[i].speed = (int)((1 + rand() % 2) * lev.speedMultiplier); // 降低速度
						}
						else if (r < threshold2) {
							fruits[i].type = FRUIT_BAD;
							fruits[i].speed = (int)((2 + rand() % 2) * lev.speedMultiplier); // 降低速度
						}
						else if (r < threshold3) {
							fruits[i].type = FRUIT_SUPER;
							fruits[i].speed = (int)((1 + rand() % 2) * lev.speedMultiplier);
						}
						else if (r < threshold4) {
							fruits[i].type = FRUIT_BOMB;
							fruits[i].speed = (int)((2 + rand() % 2) * lev.speedMultiplier); // 降低速度
						}
						else if (r < threshold5) {
							fruits[i].type = FRUIT_GOLD;
							fruits[i].speed = (int)((1 + rand() % 2) * lev.speedMultiplier); // 降低速度
						}
						else if (r < threshold6) {
							fruits[i].type = FRUIT_LIGHTNING;
							fruits[i].speed = (int)((2 + rand() % 2) * lev.speedMultiplier); // 降低速度
						}
						else if (r < threshold7) {
							fruits[i].type = FRUIT_MISSILE;   // 导弹
							fruits[i].speed = (int)((2 + rand() % 2) * lev.speedMultiplier); // 降低速度
						}
						else {
							fruits[i].type = FRUIT_SLOW;
							fruits[i].speed = (int)((1 + rand() % 2) * lev.speedMultiplier); // 降低速度
						}
						
						fruits[i].active = true;
						activeFruitCount++;
						break;
					}
				}
			}
		}
	}
	
	void shootBullet() {
		if (activeBulletCount >= MAX_BULLETS) return;
		int bulletSpeed = originalBulletSpeed;
		bool pierce = (propEffectTimer[1] > 0);
		
		if (propEffectTimer[0] > 0) {
			for (int i = 0; i < 3; i++) {
				for (int j = 0; j < MAX_BULLETS; j++) {
					if (!bullets[j].active) {
						bullets[j].x = basketX + BASKET_WIDTH / 2;
						bullets[j].y = BASKET_Y - 10;
						bullets[j].active = true;
						bullets[j].speed = bulletSpeed;
						bullets[j].pierce = pierce;
						bullets[j].angle = (i - 1) * 0.2f;
						bullets[j].color = pierce ? RGB(255, 165, 0) : RGB(100, 255, 255);
						activeBulletCount++;
						break;
					}
				}
			}
		}
		else {
			for (int i = 0; i < MAX_BULLETS; i++) {
				if (!bullets[i].active) {
					bullets[i].x = basketX + BASKET_WIDTH / 2;
					bullets[i].y = BASKET_Y - 10;
					bullets[i].active = true;
					bullets[i].speed = bulletSpeed;
					bullets[i].pierce = pierce;
					bullets[i].angle = 0.0f;
					bullets[i].color = CYAN;
					activeBulletCount++;
					break;
				}
			}
		}
	}
	
	void updateBullets() {
		for (int i = 0; i < MAX_BULLETS; i++) {
			if (!bullets[i].active) continue;
			
			Bullet& b = bullets[i];
			// 使用查找表替代 sin 计算
			int angleIndex = (int)((b.angle + 0.2f) * 2.5f + 0.5f);
			angleIndex = max(0, min(2, angleIndex));
			b.x += (int)(SIN_TABLE[angleIndex] * 2);
			b.y -= b.speed;
			
			if (b.y < 0 || b.x < 0 || b.x > WIDTH) {
				b.active = false;
				activeBulletCount--;
				continue;
			}
			
			int bx = b.x, by = b.y;
			for (int j = 0; j < MAX_FRUITS; j++) {
				if (!fruits[j].active) continue;
				
				Fruit& f = fruits[j];
				if (bx > f.x && bx < f.x + FRUIT_SIZE &&
				    by > f.y && by < f.y + FRUIT_SIZE) {
					
					handleHit(b, f);
					
					if (!b.pierce) {
						b.active = false;
						activeBulletCount--;
					}
					break;
				}
			}
		}
	}
	
	void handleHit(Bullet& bullet, Fruit& fruit) {
		COLORREF color;
		int particleCount = 8;
		switch (fruit.type) {
			case FRUIT_GOOD: color = GREEN; particleCount = 10; break;
			case FRUIT_BAD: color = RED; particleCount = 12; break;
			case FRUIT_SUPER: color = YELLOW; particleCount = 15; break;
			case FRUIT_BOMB: color = RGB(100, 100, 100); particleCount = 20; break;
			case FRUIT_GOLD: color = RGB(255, 215, 0); particleCount = 15; break;
			case FRUIT_LIGHTNING: color = RGB(0, 255, 255); particleCount = 12; break;
			case FRUIT_SLOW: color = RGB(0, 0, 255); particleCount = 12; break;
			case FRUIT_MISSILE: color = RGB(255, 0, 0); particleCount = 30; break;   // 导弹击中粒子
			default: color = WHITE;
		}
		spawnParticle(fruit.x + FRUIT_SIZE / 2, fruit.y + FRUIT_SIZE / 2, color, particleCount, 1.5f);
		
		int baseScore = 0;
		switch (fruit.type) {
		case FRUIT_GOOD:
			baseScore = 5;
			combo++;
			break;
		case FRUIT_BAD:
			baseScore = 10;
			combo += 2;
			break;
		case FRUIT_SUPER:
			baseScore = 30;
			combo += 5;
			health = min(health + 5, MAX_HEALTH);
			break;
		case FRUIT_BOMB:
			combo = 0;
			screenShake = 10;
			break;
		case FRUIT_GOLD:
			baseScore = 10;
			combo += 2;
			break;
		case FRUIT_LIGHTNING:
			baseScore = 15;
			combo += 3;
			propEffectTimer[1] += 300;
			break;
		case FRUIT_SLOW:
			baseScore = 15;
			combo += 3;
			fruitSpeedFactor = 0.5f;
			propEffectTimer[2] = 300;
			break;
			case FRUIT_MISSILE:   // 导弹被子弹击中
			baseScore = 50;
			combo += 5;
			// 爆炸清除所有其他水果
			for (int k = 0; k < MAX_FRUITS; k++) {
				if (fruits[k].active && &fruits[k] != &fruit) {
					spawnParticle(fruits[k].x + FRUIT_SIZE/2, fruits[k].y + FRUIT_SIZE/2, RGB(255, 100, 0), 5);
					fruits[k].active = false;
					activeFruitCount--;
				}
			}
			break;
		}
		
		if (fruit.type == FRUIT_GOLD) {
			score += baseScore * 2;
		}
		else {
			score += baseScore;
		}
		
		// 生成道具（排除炸弹和导弹）
		if (fruit.type != FRUIT_BOMB && fruit.type != FRUIT_MISSILE && rand() % 100 < 20) {
			spawnProp(fruit.x, fruit.y);
		}
		
		fruit.active = false;
		activeFruitCount--;
		
		comboScale = 1.5f;
	}
	
	void updateGameplay() {
		if (screenShake > 0) screenShake--;
		if (comboScale > 1.0f) comboScale -= 0.05f;
		basketGlow = sin(frameCount * 0.1f) * 0.5f + 0.5f;
		
		int moveSpeed = 10;
		if (GetAsyncKeyState(VK_LEFT) & 0x8000 || GetAsyncKeyState('A') & 0x8000) {
			basketX -= moveSpeed;
		}
		if (GetAsyncKeyState(VK_RIGHT) & 0x8000 || GetAsyncKeyState('D') & 0x8000) {
			basketX += moveSpeed;
		}
		basketX = max(0, min(basketX, WIDTH - BASKET_WIDTH));
		
		if (shootCooldown > 0) shootCooldown--;
		if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
			if (shootCooldown == 0) {
				shootBullet();
				shootCooldown = 5;
			}
		}
		
		if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
			static int escCooldown = 0;
			if (escCooldown == 0) {
				state = PAUSED;
				pauseSelection = 0;
				escCooldown = 10;
			}
			else {
				escCooldown--;
			}
		}
		
		// 作弊键：按x增加100分
		if (GetAsyncKeyState('X') & 0x8000) {
			static int xCooldown = 0;
			if (xCooldown == 0) {
				score += 100;
				xCooldown = 10;
			}
			else {
				xCooldown--;
			}
		}
		
		// 批量递减道具效果计时器
		if (propEffectTimer[0] > 0) propEffectTimer[0]--;
		if (propEffectTimer[1] > 0) propEffectTimer[1]--;
		if (propEffectTimer[2] > 0) {
			propEffectTimer[2]--;
			if (propEffectTimer[2] == 0) fruitSpeedFactor = 1.0f;
		}
		
		for (int i = 0; i < MAX_FRUITS; i++) {
			if (!fruits[i].active) continue;
			
			Fruit& f = fruits[i];
			f.rotation += 0.05f;
			if (++f.pulseTimer > 60) f.pulseTimer = 0;
			f.scale = 1.0f + sin(f.pulseTimer * 0.1f) * 0.05f;
			
			f.y += (int)(f.speed * fruitSpeedFactor);
			
			if (f.y + FRUIT_SIZE > BASKET_Y && f.y < BASKET_Y + BASKET_HEIGHT &&
			    f.x + FRUIT_SIZE > basketX && f.x < basketX + BASKET_WIDTH) {
				handleBasketCollision(f);
				continue;
			}
			
			if (f.y > HEIGHT) {
				handleFruitMiss(f);
				f.active = false;
				activeFruitCount--;
			}
		}
		
		updateBullets();
		
		for (int i = 0; i < MAX_PROPS; i++) {
			if (!props[i].active) continue;
			
			Prop& p = props[i];
			p.rotation += 0.1f;
			p.scale = 1.0f + sin(frameCount * 0.1f) * 0.1f;
			p.y += p.speed;
			
			if (p.y + 15 > BASKET_Y && p.y < BASKET_Y + BASKET_HEIGHT &&
			    p.x + 15 > basketX && p.x < basketX + BASKET_WIDTH) {
				propEffectTimer[p.type] = 300;
				p.active = false;
				activePropCount--;
				spawnParticle(p.x, p.y, RGB(255, 255, 255), 15);
				continue;
			}
			
			if (p.y > HEIGHT) {
				p.active = false;
				activePropCount--;
			}
		}
		
		for (int i = 0; i < MAX_PARTICLES; i++) {
			if (!particles[i].active) continue;
			
			Particle& p = particles[i];
			p.x += (int)p.vx;
			p.y += (int)p.vy;
			p.vy += 0.2f;
			
			if (--p.life <= 0 || p.y > HEIGHT || p.x < 0 || p.x > WIDTH) {
				p.active = false;
				activeParticleCount--;
			}
		}
		
		spawnFruit();
		updateDifficulty();
		checkLevelComplete();
		updateLevelComplete();
		
		if (frameCount % 60 == 0 && health < MAX_HEALTH) {
			health = min(health + 1, MAX_HEALTH);
		}
		
		frameCount++;
		
		if (health <= 0) {
			health = 0;
			gameOver = true;
			state = GAMEOVER;
			saveHighScore();
			spawnParticle(WIDTH / 2, HEIGHT / 2, RGB(255, 0, 0), 50, 3.0f);
		}
	}
	
	void handleBasketCollision(Fruit& fruit) {
		bool invincible = (propEffectTimer[2] > 0);
		spawnParticle(fruit.x + FRUIT_SIZE / 2, fruit.y + FRUIT_SIZE / 2, RGB(255, 255, 255), 5);
		
		switch (fruit.type) {
		case FRUIT_GOOD:
			score += 10;
			if (!invincible) health = min(health + 5, MAX_HEALTH);
			combo++;
			break;
		case FRUIT_BAD:
			if (!invincible) health -= 10; // 降低伤害
			combo = 0;
			screenShake = 5;
			break;
		case FRUIT_SUPER:
			score += 50;
			if (!invincible) health = min(health + 15, MAX_HEALTH); // 增加回血
			combo += 3;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, fruit.y + FRUIT_SIZE / 2, RGB(255, 255, 0), 20);
			break;
		case FRUIT_BOMB:
			if (!invincible) health -= 15; // 降低伤害
			combo = 0;
			screenShake = 15;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, fruit.y + FRUIT_SIZE / 2, RGB(50, 50, 50), 30);
			break;
		case FRUIT_GOLD:
			score += 20;
			if (!invincible) health = min(health + 5, MAX_HEALTH);
			combo += 2;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, fruit.y + FRUIT_SIZE / 2, RGB(255, 215, 0), 15);
			break;
		case FRUIT_LIGHTNING:
			score += 15;
			if (!invincible) health = min(health + 3, MAX_HEALTH);
			combo += 2;
			propEffectTimer[1] += 300;
			break;
		case FRUIT_SLOW:
			score += 15;
			if (!invincible) health = min(health + 3, MAX_HEALTH);
			combo += 2;
			fruitSpeedFactor = 0.5f;
			propEffectTimer[2] = 300;
			break;
			case FRUIT_MISSILE:   // 导弹落到篮子
			if (!invincible) health -= 15; // 降低伤害
			combo = 0;
			screenShake = 15;
			spawnParticle(fruit.x + FRUIT_SIZE/2, fruit.y + FRUIT_SIZE/2, RGB(255, 0, 0), 30);
			break;
		}
		// 生成道具（排除炸弹和导弹）
		if (fruit.type != FRUIT_BOMB && fruit.type != FRUIT_MISSILE && rand() % 100 < 10) {
			spawnProp(fruit.x, fruit.y);
		}
		
		fruit.active = false;
		activeFruitCount--;
	}
	
	void handleFruitMiss(Fruit& fruit) {
		bool invincible = (propEffectTimer[2] > 0);
		switch (fruit.type) {
		case FRUIT_BAD:
			if (!invincible) health -= 3; // 降低伤害
			combo = 0;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, HEIGHT, RGB(255, 0, 0), 5);
			break;
		case FRUIT_BOMB:
			if (!invincible) health -= 5; // 降低伤害
			combo = 0;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, HEIGHT, RGB(100, 100, 100), 10);
			break;
		case FRUIT_MISSILE:   // 导弹飞出屏幕底部
			if (!invincible) health -= 10; // 降低伤害
			combo = 0;
			spawnParticle(fruit.x + FRUIT_SIZE/2, HEIGHT, RGB(255, 0, 0), 20);
			break;
		}
	}
	
	void updateMenu() {
		titleFloat = sin(frameCount * 0.05f) * 10;
		if (_kbhit()) {
			int key = _getch();
			if (key == 224) {
				key = _getch();
				if (key == 72) menuSelection = (menuSelection - 1 + 5) % 5;
				else if (key == 80) menuSelection = (menuSelection + 1) % 5;
			}
			else if (key == 13) {
				switch (menuSelection) {
					case 0: state = MODE_SELECT; break; // 跳转到模式选择
					case 1: state = HIGH_SCORES; break;
					case 2: state = DIFFICULTY_SELECT; break; // 进入难度选择
					case 3: state = HELP; break;
					case 4: state = EXIT_CONFIRM; break; // 进入退出确认状态
				}
			}
		}
	}
	
	void updatePaused() {
		if (_kbhit()) {
			int key = _getch();
			// 处理方向键
			if (key == 224) {
				key = _getch();
				if (key == 72) pauseSelection = (pauseSelection - 1 + 3) % 3;
				else if (key == 80) pauseSelection = (pauseSelection + 1) % 3;
			}
			// 处理回车键
			else if (key == 13) {
				switch (pauseSelection) {
					case 0: state = PLAYING; break;
					case 1: 
						resetGame(); 
						state = PLAYING; 
						spawnParticle(WIDTH / 2, HEIGHT / 2, RGB(255, 255, 255), 30); 
						break;
					case 2: 
						state = MENU; 
						break;
				}
			}
			// 处理ESC键
			else if (key == 27) {
				state = PLAYING;
			}
		}
	}
	
	void updateHelp() {
		if (_kbhit()) {
			_getch();
			state = MENU;
		}
	}
	
	void updateStory() {
		if (storyActive) {
			if (storyTextTimer > 0) {
				storyTextTimer--;
				// 3秒内不能跳过剧情
				if (storyTextTimer == 0) {
					// 3秒结束，自动关闭剧情
					storyActive = false;
				}
			}
			else if (storyTextTimer == 0) {
				// 3秒后可以按任意键跳过
				if (_kbhit()) {
					_getch();
					storyActive = false;
					storyTextTimer = 0;
				}
			}
		}
	}
	
	void updateModeSelect() {
		if (_kbhit()) {
			int key = _getch();
			if (key == 224) {
				key = _getch();
				if (key == 72) modeSelection = (modeSelection - 1 + 3) % 3;
				else if (key == 80) modeSelection = (modeSelection + 1) % 3;
			}
			else if (key == 13) {
				switch (modeSelection) {
					case 0: gameMode = MODE_ENDLESS; break;
					case 1: gameMode = MODE_LEVEL; break;
					case 2: gameMode = MODE_STORY; storyProgress = 0; break;
				}
				resetGame();
				state = PLAYING;
				spawnParticle(WIDTH / 2, HEIGHT / 2, RGB(255, 255, 255), 30);
				
				// 剧情模式开始时显示开场剧情
				if (gameMode == MODE_STORY) {
					storyProgress = 1;
					storyActive = true;
					storyTextTimer = 180; // 3秒
					strcpy(storyText, "很久很久以前，太空果园里的水果开始变异...");
				}
			}
			else if (key == 27) {
				state = MENU;
			}
		}
	}
	
	void updateHighScores() {
		if (_kbhit()) {
			_getch();
			state = MENU;
		}
	}
	
	void updateExitConfirm() {
		if (_kbhit()) {
			int key = _getch();
			if (key == 224) {
				key = _getch();
				if (key == 72) exitSelection = (exitSelection - 1 + 2) % 2;
				else if (key == 80) exitSelection = (exitSelection + 1) % 2;
			}
			else if (key == 13) {
				switch (exitSelection) {
					case 0: closegraph(); exit(0); break; // 确认退出
					case 1: state = MENU; break; // 取消，返回主菜单
				}
			}
			else if (key == 27) state = MENU; // ESC返回主菜单
		}
	}
	
	void updateDifficultySelect() {
		if (_kbhit()) {
			int key = _getch();
			if (key == 224) {
				key = _getch();
				if (key == 72) difficultySelection = (difficultySelection - 1 + 5) % 5;
				else if (key == 80) difficultySelection = (difficultySelection + 1) % 5;
			}
			else if (key == 13) {
				difficulty = difficultySelection + 1; // 难度从1开始
				state = MENU; // 保存难度并返回主菜单
			}
			else if (key == 27) state = MENU; // ESC返回主菜单
		}
	}
	
	void updateGameOver() {
		if (_kbhit()) {
			_getch();
			state = MENU;
		}
	}
	
	void update() {
		switch (state) {
			case MENU: updateMenu(); break;
			case MODE_SELECT: updateModeSelect(); break;
			case DIFFICULTY_SELECT: updateDifficultySelect(); break;
			case PLAYING: 
				// 剧情播放时暂停游戏逻辑
				if (storyActive) {
					updateStory();
				} else {
					updateGameplay();
					updateStory();
				}
				break;
			case PAUSED: updatePaused(); break;
			case HELP: updateHelp(); break;
			case GAMEOVER: updateGameOver(); break;
			case HIGH_SCORES: updateHighScores(); break;
			case EXIT_CONFIRM: updateExitConfirm(); break;
		}
	}
	
	void drawHealthBar() {
		int barWidth = 200;
		int barHeight = 20;
		int barX = WIDTH - barWidth - 20;
		int barY = 20;
		
		setfillcolor(DARKGRAY);
		bar(barX, barY, barX + barWidth, barY + barHeight);
		
		int currentWidth = (int)((float)health / MAX_HEALTH * barWidth);
		if (propEffectTimer[2] > 0) {
			setfillcolor(RGB(255, 215, 0));
		}
		else if (health > 60) setfillcolor(GREEN);
		else if (health > 30) setfillcolor(YELLOW);
		else setfillcolor(RED);
		
		bar(barX, barY, barX + currentWidth, barY + barHeight);
		setcolor(WHITE);
		rectangle(barX - 1, barY - 1, barX + barWidth + 1, barY + barHeight + 1);
		
		char healthText[20];
		sprintf(healthText, "生命: %d/%d", health, MAX_HEALTH);
		setcolor(WHITE);
		setfont(18, 0, "微软雅黑");
		setbkmode(TRANSPARENT); // 透明背景
		outtextxy(barX, barY - 25, healthText);
	}
	
	void drawStarfield() {
		for (int i = 0; i < 100; i++) {
			unsigned char b = starBrightness[i];
			putpixel(starfield[i][0], starfield[i][1], RGB(b, b, b));
		}
	}
	
	void drawGameplay() {
		setbkmode(TRANSPARENT); // 所有文字透明背景
		
		int shakeX = (rand() % (screenShake * 2 + 1)) - screenShake;
		int shakeY = (rand() % (screenShake * 2 + 1)) - screenShake;
		
		putimage(shakeX, shakeY, &background);
		drawStarfield();
		
		// 绘制水果
		const int fruitRadius = FRUIT_SIZE / 2;
		for (int i = 0; i < MAX_FRUITS; i++) {
			if (!fruits[i].active) continue;
			
			Fruit& f = fruits[i];
			int cx = f.x + fruitRadius;
			int cy = f.y + fruitRadius;
			int radius = (int)(fruitRadius * f.scale);
			int halfRadius = radius >> 1;
			
			switch (f.type) {
				case FRUIT_GOOD:
					setfillcolor(GREEN);
					setcolor(GREEN);
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					fillcircle(cx - halfRadius, cy - halfRadius, radius / 5);
					fillcircle(cx + halfRadius, cy - halfRadius, radius / 5);
					setcolor(WHITE);
					setfillcolor(WHITE);
					fillcircle(cx - halfRadius, cy - halfRadius, radius / 8);
					fillcircle(cx + halfRadius, cy - halfRadius, radius / 8);
					arc(cx - halfRadius, cy, cx + halfRadius, cy + halfRadius, 0, 180);
					break;
				case FRUIT_BAD:
					setfillcolor(RED);
					setcolor(RED);
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					line(cx - halfRadius - 2, cy - halfRadius - 2, cx - halfRadius + 2, cy - halfRadius + 2);
					line(cx - halfRadius - 2, cy - halfRadius + 2, cx - halfRadius + 2, cy - halfRadius - 2);
					line(cx + halfRadius - 2, cy - halfRadius - 2, cx + halfRadius + 2, cy - halfRadius + 2);
					line(cx + halfRadius - 2, cy - halfRadius + 2, cx + halfRadius + 2, cy - halfRadius - 2);
					line(cx - halfRadius, cy + radius / 4, cx + halfRadius, cy + radius / 4);
					break;
				case FRUIT_SUPER:
					setfillcolor(YELLOW);
					setcolor(YELLOW);
					fillcircle(cx, cy, radius);
					setcolor(RED);
					setfont(20, 0, "Arial");
					outtextxy(cx - 10, cy - 10, "★");
					break;
				case FRUIT_BOMB:
					setfillcolor(BLACK);
					setcolor(BLACK);
					fillcircle(cx, cy, radius);
					setcolor(RED);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "B");
					break;
				case FRUIT_GOLD:
					setfillcolor(RGB(255, 215, 0));
					setcolor(RGB(255, 215, 0));
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "$");
					break;
				case FRUIT_LIGHTNING:
					setfillcolor(RGB(0, 255, 255));
					setcolor(RGB(0, 255, 255));
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "");
					break;
				case FRUIT_SLOW:
					setfillcolor(RGB(0, 0, 255));
					setcolor(RGB(0, 0, 255));
					fillcircle(cx, cy, radius);
					setcolor(WHITE);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "↓");
					break;
				case FRUIT_MISSILE:
					setfillcolor(RGB(255, 0, 0));
					setcolor(RGB(255, 0, 0));
					fillcircle(cx, cy, radius);
					setcolor(WHITE);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "M");
					break;
			}
		}
		
		// 绘制道具
		for (int i = 0; i < MAX_PROPS; i++) {
			if (props[i].active) {
				int x = props[i].x, y = props[i].y;
				int size = (int)(12 * props[i].scale);
				int pts[8] = { x, y - size, x + size, y, x, y + size, x - size, y };
				switch (props[i].type) {
					case PROP_TRIPLE: setfillcolor(RGB(255, 0, 255)); break;
					case PROP_PIERCE: setfillcolor(RGB(255, 165, 0)); break;
					case PROP_INVINCIBLE: setfillcolor(RGB(255, 255, 0)); break;
				}
				setcolor(WHITE);
				fillpoly(4, pts);
				setcolor(BLACK);
				setfont(16, 0, "Arial");
				if (props[i].type == PROP_TRIPLE) outtextxy(x - 5, y - 8, "3");
				else if (props[i].type == PROP_PIERCE) outtextxy(x - 5, y - 8, "P");
				else if (props[i].type == PROP_INVINCIBLE) outtextxy(x - 5, y - 8, "I");
			}
		}
		
		// 绘制粒子
		for (int i = 0; i < MAX_PARTICLES; i++) {
			if (!particles[i].active) continue;
			
			Particle& p = particles[i];
			setfillcolor(p.color);
			setcolor(p.color);
			fillcircle(p.x, p.y, p.size);
		}
		
		// 绘制子弹
		for (int i = 0; i < MAX_BULLETS; i++) {
			if (!bullets[i].active) continue;
			
			Bullet& b = bullets[i];
			setfillcolor(b.color);
			setcolor(b.color);
			int bx = b.x, by = b.y;
			int points[8] = {
				bx, by - 8,
				bx + 6, by,
				bx, by + 8,
				bx - 6, by
			};
			fillpoly(4, points);
			setfillcolor(RGB(GetRValue(b.color) >> 1, GetGValue(b.color) >> 1, GetBValue(b.color) >> 1));
			fillcircle(bx, by + 5, 2);
		}
		
		// 绘制篮子
		setfillcolor(BROWN);
		bar(basketX, BASKET_Y, basketX + BASKET_WIDTH, BASKET_Y + BASKET_HEIGHT);
		setcolor(WHITE);
		rectangle(basketX - 1, BASKET_Y - 1, basketX + BASKET_WIDTH + 1, BASKET_Y + BASKET_HEIGHT + 1);
		line(basketX + 10, BASKET_Y, basketX + BASKET_WIDTH - 10, BASKET_Y);
		
		// 顶部信息栏
		// 分数显示
		setbkmode(TRANSPARENT); // 透明背景
		setfillcolor(RGB(30, 30, 60));
		bar(10, 10, 180, 60);
		char text[100];
		setfont(28, 0, "微软雅黑");
		sprintf(text, "得分: %d", score);
		setcolor(WHITE);
		outtextxy(20, 20, text);
		
		// 连击显示
		if (combo > 1) {
			setfillcolor(RGB(60, 30, 60));
			bar(10, 70, 200, 110);
			setfont((int)(28 * comboScale), 0, "微软雅黑");
			sprintf(text, "连击 x%d!", combo);
			setcolor(RGB(255, 215, 0));
			outtextxy(20, 75, text);
		}
		
		// 关卡信息
		setfillcolor(RGB(30, 30, 60));
		bar(200, 10, 360, 70);
		setfont(20, 0, "微软雅黑");
		sprintf(text, "第 %d 关", currentLevel);
		setcolor(RGB(255, 255, 100));
		outtextxy(210, 15, text);
		sprintf(text, "目标: %d", levelTarget);
		setcolor(RGB(200, 200, 100));
		outtextxy(210, 45, text);
		
		// 生命值条（在关卡信息之后绘制，避免被遮挡）
		drawHealthBar();
		
		// 关卡通过动画
		if (levelCompleteTimer > 0) {
			setfont(40, 0, "华文楷体");
			for (int i = 0; i < 5; i++) {
				setcolor(RGB(255 - i * 40, 215 - i * 30, 0));
				outtextxy(WIDTH / 2 - 100 + i, HEIGHT / 2 - 50 + i, "关卡通过!");
			}
			setcolor(RGB(255, 255, 100));
			outtextxy(WIDTH / 2 - 100, HEIGHT / 2 - 50, "关卡通过!");
		}
		
		// 底部信息
		setfont(18, 0, "微软雅黑");
		
		// 难度显示
		setfillcolor(RGB(30, 30, 60));
		bar(10, HEIGHT - 100, 120, HEIGHT - 70);
		sprintf(text, "难度: %d", difficulty);
		setcolor(LIGHTGRAY);
		outtextxy(20, HEIGHT - 90, text);
		
		// 道具效果
		int yOffset = HEIGHT - 160;
		if (propEffectTimer[0] > 0) {
			setfillcolor(RGB(60, 30, 60));
			bar(10, yOffset, 150, yOffset + 30);
			sprintf(text, "三向: %d", propEffectTimer[0] / 60 + 1);
			setcolor(RGB(255, 0, 255));
			outtextxy(20, yOffset + 5, text);
			yOffset -= 40;
		}
		if (propEffectTimer[1] > 0) {
			setfillcolor(RGB(60, 45, 30));
			bar(10, yOffset, 150, yOffset + 30);
			sprintf(text, "穿透: %d", propEffectTimer[1] / 60 + 1);
			setcolor(RGB(255, 165, 0));
			outtextxy(20, yOffset + 5, text);
			yOffset -= 40;
		}
		if (propEffectTimer[2] > 0) {
			setfillcolor(RGB(60, 60, 30));
			bar(10, yOffset, 150, yOffset + 30);
			sprintf(text, "无敌: %d", propEffectTimer[2] / 60 + 1);
			setcolor(RGB(255, 255, 0));
			outtextxy(20, yOffset + 5, text);
		}
		
		// 资源信息
		setfillcolor(RGB(30, 30, 60));
		bar(10, HEIGHT - 65, 150, HEIGHT - 35);
		sprintf(text, "水果: %d/%d", activeFruitCount, MAX_FRUITS);
		setcolor(LIGHTGRAY);
		outtextxy(20, HEIGHT - 60, text);
		sprintf(text, "子弹: %d/%d", activeBulletCount, MAX_BULLETS);
		outtextxy(20, HEIGHT - 35, text);
		
		// 操作提示
		setfont(14, 0, "微软雅黑");
		sprintf(text, "A/D或←/→移动 | 空格射击 | ESC暂停");
		setcolor(RGB(200, 200, 200));
		outtextxy(WIDTH / 2 - 160, HEIGHT - 25, text);
		
		// 绘制剧情
		drawStory();
	}
	
	// 确保所有文字绘制都有透明背景
	void drawText(const char* text, int x, int y, COLORREF color, int fontSize = 16) {
		setbkmode(TRANSPARENT);
		setcolor(color);
		setfont(fontSize, 0, "微软雅黑");
		outtextxy(x, y, text);
	}
	
	void drawMenu() {
		setbkmode(TRANSPARENT);
		putimage(0, 0, &background);
		drawStarfield();
		
		// 标题发光效果
		setfont(70, 0, "华文楷体");
		setcolor(RGB(255, 255, 100));
		outtextxy(WIDTH / 2 - 180, 150 + (int)titleFloat, "太空水果大战");
		// 副标题
		setfont(24, 0, "微软雅黑");
		setcolor(RGB(200, 200, 255));
		outtextxy(WIDTH / 2 - 80, 220, "宇宙冒险之旅");
		
		// 最高分显示框
		char hsText[50];
		int currentHighScore = modeHighScores[gameMode];
		sprintf(hsText, "最高分: %d", currentHighScore);
		setfillcolor(RGB(30, 30, 60));
		bar(WIDTH - 220, 40, WIDTH - 20, 80);
		setcolor(RGB(255, 215, 0));
		setfont(24, 0, "微软雅黑");
		outtextxy(WIDTH - 200, 50, hsText);
		
		// 菜单选项
		setfont(32, 0, "微软雅黑");
		const char* options[] = { "开始游戏", "历史记录", "难度调节", "帮助", "退出" };
		int boxHeight = 45;
		int fontSize = 32;
		for (int i = 0; i < 5; i++) {
			int y = 300 + i * 50;
			int textY = y + (boxHeight - fontSize) / 2 + 5; // 垂直居中（微调）
			// 中文字符宽度约为字体大小的0.6倍
			int textWidth = fontSize * 0.6 * strlen(options[i]);
			int textX = WIDTH / 2 - textWidth / 2;
			if (i == menuSelection) {
				// 选中效果
				setfillcolor(RGB(50, 50, 100));
				bar(WIDTH / 2 - 120, y, WIDTH / 2 + 120, y + boxHeight);
				setcolor(RGB(255, 255, 0));
				outtextxy(textX, textY, options[i]);
				// 发光边框
				setcolor(RGB(255, 215, 0));
				rectangle(WIDTH / 2 - 120, y, WIDTH / 2 + 120, y + boxHeight);
			}
			else {
				setcolor(RGB(200, 200, 200));
				outtextxy(textX, textY, options[i]);
			}
		}
		
		// 提示信息
		setfont(16, 0, "微软雅黑");
		setcolor(RGB(150, 150, 150));
		outtextxy(20, HEIGHT - 30, "使用 ↑/↓ 选择，Enter 确认");
		
		// 底部装饰
		setcolor(RGB(50, 50, 100));
		line(0, HEIGHT - 2, WIDTH, HEIGHT - 2);
	}
	
	void drawHelp() {
		setbkmode(TRANSPARENT);
		putimage(0, 0, &background);
		drawStarfield();
		
		setfont(48, 0, "华文楷体");
		setcolor(RGB(255, 215, 0));
		outtextxy(WIDTH / 2 - 60, 80, "帮助");
		
		setfont(18, 0, "微软雅黑");
		int y = 160;
		setfillcolor(RGB(0, 0, 0));
		bar(50, y - 20, WIDTH - 50, HEIGHT - 100);
		
		setcolor(WHITE);
		outtextxy(80, y, "游戏规则：");
		y += 35;
		
		setcolor(GREEN);
		outtextxy(100, y, "● 绿色圆形：接住+10分/加血，子弹+5分");
		y += 25;
		setcolor(RED);
		outtextxy(100, y, "● 红色方形：接住-20血，落地-5血，子弹+10分");
		y += 25;
		setcolor(YELLOW);
		outtextxy(100, y, "● 黄色星星：接住+50分/加血，子弹+30分");
		y += 25;
		setcolor(LIGHTGRAY);
		outtextxy(100, y, "● 黑色炸弹：接住-30血，落地-10血，子弹无分");
		y += 25;
		setcolor(RGB(255, 215, 0));
		outtextxy(100, y, "● 金色水果：双倍得分");
		y += 25;
		setcolor(RGB(0, 255, 255));
		outtextxy(100, y, "● 闪电水果：击中后子弹加速5秒");
		y += 25;
		setcolor(RGB(0, 0, 255));
		outtextxy(100, y, "● 蓝色水果：击中后敌人减速5秒");
		y += 25;
		setcolor(RGB(255, 0, 0));   // 新增导弹说明
		outtextxy(100, y, "● 红色导弹：被子弹击中后爆炸清除所有其他水果，落地造成大量伤害");
		y += 35;
		
		setcolor(WHITE);
		outtextxy(80, y, "道具（菱形）：");
		y += 25;
		setcolor(RGB(255, 0, 255));
		outtextxy(100, y, "◆ 紫色三向：子弹变为三向5秒");
		y += 25;
		setcolor(RGB(255, 165, 0));
		outtextxy(100, y, "◆ 橙色穿透：子弹穿透一个敌人5秒");
		y += 25;
		setcolor(RGB(255, 255, 0));
		outtextxy(100, y, "◆ 黄色无敌：5秒内不扣血");
		y += 35;
		
		setcolor(WHITE);
		outtextxy(80, y, "操作：A/D或←/→移动，空格射击，ESC暂停");
		
		setcolor(RGB(255, 215, 0));
		setfont(20, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 100, HEIGHT - 60, "按任意键返回主菜单");
	}
	
	void drawPaused() {
		// 绘制游戏背景（不更新游戏逻辑）
		putimage(0, 0, &background);
		drawStarfield();
		
		// 绘制篮子
		setfillcolor(BROWN);
		bar(basketX, BASKET_Y, basketX + BASKET_WIDTH, BASKET_Y + BASKET_HEIGHT);
		setcolor(WHITE);
		rectangle(basketX - 1, BASKET_Y - 1, basketX + BASKET_WIDTH + 1, BASKET_Y + BASKET_HEIGHT + 1);
		line(basketX + 10, BASKET_Y, basketX + BASKET_WIDTH - 10, BASKET_Y);
		
		// 半透明遮罩
		setbkmode(TRANSPARENT);
		setfillcolor(RGB(0, 0, 0));
		bar(0, 0, WIDTH, HEIGHT);
		setcolor(WHITE);
		setfont(50, 0, "华文楷体");
		outtextxy(WIDTH / 2 - 80, 200, "暂停");
		
		setfont(30, 0, "微软雅黑");
		const char* options[] = { "继续游戏", "重新开始", "返回主菜单" };
		int boxHeight = 50;
		int fontSize = 30;
		for (int i = 0; i < 3; i++) {
			int y = 330 + i * 60;
			int textY = y + (boxHeight - fontSize) / 2 + 5; // 垂直居中（微调）
			// 中文字符宽度约为字体大小的0.6倍
			int textWidth = fontSize * 0.6 * strlen(options[i]);
			int textX = WIDTH / 2 - textWidth / 2;
			if (i == pauseSelection) {
				// 选中效果
				setfillcolor(RGB(50, 50, 80));
				bar(WIDTH / 2 - 120, y, WIDTH / 2 + 120, y + boxHeight);
				setcolor(RGB(255, 255, 0));
				outtextxy(textX, textY, options[i]);
				// 发光边框
				setcolor(RGB(255, 215, 0));
				rectangle(WIDTH / 2 - 120, y, WIDTH / 2 + 120, y + boxHeight);
			}
			else {
				setcolor(WHITE);
				outtextxy(textX, textY, options[i]);
			}
		}
		setcolor(RGB(200, 200, 200));
		setfont(16, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 120, 550, "↑/↓ 选择，Enter 确认，ESC 继续");
	}
	
	void drawStory() {
		if (storyActive) {
			setbkmode(TRANSPARENT);
			
			// 半透明背景（使用深色背景）
			setfillcolor(RGB(30, 30, 50));
			bar(50, HEIGHT / 2 - 60, WIDTH - 50, HEIGHT / 2 + 60);
			
			// 边框
			setcolor(RGB(255, 215, 0));
			rectangle(50, HEIGHT / 2 - 60, WIDTH - 50, HEIGHT / 2 + 60);
			
			// 剧情文字
			setfont(24, 0, "微软雅黑");
			setcolor(RGB(255, 255, 255));
			outtextxy(WIDTH / 2 - 150, HEIGHT / 2 - 20, storyText);
			
			// 提示信息
			setfont(16, 0, "微软雅黑");
			setcolor(RGB(200, 200, 200));
			outtextxy(WIDTH / 2 - 80, HEIGHT / 2 + 30, "按任意键继续");
		}
	}
	
	void drawModeSelect() {
		setbkmode(TRANSPARENT);
		putimage(0, 0, &background);
		drawStarfield();
		
		// 标题
		setfont(50, 0, "华文楷体");
		for (int i = 0; i < 5; i++) {
			setcolor(RGB(255 - i * 40, 200 - i * 30, 0));
			outtextxy(WIDTH / 2 - 150 + i, 100 + i, "选择游戏模式");
		}
		setcolor(RGB(255, 215, 0));
		outtextxy(WIDTH / 2 - 150, 100, "选择游戏模式");
		
		// 模式选项
		setfont(28, 0, "微软雅黑");
		const char* modes[] = { "无尽模式", "关卡模式", "剧情模式" };
		const char* descriptions[] = {
			"经典玩法，挑战最高分",
			"关卡挑战，逐步解锁",
			"故事模式，体验剧情"
		};
		const COLORREF modeColors[] = {
			RGB(100, 150, 255),  // 无尽模式 - 蓝色
			RGB(100, 255, 150),  // 关卡模式 - 绿色
			RGB(255, 150, 100)   // 剧情模式 - 橙色
		};
		
		int y = 220;
		int boxHeight = 90;
		int modeFontSize = 28;
		int descFontSize = 18;
		for (int i = 0; i < 3; i++) {
			// 中文字符宽度约为字体大小的0.6倍
			int modeTextWidth = modeFontSize * 0.6 * strlen(modes[i]);
			int descTextWidth = descFontSize * 0.6 * strlen(descriptions[i]);
			int modeTextY = y + 15; // 模式名称位置（垂直居中微调）
			int descTextY = y + 50; // 描述位置
			if (i == modeSelection) {
				// 选中效果
				setfillcolor(RGB(50, 50, 80));
				bar(WIDTH / 2 - 180, y, WIDTH / 2 + 180, y + boxHeight);
				// 发光边框
				setcolor(modeColors[i]);
				for (int j = 0; j < 3; j++) {
					rectangle(WIDTH / 2 - 180 - j, y - j, WIDTH / 2 + 180 + j, y + boxHeight + j);
				}
				// 模式名称 - 水平居中
				setcolor(RGB(255, 255, 255));
				outtextxy(WIDTH / 2 - modeTextWidth / 2, modeTextY, modes[i]);
				// 描述 - 水平居中
				setcolor(modeColors[i]);
				outtextxy(WIDTH / 2 - descTextWidth / 2, descTextY, descriptions[i]);
			}
			else {
				// 未选中效果
				setfillcolor(RGB(30, 30, 50));
				bar(WIDTH / 2 - 175, y + 5, WIDTH / 2 + 175, y + boxHeight - 5);
				// 模式名称 - 水平居中
				setcolor(RGB(200, 200, 200));
				outtextxy(WIDTH / 2 - modeTextWidth / 2, modeTextY, modes[i]);
				// 描述 - 水平居中
				setcolor(RGB(150, 150, 150));
				outtextxy(WIDTH / 2 - descTextWidth / 2, descTextY, descriptions[i]);
			}
			y += 100;
		}
		
		// 提示信息
		setcolor(RGB(255, 215, 0));
		setfont(20, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 120, HEIGHT - 60, "按 ESC 返回主菜单");
	}
	
	void drawHighScores() {
		setbkmode(TRANSPARENT);
		putimage(0, 0, &background);
		drawStarfield();
		
		setfont(48, 0, "华文楷体");
		setcolor(RGB(255, 215, 0));
		outtextxy(WIDTH / 2 - 100, 80, "历史最高分");
		
		setfont(18, 0, "微软雅黑");
		int y = 180;
		setfillcolor(RGB(0, 0, 0));
		bar(100, y - 20, WIDTH - 100, HEIGHT - 100);
		
		// 显示当前模式
		const char* modeNames[] = { "无尽模式", "关卡模式", "剧情模式" };
		char modeText[50];
		sprintf(modeText, "当前模式: %s", modeNames[gameMode]);
		setcolor(RGB(255, 215, 0));
		outtextxy(150, y - 15, modeText);
		
		setcolor(WHITE);
		outtextxy(150, y + 15, "排名     分数");
		y += 50;
		
		int mode = gameMode;
		for (int i = 0; i < highScoreCounts[mode]; i++) {
			char text[50];
			if (i == 0) {
				setcolor(RGB(255, 215, 0)); // 第一名金色
			} else if (i == 1) {
				setcolor(RGB(192, 192, 192)); // 第二名银色
			} else if (i == 2) {
				setcolor(RGB(205, 127, 50)); // 第三名铜色
			} else {
				setcolor(WHITE);
			}
			sprintf(text, "%d.       %d", i + 1, highScores[mode][i]);
			outtextxy(150, y, text);
			y += 30;
		}
		
		if (highScoreCounts[gameMode] == 0) {
			setcolor(LIGHTGRAY);
			outtextxy(WIDTH / 2 - 60, y, "暂无记录");
		}
		
		setcolor(RGB(255, 215, 0));
		setfont(20, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 100, HEIGHT - 60, "按任意键返回主菜单");
	}
	
	void drawGameOver() {
		drawGameplay();
		setbkmode(TRANSPARENT);
		setfillcolor(RGB(0, 0, 0));
		bar(0, 0, WIDTH, HEIGHT);
		setcolor(RGB(255, 0, 0));
		setfont(50, 0, "华文楷体");
		outtextxy(WIDTH / 2 - 100, 200, "游戏结束");
		
		char text[50];
		sprintf(text, "最终得分: %d", score);
		setcolor(RGB(255, 215, 0));
		setfont(30, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 80, 300, text);
		
		int currentHighScore = modeHighScores[gameMode];
		if (score >= currentHighScore && currentHighScore > 0) {
			setfont(24, 0, "微软雅黑");
			setcolor(RGB(255, 255, 0));
			outtextxy(WIDTH / 2 - 50, 360, "新纪录!");
		}
		
		// 显示排名信息
		int rank = 0;
		int mode = gameMode;
		for (int i = 0; i < highScoreCounts[mode]; i++) {
			if (score >= highScores[mode][i]) {
				rank = i + 1;
				break;
			}
		}
		if (rank == 0 && score > 0) {
			rank = highScoreCounts[mode] + 1;
		}
		
		if (rank > 0) {
			sprintf(text, "本次排名: 第 %d 名", rank);
			setcolor(WHITE);
			setfont(20, 0, "微软雅黑");
			outtextxy(WIDTH / 2 - 90, 400, text);
		}
		
		setcolor(WHITE);
		setfont(20, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 130, 450, "按任意键返回主菜单");
	}
	
	void drawExitConfirm() {
		setbkmode(TRANSPARENT);
		putimage(0, 0, &background);
		drawStarfield();
		
		// 标题
		setfont(48, 0, "华文楷体");
		for (int i = 0; i < 5; i++) {
			setcolor(RGB(255 - i * 40, 200 - i * 30, 0));
			outtextxy(WIDTH / 2 - 120 + i, 150 + i, "确认退出");
		}
		setcolor(RGB(255, 215, 0));
		outtextxy(WIDTH / 2 - 120, 150, "确认退出");
		
		// 确认框
		setfillcolor(RGB(50, 50, 80));
		bar(WIDTH / 2 - 200, 250, WIDTH / 2 + 200, 350);
		// 边框
		setcolor(RGB(255, 215, 0));
		rectangle(WIDTH / 2 - 200, 250, WIDTH / 2 + 200, 350);
		
		// 提示文字
		setfont(24, 0, "微软雅黑");
		setcolor(WHITE);
		outtextxy(WIDTH / 2 - 100, 270, "确定要退出游戏吗？");
		
		// 选项
		setfont(28, 0, "微软雅黑");
		const char* options[] = { "确认退出", "取消" };
		int boxHeight = 45;
		int fontSize = 28;
		for (int i = 0; i < 2; i++) {
			int y = 300 + i * 45;
			int textY = y + (boxHeight - fontSize) / 2 + 5; // 垂直居中（微调）
			// 中文字符宽度约为字体大小的0.6倍
			int textWidth = fontSize * 0.6 * strlen(options[i]);
			int textX = WIDTH / 2 - textWidth / 2;
			if (i == exitSelection) {
				// 选中效果
				setfillcolor(RGB(80, 80, 120));
				bar(WIDTH / 2 - 80, y, WIDTH / 2 + 80, y + boxHeight);
				setcolor(RGB(255, 255, 0));
				outtextxy(textX, textY, options[i]);
				// 发光边框
				setcolor(RGB(255, 215, 0));
				rectangle(WIDTH / 2 - 80, y, WIDTH / 2 + 80, y + boxHeight);
			}
			else {
				setcolor(RGB(200, 200, 200));
				outtextxy(textX, textY, options[i]);
			}
		}
		
		// 提示信息
		setfont(16, 0, "微软雅黑");
		setcolor(RGB(150, 150, 150));
		outtextxy(20, HEIGHT - 30, "使用 ↑/↓ 选择，Enter 确认");
	}
	
	void drawDifficultySelect() {
		setbkmode(TRANSPARENT);
		putimage(0, 0, &background);
		drawStarfield();
		
		// 标题
		setfont(48, 0, "华文楷体");
		for (int i = 0; i < 5; i++) {
			setcolor(RGB(255 - i * 40, 200 - i * 30, 0));
			outtextxy(WIDTH / 2 - 150 + i, 150 + i, "选择难度");
		}
		setcolor(RGB(255, 215, 0));
		outtextxy(WIDTH / 2 - 150, 150, "选择难度");
		
		// 难度选项
		setfont(28, 0, "微软雅黑");
		const char* difficulties[] = { "简单", "普通", "困难", "专家", "地狱" };
		const COLORREF diffColors[] = {
			RGB(100, 255, 100),  // 简单 - 绿色
			RGB(100, 150, 255),  // 普通 - 蓝色
			RGB(255, 150, 100),  // 困难 - 橙色
			RGB(255, 100, 100),  // 专家 - 红色
			RGB(150, 100, 255)   // 地狱 - 紫色
		};
		
		int y = 250;
		int boxHeight = 50;
		int fontSize = 28;
		for (int i = 0; i < 5; i++) {
			int textY = y + (boxHeight - fontSize) / 2 + 5; // 垂直居中（微调）
			// 中文字符宽度约为字体大小的0.6倍
			int textWidth = fontSize * 0.6 * strlen(difficulties[i]);
			int textX = WIDTH / 2 - textWidth / 2;
			if (i == difficultySelection) {
				// 选中效果
				setfillcolor(RGB(50, 50, 80));
				bar(WIDTH / 2 - 150, y, WIDTH / 2 + 150, y + boxHeight);
				// 发光边框
				setcolor(diffColors[i]);
				for (int j = 0; j < 3; j++) {
					rectangle(WIDTH / 2 - 150 - j, y - j, WIDTH / 2 + 150 + j, y + boxHeight + j);
				}
				// 难度名称 - 水平居中
				setcolor(RGB(255, 255, 255));
				outtextxy(textX, textY, difficulties[i]);
			}
			else {
				// 未选中效果
				setfillcolor(RGB(30, 30, 50));
				bar(WIDTH / 2 - 145, y + 5, WIDTH / 2 + 145, y + boxHeight - 5);
				// 难度名称 - 水平居中
				setcolor(diffColors[i]);
				outtextxy(textX, textY, difficulties[i]);
			}
			y += 60;
		}
		
		// 当前难度显示
		char currentDiff[50];
		sprintf(currentDiff, "当前难度: %s", difficulties[difficulty - 1]);
		setfillcolor(RGB(30, 30, 60));
		bar(10, 10, 200, 50);
		setcolor(RGB(255, 215, 0));
		setfont(18, 0, "微软雅黑");
		outtextxy(20, 20, currentDiff);
		
		// 提示信息
		setfont(16, 0, "微软雅黑");
		setcolor(RGB(150, 150, 150));
		outtextxy(20, HEIGHT - 30, "使用 ↑/↓ 选择，Enter 确认，ESC返回");
	}
	
	void draw() {
		BeginBatchDraw();
		switch (state) {
			case MENU: drawMenu(); break;
			case MODE_SELECT: drawModeSelect(); break;
			case DIFFICULTY_SELECT: drawDifficultySelect(); break;
			case PLAYING: drawGameplay(); break;
			case PAUSED: drawPaused(); break;
			case HELP: drawHelp(); break;
			case GAMEOVER: drawGameOver(); break;
			case HIGH_SCORES: drawHighScores(); break;
			case EXIT_CONFIRM: drawExitConfirm(); break;
		}
		EndBatchDraw();
	}
};

int main() {
	initgraph(WIDTH, HEIGHT);
	setbkcolor(BLACK);
	cleardevice();
	
	FruitGame game;
	
	clock_t lastTime = clock();
	int frameDelay = 16;
	
	while (true) {
		clock_t currentTime = clock();
		int elapsed = (int)((currentTime - lastTime) * 1000 / CLOCKS_PER_SEC);
		
		if (elapsed >= frameDelay) {
			game.update();
			game.draw();
			lastTime = currentTime;
		}
		else {
			Sleep(1);
		}
	}
	
	closegraph();
	return 0;
}
