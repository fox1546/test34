// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include <vector>
#include <ctime>
#include <algorithm>

#define MAX_LOADSTRING 100
#define TANK_SIZE 40
#define BULLET_SIZE 8
#define TANK_SPEED 4
#define BULLET_SPEED 8

enum Direction { UP, DOWN, LEFT, RIGHT };

struct Tank {
    int x, y;
    Direction dir;
    bool isPlayer;
    bool alive;
    int fireCooldown;
    COLORREF color;
};

struct Bullet {
    int x, y;
    Direction dir;
    bool isPlayerBullet;
    bool active;
};

struct GameConfig {
    int enemyCount;
    int keyUp;
    int keyDown;
    int keyLeft;
    int keyRight;
    int keyFire;
};

struct GameStats {
    int enemiesKilled;
    int bulletsFired;
    int playerHP;
    int timeElapsed;
};

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

HWND g_hWnd = nullptr;
std::vector<Tank> g_tanks;
std::vector<Bullet> g_bullets;
GameConfig g_config = {3, 'W', 'S', 'A', 'D', VK_SPACE};
GameStats g_stats = {0, 0, 3, 0};
bool g_gameRunning = false;
bool g_gamePaused = true;
bool g_gameInitialized = false;
UINT_PTR g_timerId = 0;
int g_windowWidth = 800;
int g_windowHeight = 600;

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK ConfigDlgProc(HWND, UINT, WPARAM, LPARAM);

void InitGame();
void StartGame();
void PauseGame();
void ResumeGame();
void GameLoop();
void MoveTank(Tank& tank, Direction dir);
void FireBullet(Tank& tank);
void MoveBullets();
void CheckCollisions();
void UpdateEnemies();
void DrawGame(HDC hdc);
void DrawTank(HDC hdc, const Tank& tank);
void DrawBullet(HDC hdc, const Bullet& bullet);
void DrawStats(HDC hdc);
void DrawGameStatus(HDC hdc);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    g_windowWidth = 800;
    g_windowHeight = 600;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, g_windowWidth, g_windowHeight, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    g_hWnd = hWnd;
    srand((unsigned int)time(nullptr));

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

void InitGame()
{
    g_tanks.clear();
    g_bullets.clear();
    g_stats = {0, 0, 3, 0};
    g_gameRunning = false;
    g_gamePaused = true;
    g_gameInitialized = true;

    Tank player;
    player.x = g_windowWidth / 2 - TANK_SIZE / 2;
    player.y = g_windowHeight - TANK_SIZE - 50;
    player.dir = UP;
    player.isPlayer = true;
    player.alive = true;
    player.fireCooldown = 0;
    player.color = RGB(0, 100, 255);
    g_tanks.push_back(player);

    for (int i = 0; i < g_config.enemyCount; i++)
    {
        Tank enemy;
        enemy.x = (rand() % (g_windowWidth - TANK_SIZE - 20)) + 10;
        enemy.y = (rand() % 200) + 50;
        enemy.dir = (Direction)(rand() % 4);
        enemy.isPlayer = false;
        enemy.alive = true;
        enemy.fireCooldown = 0;
        enemy.color = RGB(255, 50, 50);
        g_tanks.push_back(enemy);
    }

    if (g_timerId == 0)
    {
        g_timerId = SetTimer(g_hWnd, 1, 30, nullptr);
    }
}

void StartGame()
{
    if (!g_gameInitialized)
        InitGame();
    
    g_gameRunning = true;
    g_gamePaused = false;
}

void PauseGame()
{
    g_gamePaused = true;
}

void ResumeGame()
{
    g_gamePaused = false;
}

void GameLoop()
{
    if (!g_gameRunning || g_gamePaused)
    {
        InvalidateRect(g_hWnd, nullptr, FALSE);
        return;
    }

    UpdateEnemies();
    MoveBullets();
    CheckCollisions();

    for (auto& tank : g_tanks)
    {
        if (tank.fireCooldown > 0)
            tank.fireCooldown--;
    }

    static int frameCount = 0;
    frameCount++;
    if (frameCount >= 33)
    {
        g_stats.timeElapsed++;
        frameCount = 0;
    }

    InvalidateRect(g_hWnd, nullptr, FALSE);
}

