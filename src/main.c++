#include <graphics.h>
#include <conio.h>
#include <vector>
#include <cmath>
#include <string>
#include <algorithm>
#include <windows.h>

// 全局常量
const int WIN_WIDTH = 800;       
const int WIN_HEIGHT = 450;      
const float GRAVITY = 0.7f;      
const float JUMP_FORCE = -11.0f; 
const float MOVE_SPEED = 5.0f;   
const float PROJECTILE_SPEED = 8.0f;
const int ATTACK_FRAME = 5;     

// 角色状态
enum class State {
    IDLE, WALK, PUNCH, KICK, SWEEP, JUMP, FIRE, CROUCH, DEAD
};

// 投射物类
struct Projectile {
    int x, y;           
    int dir;            
    bool isPlayer;      
    bool active;        

    Projectile(int x_, int y_, int dir_, bool isPlayer_) 
        : x(x_), y(y_), dir(dir_), isPlayer(isPlayer_), active(true) {}
};

// 攻击特效类
struct AttackEffect {
    RECT rect;          
    COLORREF color;     
    int frameLeft;      

    AttackEffect(RECT r, COLORREF c) : rect(r), color(c), frameLeft(ATTACK_FRAME) {}
};

// 角色类
class Character {
public:
    int x, y;           
    int width = 50;     
    int baseHeight = 100;
    int height = baseHeight;
    float vx = 0;       
    float vy = 0;       
    bool facingRight = true;
    int jumpCount = 0;  
    State state = State::IDLE;
    bool attacking = false;    
    int attackCD = 0;          
    int health = 100;          
    COLORREF color;
    bool isCrouching = false;  
    bool isDead = false;
    int attackFrameCount = 0;  

    Character(int x_, int y_, COLORREF color_) 
        : x(x_), y(y_), color(color_) {}

    void moveLeft() {
        if (isDead) return;
        float speed = isCrouching ? MOVE_SPEED / 2 : MOVE_SPEED;
        vx = -speed;
        facingRight = false;
        if (!isCrouching && state != State::JUMP && !attacking)
            state = State::WALK;
    }

    void moveRight() {
        if (isDead) return;
        float speed = isCrouching ? MOVE_SPEED / 2 : MOVE_SPEED;
        vx = speed;
        facingRight = true;
        if (!isCrouching && state != State::JUMP && !attacking)
            state = State::WALK;
    }

    void crouch() {
        if (isDead || state == State::JUMP) return;
        if (!isCrouching) {
            isCrouching = true;
            height = 60;
            y = 350 - height;
            state = State::CROUCH;
        }
    }

    void standUp() {
        if (isDead || state == State::JUMP) return;
        if (isCrouching) {
            isCrouching = false;
            height = baseHeight;
            y = 350 - height;
            state = (vx == 0) ? State::IDLE : State::WALK;
        }
    }

    void jump() {
        if (isDead || isCrouching || jumpCount >= 2) return;
        vy = JUMP_FORCE;
        state = State::JUMP;
        jumpCount++;
        y -= 5;
    }

    void punch() {
        if (isDead || attacking || attackCD > 0) return;
        state = State::PUNCH;
        attacking = true;
        attackCD = 15;
        attackFrameCount = ATTACK_FRAME;
    }

    void kick() {
        if (isDead || attacking || attackCD > 0) return;
        state = State::KICK;
        attacking = true;
        attackCD = 20;
        attackFrameCount = ATTACK_FRAME;
    }

    void sweep() {
        if (isDead || !isCrouching || attacking || attackCD > 0) return;
        state = State::SWEEP;
        attacking = true;
        attackCD = 25;
        attackFrameCount = ATTACK_FRAME;
    }

    void fire(std::vector<Projectile>& projectiles) {
        if (isDead || attackCD > 0) return;
        state = State::FIRE;
        attackCD = 30;
        attackFrameCount = ATTACK_FRAME;
        int spawnX = facingRight ? x + width : x - 15;
        int spawnY = y + height / 2;
        projectiles.emplace_back(spawnX, spawnY, facingRight ? 1 : -1, true);
    }

    void die() {
        isDead = true;
        state = State::DEAD;
        color = RGB(100, 100, 100);
    }

    void update() {
        if (isDead) return;

        if (health <= 0) {
            die();
            return;
        }

        vy += GRAVITY;

        if (y + height > 350) {
            y = 350 - height;
            vy = 0;
            jumpCount = 0;
            if (state == State::JUMP) {
                state = isCrouching ? State::CROUCH : (vx == 0 ? State::IDLE : State::WALK);
            }
        }

        x += (int)vx;
        y += (int)vy;

        if (x < 0) x = 0;
        if (x + width > WIN_WIDTH) x = WIN_WIDTH - width;

        if (attackFrameCount > 0) attackFrameCount--;

        if (attackCD > 0) attackCD--;
        else {
            attacking = false;
            if (isCrouching) state = State::CROUCH;
            else if (state == State::JUMP) state = State::JUMP;
            else state = (vx == 0) ? State::IDLE : State::WALK;
        }

        vx = 0;
    }

