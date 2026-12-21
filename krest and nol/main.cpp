#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <string>

using namespace std;

// 
// NEON XO 3D — 3x3x3
// 

constexpr int N = 3;
constexpr float STEP = 2.0f;

const Color CYAN_NEON = {0, 235, 255, 255};
const Color PINK_NEON = {255, 25, 145, 255};
const Color PURPLE_NEON = {145, 65, 255, 255};
const Color GOLD_NEON = {255, 220, 65, 255};
const Color GREEN_NEON = {65, 255, 160, 255};

const Color BG = {5, 5, 20, 255};
const Color PANEL = {15, 17, 42, 240};
const Color MUTED = {145, 150, 190, 255};

// 
// Игровая логика
// 

struct Cell
{
    int x, y, z;
};

struct WinLine
{
    Cell a, b, c;
};

int board[3][3][3] = {};
float animations[3][3][3] = {};

vector<WinLine> lines;

int player = 2;
int winner = 0;
int selectedLayer = 1;
int winningLine = -1;

int scoreX = 0;
int scoreO = 0;
int draws = 0;

bool vsBot = true;
bool isolateLayer = false;

float botTimer = 0.0f;
float winTimer = 0.0f;

Cell hovered = {-1, -1, -1};

bool Valid(Cell c)
{
    return c.x >= 0 && c.x < 3 &&
           c.y >= 0 && c.y < 3 &&
           c.z >= 0 && c.z < 3;
}

bool Same(Cell a, Cell b)
{
    return a.x == b.x &&
           a.y == b.y &&
           a.z == b.z;
}

int& At(Cell c)
{
    return board[c.x][c.y][c.z];
}

Vector3 Position(Cell c)
{
    return {
        (c.x - 1) * STEP,
        (c.y - 1) * STEP,
        (c.z - 1) * STEP
    };
}

Color PlayerColor(int p)
{
    return p == 1 ? CYAN_NEON : PINK_NEON;
}

// 
// Генерация всех 49 выигрышных линий
// 

void GenerateLines()
{
    lines.clear();

    for (int dx = -1; dx <= 1; dx++)
    for (int dy = -1; dy <= 1; dy++)
    for (int dz = -1; dz <= 1; dz++)
    {
        if (dx == 0 && dy == 0 && dz == 0)
            continue;

        // Убираем обратные дубликаты
        if (dx < 0)
            continue;

        if (dx == 0 && dy < 0)
            continue;

        if (dx == 0 && dy == 0 && dz < 0)
            continue;

        for (int x = 0; x < 3; x++)
        for (int y = 0; y < 3; y++)
        for (int z = 0; z < 3; z++)
        {
            Cell a = {x, y, z};

            Cell b = {
                x + dx,
                y + dy,
                z + dz
            };

            Cell c = {
                x + dx * 2,
                y + dy * 2,
                z + dz * 2
            };

            if (Valid(a) && Valid(b) && Valid(c))
            {
                lines.push_back({a, b, c});
            }
        }
    }
}

int CheckWinner(int* lineIndex = nullptr)
{
    for (int i = 0; i < (int)lines.size(); i++)
    {
        WinLine line = lines[i];

        int a = At(line.a);
        int b = At(line.b);
        int c = At(line.c);

        if (a != 0 && a == b && b == c)
        {
            if (lineIndex)
                *lineIndex = i;

            return a;
        }
    }

    return 0;
}

bool FullBoard()
{
    for (int x = 0; x < 3; x++)
    for (int y = 0; y < 3; y++)
    for (int z = 0; z < 3; z++)
    {
        if (board[x][y][z] == 0)
            return false;
    }

    return true;
}

void ResetGame()
{
    for (int x = 0; x < 3; x++)
    for (int y = 0; y < 3; y++)
    for (int z = 0; z < 3; z++)
    {
        board[x][y][z] = 0;
        animations[x][y][z] = 0;
    }

    player = 2;
    winner = 0;
    winningLine = -1;

    botTimer = 0;
    winTimer = 0;

    hovered = {-1, -1, -1};
}