void MoveTank(Tank& tank, Direction dir)
{
    if (!tank.alive)
        return;

    tank.dir = dir;
    int newX = tank.x;
    int newY = tank.y;

    switch (dir)
    {
    case UP:    newY -= TANK_SPEED; break;
    case DOWN:  newY += TANK_SPEED; break;
    case LEFT:  newX -= TANK_SPEED; break;
    case RIGHT: newX += TANK_SPEED; break;
    }

    if (newX >= 0 && newX + TANK_SIZE <= g_windowWidth - 20 &&
        newY >= 0 && newY + TANK_SIZE <= g_windowHeight - 40)
    {
        bool canMove = true;
        for (const auto& other : g_tanks)
        {
            if (&other == &tank || !other.alive)
                continue;
            if (newX < other.x + TANK_SIZE && newX + TANK_SIZE > other.x &&
                newY < other.y + TANK_SIZE && newY + TANK_SIZE > other.y)
            {
                canMove = false;
                break;
            }
        }
        if (canMove)
        {
            tank.x = newX;
            tank.y = newY;
        }
    }
}

void FireBullet(Tank& tank)
{
    if (!tank.alive || tank.fireCooldown > 0)
        return;

    Bullet bullet;
    bullet.active = true;
    bullet.isPlayerBullet = tank.isPlayer;
    bullet.dir = tank.dir;

    switch (tank.dir)
    {
    case UP:
        bullet.x = tank.x + TANK_SIZE / 2 - BULLET_SIZE / 2;
        bullet.y = tank.y - BULLET_SIZE;
        break;
    case DOWN:
        bullet.x = tank.x + TANK_SIZE / 2 - BULLET_SIZE / 2;
        bullet.y = tank.y + TANK_SIZE;
        break;
    case LEFT:
        bullet.x = tank.x - BULLET_SIZE;
        bullet.y = tank.y + TANK_SIZE / 2 - BULLET_SIZE / 2;
        break;
    case RIGHT:
        bullet.x = tank.x + TANK_SIZE;
        bullet.y = tank.y + TANK_SIZE / 2 - BULLET_SIZE / 2;
        break;
    }

    g_bullets.push_back(bullet);
    tank.fireCooldown = 15;

    if (tank.isPlayer)
    {
        g_stats.bulletsFired++;
    }
}

void MoveBullets()
{
    for (auto& bullet : g_bullets)
    {
        if (!bullet.active)
            continue;

        switch (bullet.dir)
        {
        case UP:    bullet.y -= BULLET_SPEED; break;
        case DOWN:  bullet.y += BULLET_SPEED; break;
        case LEFT:  bullet.x -= BULLET_SPEED; break;
        case RIGHT: bullet.x += BULLET_SPEED; break;
        }

        if (bullet.x < 0 || bullet.x > g_windowWidth ||
            bullet.y < 0 || bullet.y > g_windowHeight)
        {
            bullet.active = false;
        }
    }

    g_bullets.erase(
        std::remove_if(g_bullets.begin(), g_bullets.end(),
            [](const Bullet& b) { return !b.active; }),
        g_bullets.end());
}

