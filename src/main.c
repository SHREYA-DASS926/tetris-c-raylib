#include "raylib.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

#define SCREEN_WIDTH  700
#define SCREEN_HEIGHT 980
#define TITLE         "Tetris"
#define COLS          10
#define ROWS          20
#define CELL_SIZE     46
#define BOARD_X       50
#define BOARD_Y       30

int   valid(int ox, int oy, int s[4][4]);
void  copyShape(int dst[4][4], int src[4][4]);
int   topGap(int s[4][4]);
void  spawn(void);
void  clearLines(void);
void  lock(void);
void  rotate(void);
void  restart(void);
void  drawBorder(void);
void  drawPanel(int x, int y, int w, int h, Color col);
void  drawBoard(void);
void  drawGhost(void);
void  drawPiece(void);
void  drawNextPiece(void);
void  drawHUD(void);
void  drawStartScreen(void);
void  drawGameOver(void);
void  applyLineClear(void);
void  saveHighScore(void);
void  loadHighScore(void);
void  loadSounds(void);

Color BG        = {15,  15,  20,  255};
Color GRID_DARK = {28,  28,  36,  255};
Color GRID_LINE = {42,  42,  54,  255};
Color BORDER_HI = {80,  80,  100, 255};
Color PANEL_BG  = {22,  22,  30,  255};
Color PANEL_BD  = {55,  55,  70,  255};
Color TEXT_HI   = {240, 240, 255, 255};
Color TEXT_DIM  = {110, 110, 140, 255};
Color GHOST_COL = {255, 255, 255, 45};

Color PIECE_COLORS[7] = {
    {  0, 200, 220, 255},
    { 50,  80, 200, 255},
    {220, 120,  30, 255},
    {210, 190,  30, 255},
    { 50, 190,  80, 255},
    {210,  50,  60, 255},
    {160,  60, 210, 255}
};

int shapes[7][4][4] = {
    { {0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0} },
    { {1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0} },
    { {0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0} },
    { {0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0} },
    { {0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0} },
    { {1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0} },
    { {0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0} }
};

int   board[ROWS][COLS] = {0};
int   cur[4][4]         = {0};
int   curPiece          = 0;
int   nextPiece         = 0;
int   nextShape[4][4]   = {0};
int   px                = 3;
int   py                = 0;
float fallTimer         = 0.0f;
float fallSpeed         = 0.5f;
int   score             = 0;
int   level             = 1;
int   lines             = 0;
int   gameOver          = 0;
int   started           = 0;
Sound sndMove;
Sound sndRotate;
Sound sndLock;
Sound sndClear;
Sound sndGameOver;
int   flashTimer          = 0;
int   flashRows[4]        = {-1,-1,-1,-1};
int   flashCount          = 0;
int   highScore           = 0;
int   difficulty          = 1;
float DIFF_SPEEDS[3]      = {0.8f, 0.5f, 0.25f};

void copyShape(int dst[4][4], int src[4][4])
{
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            dst[r][c] = src[r][c];
}

int topGap(int s[4][4])
{
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (s[r][c]) return r;
    return 0;
}

int valid(int ox, int oy, int s[4][4])
{
    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c < 4; c++)
        {
            if (!s[r][c]) continue;
            int bx = ox + c;
            int by = oy + r;
            if (bx < 0 || bx >= COLS) return 0;
            if (by >= ROWS)           return 0;
            if (by < 0)               continue;
            if (board[by][bx] != 0)   return 0;
        }
    }
    return 1;
}

void spawn(void)
{
    curPiece  = nextPiece;
    copyShape(cur, nextShape);
    px        = 3;
    py        = -topGap(cur);
    fallTimer = 0.0f;
    nextPiece = GetRandomValue(0, 6);
    copyShape(nextShape, shapes[nextPiece]);
    if (!valid(px, py, cur))
{
    gameOver = 1;
    PlaySound(sndGameOver);
}
}

void clearLines(void)
{
    if (flashTimer > 0) return;

    flashCount = 0;

    for (int r = ROWS - 1; r >= 0; r--)
    {
        int full = 1;
        for (int c = 0; c < COLS; c++)
            if (!board[r][c]) { full = 0; break; }
        if (full)
            flashRows[flashCount++] = r;
    }

    if (flashCount == 0) return;

    flashTimer = 12;
}