void MakeMove(Cell c)
{
    if (!Valid(c) || winner != 0 || At(c) != 0)
        return;

    At(c) = player;

    animations[c.x][c.y][c.z] = 0.001f;

    winner = CheckWinner(&winningLine);

    if (winner != 0)
    {
        if (winner == 1)
            scoreX++;
        else
            scoreO++;

        isolateLayer = false;
        return;
    }

    if (FullBoard())
    {
        winner = 3;
        draws++;
        isolateLayer = false;
        return;
    }

    player = 3 - player;

    botTimer = 0;
}

// 
// Бот
// 

vector<Cell> EmptyCells()
{
    vector<Cell> cells;

    for (int x = 0; x < 3; x++)
    for (int y = 0; y < 3; y++)
    for (int z = 0; z < 3; z++)
    {
        Cell c = {x, y, z};

        if (At(c) == 0)
            cells.push_back(c);
    }

    return cells;
}

Cell BotMove()
{
    vector<Cell> cells = EmptyCells();

    // Попытаться победить или заблокировать соперника
    for (int p : {2, 1})
    {
        for (Cell c : cells)
        {
            At(c) = p;

            bool win = CheckWinner() == p;

            At(c) = 0;

            if (win)
                return c;
        }
    }

    Cell best = {-1, -1, -1};
    int bestScore = -100000;

    for (Cell c : cells)
    {
        int score = GetRandomValue(0, 4);

        if (c.x == 1 && c.y == 1 && c.z == 1)
            score += 100;

        if (c.x != 1 && c.y != 1 && c.z != 1)
            score += 15;

        for (const WinLine& line : lines)
        {
            if (!Same(line.a, c) &&
                !Same(line.b, c) &&
                !Same(line.c, c))
                continue;

            int own = 0;
            int enemy = 0;

            for (Cell p : {line.a, line.b, line.c})
            {
                if (At(p) == 2)
                    own++;

                if (At(p) == 1)
                    enemy++;
            }

            if (enemy == 0)
                score += 5 + own * 30;

            if (own == 0)
                score += 3 + enemy * 20;
        }

        if (score > bestScore)
        {
            bestScore = score;
            best = c;
        }
    }

    return best;
}

// 
// Неоновая графика
// 

void Tube(
    Vector3 a,
    Vector3 b,
    float radius,
    Color color)
{
    if (Vector3Distance(a, b) < 0.001f)
        return;

    DrawCylinderEx(
        a, b,
        radius, radius,
        10, color
    );
}

void NeonLine(
    Vector3 a,
    Vector3 b,
    float radius,
    Color color,
    float alpha = 1.0f)
{
    Tube(a, b, radius, Fade(color, alpha));

    BeginBlendMode(BLEND_ADDITIVE);

    Tube(
        a, b,
        radius * 1.7f,
        Fade(color, alpha * 0.18f)
    );

    Tube(
        a, b,
        radius * 2.8f,
        Fade(color, alpha * 0.06f)
    );

    EndBlendMode();
}

// Объемный крестик

void DrawX(
    Vector3 center,
    float size,
    float alpha)
{
    float r = 0.52f * size;

    Vector3 a = {
        center.x - r,
        center.y - r,
        center.z
    };

    Vector3 b = {
        center.x + r,
        center.y + r,
        center.z
    };

    Vector3 c = {
        center.x - r,
        center.y + r,
        center.z
    };

    Vector3 d = {
        center.x + r,
        center.y - r,
        center.z
    };

    NeonLine(a, b, 0.085f * size, CYAN_NEON, alpha);
    NeonLine(c, d, 0.085f * size, CYAN_NEON, alpha);

    // Дополнительные светящиеся точки
    for (Vector3 point : {a, b, c, d})
    {
        DrawSphereEx(
            point,
            0.085f * size,
            6, 8,
            Fade(CYAN_NEON, alpha)
        );
    }
}

// Объемный нолик