void CheckCollisions()
{
    for (auto& bullet : g_bullets)
    {
        if (!bullet.active)
            continue;

        for (auto& tank : g_tanks)
        {
            if (!tank.alive)
                continue;
            if (bullet.isPlayerBullet == tank.isPlayer)
                continue;

            if (bullet.x < tank.x + TANK_SIZE && bullet.x + BULLET_SIZE > tank.x &&
                bullet.y < tank.y + TANK_SIZE && bullet.y + BULLET_SIZE > tank.y)
            {
                bullet.active = false;
                tank.alive = false;

                if (bullet.isPlayerBullet)
                {
                    g_stats.enemiesKilled++;
                }
                else
                {
                    g_stats.playerHP--;
                    if (g_stats.playerHP <= 0)
                    {
                        g_gameRunning = false;
                        KillTimer(g_hWnd, g_timerId);
                        g_timerId = 0;
                        MessageBox(g_hWnd, L"游戏结束！按\"目录->配置\"重新开始游戏", L"坦克大战", MB_OK);
                    }
                }
                break;
            }
        }
    }

    int aliveEnemies = 0;
    for (const auto& tank : g_tanks)
    {
        if (!tank.isPlayer && tank.alive)
            aliveEnemies++;
    }

    if (aliveEnemies == 0 && g_gameRunning)
    {
        g_gameRunning = false;
        KillTimer(g_hWnd, g_timerId);
        g_timerId = 0;
        MessageBox(g_hWnd, L"恭喜胜利！按\"目录->配置\"重新开始游戏", L"坦克大战", MB_OK);
    }
}

void UpdateEnemies()
{
    static int moveCounter = 0;
    moveCounter++;

    for (size_t i = 1; i < g_tanks.size(); i++)
    {
        auto& enemy = g_tanks[i];
        if (!enemy.alive)
            continue;

        if (moveCounter % 10 == 0)
        {
            if (rand() % 3 == 0)
            {
                enemy.dir = (Direction)(rand() % 4);
            }
        }

        MoveTank(enemy, enemy.dir);

        if (enemy.fireCooldown == 0 && rand() % 30 == 0)
        {
            FireBullet(enemy);
        }
    }
}

void DrawGame(HDC hdc)
{
    RECT rect;
    GetClientRect(g_hWnd, &rect);
    g_windowWidth = rect.right;
    g_windowHeight = rect.bottom;

    HBRUSH hBgBrush = CreateSolidBrush(RGB(30, 30, 40));
    FillRect(hdc, &rect, hBgBrush);
    DeleteObject(hBgBrush);

    for (const auto& tank : g_tanks)
    {
        if (tank.alive)
        {
            DrawTank(hdc, tank);
        }
    }

    for (const auto& bullet : g_bullets)
    {
        if (bullet.active)
        {
            DrawBullet(hdc, bullet);
        }
    }

    DrawStats(hdc);
    DrawGameStatus(hdc);
}