void applyLineClear(void)
{
    for (int i = 0; i < flashCount; i++)
    {
        int r = flashRows[i];
        for (int mr = r; mr > 0; mr--)
            for (int c = 0; c < COLS; c++)
                board[mr][c] = board[mr-1][c];
        for (int c = 0; c < COLS; c++)
            board[0][c] = 0;

        for (int j = i+1; j < flashCount; j++)
            if (flashRows[j] <= r) flashRows[j]++;
    }

    lines      += flashCount;
    int jc      = flashCount;
    if (jc == 1) score += 100 * level;
    if (jc == 2) score += 300 * level;
    if (jc == 3) score += 500 * level;
    if (jc >= 4) score += 800 * level;

    if (score > highScore)
    {
        highScore = score;
        saveHighScore();
    }

    level     = (lines / 10) + 1;
    fallSpeed = DIFF_SPEEDS[difficulty] - (level - 1) * 0.04f;
    if (fallSpeed < 0.05f) fallSpeed = 0.05f;
PlaySound(sndClear);
    flashCount = 0;
    flashTimer = 0;
}

void lock(void)
{
    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c < 4; c++)
        {
            if (!cur[r][c]) continue;
            int bx = px + c;
            int by = py + r;
            if (by < 0) { gameOver = 1; return; }
            board[by][bx] = curPiece + 1;
        }
    }
    clearLines();
if (flashCount == 0) spawn();
}

void rotate(void)
{
    int tmp[4][4] = {0};
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            tmp[c][3-r] = cur[r][c];
    if (valid(px, py, tmp)) copyShape(cur, tmp);
}
void saveHighScore(void)
{
    FILE *f = fopen("highscore.dat", "w");
    if (f)
    {
        fprintf(f, "%d", highScore);
        fclose(f);
    }
}

void loadHighScore(void)
{
    FILE *f = fopen("highscore.dat", "r");
    if (f)
    {
        fscanf(f, "%d", &highScore);
        fclose(f);
    }
}
void restart(void)
{
    memset(board, 0, sizeof(board));
    score     = 0;
    level     = 1;
    lines     = 0;
    fallSpeed = DIFF_SPEEDS[difficulty];
    gameOver  = 0;
    nextPiece = GetRandomValue(0, 6);
    copyShape(nextShape, shapes[nextPiece]);
    spawn();
}

void drawBorder(void)
{
    int x = BOARD_X - 2;
    int y = BOARD_Y - 2;
    int w = COLS * CELL_SIZE + 4;
    int h = ROWS * CELL_SIZE + 4;
    DrawRectangle(x, y, w, h, BORDER_HI);
    DrawRectangle(BOARD_X, BOARD_Y,
                  COLS * CELL_SIZE, ROWS * CELL_SIZE, BG);
}

void drawBoard(void)
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            int x = BOARD_X + c * CELL_SIZE;
            int y = BOARD_Y + r * CELL_SIZE;

            if (board[r][c])
{
    int flashing = 0;
    for (int i = 0; i < flashCount; i++)
        if (flashRows[i] == r) { flashing = 1; break; }

    if (flashing)
    {
        int bright = (flashTimer % 4 < 2) ? 255 : 160;
        Color fc = {bright, bright, bright, 255};
        DrawRectangle(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2, fc);
    }
    else
    {
        Color col = PIECE_COLORS[board[r][c]-1];
        DrawRectangle(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2, col);
        Color dim = {col.r/3, col.g/3, col.b/3, 255};
        DrawRectangleLines(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2, dim);
        DrawLine(x+2, y+2, x+CELL_SIZE-3, y+2,
                 (Color){255,255,255,60});
    }
}
            else
            {
                DrawRectangle(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2, GRID_DARK);
                DrawRectangleLines(x, y, CELL_SIZE, CELL_SIZE, GRID_LINE);
            }
        }
    }
}