void DrawO(
    Vector3 center,
    float size,
    float alpha)
{
    constexpr int segments = 32;

    float radius = 0.59f * size;

    for (int i = 0; i < segments; i++)
    {
        float a = 2.0f * PI * i / segments;
        float b = 2.0f * PI * (i + 1) / segments;

        Vector3 p1 = {
            center.x + cosf(a) * radius,
            center.y + sinf(a) * radius,
            center.z
        };

        Vector3 p2 = {
            center.x + cosf(b) * radius,
            center.y + sinf(b) * radius,
            center.z
        };

        Tube(
            p1, p2,
            0.085f * size,
            Fade(PINK_NEON, alpha)
        );
    }

    BeginBlendMode(BLEND_ADDITIVE);

    for (int i = 0; i < segments; i++)
    {
        float a = 2 * PI * i / segments;
        float b = 2 * PI * (i + 1) / segments;

        Vector3 p1 = {
            center.x + cosf(a) * radius,
            center.y + sinf(a) * radius,
            center.z
        };

        Vector3 p2 = {
            center.x + cosf(b) * radius,
            center.y + sinf(b) * radius,
            center.z
        };

        Tube(
            p1, p2,
            0.15f * size,
            Fade(PINK_NEON, alpha * 0.16f)
        );
    }

    EndBlendMode();
}

// 
// Трехмерная сетка 3x3x3
// 

void DrawGrid3D(float time)
{
    float pulse = 0.5f + 0.5f * sinf(time * 2.5f);

    // Все разделительные линии куба
    if (!isolateLayer)
    {
        for (int i = 0; i <= 3; i++)
        for (int j = 0; j <= 3; j++)
        {
            float a = -3.0f + i * 2.0f;
            float b = -3.0f + j * 2.0f;

            bool outer =
                (i == 0 || i == 3) &&
                (j == 0 || j == 3);

            Color color = outer
                ? Fade(PURPLE_NEON, 0.85f)
                : Fade(PURPLE_NEON, 0.29f);

            float radius = outer ? 0.024f : 0.010f;

            // Ось X
            Tube(
                {-3, a, b},
                { 3, a, b},
                radius, color
            );

            // Ось Y
            Tube(
                {a, -3, b},
                {a,  3, b},
                radius, color
            );

            // Ось Z
            Tube(
                {a, b, -3},
                {a, b,  3},
                radius, color
            );
        }

        // Светящиеся вершины куба
        for (int x : {-3, 3})
        for (int y : {-3, 3})
        for (int z : {-3, 3})
        {
            DrawSphereEx(
                {(float)x, (float)y, (float)z},
                0.055f + pulse * 0.015f,
                6, 10,
                PURPLE_NEON
            );
        }
    }

    // Выбранный горизонтальный уровень
    float level = (selectedLayer - 1) * STEP;

    Color color = PlayerColor(player);

    if (winner != 0)
        color = GOLD_NEON;

    for (int i = 0; i <= 3; i++)
    {
        float v = -3.0f + i * 2.0f;

        NeonLine(
            {-3, level - 0.82f, v},
            { 3, level - 0.82f, v},
            0.017f,
            color,
            0.65f
        );

        NeonLine(
            {v, level - 0.82f, -3},
            {v, level - 0.82f,  3},
            0.017f,
            color,
            0.65f
        );
    }

    // Метки центров 27 клеток
    for (int x = 0; x < 3; x++)
    for (int y = 0; y < 3; y++)
    for (int z = 0; z < 3; z++)
    {
        Cell c = {x, y, z};

        if (isolateLayer && y != selectedLayer)
            continue;

        if (At(c) != 0)
            continue;

        Vector3 pos = Position(c);

        bool active = y == selectedLayer;

        DrawSphereEx(
            pos,
            active ? 0.055f : 0.027f,
            6, 8,
            active
                ? Fade(color, 0.85f)
                : Fade(PURPLE_NEON, 0.38f)
        );
    }
}

// 
// Отображение фигур
// 

void DrawFigures(float time)
{
    for (int x = 0; x < 3; x++)
    for (int y = 0; y < 3; y++)
    for (int z = 0; z < 3; z++)
    {
        Cell c = {x, y, z};

        if (At(c) == 0)
            continue;

        if (isolateLayer && y != selectedLayer)
            continue;

        Vector3 pos = Position(c);

        float t = animations[x][y][z];

        float size = 1.0f - powf(1.0f - t, 3.0f);

        float alpha =
            y == selectedLayer || winner != 0
                ? 1.0f
                : 0.60f;

        if (winningLine >= 0)
        {
            WinLine line = lines[winningLine];

            if (Same(c, line.a) ||
                Same(c, line.b) ||
                Same(c, line.c))
            {
                size *= 1.0f + 0.10f * sinf(time * 5);
                alpha = 1.0f;
            }
        }

        if (At(c) == 1)
            DrawX(pos, size, alpha);
        else
            DrawO(pos, size, alpha);
    }
}