void DrawTank(HDC hdc, const Tank& tank)
{
    HBRUSH hBrush = CreateSolidBrush(tank.color);
    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    int cx = tank.x + TANK_SIZE / 2;
    int cy = tank.y + TANK_SIZE / 2;

    Rectangle(hdc, tank.x + 5, tank.y + 5, tank.x + TANK_SIZE - 5, tank.y + TANK_SIZE - 5);

    int trackWidth = 8;
    Rectangle(hdc, tank.x, tank.y + 3, tank.x + trackWidth, tank.y + TANK_SIZE - 3);
    Rectangle(hdc, tank.x + TANK_SIZE - trackWidth, tank.y + 3, tank.x + TANK_SIZE, tank.y + TANK_SIZE - 3);

    int gunLength = 20;
    int gunWidth = 6;
    switch (tank.dir)
    {
    case UP:
        Rectangle(hdc, cx - gunWidth / 2, tank.y - gunLength, cx + gunWidth / 2, tank.y + 5);
        break;
    case DOWN:
        Rectangle(hdc, cx - gunWidth / 2, tank.y + TANK_SIZE - 5, cx + gunWidth / 2, tank.y + TANK_SIZE + gunLength);
        break;
    case LEFT:
        Rectangle(hdc, tank.x - gunLength, cy - gunWidth / 2, tank.x + 5, cy + gunWidth / 2);
        break;
    case RIGHT:
        Rectangle(hdc, tank.x + TANK_SIZE - 5, cy - gunWidth / 2, tank.x + TANK_SIZE + gunLength, cy + gunWidth / 2);
        break;
    }

    HBRUSH hTurretBrush = CreateSolidBrush(tank.isPlayer ? RGB(0, 150, 255) : RGB(255, 100, 100));
    HBRUSH hOldTurret = (HBRUSH)SelectObject(hdc, hTurretBrush);
    Ellipse(hdc, cx - 10, cy - 10, cx + 10, cy + 10);
    SelectObject(hdc, hOldTurret);
    DeleteObject(hTurretBrush);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

void DrawBullet(HDC hdc, const Bullet& bullet)
{
    COLORREF color = bullet.isPlayerBullet ? RGB(255, 255, 0) : RGB(255, 150, 0);
    HBRUSH hBrush = CreateSolidBrush(color);
    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    Ellipse(hdc, bullet.x, bullet.y, bullet.x + BULLET_SIZE, bullet.y + BULLET_SIZE);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

void DrawStats(HDC hdc)
{
    WCHAR buffer[256];
    int y = 10;
    int x = 10;

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));

    HFONT hFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"宋体");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    swprintf_s(buffer, L"玩家生命: %d", g_stats.playerHP);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 25;

    swprintf_s(buffer, L"消灭敌人: %d", g_stats.enemiesKilled);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 25;

    swprintf_s(buffer, L"发射子弹: %d", g_stats.bulletsFired);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 25;

    swprintf_s(buffer, L"游戏时间: %d秒", g_stats.timeElapsed);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 25;

    int aliveEnemies = 0;
    for (const auto& tank : g_tanks)
    {
        if (!tank.isPlayer && tank.alive)
            aliveEnemies++;
    }
    swprintf_s(buffer, L"剩余敌人: %d", aliveEnemies);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));

    x = g_windowWidth - 200;
    y = 10;
    SetTextColor(hdc, RGB(150, 200, 255));
    TextOut(hdc, x, y, L"操作说明:", 5);
    y += 25;
    SetTextColor(hdc, RGB(200, 200, 200));

    WCHAR keyNames[5][32];
    if (g_config.keyUp >= 'A' && g_config.keyUp <= 'Z')
        swprintf_s(keyNames[0], L"%c", (WCHAR)g_config.keyUp);
    else if (g_config.keyUp == VK_UP) swprintf_s(keyNames[0], L"↑");
    else swprintf_s(keyNames[0], L"0x%X", g_config.keyUp);

    if (g_config.keyDown >= 'A' && g_config.keyDown <= 'Z')
        swprintf_s(keyNames[1], L"%c", (WCHAR)g_config.keyDown);
    else if (g_config.keyDown == VK_DOWN) swprintf_s(keyNames[1], L"↓");
    else swprintf_s(keyNames[1], L"0x%X", g_config.keyDown);

    if (g_config.keyLeft >= 'A' && g_config.keyLeft <= 'Z')
        swprintf_s(keyNames[2], L"%c", (WCHAR)g_config.keyLeft);
    else if (g_config.keyLeft == VK_LEFT) swprintf_s(keyNames[2], L"←");
    else swprintf_s(keyNames[2], L"0x%X", g_config.keyLeft);

    if (g_config.keyRight >= 'A' && g_config.keyRight <= 'Z')
        swprintf_s(keyNames[3], L"%c", (WCHAR)g_config.keyRight);
    else if (g_config.keyRight == VK_RIGHT) swprintf_s(keyNames[3], L"→");
    else swprintf_s(keyNames[3], L"0x%X", g_config.keyRight);

    if (g_config.keyFire == VK_SPACE)
        swprintf_s(keyNames[4], L"空格");
    else if (g_config.keyFire >= 'A' && g_config.keyFire <= 'Z')
        swprintf_s(keyNames[4], L"%c", (WCHAR)g_config.keyFire);
    else swprintf_s(keyNames[4], L"0x%X", g_config.keyFire);

    swprintf_s(buffer, L"上移: %s", keyNames[0]);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 20;

    swprintf_s(buffer, L"下移: %s", keyNames[1]);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 20;

    swprintf_s(buffer, L"左移: %s", keyNames[2]);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 20;

    swprintf_s(buffer, L"右移: %s", keyNames[3]);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));
    y += 20;

    swprintf_s(buffer, L"发射: %s", keyNames[4]);
    TextOut(hdc, x, y, buffer, (int)wcslen(buffer));

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