void drawGhost(void)
{
    int ghostY = py;
    while (valid(px, ghostY + 1, cur)) ghostY++;
    if (ghostY == py) return;

    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c < 4; c++)
        {
            if (!cur[r][c]) continue;
            int by = ghostY + r;
            int bx = px + c;
            if (by < 0 || by >= ROWS) continue;
            if (bx < 0 || bx >= COLS) continue;
            int x = BOARD_X + bx * CELL_SIZE;
            int y = BOARD_Y + by * CELL_SIZE;
            DrawRectangle(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2, GHOST_COL);
            DrawRectangleLines(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2,
                               (Color){180,180,220,80});
        }
    }
}

void drawPiece(void)
{
    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c < 4; c++)
        {
            if (!cur[r][c]) continue;
            int by = py + r;
            int bx = px + c;
            if (by < 0 || by >= ROWS) continue;
            if (bx < 0 || bx >= COLS) continue;
            int x = BOARD_X + bx * CELL_SIZE;
            int y = BOARD_Y + by * CELL_SIZE;
            Color col = PIECE_COLORS[curPiece];
            DrawRectangle(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2, col);
            Color dim = {col.r/3, col.g/3, col.b/3, 255};
            DrawRectangleLines(x+1, y+1, CELL_SIZE-2, CELL_SIZE-2, dim);
            DrawLine(x+2, y+2, x+CELL_SIZE-3, y+2,
                     (Color){255,255,255,60});
        }
    }
}

void drawPanel(int x, int y, int w, int h, Color col)
{
    DrawRectangle(x, y, w, h, col);
    DrawRectangleLines(x, y, w, h, PANEL_BD);
}
void drawNextPiece(void)
{
    int panelX  = BOARD_X + COLS * CELL_SIZE + 20;
    int panelY  = 310;
    int prevSz  = 22;
    int boxW    = 148;
    int boxH    = 110;

    drawPanel(panelX - 8, panelY, boxW, boxH, PANEL_BG);

    DrawText("NEXT", panelX, panelY + 10, 16, TEXT_DIM);

    for (int r = 0; r < 4; r++)
    {
        for (int c = 0; c < 4; c++)
        {
            if (!nextShape[r][c]) continue;
            int x = panelX + 8  + c * prevSz;
            int y = panelY + 34 + r * prevSz;
            Color col = PIECE_COLORS[nextPiece];
            DrawRectangle(x, y, prevSz-2, prevSz-2, col);
            Color dim = {col.r/3, col.g/3, col.b/3, 255};
            DrawRectangleLines(x, y, prevSz-2, prevSz-2, dim);
        }
    }
}

void drawHUD(void)
{
    int panelX = BOARD_X + COLS * CELL_SIZE + 20;
    int boxW   = 148;

    drawPanel(panelX - 8, 30,  boxW, 88, PANEL_BG);
DrawText("SCORE",                    panelX, 38,  14, TEXT_DIM);
DrawText(TextFormat("%d", score),    panelX, 56,  26, TEXT_HI);
DrawText("BEST",                     panelX, 86,  12, TEXT_DIM);
DrawText(TextFormat("%d", highScore),panelX, 100, 16,
         (Color){210,190,30,255});

    drawPanel(panelX - 8, 130, boxW, 68, PANEL_BG);
DrawText("LEVEL",                    panelX, 138, 14, TEXT_DIM);
DrawText(TextFormat("%d", level),    panelX, 158, 26, TEXT_HI);

drawPanel(panelX - 8, 210, boxW, 68, PANEL_BG);
DrawText("LINES",                    panelX, 218, 14, TEXT_DIM);
DrawText(TextFormat("%d", lines),    panelX, 238, 26, TEXT_HI);

    drawNextPiece();

    int cy = 450;
    DrawLine(panelX - 8, cy, panelX + boxW - 8, cy, PANEL_BD);
    DrawText("CONTROLS",      panelX, cy + 14, 14, TEXT_DIM);
    DrawText("< >   move",    panelX, cy + 36, 13, (Color){70,70,90,255});
    DrawText("^      rotate", panelX, cy + 54, 13, (Color){70,70,90,255});
    DrawText("v      drop",   panelX, cy + 72, 13, (Color){70,70,90,255});
    DrawText("R      restart",panelX, cy + 90, 13, (Color){70,70,90,255});
}