// 
// Подсветка клетки
// 

void DrawHover(float time)
{
    if (!Valid(hovered))
        return;

    if (winner != 0 || At(hovered) != 0)
        return;

    Vector3 pos = Position(hovered);

    Color color = PlayerColor(player);

    float pulse = 0.5f + 0.5f * sinf(time * 5);

    DrawCubeWires(
        pos,
        1.90f, 1.90f, 1.90f,
        color
    );

    BeginBlendMode(BLEND_ADDITIVE);

    DrawCube(
        pos,
        1.87f, 1.87f, 1.87f,
        Fade(color, 0.035f + pulse * 0.025f)
    );

    EndBlendMode();

    if (player == 1)
        DrawX(pos, 0.85f, 0.34f);
    else
        DrawO(pos, 0.85f, 0.34f);
}

// 
// Выигрышная линия
// 

void DrawVictory(float time)
{
    if (winningLine < 0)
        return;

    WinLine line = lines[winningLine];

    Vector3 a = Position(line.a);
    Vector3 b = Position(line.c);

    Vector3 direction = Vector3Normalize(
        Vector3Subtract(b, a)
    );

    a = Vector3Subtract(
        a,
        Vector3Scale(direction, 0.55f)
    );

    b = Vector3Add(
        b,
        Vector3Scale(direction, 0.55f)
    );

    float t = min(1.0f, winTimer * 2.0f);

    Vector3 end = Vector3Lerp(a, b, t);

    NeonLine(
        a, end,
        0.065f + 0.015f * sinf(time * 5),
        GOLD_NEON
    );

    for (Cell c : {line.a, line.b, line.c})
    {
        DrawCubeWires(
            Position(c),
            1.8f, 1.8f, 1.8f,
            GOLD_NEON
        );
    }
}

// 
// Выбор клетки мышью
// 

Cell PickCell(Camera3D camera)
{
    Ray ray = GetMouseRay(
        GetMousePosition(),
        camera
    );

    float layerY = (selectedLayer - 1) * STEP;

    if (fabsf(ray.direction.y) < 0.0001f)
        return {-1, -1, -1};

    float t =
        (layerY - ray.position.y) /
        ray.direction.y;

    if (t <= 0)
        return {-1, -1, -1};

    Vector3 hit = Vector3Add(
        ray.position,
        Vector3Scale(ray.direction, t)
    );

    if (hit.x < -3 || hit.x >= 3 ||
        hit.z < -3 || hit.z >= 3)
    {
        return {-1, -1, -1};
    }

    int x = (int)floorf((hit.x + 3) / 2);
    int z = (int)floorf((hit.z + 3) / 2);

    return {x, selectedLayer, z};
}

// 
// Интерфейс
// 

void CenterText(
    const char* text,
    int y,
    int size,
    Color color)
{
    int w = MeasureText(text, size);

    DrawText(
        text,
        GetScreenWidth() / 2 - w / 2,
        y,
        size,
        color
    );
}

Rectangle LayerButton(int layer)
{
    return {
        25.0f,
        220.0f + (2 - layer) * 65.0f,
        145.0f,
        50.0f
    };
}

