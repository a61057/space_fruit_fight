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

// 游戏状态
enum GameState {
	MENU,
	PLAYING,
	PAUSED,
	GAMEOVER,
	HELP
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
	
	// 难度与关卡
	int difficulty;
	int scoreForNextDifficulty;
	int propEffectTimer[3];
	int originalBulletSpeed;
	float fruitSpeedFactor;
	int highScore;
	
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
		
		// 初始化星星
		for (int i = 0; i < 100; i++) {
			starfield[i][0] = rand() % WIDTH;
			starfield[i][1] = rand() % HEIGHT;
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
		// 预设前5个关卡
		levelData.push_back({ 100, 30, 20, 1.0f, RGB(30, 30, 50), "新手村" });
		levelData.push_back({ 300, 35, 25, 1.1f, RGB(40, 20, 50), "果园" });
		levelData.push_back({ 600, 40, 30, 1.2f, RGB(50, 20, 40), "丛林" });
		levelData.push_back({ 1000, 45, 35, 1.3f, RGB(60, 30, 30), "火山" });
		levelData.push_back({ 1500, 50, 40, 1.4f, RGB(20, 20, 70), "冰原" });
	}
	
	Level getCurrentLevelData() {
		int index = min(currentLevel - 1, (int)levelData.size() - 1);
		if (currentLevel > levelData.size()) {
			// 无限关卡：基于最后一个关卡递增
			Level base = levelData.back();
			int extra = currentLevel - levelData.size();
			base.targetScore += extra * 200;
			base.spawnRateBase = min(70, base.spawnRateBase + extra * 2);
			base.badProbBase = min(60, base.badProbBase + extra * 2);
			base.speedMultiplier += extra * 0.05f;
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
	}
	
	void checkLevelComplete() {
		if (!levelComplete && score >= levelTarget) {
			levelComplete = true;
			levelCompleteTimer = 60; // 显示1秒动画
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
		
		difficulty = 1;
		scoreForNextDifficulty = 200;
		for (int i = 0; i < 3; i++) propEffectTimer[i] = 0;
		fruitSpeedFactor = 1.0f;
		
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
			file.read((char*)&highScore, sizeof(int));
			file.close();
		}
		else {
			highScore = 0;
		}
	}
	
	void saveHighScore() {
		if (score > highScore) {
			highScore = score;
			ofstream file("highscore.dat", ios::binary);
			if (file.is_open()) {
				file.write((char*)&highScore, sizeof(int));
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
		int spawnRate = lev.spawnRateBase + difficulty * 3;
		if (frameCount % max(1, 4 - difficulty / 2) == 0 && activeFruitCount < MAX_FRUITS) {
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
							fruits[i].speed = (int)((2 + rand() % 3) * lev.speedMultiplier);
						}
						else if (r < threshold2) {
							fruits[i].type = FRUIT_BAD;
							fruits[i].speed = (int)((3 + rand() % 4) * lev.speedMultiplier);
						}
						else if (r < threshold3) {
							fruits[i].type = FRUIT_SUPER;
							fruits[i].speed = (int)((1 + rand() % 2) * lev.speedMultiplier);
						}
						else if (r < threshold4) {
							fruits[i].type = FRUIT_BOMB;
							fruits[i].speed = (int)((4 + rand() % 3) * lev.speedMultiplier);
						}
						else if (r < threshold5) {
							fruits[i].type = FRUIT_GOLD;
							fruits[i].speed = (int)((2 + rand() % 3) * lev.speedMultiplier);
						}
						else if (r < threshold6) {
							fruits[i].type = FRUIT_LIGHTNING;
							fruits[i].speed = (int)((3 + rand() % 3) * lev.speedMultiplier);
						}
						else if (r < threshold7) {
							fruits[i].type = FRUIT_MISSILE;   // 导弹
							fruits[i].speed = (int)((3 + rand() % 3) * lev.speedMultiplier);
						}
						else {
							fruits[i].type = FRUIT_SLOW;
							fruits[i].speed = (int)((2 + rand() % 3) * lev.speedMultiplier);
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
			if (bullets[i].active) {
				bullets[i].x += (int)(sin(bullets[i].angle) * 2);
				bullets[i].y -= bullets[i].speed;
				
				if (bullets[i].y < 0 || bullets[i].x < 0 || bullets[i].x > WIDTH) {
					bullets[i].active = false;
					activeBulletCount--;
					continue;
				}
				
				for (int j = 0; j < MAX_FRUITS; j++) {
					if (fruits[j].active) {
						if (bullets[i].x > fruits[j].x &&
							bullets[i].x < fruits[j].x + FRUIT_SIZE &&
							bullets[i].y > fruits[j].y &&
							bullets[i].y < fruits[j].y + FRUIT_SIZE) {
							
							handleHit(bullets[i], fruits[j]);
							
							if (!bullets[i].pierce) {
								bullets[i].active = false;
								activeBulletCount--;
							}
							break;
						}
					}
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
		
		for (int i = 0; i < 3; i++) {
			if (propEffectTimer[i] > 0) {
				propEffectTimer[i]--;
			}
		}
		if (propEffectTimer[2] == 0) fruitSpeedFactor = 1.0f;
		
		for (int i = 0; i < MAX_FRUITS; i++) {
			if (fruits[i].active) {
				fruits[i].rotation += 0.05f;
				fruits[i].pulseTimer++;
				if (fruits[i].pulseTimer > 60) {
					fruits[i].pulseTimer = 0;
				}
				fruits[i].scale = 1.0f + sin(fruits[i].pulseTimer * 0.1f) * 0.05f;
				
				fruits[i].y += (int)(fruits[i].speed * fruitSpeedFactor);
				
				if (fruits[i].y + FRUIT_SIZE > BASKET_Y &&
					fruits[i].y < BASKET_Y + BASKET_HEIGHT) {
					
					if (fruits[i].x + FRUIT_SIZE > basketX &&
						fruits[i].x < basketX + BASKET_WIDTH) {
						
						handleBasketCollision(fruits[i]);
						continue;
					}
				}
				
				if (fruits[i].y > HEIGHT) {
					handleFruitMiss(fruits[i]);
					fruits[i].active = false;
					activeFruitCount--;
				}
			}
		}
		
		updateBullets();
		
		for (int i = 0; i < MAX_PROPS; i++) {
			if (props[i].active) {
				props[i].rotation += 0.1f;
				props[i].scale = 1.0f + sin(frameCount * 0.1f) * 0.1f;
				props[i].y += props[i].speed;
				
				if (props[i].y + 15 > BASKET_Y && props[i].y < BASKET_Y + BASKET_HEIGHT &&
					props[i].x + 15 > basketX && props[i].x < basketX + BASKET_WIDTH) {
					switch (props[i].type) {
					case PROP_TRIPLE:
						propEffectTimer[0] = 300;
						break;
					case PROP_PIERCE:
						propEffectTimer[1] = 300;
						break;
					case PROP_INVINCIBLE:
						propEffectTimer[2] = 300;
						break;
					}
					props[i].active = false;
					activePropCount--;
					spawnParticle(props[i].x, props[i].y, RGB(255, 255, 255), 15);
					continue;
				}
				
				if (props[i].y > HEIGHT) {
					props[i].active = false;
					activePropCount--;
				}
			}
		}
		
		for (int i = 0; i < MAX_PARTICLES; i++) {
			if (particles[i].active) {
				particles[i].x += (int)particles[i].vx;
				particles[i].y += (int)particles[i].vy;
				particles[i].vy += 0.2f;
				particles[i].life--;
				if (particles[i].life <= 0 || particles[i].y > HEIGHT || particles[i].x < 0 || particles[i].x > WIDTH) {
					particles[i].active = false;
					activeParticleCount--;
				}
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
			if (!invincible) health -= 20;
			combo = 0;
			screenShake = 5;
			break;
		case FRUIT_SUPER:
			score += 50;
			if (!invincible) health = min(health + 10, MAX_HEALTH);
			combo += 3;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, fruit.y + FRUIT_SIZE / 2, RGB(255, 255, 0), 20);
			break;
		case FRUIT_BOMB:
			if (!invincible) health -= 30;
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
			if (!invincible) health -= 30;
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
			if (!invincible) health -= 5;
			combo = 0;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, HEIGHT, RGB(255, 0, 0), 5);
			break;
		case FRUIT_BOMB:
			if (!invincible) health -= 10;
			combo = 0;
			spawnParticle(fruit.x + FRUIT_SIZE / 2, HEIGHT, RGB(100, 100, 100), 10);
			break;
			case FRUIT_MISSILE:   // 导弹飞出屏幕底部
			if (!invincible) health -= 20;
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
				if (key == 72) menuSelection = (menuSelection - 1 + 3) % 3;
				else if (key == 80) menuSelection = (menuSelection + 1) % 3;
			}
			else if (key == 13) {
				switch (menuSelection) {
					case 0: resetGame(); state = PLAYING; spawnParticle(WIDTH / 2, HEIGHT / 2, RGB(255, 255, 255), 30); break;
					case 1: state = HELP; break;
					case 2: closegraph(); exit(0); break;
				}
			}
		}
	}
	
	void updatePaused() {
		if (_kbhit()) {
			int key = _getch();
			if (key == 224) {
				key = _getch();
				if (key == 72) pauseSelection = (pauseSelection - 1 + 3) % 3;
				else if (key == 80) pauseSelection = (pauseSelection + 1) % 3;
			}
			else if (key == 13) {
				switch (pauseSelection) {
					case 0: state = PLAYING; break;
					case 1: resetGame(); state = PLAYING; spawnParticle(WIDTH / 2, HEIGHT / 2, RGB(255, 255, 255), 30); break;
					case 2: state = MENU; break;
				}
			}
			else if (key == 27) state = PLAYING;
		}
	}
	
	void updateHelp() {
		if (_kbhit()) {
			_getch();
			state = MENU;
		}
	}
	
	void updateGameOver() {
		if (_kbhit()) {
			_getch();
			state = MENU;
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
			int brightness = 100 + rand() % 156;
			putpixel(starfield[i][0], starfield[i][1], RGB(brightness, brightness, brightness));
		}
	}
	
	void drawGameplay() {
		setbkmode(TRANSPARENT); // 所有文字透明背景
		
		int shakeX = (rand() % (screenShake * 2 + 1)) - screenShake;
		int shakeY = (rand() % (screenShake * 2 + 1)) - screenShake;
		
		putimage(shakeX, shakeY, &background);
		drawStarfield();
		
		// 绘制水果
		for (int i = 0; i < MAX_FRUITS; i++) {
			if (fruits[i].active) {
				int cx = fruits[i].x + FRUIT_SIZE / 2;
				int cy = fruits[i].y + FRUIT_SIZE / 2;
				int radius = (int)(FRUIT_SIZE / 2 * fruits[i].scale);
				
				if (fruits[i].type == FRUIT_GOOD) {
					setfillcolor(GREEN);
					setcolor(GREEN);
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					fillcircle(cx - radius / 2, cy - radius / 2, radius / 5);
					fillcircle(cx + radius / 2, cy - radius / 2, radius / 5);
					setcolor(WHITE);
					setfillcolor(WHITE);
					fillcircle(cx - radius / 2, cy - radius / 2, radius / 8);
					fillcircle(cx + radius / 2, cy - radius / 2, radius / 8);
					arc(cx - radius / 2, cy, cx + radius / 2, cy + radius / 2, 0, 180);
				}
				else if (fruits[i].type == FRUIT_BAD) {
					setfillcolor(RED);
					setcolor(RED);
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					line(cx - radius / 2 - 2, cy - radius / 2 - 2, cx - radius / 2 + 2, cy - radius / 2 + 2);
					line(cx - radius / 2 - 2, cy - radius / 2 + 2, cx - radius / 2 + 2, cy - radius / 2 - 2);
					line(cx + radius / 2 - 2, cy - radius / 2 - 2, cx + radius / 2 + 2, cy - radius / 2 + 2);
					line(cx + radius / 2 - 2, cy - radius / 2 + 2, cx + radius / 2 + 2, cy - radius / 2 - 2);
					line(cx - radius / 2, cy + radius / 4, cx + radius / 2, cy + radius / 4);
				}
				else if (fruits[i].type == FRUIT_SUPER) {
					setfillcolor(YELLOW);
					setcolor(YELLOW);
					fillcircle(cx, cy, radius);
					setcolor(RED);
					setfont(20, 0, "Arial");
					outtextxy(cx - 10, cy - 10, "★");
				}
				else if (fruits[i].type == FRUIT_BOMB) {
					setfillcolor(BLACK);
					setcolor(BLACK);
					fillcircle(cx, cy, radius);
					setcolor(RED);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "B");
				}
				else if (fruits[i].type == FRUIT_GOLD) {
					setfillcolor(RGB(255, 215, 0));
					setcolor(RGB(255, 215, 0));
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "$");
				}
				else if (fruits[i].type == FRUIT_LIGHTNING) {
					setfillcolor(RGB(0, 255, 255));
					setcolor(RGB(0, 255, 255));
					fillcircle(cx, cy, radius);
					setcolor(BLACK);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "");
				}
				else if (fruits[i].type == FRUIT_SLOW) {
					setfillcolor(RGB(0, 0, 255));
					setcolor(RGB(0, 0, 255));
					fillcircle(cx, cy, radius);
					setcolor(WHITE);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "↓");
				}
				else if (fruits[i].type == FRUIT_MISSILE) {   // 新增导弹绘制
					setfillcolor(RGB(255, 0, 0));
					setcolor(RGB(255, 0, 0));
					fillcircle(cx, cy, radius);
					setcolor(WHITE);
					setfont(20, 0, "Arial");
					outtextxy(cx - 5, cy - 10, "M");
				}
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
			if (particles[i].active) {
				setfillcolor(particles[i].color);
				setcolor(particles[i].color);
				fillcircle(particles[i].x, particles[i].y, particles[i].size);
			}
		}
		
		// 绘制子弹
		for (int i = 0; i < MAX_BULLETS; i++) {
			if (bullets[i].active) {
				setfillcolor(bullets[i].color);
				setcolor(bullets[i].color);
				int points[8] = {
					bullets[i].x, bullets[i].y - 8,
					bullets[i].x + 6, bullets[i].y,
					bullets[i].x, bullets[i].y + 8,
					bullets[i].x - 6, bullets[i].y
				};
				fillpoly(4, points);
				setfillcolor(RGB(GetRValue(bullets[i].color) / 2,
					GetGValue(bullets[i].color) / 2,
					GetBValue(bullets[i].color) / 2));
				fillcircle(bullets[i].x, bullets[i].y + 5, 2);
			}
		}
		
		// 绘制篮子
		setfillcolor(BROWN);
		bar(basketX, BASKET_Y, basketX + BASKET_WIDTH, BASKET_Y + BASKET_HEIGHT);
		setcolor(WHITE);
		rectangle(basketX - 1, BASKET_Y - 1, basketX + BASKET_WIDTH + 1, BASKET_Y + BASKET_HEIGHT + 1);
		line(basketX + 10, BASKET_Y, basketX + BASKET_WIDTH - 10, BASKET_Y);
		
		// UI文字
		char text[100];
		setfont(28, 0, "微软雅黑");
		sprintf(text, "得分: %d", score);
		setcolor(WHITE);
		outtextxy(20, 20, text);
		
		if (combo > 1) {
			setfont((int)(28 * comboScale), 0, "微软雅黑");
			sprintf(text, "连击 x%d!", combo);
			setcolor(RGB(255, 215, 0));
			outtextxy(20, 60, text);
		}
		
		drawHealthBar();
		
		// 关卡信息
		setfont(20, 0, "微软雅黑");
		sprintf(text, "第 %d 关", currentLevel);
		setcolor(RGB(255, 255, 100));
		outtextxy(WIDTH - 150, 20, text);
		sprintf(text, "目标: %d", levelTarget);
		setcolor(RGB(200, 200, 100));
		outtextxy(WIDTH - 150, 45, text);
		
		if (levelCompleteTimer > 0) {
			setfont(40, 0, "华文楷体");
			setcolor(RGB(255, 215, 0));
			outtextxy(WIDTH / 2 - 100, HEIGHT / 2 - 50, "关卡通过!");
		}
		
		setfont(18, 0, "微软雅黑");
		sprintf(text, "难度: %d", difficulty);
		setcolor(LIGHTGRAY);
		outtextxy(20, HEIGHT - 90, text);
		
		int yOffset = 120;
		if (propEffectTimer[0] > 0) {
			sprintf(text, "三向: %d", propEffectTimer[0] / 60 + 1);
			setcolor(RGB(255, 0, 255));
			outtextxy(20, yOffset, text);
			yOffset += 25;
		}
		if (propEffectTimer[1] > 0) {
			sprintf(text, "穿透: %d", propEffectTimer[1] / 60 + 1);
			setcolor(RGB(255, 165, 0));
			outtextxy(20, yOffset, text);
			yOffset += 25;
		}
		if (propEffectTimer[2] > 0) {
			sprintf(text, "无敌: %d", propEffectTimer[2] / 60 + 1);
			setcolor(RGB(255, 255, 0));
			outtextxy(20, yOffset, text);
		}
		
		sprintf(text, "水果: %d/%d", activeFruitCount, MAX_FRUITS);
		setcolor(LIGHTGRAY);
		outtextxy(20, HEIGHT - 60, text);
		sprintf(text, "子弹: %d/%d", activeBulletCount, MAX_BULLETS);
		outtextxy(20, HEIGHT - 35, text);
		
		setfont(14, 0, "微软雅黑");
		sprintf(text, "A/D或←/→移动 | 空格射击 | ESC暂停");
		setcolor(RGB(200, 200, 200));
		outtextxy(WIDTH / 2 - 160, HEIGHT - 25, text);
	}
	
	void drawMenu() {
		setbkmode(TRANSPARENT);
		putimage(0, 0, &background);
		drawStarfield();
		
		setfont(70, 0, "华文楷体");
		for (int i = 0; i < 5; i++) {
			setcolor(RGB(255 - i * 40, 200 - i * 30, 0));
			outtextxy(WIDTH / 2 - 180 + i, 150 + (int)titleFloat + i, "太空水果大战");
		}
		setcolor(RGB(255, 215, 0));
		outtextxy(WIDTH / 2 - 180, 150 + (int)titleFloat, "太空水果大战");
		
		char hsText[50];
		sprintf(hsText, "最高分: %d", highScore);
		setcolor(RGB(255, 215, 0));
		setfont(24, 0, "微软雅黑");
		outtextxy(WIDTH - 200, 50, hsText);
		
		setfont(32, 0, "微软雅黑");
		const char* options[] = { "开始游戏", "帮助", "退出" };
		for (int i = 0; i < 3; i++) {
			int y = 320 + i * 60;
			if (i == menuSelection) {
				for (int j = 0; j < 3; j++) {
					setcolor(RGB(255, 255 - j * 50, 0));
					outtextxy(WIDTH / 2 - 60 - j, y - j, "");
				}
				setcolor(RGB(255, 255, 0));
				outtextxy(WIDTH / 2 - 60, y, "");
				outtextxy(WIDTH / 2 - 30, y, options[i]);
			}
			else {
				setcolor(RGB(200, 200, 200));
				outtextxy(WIDTH / 2 - 30, y, options[i]);
			}
		}
		
		setfont(16, 0, "微软雅黑");
		setcolor(RGB(150, 150, 150));
		outtextxy(20, HEIGHT - 30, "使用 ↑/↓ 选择，Enter 确认");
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
		drawGameplay();
		setbkmode(TRANSPARENT);
		setfillcolor(RGB(0, 0, 0));
		bar(0, 0, WIDTH, HEIGHT);
		setcolor(WHITE);
		setfont(50, 0, "华文楷体");
		outtextxy(WIDTH / 2 - 80, 200, "暂停");
		
		setfont(30, 0, "微软雅黑");
		const char* options[] = { "继续游戏", "重新开始", "返回主菜单" };
		for (int i = 0; i < 3; i++) {
			int y = 330 + i * 60;
			if (i == pauseSelection) {
				setcolor(RGB(255, 255, 0));
				outtextxy(WIDTH / 2 - 60, y, "");
				outtextxy(WIDTH / 2 - 30, y, options[i]);
			}
			else {
				setcolor(WHITE);
				outtextxy(WIDTH / 2 - 30, y, options[i]);
			}
		}
		setcolor(RGB(200, 200, 200));
		setfont(16, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 120, 550, "↑/↓ 选择，Enter 确认，ESC 继续");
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
		
		if (score >= highScore && highScore > 0) {
			setfont(24, 0, "微软雅黑");
			setcolor(RGB(255, 255, 0));
			outtextxy(WIDTH / 2 - 50, 360, "新纪录!");
		}
		
		setcolor(WHITE);
		setfont(20, 0, "微软雅黑");
		outtextxy(WIDTH / 2 - 100, 450, "按任意键返回主菜单");
	}
	
	void update() {
		switch (state) {
			case MENU: updateMenu(); break;
			case PLAYING: updateGameplay(); break;
			case PAUSED: updatePaused(); break;
			case HELP: updateHelp(); break;
			case GAMEOVER: updateGameOver(); break;
		}
	}
	
	void draw() {
		BeginBatchDraw();
		switch (state) {
			case MENU: drawMenu(); break;
			case PLAYING: drawGameplay(); break;
			case PAUSED: drawPaused(); break;
			case HELP: drawHelp(); break;
			case GAMEOVER: drawGameOver(); break;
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