void drawStartScreen(void)
{
    ClearBackground(BG);

    int cx = SCREEN_WIDTH / 2;
    int cy = SCREEN_HEIGHT / 2;

    DrawRectangle(cx - 160, cy - 220, 320, 2, BORDER_HI);
    DrawText("TETRIS", cx - 96, cy - 200, 72, TEXT_HI);
    DrawText("Built in C  +  Raylib",
             cx - 118, cy - 110, 18, TEXT_DIM);
    DrawRectangle(cx - 160, cy - 76, 320, 2, PANEL_BD);

    DrawText("DIFFICULTY", cx - 60, cy - 58, 16, TEXT_DIM);

    const char *labels[3] = {"EASY", "NORMAL", "HARD"};
    Color  labelCols[3]   = {
        {50,190,80,255},
        {210,190,30,255},
        {210,50,60,255}
    };

    for (int i = 0; i < 3; i++)
    {
        int bx = cx - 138 + i * 96;
        int by = cy - 34;

        if (difficulty == i)
        {
            DrawRectangle(bx, by, 86, 36, labelCols[i]);
            DrawRectangleLines(bx, by, 86, 36, TEXT_HI);
            DrawText(labels[i], bx + 10, by + 10, 16,
                     (Color){15,15,20,255});
        }
        else
        {
            drawPanel(bx, by, 86, 36, PANEL_BG);
            DrawText(labels[i], bx + 10, by + 10, 16, TEXT_DIM);
        }
    }

    DrawText("< > to change difficulty",
             cx - 128, cy + 16, 14, (Color){70,70,90,255});

    DrawRectangle(cx - 160, cy + 40, 320, 2, PANEL_BD);

    drawPanel(cx - 140, cy + 50, 280, 56, PANEL_BG);
    DrawRectangleLines(cx - 140, cy + 50, 280, 56, BORDER_HI);
    DrawText("PRESS  ENTER  TO  PLAY",
             cx - 120, cy + 68, 18, TEXT_HI);

    DrawText("Arrow keys to move and rotate",
             cx - 140, cy + 124, 15, (Color){70,70,90,255});
    DrawText("Fill rows to score points",
             cx - 116, cy + 146, 15, (Color){70,70,90,255});
    DrawText("Game speeds up every 10 lines",
             cx - 140, cy + 168, 15, (Color){70,70,90,255});
}
void drawGameOver(void)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
                  (Color){0, 0, 0, 190});

    int cx = SCREEN_WIDTH / 2;
    int cy = SCREEN_HEIGHT / 2;

    drawPanel(cx - 160, cy - 100, 320, 220, PANEL_BG);
DrawRectangleLines(cx - 160, cy - 100, 320, 220, BORDER_HI);
    DrawText("GAME  OVER",
             cx - 118, cy - 76, 36, (Color){210,50,60,255});

    DrawLine(cx - 130, cy - 28, cx + 130, cy - 28, PANEL_BD);

    DrawText(TextFormat("Score   %d", score),
         cx - 100, cy - 14, 22, TEXT_HI);
if (score >= highScore && score > 0)
    DrawText("NEW BEST!", cx - 10, cy - 14, 14,
             (Color){210,190,30,255});
DrawText(TextFormat("Best     %d", highScore),
         cx - 100, cy + 18, 16,
         (Color){210,190,30,255});
DrawText(TextFormat("Level    %d", level),
         cx - 100, cy + 42, 16, TEXT_DIM);
DrawText(TextFormat("Lines    %d", lines),
         cx - 100, cy + 64, 16, TEXT_DIM);

    DrawLine(cx - 130, cy + 94, cx + 130, cy + 94, PANEL_BD);