void DrawUI()
{
    int w = GetScreenWidth();
    int h = GetScreenHeight();

    CenterText(
        "N E O N   X O",
        20, 36,
        CYAN_NEON
    );

    CenterText(
        "3D   /   3 x 3 x 3",
        63, 19,
        PURPLE_NEON
    );

    // Счет X

    DrawRectangleRounded(
        {25, 25, 175, 85},
        0.22f, 10,
        PANEL
    );

    DrawText(
        vsBot ? "YOU  [X]" : "PLAYER X",
        42, 39, 19,
        CYAN_NEON
    );

    DrawText(
        TextFormat("%02d", scoreX),
        42, 63, 32,
        WHITE
    );

    // Счет O

    DrawRectangleRounded(
        {(float)w - 200, 25, 175, 85},
        0.22f, 10,
        PANEL
    );

    DrawText(
        vsBot ? "CPU  [O]" : "PLAYER O",
        w - 183, 39, 19,
        PINK_NEON
    );

    DrawText(
        TextFormat("%02d", scoreO),
        w - 183, 63, 32,
        WHITE
    );

    // Состояние игры

    if (winner == 0)
    {
        CenterText(
            player == 1
                ? "X TURN"
                : (vsBot ? "CPU THINKING..." : "O TURN"),
            94, 21,
            PlayerColor(player)
        );
    }
    else
    {
        const char* text =
            winner == 1 ? "X WINS!" :
            winner == 2 ? "O WINS!" :
                          "DRAW!";

        CenterText(
            text,
            95, 31,
            winner == 3
                ? GOLD_NEON
                : PlayerColor(winner)
        );

        CenterText(
            "PRESS R TO RESTART",
            h - 124, 21,
            GREEN_NEON
        );
    }

    // Выбор уровня

    DrawText(
        "LAYERS",
        27, 184, 20,
        MUTED
    );

    for (int i = 0; i < 3; i++)
    {
        Rectangle rect = LayerButton(i);

        bool active = selectedLayer == i;

        bool hover = CheckCollisionPointRec(
            GetMousePosition(), rect
        );

        Color color = active
            ? CYAN_NEON
            : PURPLE_NEON;

        DrawRectangleRounded(
            rect,
            0.20f, 10,
            active
                ? Color{22, 59, 80, 245}
                : PANEL
        );

        DrawRectangleLinesEx(
            rect,
            active ? 2.5f : 1.0f,
            Fade(color, active || hover ? 1.0f : 0.5f)
        );

        const char* label =
            i == 2 ? "[3] TOP" :
            i == 1 ? "[2] MIDDLE" :
                     "[1] BOTTOM";

        DrawText(
            label,
            (int)rect.x + 12,
            (int)rect.y + 16,
            17,
            active ? CYAN_NEON : WHITE
        );
    }

    // Нижняя панель

    DrawRectangle(
        0, h - 87, w, 87,
        Color{8, 9, 27, 235}
    );

    DrawLine(
        0, h - 87,
        w, h - 87,
        Fade(PURPLE_NEON, 0.65f)
    );

    CenterText(
        "LMB: PLAY    RMB: ROTATE    WHEEL: ZOOM    1/2/3: LAYER",
        h - 69, 16,
        WHITE
    );

    CenterText(
        "R: RESTART    M: MODE    C: CAMERA    SPACE: ISOLATE    F11: FULLSCREEN",
        h - 37, 15,
        MUTED
    );
}

// 
// Космический фон
// 

struct Star
{
    float x, y;
    float size;
    float phase;
};

vector<Star> stars;

void CreateStars()
{
    for (int i = 0; i < 220; i++)
    {
        stars.push_back({
            GetRandomValue(0, 10000) / 10000.0f,
            GetRandomValue(0, 10000) / 10000.0f,
            GetRandomValue(5, 20) / 10.0f,
            GetRandomValue(0, 628) / 100.0f
        });
    }
}

void DrawBackground(float time)
{
    int w = GetScreenWidth();
    int h = GetScreenHeight();

    DrawRectangleGradientV(
        0, 0, w, h,
        BG,
        Color{19, 7, 40, 255}
    );

    BeginBlendMode(BLEND_ADDITIVE);

    DrawCircleGradient(
        w / 5,
        h / 3,
        h * 0.7f,
        Fade(CYAN_NEON, 0.07f),
        BLANK
    );

    DrawCircleGradient(
        w * 4 / 5,
        h * 2 / 3,
        h * 0.8f,
        Fade(PINK_NEON, 0.08f),
        BLANK
    );

    for (const Star& star : stars)
    {
        float brightness =
            0.25f +
            0.25f * sinf(time * 1.5f + star.phase);

        DrawCircle(
            (int)(star.x * w),
            (int)(star.y * h),
            star.size,
            Fade(WHITE, brightness)
        );
    }

    EndBlendMode();
}

// 
// Главная функция
// 