    RECT getAttackRect() {
        RECT rect = getRect();
        switch (state) {
            case State::PUNCH:
                if (facingRight) {
                    rect.left = x + width;
                    rect.right = x + width + 40;
                } else {
                    rect.left = x - 40;
                    rect.right = x;
                }
                rect.top = y + 20;
                rect.bottom = y + 60;
                break;
            case State::KICK:
                if (facingRight) {
                    rect.left = x + width;
                    rect.right = x + width + 50;
                } else {
                    rect.left = x - 50;
                    rect.right = x;
                }
                rect.top = y + 10;
                rect.bottom = y + 80;
                break;
            case State::SWEEP:
                if (facingRight) {
                    rect.left = x + width;
                    rect.right = x + width + 30;
                } else {
                    rect.left = x - 30;
                    rect.right = x;
                }
                rect.top = y + height - 10;
                rect.bottom = y + height;
                break;
            default:
                rect = {0,0,0,0};
        }
        return rect;
    }

    void draw(std::vector<AttackEffect>& attackEffects) {
        setfillcolor(color);
        solidrectangle(x, y, x + width, y + height);

        setfillcolor(RGB(255, 255, 255));
        POINT points[3];
        if (facingRight) {
            points[0] = {x + width, y + 20};
            points[1] = {x + width + 15, y + 30};
            points[2] = {x + width, y + 40};
        } else {
            points[0] = {x, y + 20};
            points[1] = {x - 15, y + 30};
            points[2] = {x, y + 40};
        }
        solidpolygon(points, 3);

        if (attacking && attackFrameCount > 0) {
            RECT attackRect = getAttackRect();
            COLORREF attackColor;
            switch (state) {
                case State::PUNCH: attackColor = RGB(0, 255, 255); break;
                case State::KICK: attackColor = RGB(255, 165, 0); break;
                case State::SWEEP: attackColor = RGB(128, 0, 128); break;
                case State::FIRE: attackColor = RGB(255, 255, 0); break;
                default: attackColor = WHITE;
            }
            attackEffects.emplace_back(attackRect, attackColor);
        }

        if (isDead) {
            settextcolor(RGB(255, 0, 0));
            outtextxy(x + 10, y - 20, "DEAD"); // 窄字符
        }
    }

    void takeDamage(int damage) {
        if (isDead) return;
        health -= damage;
        if (health < 0) health = 0;
    }

    RECT getRect() {
        return { x, y, x + width, y + height };
    }
};

bool checkCollision(RECT a, RECT b) {
    return !(a.right < b.left || a.left > b.right || a.bottom < b.top || a.top > b.bottom);
}

void drawGameOver(bool isPlayerWin) {
    setfillcolor(RGB(30, 30, 50));
    solidrectangle(0, 0, WIN_WIDTH, WIN_HEIGHT);

    settextcolor(YELLOW);
    settextstyle(60, 0, "黑体"); // 窄字符字体
    const char* winText = isPlayerWin ? "玩家胜利！" : "敌人胜利！";
    outtextxy(WIN_WIDTH/2 - textwidth(winText)/2, WIN_HEIGHT/2 - 50, winText);

    settextstyle(20, 0, "黑体");
    const char* tipText = "按ESC退出游戏";
    outtextxy(WIN_WIDTH/2 - textwidth(tipText)/2, WIN_HEIGHT/2 + 20, tipText);
}