void DrawGameStatus(HDC hdc)
{
    WCHAR buffer[256];
    int cx = g_windowWidth / 2;
    int cy = g_windowHeight / 2;

    SetBkMode(hdc, TRANSPARENT);

    HFONT hFont = CreateFont(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"宋体");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    SIZE textSize;

    if (!g_gameRunning)
    {
        SetTextColor(hdc, RGB(100, 255, 100));
        wcscpy_s(buffer, L"坦克大战");
        GetTextExtentPoint32(hdc, buffer, (int)wcslen(buffer), &textSize);
        TextOut(hdc, cx - textSize.cx / 2, cy - 60, buffer, (int)wcslen(buffer));

        HFONT hFont2 = CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"宋体");
        HFONT hOldFont2 = (HFONT)SelectObject(hdc, hFont2);
        
        SetTextColor(hdc, RGB(200, 200, 255));
        wcscpy_s(buffer, L"请点击 菜单->目录->开始游戏");
        GetTextExtentPoint32(hdc, buffer, (int)wcslen(buffer), &textSize);
        TextOut(hdc, cx - textSize.cx / 2, cy + 20, buffer, (int)wcslen(buffer));

        SelectObject(hdc, hOldFont2);
        DeleteObject(hFont2);
    }
    else if (g_gamePaused)
    {
        SetTextColor(hdc, RGB(255, 255, 100));
        wcscpy_s(buffer, L"游戏暂停");
        GetTextExtentPoint32(hdc, buffer, (int)wcslen(buffer), &textSize);
        TextOut(hdc, cx - textSize.cx / 2, cy - 20, buffer, (int)wcslen(buffer));

        HFONT hFont2 = CreateFont(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"宋体");
        HFONT hOldFont2 = (HFONT)SelectObject(hdc, hFont2);
        
        SetTextColor(hdc, RGB(200, 200, 255));
        wcscpy_s(buffer, L"点击 菜单->目录->暂停/继续 继续游戏");
        GetTextExtentPoint32(hdc, buffer, (int)wcslen(buffer), &textSize);
        TextOut(hdc, cx - textSize.cx / 2, cy + 30, buffer, (int)wcslen(buffer));

        SelectObject(hdc, hOldFont2);
        DeleteObject(hFont2);
    }

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        InitGame();
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_START:
                StartGame();
                break;
            case IDM_PAUSE:
                if (g_gameRunning)
                {
                    if (g_gamePaused)
                        ResumeGame();
                    else
                        PauseGame();
                }
                break;
            case IDM_CONFIG:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_CONFIG), hWnd, ConfigDlgProc);
                break;
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                if (g_timerId != 0)
                {
                    KillTimer(hWnd, g_timerId);
                    g_timerId = 0;
                }
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_KEYDOWN:
        {
            if (!g_gameRunning)
                break;

            Tank* pPlayer = nullptr;
            for (auto& tank : g_tanks)
            {
                if (tank.isPlayer)
                {
                    pPlayer = &tank;
                    break;
                }
            }

            if (pPlayer)
            {
                if (wParam == g_config.keyUp)
                    MoveTank(*pPlayer, UP);
                else if (wParam == g_config.keyDown)
                    MoveTank(*pPlayer, DOWN);
                else if (wParam == g_config.keyLeft)
                    MoveTank(*pPlayer, LEFT);
                else if (wParam == g_config.keyRight)
                    MoveTank(*pPlayer, RIGHT);
                else if (wParam == g_config.keyFire)
                    FireBullet(*pPlayer);
            }
        }
        break;

    case WM_TIMER:
        if (wParam == 1)
        {
            GameLoop();
        }
        break;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            DrawGame(hdc);
            EndPaint(hWnd, &ps);
        }
        break;

    case WM_SIZE:
        g_windowWidth = LOWORD(lParam);
        g_windowHeight = HIWORD(lParam);
        break;

    case WM_DESTROY:
        if (g_timerId != 0)
        {
            KillTimer(hWnd, g_timerId);
            g_timerId = 0;
        }
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