DrawText("Press  R  to  restart",
         cx - 102, cy + 102, 16, (Color){70,70,90,255});
}
void loadSounds(void)
{
    InitAudioDevice();

    Wave w;
    w.sampleRate  = 44100;
    w.sampleSize  = 16;
    w.channels    = 1;
    w.frameCount  = 44100 / 8;

    short *data = (short *)MemAlloc(w.frameCount * sizeof(short));

    for (unsigned int i = 0; i < w.frameCount; i++)
        data[i] = (short)(32000 * sinf(2 * 3.14159f * 440.0f * i / 44100.0f)
                  * (1.0f - (float)i / w.frameCount));
    w.data  = data;
    sndMove = LoadSoundFromWave(w);

    for (unsigned int i = 0; i < w.frameCount; i++)
        data[i] = (short)(32000 * sinf(2 * 3.14159f * 600.0f * i / 44100.0f)
                  * (1.0f - (float)i / w.frameCount));
    w.data    = data;
    sndRotate = LoadSoundFromWave(w);

    w.frameCount = 44100 / 5;
    data = (short *)MemAlloc(w.frameCount * sizeof(short));
    for (unsigned int i = 0; i < w.frameCount; i++)
        data[i] = (short)(28000 * sinf(2 * 3.14159f * 220.0f * i / 44100.0f)
                  * (1.0f - (float)i / w.frameCount));
    w.data  = data;
    sndLock = LoadSoundFromWave(w);

    w.frameCount = 44100 / 4;
    data = (short *)MemAlloc(w.frameCount * sizeof(short));
    for (unsigned int i = 0; i < w.frameCount; i++)
    {
        float freq = 300.0f + 400.0f * i / w.frameCount;
        data[i] = (short)(30000 * sinf(2 * 3.14159f * freq * i / 44100.0f)
                  * (1.0f - (float)i / w.frameCount));
    }
    w.data   = data;
    sndClear = LoadSoundFromWave(w);

    w.frameCount = 44100 / 2;
    data = (short *)MemAlloc(w.frameCount * sizeof(short));
    for (unsigned int i = 0; i < w.frameCount; i++)
    {
        float freq = 440.0f * (1.0f - (float)i / w.frameCount);
        data[i] = (short)(26000 * sinf(2 * 3.14159f * freq * i / 44100.0f)
                  * (1.0f - (float)i / w.frameCount));
    }
    w.data       = data;
    sndGameOver  = LoadSoundFromWave(w);

    MemFree(data);
}
int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, TITLE);
    SetTargetFPS(60);
    loadHighScore();
loadSounds();
    nextPiece = GetRandomValue(0, 6);
    copyShape(nextShape, shapes[nextPiece]);
    spawn();

    while (!WindowShouldClose())
    {
        if (!started)
{
    if (IsKeyPressed(KEY_ENTER))
    {
        fallSpeed = DIFF_SPEEDS[difficulty];
        started   = 1;
    }
    if (IsKeyPressed(KEY_LEFT)  && difficulty > 0) difficulty--;
    if (IsKeyPressed(KEY_RIGHT) && difficulty < 2) difficulty++;

    BeginDrawing();
        drawStartScreen();
    EndDrawing();
    continue;
}
        if (gameOver)
        {
            if (IsKeyPressed(KEY_R)) restart();
            BeginDrawing();
                ClearBackground(BG);
                drawBoard();
                drawGameOver();
            EndDrawing();
            continue;
        }

        fallTimer += GetFrameTime();

        if (IsKeyPressed(KEY_LEFT)  && valid(px-1, py,   cur))
    { px--; PlaySound(sndMove); }
if (IsKeyPressed(KEY_RIGHT) && valid(px+1, py,   cur))
    { px++; PlaySound(sndMove); }
if (IsKeyPressed(KEY_DOWN)  && valid(px,   py+1, cur))
    { py++; PlaySound(sndMove); }
if (IsKeyPressed(KEY_UP))
    { rotate(); PlaySound(sndRotate); }

        if (flashTimer > 0)
{
    flashTimer--;
    if (flashTimer == 0)
    {
        applyLineClear();
        spawn();
    }
}
else if (fallTimer >= fallSpeed)
{
    if (valid(px, py+1, cur))
    py++;
else
{
    PlaySound(sndLock);
    lock();
}
    fallTimer = 0.0f;
}
        BeginDrawing();
            ClearBackground(BG);
            drawBorder();
            drawBoard();
            drawGhost();
            drawPiece();
            drawHUD();
        EndDrawing();
    }

    CloseAudioDevice();
CloseWindow();
return 0;
}