int main() {
    initgraph(WIN_WIDTH, WIN_HEIGHT);
    setbkcolor(RGB(30, 30, 30));
    settextcolor(WHITE);
    setbkmode(TRANSPARENT);
    settextstyle(20, 0, "宋体"); // 窄字符字体

    Character player(100, 250, RGB(0, 150, 255));
    Character enemy(600, 250, RGB(255, 100, 100));
    std::vector<Projectile> projectiles;
    std::vector<AttackEffect> attackEffects;
    bool gameOver = false;
    bool isPlayerWin = false;

    while (true) {
        // 处理窗口关闭事件
        MSG msg;
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_CLOSE) {
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        // ESC退出
        if (_kbhit() && _getch() == 27) break;

        if (gameOver) {
            drawGameOver(isPlayerWin);
            Sleep(16);
            continue;
        }

        // 玩家操作（W键起跳）
        if (GetAsyncKeyState('A') & 0x8000) player.moveLeft();
        if (GetAsyncKeyState('D') & 0x8000) player.moveRight();
        if (GetAsyncKeyState('S') & 0x8000) player.crouch();
        else player.standUp();
        if (GetAsyncKeyState('W') & 0x8000) player.jump();
        if (GetAsyncKeyState('J') & 0x8000) player.punch();
        if (GetAsyncKeyState('K') & 0x8000) player.kick();
        if (GetAsyncKeyState('L') & 0x8000) player.sweep();
        if (GetAsyncKeyState('U') & 0x8000) player.fire(projectiles);

        // 敌人操作
        if (GetAsyncKeyState(VK_LEFT) & 0x8000) enemy.moveLeft();
        if (GetAsyncKeyState(VK_RIGHT) & 0x8000) enemy.moveRight();
        if (GetAsyncKeyState(VK_DOWN) & 0x8000) enemy.crouch();
        else enemy.standUp();
        static bool enemyJumpPressed = false;
        if (GetAsyncKeyState(VK_UP) & 0x8000) {
            if (!enemyJumpPressed) {
                enemy.jump();
                enemyJumpPressed = true;
            }
        } else {
            enemyJumpPressed = false;
        }
        if (GetAsyncKeyState(VK_NUMPAD1) & 0x8000) enemy.punch();
        if (GetAsyncKeyState(VK_NUMPAD2) & 0x8000) enemy.kick();
        if (GetAsyncKeyState(VK_NUMPAD3) & 0x8000) enemy.sweep();
        if (GetAsyncKeyState(VK_NUMPAD0) & 0x8000) {
            if (enemy.attackCD == 0) {
                enemy.fire(projectiles);
            }
        }

        // 更新逻辑
        player.update();
        enemy.update();

        for (auto& p : projectiles) {
            p.x += p.dir * PROJECTILE_SPEED;
            if (p.x < 0 || p.x > WIN_WIDTH) p.active = false;
        }
        projectiles.erase(
            remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return !p.active; }),
            projectiles.end()
        );

        for (auto& effect : attackEffects) {
            effect.frameLeft--;
        }
        attackEffects.erase(
            remove_if(attackEffects.begin(), attackEffects.end(), [](const AttackEffect& e) { return e.frameLeft <= 0; }),
            attackEffects.end()
        );

        // 碰撞检测
        if (player.attacking && player.attackFrameCount > 0) {
            RECT pAttackRect = player.getAttackRect();
            if (checkCollision(pAttackRect, enemy.getRect())) {
                int dmg = (player.state == State::PUNCH) ? 10 : (player.state == State::KICK) ? 15 : 12;
                enemy.takeDamage(dmg);
            }
        }

        if (enemy.attacking && enemy.attackFrameCount > 0) {
            RECT eAttackRect = enemy.getAttackRect();
            if (checkCollision(eAttackRect, player.getRect())) {
                int dmg = (enemy.state == State::PUNCH) ? 10 : (enemy.state == State::KICK) ? 15 : 12;
                player.takeDamage(dmg);
            }
        }

        for (auto& p : projectiles) {
            RECT pRect = {p.x, p.y, p.x + 15, p.y + 10};
            if (p.isPlayer && checkCollision(pRect, enemy.getRect())) {
                enemy.takeDamage(5);
                p.active = false;
            } else if (!p.isPlayer && checkCollision(pRect, player.getRect())) {
                player.takeDamage(5);
                p.active = false;
            }
        }

        // 游戏结束检测
        if (player.health <= 0 && !player.isDead) {
            player.die();
            gameOver = true;
            isPlayerWin = false;
        }
        if (enemy.health <= 0 && !enemy.isDead) {
            enemy.die();
            gameOver = true;
            isPlayerWin = true;
        }

        // 渲染
        cleardevice();

        // 绘制地面
        setfillcolor(RGB(80, 80, 80));
        solidrectangle(0, 350, WIN_WIDTH, 450);

        // 绘制攻击特效
        for (auto& effect : attackEffects) {
            setfillcolor(effect.color);
            solidrectangle(effect.rect.left, effect.rect.top, effect.rect.right, effect.rect.bottom);
        }

        // 绘制角色+投射物
        player.draw(attackEffects);
        enemy.draw(attackEffects);
        for (auto& p : projectiles) {
            setfillcolor(p.isPlayer ? RGB(0, 255, 255) : RGB(255, 0, 0));
            solidellipse(p.x, p.y, 15, 10);
        }

        // 绘制血条
        setfillcolor(RGB(100, 0, 0));
        solidrectangle(50, 30, 250, 55);
        setfillcolor(RGB(0, 200, 0));
        solidrectangle(52, 32, 52 + 1.96 * player.health, 53);
        std::string playerHealthText = "玩家血量: " + std::to_string(player.health);
        outtextxy(50, 10, playerHealthText.c_str());

        setfillcolor(RGB(100, 0, 0));
        solidrectangle(550, 30, 750, 55);
        setfillcolor(RGB(0, 200, 0));
        solidrectangle(552, 32, 552 + 1.96 * enemy.health, 53);
        std::string enemyHealthText = "敌人血量: " + std::to_string(enemy.health);
        outtextxy(550, 10, enemyHealthText.c_str());

        // 操作提示
        settextcolor(RGB(200, 200, 200));
        outtextxy(10, 410, "玩家: A/D移动 S蹲 W跳 J拳 K踢 L下扫 U放波");
        outtextxy(400, 410, "敌人: 方向键移动 下键蹲 上键跳 1拳 2踢 3下扫 0放波");

        Sleep(16);
    }

    closegraph();
    return 0;
}