static int g_settingKey = 0;
static HWND g_hKeyEdit = nullptr;

INT_PTR CALLBACK ConfigDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        {
            WCHAR buffer[32];
            swprintf_s(buffer, L"%d", g_config.enemyCount);
            SetDlgItemText(hDlg, IDC_ENEMY_COUNT, buffer);

            auto SetKeyText = [&](int id, int key) {
                if (key >= 'A' && key <= 'Z')
                    swprintf_s(buffer, L"%c", (WCHAR)key);
                else if (key == VK_UP) swprintf_s(buffer, L"↑");
                else if (key == VK_DOWN) swprintf_s(buffer, L"↓");
                else if (key == VK_LEFT) swprintf_s(buffer, L"←");
                else if (key == VK_RIGHT) swprintf_s(buffer, L"→");
                else if (key == VK_SPACE) swprintf_s(buffer, L"空格");
                else swprintf_s(buffer, L"0x%X", key);
                SetDlgItemText(hDlg, id, buffer);
            };

            SetKeyText(IDC_KEY_UP, g_config.keyUp);
            SetKeyText(IDC_KEY_DOWN, g_config.keyDown);
            SetKeyText(IDC_KEY_LEFT, g_config.keyLeft);
            SetKeyText(IDC_KEY_RIGHT, g_config.keyRight);
            SetKeyText(IDC_KEY_FIRE, g_config.keyFire);
        }
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (code == EN_SETFOCUS)
            {
                switch (wmId)
                {
                case IDC_KEY_UP:    g_settingKey = 1; g_hKeyEdit = (HWND)lParam; break;
                case IDC_KEY_DOWN:  g_settingKey = 2; g_hKeyEdit = (HWND)lParam; break;
                case IDC_KEY_LEFT:  g_settingKey = 3; g_hKeyEdit = (HWND)lParam; break;
                case IDC_KEY_RIGHT: g_settingKey = 4; g_hKeyEdit = (HWND)lParam; break;
                case IDC_KEY_FIRE:  g_settingKey = 5; g_hKeyEdit = (HWND)lParam; break;
                default: g_settingKey = 0; g_hKeyEdit = nullptr; break;
                }
            }

            switch (wmId)
            {
            case IDOK:
                {
                    WCHAR buffer[32];
                    GetDlgItemText(hDlg, IDC_ENEMY_COUNT, buffer, 32);
                    int count = _wtoi(buffer);
                    if (count < 1) count = 1;
                    if (count > 10) count = 10;
                    g_config.enemyCount = count;

                    EndDialog(hDlg, IDOK);
                    InitGame();
                }
                return (INT_PTR)TRUE;

            case IDCANCEL:
                EndDialog(hDlg, IDCANCEL);
                return (INT_PTR)TRUE;
            }
        }
        break;

    case WM_KEYDOWN:
        if (g_settingKey > 0 && g_hKeyEdit != nullptr)
        {
            int key = (int)wParam;
            if (key != VK_CONTROL && key != VK_SHIFT && key != VK_MENU)
            {
                WCHAR buffer[32];
                if (key >= 'A' && key <= 'Z')
                    swprintf_s(buffer, L"%c", (WCHAR)key);
                else if (key == VK_UP) swprintf_s(buffer, L"↑");
                else if (key == VK_DOWN) swprintf_s(buffer, L"↓");
                else if (key == VK_LEFT) swprintf_s(buffer, L"←");
                else if (key == VK_RIGHT) swprintf_s(buffer, L"→");
                else if (key == VK_SPACE) swprintf_s(buffer, L"空格");
                else swprintf_s(buffer, L"0x%X", key);

                SetWindowText(g_hKeyEdit, buffer);

                switch (g_settingKey)
                {
                case 1: g_config.keyUp = key; break;
                case 2: g_config.keyDown = key; break;
                case 3: g_config.keyLeft = key; break;
                case 4: g_config.keyRight = key; break;
                case 5: g_config.keyFire = key; break;
                }
                return (INT_PTR)TRUE;
            }
        }
        break;
    }
    return (INT_PTR)FALSE;
}