int main()
{
    SetConfigFlags(
        FLAG_MSAA_4X_HINT |
        FLAG_WINDOW_RESIZABLE |
        FLAG_VSYNC_HINT
    );

    InitWindow(
        1400, 900,
        "NEON XO | TRUE 3D | 3x3x3"
    );

    SetWindowMinSize(950, 700);
    SetTargetFPS(120);

    GenerateLines();
    CreateStars();
    ResetGame();

    float yaw = 0.65f;
    float pitch = 0.55f;
    float distance = 17.5f;

    float time = 0;

    Camera3D camera = {};

    camera.target = {0, 0, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 42.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose())
    {
        float dt = min(GetFrameTime(), 0.05f);

        time += dt;

        // 
        // Управление
        // 

        if (IsKeyPressed(KEY_R))
            ResetGame();

        if (IsKeyPressed(KEY_M))
        {
            vsBot = !vsBot;

            scoreX = 0;
            scoreO = 0;
            draws = 0;

            ResetGame();
        }

        if (IsKeyPressed(KEY_SPACE))
            isolateLayer = !isolateLayer;

        if (IsKeyPressed(KEY_ONE))
            selectedLayer = 0;

        if (IsKeyPressed(KEY_TWO))
            selectedLayer = 1;

        if (IsKeyPressed(KEY_THREE))
            selectedLayer = 2;

        if (IsKeyPressed(KEY_F11))
            ToggleFullscreen();

        if (IsKeyPressed(KEY_C))
        {
            yaw = 0.65f;
            pitch = 0.55f;
            distance = 17.5f;
        }

        // -----------------------------
        // Вращение камеры
        // -----------------------------

        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
        {
            Vector2 delta = GetMouseDelta();

            yaw -= delta.x * 0.006f;
            pitch += delta.y * 0.006f;

            pitch = clamp(
                pitch,
                0.25f,
                1.40f
            );
        }

        distance -= GetMouseWheelMove() * 0.8f;

        distance = clamp(
            distance,
            10.0f,
            28.0f
        );

        camera.position = {
            sinf(yaw) * cosf(pitch) * distance,
            sinf(pitch) * distance,
            cosf(yaw) * cosf(pitch) * distance
        };

        // -----------------------------
        // Выбор уровня
        // -----------------------------

        bool click =
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        Vector2 mouse = GetMousePosition();

        bool overUI =
            mouse.y < 135 ||
            mouse.y > GetScreenHeight() - 87;

        for (int i = 0; i < 3; i++)
        {
            Rectangle rect = LayerButton(i);

            if (CheckCollisionPointRec(mouse, rect))
            {
                overUI = true;

                if (click)
                    selectedLayer = i;
            }
        }

        // 
        // Ход игрока
        // 

        hovered = {-1, -1, -1};

        bool botTurn = vsBot && player == 2;

        if (!overUI &&
            winner == 0 &&
            !botTurn &&
            !IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
        {
            hovered = PickCell(camera);

            if (click && Valid(hovered))
            {
                MakeMove(hovered);

                hovered = {-1, -1, -1};
            }
        }

        // 
        // Ход компьютера
        // 

        if (winner == 0 && vsBot && player == 2)
        {
            botTimer += dt;

            if (botTimer >= 0.65f)
            {
                Cell move = BotMove();

                if (Valid(move))
                {
                    selectedLayer = move.y;
                    MakeMove(move);
                }
            }
        }

        // -----------------------------
        // Анимации
        // -----------------------------

        if (winner != 0)
            winTimer += dt;

        for (int x = 0; x < 3; x++)
        for (int y = 0; y < 3; y++)
        for (int z = 0; z < 3; z++)
        {
            float& anim = animations[x][y][z];

            if (anim > 0 && anim < 1)
            {
                anim = min(
                    1.0f,
                    anim + dt * 4.2f
                );
            }
        }

        // -----------------------------
        // Отрисовка
        // -----------------------------

        BeginDrawing();

        ClearBackground(BG);

        DrawBackground(time);

        BeginMode3D(camera);

        DrawGrid3D(time);

        DrawFigures(time);

        DrawHover(time);

        DrawVictory(time);

        EndMode3D();

        DrawUI();

        EndDrawing();
    }

    CloseWindow();

    return 0;
}