#include <Adafruit_GFX.h>         // Core graphics library
#include <MCUFRIEND_kbv.h>        // Hardware display library
#include <TouchScreen.h>          // Touchscreen library

MCUFRIEND_kbv tft;
// --- SHARED TOUCH SCREEN CONFIGURATION ---
#define XP 8
#define XM A2
#define YP A3
#define YM 9

const int TS_LEFT = 187, TS_RT = 987, TS_TOP = 902, TS_BOT = 186;
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

#define MINPRESSURE 40
#define MAXPRESSURE 2000

// D-Pad
#define BTN_UP      37
#define BTN_CENTER  35
#define BTN_RIGHT   33
#define BTN_LEFT    49
#define BTN_DOWN    51

// Media buttons
#define BTN_VOLUP   31
#define BTN_VOLDOWN 53

// SYSTEM STATE ENGINE
enum GameMode { STATE_MENU, STATE_FLAPPY, STATE_BREAKOUT, STATE_TETRIS };
GameMode currentMode = STATE_MENU;
bool refreshMenuScreen = true;

// Shared touchscreen handler helper
bool readTouch(int16_t &screenX, int16_t &screenY) {
  TSPoint tp = ts.getPoint();
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  if (tp.z > MINPRESSURE && tp.z < MAXPRESSURE) {
    screenX = map(tp.x, TS_LEFT, TS_RT, 0, tft.width());
    screenY = map(tp.y, TS_TOP, TS_BOT, 0, tft.height());
    return true;
  }
  return false;
}

// Global utility shared text box builder
void drawBoxedString(const uint16_t x, const uint16_t y, const char* string, const uint16_t fontsize, const uint16_t foreColor, const uint16_t backgroundColor) {
  tft.setFont();
  tft.setTextSize(fontsize);
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(string, x, y, &x1, &y1, &w, &h);
  tft.fillRect(x, y, w, h, backgroundColor);
  tft.setCursor(x, y);
  tft.setTextColor(foreColor);
  tft.print(string);
}


// =========================================================================
// FLOPPY BIRD ENGINE ENVIRONMENT
// =========================================================================
namespace Flappy {
  #define SKY   0x867D   
  #define PIPE  0x07E0   
  #define WHITE 0xFFFF

  #define YLW 0xFDE0  
  #define LYL 0xFFF0  
  #define RED 0xF800  
  #define WHT 0xFFFF  
  #define DRK 0x0000  
  #define TRN 0x0000

  const int DUCK_SIZE = 32;
  const uint16_t duck_bitmap[256] PROGMEM = {
    TRN, TRN, TRN, DRK, DRK, DRK, DRK, DRK, DRK, DRK, TRN, TRN, TRN, TRN, TRN, TRN,
    TRN, DRK, DRK, YLW, YLW, YLW, YLW, YLW, YLW, YLW, DRK, DRK, TRN, TRN, TRN, TRN,
    DRK, LYL, LYL, LYL, YLW, YLW, YLW, YLW, WHT, WHT, WHT, WHT, DRK, TRN, TRN, TRN,
    DRK, LYL, LYL, LYL, LYL, YLW, YLW, WHT, WHT, WHT, DRK, DRK, DRK, DRK, TRN, TRN,
    DRK, LYL, LYL, LYL, LYL, YLW, YLW, WHT, WHT, DRK, DRK, DRK, DRK, DRK, TRN, TRN,
    DRK, LYL, LYL, LYL, YLW, YLW, YLW, WHT, WHT, DRK, DRK, DRK, DRK, DRK, TRN, TRN,
    TRN, DRK, LYL, YLW, YLW, YLW, YLW, YLW, WHT, WHT, DRK, DRK, DRK, DRK, TRN, TRN,
    TRN, TRN, DRK, YLW, YLW, YLW, YLW, YLW, YLW, WHT, WHT, WHT, DRK, TRN, TRN, TRN,
    TRN, TRN, DRK, YLW, YLW, YLW, YLW, DRK, DRK, DRK, DRK, DRK, DRK, DRK, TRN, TRN,
    TRN, TRN, TRN, DRK, YLW, YLW, DRK, RED, RED, RED, RED, RED, RED, RED, DRK, TRN,
    TRN, TRN, TRN, TRN, DRK, DRK, RED, RED, RED, RED, RED, RED, RED, RED, RED, DRK,
    TRN, TRN, TRN, TRN, TRN, DRK, RED, DRK, RED, RED, RED, RED, RED, RED, RED, DRK,
    TRN, TRN, TRN, TRN, TRN, DRK, RED, RED, DRK, DRK, DRK, DRK, DRK, DRK, DRK, TRN,
    TRN, TRN, TRN, TRN, TRN, TRN, DRK, RED, RED, RED, RED, RED, RED, DRK, TRN, TRN,
    TRN, TRN, TRN, TRN, TRN, TRN, TRN, DRK, DRK, DRK, DRK, DRK, DRK, TRN, TRN, TRN,
    TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN, TRN 
  };

  int birdX;
  int birdY, lastBirdY;
  float velY = 0;

  int pipeX;
  int gapY;
  int gapSize = 100;
  int score = 0;
  bool gameOver = false;
  int pipeSpeed = 3; 

  int lastPipeX = -1;

  bool checkTouchInput() {
    int16_t dummyX, dummyY;
    return readTouch(dummyX, dummyY);
  }

  void resetGame() {
    tft.setFont(); 
    tft.fillScreen(SKY);
    birdX = tft.width() / 2 - DUCK_SIZE / 2;
    birdY = tft.height() / 2 - DUCK_SIZE / 2;
    lastBirdY = birdY;
    pipeX = tft.width();
    gapY = random(50, tft.height() - 150);
    velY = 0;
    score = 0;
    gameOver = false;
    lastPipeX = -1;
  }

  void updateGame() {
    lastBirdY = birdY;
    velY += 0.55;
    birdY += velY;
    pipeX -= pipeSpeed;
    if (pipeX < -20) {
      pipeX = tft.width();
      gapY = random(50, tft.height() - 150);
      score++;
    }

    if (pipeX < birdX + DUCK_SIZE && pipeX + 20 > birdX) {
      if (birdY < gapY || birdY + DUCK_SIZE > gapY + gapSize) {
        gameOver = true;
      }
    }
    if (birdY < 0 || birdY + DUCK_SIZE > tft.height()) gameOver = true;
  }

  void drawBird(int x, int y, int lastY) {
    if (y > lastY) {
      tft.fillRect(x, lastY, DUCK_SIZE, y - lastY, SKY);
    } else if (y < lastY) {
      tft.fillRect(x, y + DUCK_SIZE, DUCK_SIZE, lastY - y, SKY);
    }

    for (int r = 0; r < 16; r++) {
      for (int c = 0; c < 16; c++) {
        uint16_t col = pgm_read_word(&duck_bitmap[r * 16 + c]);
        if (col != TRN) {
          tft.fillRect(x + c * 2, y + r * 2, 2, 2, col);
        }
      }
    }
  }

  void render() {
    if (lastPipeX != -1) {
      tft.fillRect(lastPipeX + 20 - pipeSpeed, 0, pipeSpeed, gapY, SKY);
      tft.fillRect(lastPipeX + 20 - pipeSpeed, gapY + gapSize, pipeSpeed, tft.height() - (gapY + gapSize), SKY);
    }

    tft.fillRect(pipeX, 0, 20, gapY, PIPE);
    tft.fillRect(pipeX, gapY + gapSize, 20, tft.height() - (gapY + gapSize), PIPE);
    lastPipeX = pipeX;

    drawBird(birdX, birdY, lastBirdY);

    static int lastScore = -1;
    if (score != lastScore) {
      tft.setTextSize(2);
      tft.setTextColor(WHITE);
      tft.setCursor(5, 5);
      tft.print("     ");
      tft.setCursor(5, 5);
      tft.print(score);
      lastScore = score;
    }

    if (gameOver) {
      tft.setTextSize(3);
      tft.setTextColor(WHITE);
      tft.setCursor(20, tft.height() / 2 - 15);
      tft.print("GAME OVER");
    }
  }

  void loopRun() {
    if (gameOver) {
      if (checkTouchInput()) {
        currentMode = STATE_MENU;
        refreshMenuScreen = true;
        delay(300);
      }
      return;
    }

    if (checkTouchInput()) velY = -7;
    updateGame();
    render();
    delay(18);
  }
}


// =========================================================================
// BREAKOUT ENGINE ENVIRONMENT
// =========================================================================
namespace Breakout {
  #define BLACK   0x0000
  #define BLUE    0x001F
  #define RED     0xF800
  #define GREEN   0x07E0
  #define CYAN    0x07FF
  #define YELLOW  0xFFE0
  #define WHITE   0xFFFF
  #define PRIMARY_DARK_COLOR 0x4016

  #define SCORE_SIZE 30
  #define GAMES_NUMBER 4 

  typedef struct gameSize_type {
    int16_t x, y, width, height;
  } gameSize_type;

  gameSize_type gameSize;
  uint16_t backgroundColor = BLACK;
  int level;
  const uint8_t BIT_MASK[] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80};
  uint8_t pointsForRow[] = {7, 7, 5, 5, 3, 3 , 1, 1};
  typedef struct game_type {
    int ballsize;
    int playerwidth;
    int playerheight;
    int exponent;
    int top;
    int rows;
    int columns;
    int brickGap;
    int lives;
    int wall[8];
    int initVelx;
    int initVely;
  } game_type;
  const game_type games[GAMES_NUMBER] PROGMEM = {
    { 10, 60, 8, 6, 40, 8, 8, 3, 3, {0x18, 0x66, 0xFF, 0xDB, 0xFF, 0x7E, 0x24, 0x3C}, 28, -28},
    { 10, 50, 8, 6, 40, 8, 8, 3, 3, {0xFF, 0x99, 0xFF, 0xE7, 0xBD, 0xDB, 0xE7, 0xFF}, 28, -28},
    { 10, 50, 8, 6, 40, 8, 8, 3, 3, {0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55}, 28, -28},
    { 8,  50, 8, 6, 40, 8, 8, 3, 3, {0xFF, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xFF}, 34, -34}
  
  };

  game_type activeGame; 

  typedef struct {
    uint16_t ballx;
    uint16_t bally;
    uint16_t ballxold;
    uint16_t ballyold;
    int velx;
    int vely;
    int playerx;
    int playerxold;
    int wallState[8];
    int score;
    int remainingLives;
    int top;
    int bottom;
    int walltop;
    int wallbottom ;
    int brickheight;
    int brickwidth;
  } game_state_type;
  
  game_state_type state;
  void setupStateSizes(game_type* g, game_state_type * s) {
    s->bottom = tft.height() - 30;
    s->brickwidth = tft.width() / g->columns;
    s->brickheight = tft.height() / 24;
  }

  void setupState(game_type* g, game_state_type * s) {
    setupStateSizes(g, s);
    for (int i = 0; i < g->rows ; i ++) {
      s->wallState[i] = 0;
    }
    s->playerx = tft.width() / 2 - g->playerwidth / 2;
    s->remainingLives = g->lives;
    s->bally = (uint32_t)s->bottom << g->exponent;
    s->ballyold = (uint32_t)s->bottom << g->exponent;
    s->velx = g->initVelx;
    s->vely = g->initVely;
  }

  void updateLives(int lives, int remainingLives) {
    for (int i = 0; i < lives; i++) {
      tft.fillCircle((1 + i) * 15, 15, 5, BLACK);
    }
    for (int i = 0; i < remainingLives; i++) {
      tft.fillCircle((1 + i) * 15, 15, 5, YELLOW);
    }
  }

  boolean isBrickIn(int wall[], uint8_t x, uint8_t y) {
    return wall[y] & BIT_MASK[x];
  }

  void setBrick(int wall[], uint8_t x, uint8_t y) {
    wall[y] = wall[y] | BIT_MASK[x];
  }

  void unsetBrick(int wall[], uint8_t x, uint8_t y) {
    wall[y] = wall[y] & ~BIT_MASK[x];
  }

  void drawBrick(game_state_type * s, int xBrick, int yBrickRow, uint16_t bg) {
    tft.fillRect((s->brickwidth * xBrick) + activeGame.brickGap,
                 s->walltop + (s->brickheight * yBrickRow) + activeGame.brickGap ,
                 s->brickwidth - activeGame.brickGap * 2,
                 s->brickheight - activeGame.brickGap * 2, bg);
  }

  void setupWall(game_type * g, game_state_type * s) {
    int colors[] = {RED, RED, BLUE, BLUE, YELLOW, YELLOW, GREEN, GREEN};
    s->walltop = g->top + 40;
    s->wallbottom = s->walltop + g->rows * s->brickheight;
    for (int i = 0; i < g->rows; i++) {
      for (int j = 0; j < g->columns; j++) {
        if (isBrickIn(g->wall, j, i)) {
          setBrick(s->wallState, j, i);
          drawBrick(s, j, i, colors[i]);
        }
      }
    }
  }

  void clearDialog(gameSize_type gSize) {
    tft.fillRect(gSize.x, gSize.y, gSize.width, gSize.height, backgroundColor);
    tft.fillRect(gSize.x, gSize.y, gSize.width, SCORE_SIZE, PRIMARY_DARK_COLOR);
  }

  int waitForTouch() {
    int16_t tx, ty;
    if (readTouch(tx, ty)) return 100; 
    return -1;
  }

  void touchToStart() {
    drawBoxedString(0, 200, "   BREAKOUT", 3, YELLOW, BLACK);
    drawBoxedString(0, 240, "    TOUCH TO START", 2, RED, BLACK);
    while (waitForTouch() < 0) {}
  }

  void updateScore(int score) {
    char buffer[5];
    snprintf(buffer, sizeof(buffer), "%04d", score);
    drawBoxedString(tft.width() - 50, 6, buffer, 2, YELLOW, PRIMARY_DARK_COLOR);
  }

  void newGame(int lvl) {
    tft.setFont(); 
    level = lvl;
    memcpy_P(&activeGame, &games[level], sizeof(game_type));
    
    setupState(&activeGame, &state);

    clearDialog(gameSize);
    updateLives(activeGame.lives, state.remainingLives);
    updateScore(state.score);

    setupWall(&activeGame, &state);
    touchToStart();

    clearDialog(gameSize);
    updateLives(activeGame.lives, state.remainingLives);
    updateScore(state.score);
    setupWall(&activeGame, &state);
  }

  int readUiSelection() {
    int16_t tx, ty;
    if (readTouch(tx, ty)) {
      state.playerx = tx - activeGame.playerwidth / 2;
      if (state.playerx >= tft.width() - activeGame.playerwidth) state.playerx = tft.width() - activeGame.playerwidth;
      if (state.playerx < 0) state.playerx = 0;
      return 1;
    }
    return -1;
  }

  void drawPlayer() {
    tft.fillRect(state.playerx, state.bottom, activeGame.playerwidth, activeGame.playerheight, YELLOW);
    if (state.playerx != state.playerxold) {
      if (state.playerx < state.playerxold) {
        tft.fillRect(state.playerx + activeGame.playerwidth, state.bottom, abs(state.playerx - state.playerxold), activeGame.playerheight, backgroundColor);
      } else {
        tft.fillRect(state.playerxold, state.bottom, abs(state.playerx - state.playerxold), activeGame.playerheight, backgroundColor);
      }
    }
  }

  void drawBall(int x, int y, int xold, int yold, int bsize) {
    if (xold <= x && yold <= y) {
      tft.fillRect(xold, yold, bsize, y - yold, BLACK);
      tft.fillRect(xold, yold, x - xold, bsize, BLACK);
    } else if (xold >= x && yold >= y) {
      tft.fillRect(x + bsize, yold, xold - x, bsize, BLACK);
      tft.fillRect(xold, y + bsize, bsize, yold - y, BLACK);
    } else if (xold <= x && yold >= y) {
      tft.fillRect(xold, yold, x - xold, bsize, BLACK);
      tft.fillRect(xold, y + bsize, bsize, yold - y, BLACK);
    } else if (xold >= x && yold <= y) {
      tft.fillRect(xold, yold, bsize, y - yold, BLACK);
      tft.fillRect(x + bsize, yold, xold - x, bsize, BLACK);
    }
    tft.fillRect(x, y, bsize, bsize, YELLOW);
  }

  int checkCornerCollision(uint16_t x, uint16_t y) {
    if ((y > state.walltop) && (y < state.wallbottom)) {
      int yBrickRow = (y - state.walltop) / state.brickheight;
      int xBrickColumn = (x / state.brickwidth);
      if (isBrickIn(state.wallState, xBrickColumn, yBrickRow)) {
        state.score += pointsForRow[yBrickRow];
        drawBrick(&state, xBrickColumn, yBrickRow, WHITE);
        delay(16);
        drawBrick(&state, xBrickColumn, yBrickRow, BLUE);
        delay(8);
        drawBrick(&state, xBrickColumn, yBrickRow, backgroundColor);
        unsetBrick(state.wallState, xBrickColumn, yBrickRow);
        state.score = state.score + 4;
        updateScore(state.score);
        return 1;
      }
    }
    return 0;
  }

  void checkBrickCollision(uint16_t x, uint16_t y) {
    int x1 = x + activeGame.ballsize;
    int y1 = y + activeGame.ballsize;
    int collisions = 0;
    collisions += checkCornerCollision(x, y);
    collisions += checkCornerCollision(x1, y1);
    collisions += checkCornerCollision(x, y1);
    collisions += checkCornerCollision(x1, y);
    if (collisions > 0) {
      state.vely = (-1 * state.vely);
      if ((((x % state.brickwidth) == 0) && (state.velx < 0)) || ((((x + activeGame.ballsize) % state.brickwidth) == 0) && (state.velx > 0))) {
        state.velx = (-1 * state.velx);
      }
    }
  }

  void checkBorderCollision(uint16_t x, uint16_t y) {
    if (x + activeGame.ballsize >= tft.width()) state.velx = -abs(state.velx);
    if (x <= 0) state.velx = abs(state.velx);
    if (y <= SCORE_SIZE) state.vely = abs(state.vely);
    if (((y + activeGame.ballsize) >= state.bottom) && ((y + activeGame.ballsize) <= (state.bottom + activeGame.playerheight)) && (x >= state.playerx) && (x <= (state.playerx + activeGame.playerwidth))) {
      if (x > (state.playerx + activeGame.playerwidth - 6)) {
        state.velx = state.velx - 1;
      } else if (x < state.playerx + 6) {
        state.velx = state.velx + 1;
      }
      state.vely = -abs(state.vely);
    }
  }

  boolean noBricks() {
    for (int i = 0; i < activeGame.rows; i++) {
      if (state.wallState[i]) return false;
    }
    return true;
  }

  void gameOverTouchToStart() {
    drawBoxedString(0, 180, "   GAME OVER", 3, YELLOW, BLACK);
    drawBoxedString(0, 220, "   TOUCH TO EXIT", 2, RED, BLACK);
    while (waitForTouch() < 0) {}
  }

  void loopRun() {
    readUiSelection();
    drawPlayer();
    state.playerxold = state.playerx;
    if (abs(state.vely) > ((1 << activeGame.exponent) - 1)) {
      state.vely = ((1 << activeGame.exponent) - 1) * ((state.vely > 0) - (state.vely < 0));
    }
    if (abs(state.velx) > ((1 << activeGame.exponent) - 1)) {
      state.velx = ((1 << activeGame.exponent) - 1) * ((state.velx > 0) - (state.velx < 0));
    }

    state.ballx += state.velx;
    state.bally += state.vely;

    checkBrickCollision(state.ballx >> activeGame.exponent, state.bally >> activeGame.exponent);
    checkBorderCollision(state.ballx >> activeGame.exponent, state.bally >> activeGame.exponent);

    if (((state.bally >> activeGame.exponent) + activeGame.ballsize) >= tft.height()) {
      state.remainingLives--;
      updateLives(activeGame.lives, state.remainingLives);
      delay(500);
      state.vely = -abs(state.vely);
    }

    drawBall(state.ballx >> activeGame.exponent, state.bally >> activeGame.exponent, state.ballxold >> activeGame.exponent, state.ballyold >> activeGame.exponent, activeGame.ballsize);
    state.ballxold = state.ballx;
    state.ballyold = state.bally;

    state.velx = (20 + (state.score >> 3)) * ((state.velx > 0) - (state.velx < 0));
    state.vely = (20 + (state.score >> 3)) * ((state.vely > 0) - (state.vely < 0));
    if (noBricks() && level < (GAMES_NUMBER - 1)) {
      level++;
      newGame(level);
    } else if (state.remainingLives <= 0) {
      gameOverTouchToStart();
      currentMode = STATE_MENU;
      refreshMenuScreen = true;
      delay(300);
    }
  }
}


// ========================================
// TETRIS GAME MODULE
// ========================================
namespace Tetris {
  // Colors
  const uint16_t T_BLACK   = 0x0000;
  const uint16_t T_BLUE    = 0x001F;
  const uint16_t T_RED     = 0xF800;
  const uint16_t T_GREEN   = 0x07E0;
  const uint16_t T_CYAN    = 0x07FF;
  const uint16_t T_MAGENTA = 0xF81F;
  const uint16_t T_YELLOW  = 0xFFE0;
  const uint16_t T_WHITE   = 0xFFFF;
  const uint16_t T_ORANGE  = 0xFD20;
  const uint16_t T_GRAY    = 0x7BEF;

  // --- LEFT SCORE PANEL ---
  // The panel only needs to be as wide as the widest thing it displays,
  // which is the 4x4 "next piece" preview grid. Everything else (pause
  // button, score, level, drop button) is sized to fit inside that width.
  const int NEXT_BLOCK = 10;                              // size of each cell in the "next" preview
  const int LEFT_PANEL_W = (4 * NEXT_BLOCK) + 8;           // 48px: 40px preview + 8px margin

  // --- BOARD SETTINGS (grid grown to reclaim the space that used to be
  // wasted by an oversized score panel and control panel) ---
  const int COLS = 15;
  const int ROWS = 22;
  const int BLOCK = 12;
  const int GAME_X = LEFT_PANEL_W + 3;
  const int GAME_Y = 0;
  const int GAME_W = (COLS * BLOCK);
  const int GAME_H = (ROWS * BLOCK);

  // --- BOTTOM CONTROL PANEL (now only left / rotate / right) ---
  const int PANEL_H = 50;
  const int PANEL_Y = 320 - PANEL_H;

  int board[ROWS][COLS];
  int pieceX = 0, pieceY = 0, currentPiece = 0, rotation = 0;
  int prevX = 0, prevY = 0, prevRot = 0, prevPiece = 0, nextPiece = 0;
  unsigned long lastDrop = 0;
  int dropDelay = 500;
  bool gameOver = false;
  bool paused = false;
  long score = 0;
  int level = 1, totalLines = 0;
  bool gameOverDrawn = false;

  uint16_t pieceColors[7] = { T_CYAN, T_BLUE, T_ORANGE, T_YELLOW, T_GREEN, T_MAGENTA, T_RED };

  const byte tetromino[7][4][4][4] = {
    { { {0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0} }, { {0,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,1,0,0} }, { {0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0} }, { {0,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,1,0,0} } },
    { { {1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,1,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0} }, { {0,0,0,0}, {1,1,1,0}, {0,0,1,0}, {0,0,0,0} }, { {0,1,0,0}, {0,1,0,0}, {1,1,0,0}, {0,0,0,0} } },
    { { {0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,0,0}, {0,1,0,0}, {0,1,1,0}, {0,0,0,0} }, { {0,0,0,0}, {1,1,1,0}, {1,0,0,0}, {0,0,0,0} }, { {1,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0} } },
    { { {0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} } },
    { { {0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0} }, { {0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0} } },
    { { {0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,1,0,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0} }, { {0,0,0,0}, {1,1,1,0}, {0,1,0,0}, {0,0,0,0} }, { {0,1,0,0}, {1,1,0,0}, {0,1,0,0}, {0,0,0,0} } },
    { { {1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0} }, { {1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }, { {0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0} } }
  };

  void drawCell(int col, int row, uint16_t color) {
    tft.fillRect(GAME_X + col * BLOCK, GAME_Y + row * BLOCK, BLOCK - 1, BLOCK - 1, color);
  }

  void drawPiece(int col, int row, int rot, int piece, bool erase = false) {
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        if (tetromino[piece][rot][r][c]) {
          drawCell(col + c, row + r, erase ? T_BLACK : pieceColors[piece]);
        }
      }
    }
  }

  void drawGame() {
    drawPiece(prevX, prevY, prevRot, prevPiece, true);
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        if (tetromino[prevPiece][prevRot][r][c]) {
          int bX = prevX + c, bY = prevY + r;
          if (bY >= 0 && bY < ROWS && bX >= 0 && bX < COLS && board[bY][bX]) {
            drawCell(bX, bY, pieceColors[board[bY][bX] - 1]);
          }
        }
      }
    }
    drawPiece(pieceX, pieceY, rotation, currentPiece);
    prevX = pieceX; prevY = pieceY; prevRot = rotation; prevPiece = currentPiece;
  }

  void redrawBoard() {
    tft.fillRect(GAME_X, GAME_Y, GAME_W, GAME_H, T_BLACK);
    for (int row = 0; row < ROWS; row++) {
      for (int col = 0; col < COLS; col++) {
        if (board[row][col]) drawCell(col, row, pieceColors[board[row][col] - 1]);
      }
    }
    drawPiece(pieceX, pieceY, rotation, currentPiece);
    prevX = pieceX; prevY = pieceY; prevRot = rotation; prevPiece = currentPiece;
  }

  // --- LEFT PANEL LAYOUT (top to bottom: PAUSE, score, level, next, drop) ---
  // PAUSE and the drop button are drawn taller, and their *touch* hit-boxes
  // (used below in loopGame) are padded further still - mostly downward -
  // since touches were registering below where the button is drawn.
  const int PAUSE_X = 2, PAUSE_Y = 2, PAUSE_W = LEFT_PANEL_W - 4, PAUSE_H = 40;
  const int PAUSE_TOUCH_PAD = 6; // extra forgiveness below the pause button
  const int SCR_LABEL_Y = 50, SCR_VAL_Y = 62;
  const int LVL_LABEL_Y = 82, LVL_VAL_Y = 96;
  const int NXT_LABEL_Y = 122;
  const int NXT_ORIGIN_X = 4, NXT_ORIGIN_Y = 134;
  const int DROP_X = 2, DROP_Y = NXT_ORIGIN_Y + (4 * NEXT_BLOCK) + 12, DROP_W = LEFT_PANEL_W - 4, DROP_H = 40;
  const int DROP_TOUCH_PAD_TOP = 6, DROP_TOUCH_PAD_BOTTOM = 26; // biased down to match where touches land

  // --- BOTTOM CONTROL PANEL HIT ZONES ---
  // Gaps (dead zones) separate left/rotate/right so an imprecise touch near
  // a boundary lands on "nothing" rather than the wrong button.
  const int CTRL_LEFT_END = 70;
  const int CTRL_ROTATE_START = 95, CTRL_ROTATE_END = 145;
  const int CTRL_RIGHT_START = 170;

  // Shared renderer for both left-panel buttons (PAUSE/RESUME and the drop
  // button) so the drawing code only needs to be compiled once. Position is
  // a fixed offset rather than measured via getTextBounds() to save flash.
  void drawPanelButton(int y, int h, uint16_t bg, const char* label, uint8_t textSize, int textX) {
    tft.fillRoundRect(2, y, LEFT_PANEL_W - 4, h, 4, bg);
    tft.drawRoundRect(2, y, LEFT_PANEL_W - 4, h, 4, T_WHITE);
    tft.setTextColor(T_BLACK); tft.setTextSize(textSize);
    tft.setCursor(textX, y + h / 2 - 4 * textSize);
    tft.print(label);
  }

  void drawPauseButton() {
    drawPanelButton(PAUSE_Y, PAUSE_H, paused ? T_GREEN : T_GRAY, paused ? "RESUME" : "PAUSE", 1, 4);
  }

  void drawDropButton() {
    drawPanelButton(DROP_Y, DROP_H, T_CYAN, "v", 2, DROP_X + DROP_W / 2 - 3);
  }

  void drawScorePanel() {
    tft.fillRect(0, 0, LEFT_PANEL_W, PANEL_Y, T_BLACK);

    drawPauseButton();

    tft.setTextColor(T_WHITE); tft.setTextSize(1);
    tft.setCursor(2, SCR_LABEL_Y); tft.print("SCR");
    tft.setTextColor(T_YELLOW); tft.setCursor(2, SCR_VAL_Y); tft.print(score);

    tft.setTextColor(T_WHITE); tft.setTextSize(1); tft.setCursor(2, LVL_LABEL_Y); tft.print("LVL");
    tft.setTextColor(T_CYAN); tft.setTextSize(2); tft.setCursor(8, LVL_VAL_Y); tft.print(level);

    tft.setTextColor(T_WHITE); tft.setTextSize(1); tft.setCursor(2, NXT_LABEL_Y); tft.print("NXT");
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        int drawX = NXT_ORIGIN_X + c * NEXT_BLOCK, drawY = NXT_ORIGIN_Y + r * NEXT_BLOCK;
        tft.fillRect(drawX, drawY, NEXT_BLOCK - 1, NEXT_BLOCK - 1, tetromino[nextPiece][0][r][c] ? pieceColors[nextPiece] : T_BLACK);
      }
    }

    drawDropButton();
  }

  void drawButtons() {
    tft.fillRect(0, PANEL_Y, 240, PANEL_H, T_BLACK);
    tft.fillRect(0, PANEL_Y, 240, 2, T_WHITE);
    int centerY = PANEL_Y + PANEL_H / 2, radius = 20;
    int centerX[3] = { 35, 120, 205 };
    uint16_t color[3] = { T_BLUE, T_RED, T_BLUE };
    const char* label[3] = { "<", "R", ">" };
    for (int i = 0; i < 3; i++) {
      tft.fillCircle(centerX[i], centerY, radius, color[i]);
      tft.drawCircle(centerX[i], centerY, radius, T_WHITE);
      tft.setTextColor(T_WHITE); tft.setTextSize(2);
      tft.setCursor(centerX[i] - 5, centerY - 8); tft.print(label[i]);
    }
  }

  void drawStaticUI() {
    tft.fillScreen(T_BLACK);
    tft.drawRect(GAME_X - 1, GAME_Y, GAME_W + 2, GAME_H, T_WHITE);
    tft.drawRect(GAME_X - 2, GAME_Y, GAME_W + 4, GAME_H, T_WHITE);
    drawScorePanel();
    drawButtons();
  }

  bool checkCollision(int newX, int newY, int newRot) {
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        if (tetromino[currentPiece][newRot][r][c]) {
          int bX = newX + c, bY = newY + r;
          if (bX < 0 || bX >= COLS || bY >= ROWS || (bY >= 0 && board[bY][bX])) return true;
        }
      }
    }
    return false;
  }

  void mergePiece() {
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        if (tetromino[currentPiece][rotation][r][c]) board[pieceY + r][pieceX + c] = currentPiece + 1;
      }
    }
  }

  void clearLines() {
    int cleared = 0;
    for (int row = ROWS - 1; row >= 0; row--) {
      bool full = true;
      for (int col = 0; col < COLS; col++) {
        if (!board[row][col]) { full = false; break; }
      }
      if (full) {
        for (int above = row; above > 0; above--) {
          for (int col = 0; col < COLS; col++) board[above][col] = board[above - 1][col];
        }
        for (int col = 0; col < COLS; col++) board[0][col] = 0;
        cleared++; row++;
      }
    }
    if (cleared > 0) {
      const int pts[5] = { 0, 100, 300, 500, 800 };
      if (cleared <= 4) score += (long)pts[cleared] * level;
      totalLines += cleared;
      level = min(10, totalLines / 10 + 1);
      dropDelay = max(80, 500 - (level - 1) * 45);
      drawScorePanel();
    }
  }

  void newPiece() {
    currentPiece = nextPiece; nextPiece = random(0, 7);
    pieceX = 5; pieceY = 0; rotation = 0;
    prevX = pieceX; prevY = pieceY; prevRot = rotation; prevPiece = currentPiece;
    if (checkCollision(pieceX, pieceY, rotation)) gameOver = true;
    drawScorePanel();
  }

  void resetGame() {
    memset(board, 0, sizeof(board));
    score = 0; level = 1; totalLines = 0; dropDelay = 500;
    gameOver = false; gameOverDrawn = false;
    paused = false;
    nextPiece = random(0, 7);
    drawStaticUI();
    newPiece();
    redrawBoard();
    lastDrop = millis();
  }

  void drawPausedOverlay() {
    int bannerH = 40;
    int bannerY = GAME_Y + GAME_H / 2 - bannerH / 2;
    tft.fillRect(GAME_X, bannerY, GAME_W, bannerH, T_BLACK);
    tft.drawRect(GAME_X, bannerY, GAME_W, bannerH, T_WHITE);
    tft.setTextColor(T_YELLOW); tft.setTextSize(2);
    // "PAUSED" at textSize 2 is 6*12=72px wide; center it by a fixed offset
    // instead of calling getTextBounds() to save flash.
    tft.setCursor(GAME_X + (GAME_W - 72) / 2, bannerY + 12);
    tft.print("PAUSED");
  }

  void loopGame() {
    int16_t touchX, touchY;

    if (gameOver) {
      if (!gameOverDrawn) {
        tft.fillScreen(T_BLACK);
        tft.drawRect(15, 100, 210, 120, T_WHITE);
        tft.setTextColor(T_RED); tft.setTextSize(3);
        tft.setCursor(50, 115); tft.print("GAME");
        tft.setCursor(50, 150); tft.print("OVER");
        tft.setTextColor(T_YELLOW); tft.setTextSize(2);
        tft.setCursor(20, 190); tft.print("SCORE:"); tft.print(score);
        gameOverDrawn = true;
        delay(1000); // Prevent accidental skipping
      }
      // Tap anywhere to return to menu
      if (readTouch(touchX, touchY)) {
        currentMode = STATE_MENU;
        refreshMenuScreen = true;
        delay(300);
      }
      return;
    }

    // Pause button is always live, whether paused or not
    if (readTouch(touchX, touchY)) {
      if (touchX >= PAUSE_X && touchX <= PAUSE_X + PAUSE_W &&
          touchY >= PAUSE_Y && touchY <= PAUSE_Y + PAUSE_H + PAUSE_TOUCH_PAD) {
        paused = !paused;
        drawPauseButton();
        if (paused) {
          drawPausedOverlay();
        } else {
          redrawBoard();
          lastDrop = millis(); // don't count paused time toward the next drop
        }
        delay(300);
        return;
      }
    }

    if (paused) return; // freeze gameplay and controls while paused

    bool moved = false;
    if (readTouch(touchX, touchY)) {
      if (touchX < LEFT_PANEL_W && touchY >= DROP_Y - DROP_TOUCH_PAD_TOP && touchY <= DROP_Y + DROP_H + DROP_TOUCH_PAD_BOTTOM) {
        // Soft-drop button, relocated into the score panel below NXT.
        // The hit-box reaches well past the drawn edges (more below than
        // above) since real touches were landing lower than the button.
        if (!checkCollision(pieceX, pieceY + 1, rotation)) { pieceY++; moved = true; }
      } else if (touchY > PANEL_Y) { // Bottom control panel: left / rotate / right, separated by dead zones
        if (touchX < CTRL_LEFT_END) {
          if (!checkCollision(pieceX - 1, pieceY, rotation)) { pieceX--; moved = true; }         // Left
        } else if (touchX >= CTRL_ROTATE_START && touchX <= CTRL_ROTATE_END) {
          int newRot = (rotation + 1) % 4;
          if (!checkCollision(pieceX, pieceY, newRot)) { rotation = newRot; moved = true; }       // Rotate
        } else if (touchX > CTRL_RIGHT_START) {
          if (!checkCollision(pieceX + 1, pieceY, rotation)) { pieceX++; moved = true; }          // Right
        }
        // else: touch landed in a gap between buttons - ignored on purpose
      }
      if (moved) { drawGame(); delay(150); } // Debounce touch
    }

    if (millis() - lastDrop > dropDelay) {
      if (!checkCollision(pieceX, pieceY + 1, rotation)) {
        pieceY++;
        drawGame();
      } else {
        mergePiece();
        clearLines();
        newPiece();
        redrawBoard();
      }
      lastDrop = millis();
    }
  }
}


// =========================================================================
// TIC TAC TOE ENGINE ENVIRONMENT
// =========================================================================



// =========================================================================
// ARDUINO SETUP & RUNTIME ROUTER LOOP
// =========================================================================
void setup() {
  tft.reset();
  uint16_t id = tft.readID();
  tft.begin(id);
  tft.setRotation(0);

  // Buttons
  pinMode(37, INPUT_PULLUP); // UP
  pinMode(35, INPUT_PULLUP); // CENTER
  pinMode(33, INPUT_PULLUP); // RIGHT
  pinMode(49, INPUT_PULLUP); // LEFT
  pinMode(51, INPUT_PULLUP); // DOWN
  pinMode(31, INPUT_PULLUP); // TOP RIGHT
  pinMode(53, INPUT_PULLUP); // TOP LEFT

  // DFPlayer
  Serial2.begin(9600);
  pinMode(23, INPUT);        // BUSY pin

  currentMode = STATE_MENU;
}

void loop() {
  switch (currentMode) {

    case STATE_MENU:

      if (refreshMenuScreen) {

        tft.fillScreen(0x0000);

        // HEADER
        tft.setTextColor(0xFFFF);
        tft.setTextSize(1);

        int16_t mX1, mY1;
        uint16_t mW, mH;

        tft.getTextBounds("SHAHAL'S ARCADE", 0, 42, &mX1, &mY1, &mW, &mH);
        tft.setCursor((tft.width() - mW) / 2, 42);
        tft.print("SHAHAL'S ARCADE");


        // BUTTONS

        tft.fillRect(20,75,tft.width()-40,46,0xF800);
        tft.drawRect(20,75,tft.width()-40,46,0xFFFF);
        tft.getTextBounds("FLOPPY BIRD",0,90,&mX1,&mY1,&mW,&mH);
        tft.setCursor((tft.width()-mW)/2,75+(46+mH)/2-2);
        tft.print("FLOPPY BIRD");


        tft.fillRect(20,134,tft.width()-40,46,0xF800);
        tft.drawRect(20,134,tft.width()-40,46,0xFFFF);
        tft.getTextBounds("BREAKOUT",0,150,&mX1,&mY1,&mW,&mH);
        tft.setCursor((tft.width()-mW)/2,134+(46+mH)/2-2);
        tft.print("BREAKOUT");


        tft.fillRect(20,193,tft.width()-40,46,0xF800);
        tft.drawRect(20,193,tft.width()-40,46,0xFFFF);
        tft.getTextBounds("TETRIS",0,210,&mX1,&mY1,&mW,&mH);
        tft.setCursor((tft.width()-mW)/2,193+(46+mH)/2-2);
        tft.print("TETRIS");
refreshMenuScreen=false;
      }


      int16_t touchX,touchY;

      if(readTouch(touchX,touchY)) {


        if(touchX>=20 && touchX<=tft.width()-20 &&
           touchY>=75 && touchY<=121)
        {
          currentMode=STATE_FLAPPY;
          Flappy::resetGame();
          delay(300);
        }

        else if(touchX>=20 && touchX<=tft.width()-20 &&
                touchY>=134 && touchY<=180)
        {
          currentMode=STATE_BREAKOUT;
          Breakout::gameSize={0,0,tft.width(),tft.height()};
          Breakout::newGame(0);
          delay(300);
        }

        else if(touchX>=20 && touchX<=tft.width()-20 &&
                touchY>=193 && touchY<=239)
        {
          currentMode=STATE_TETRIS;
          Tetris::resetGame();
          delay(300);
        }

        

      }

      break;



    case STATE_FLAPPY:

      Flappy::loopRun();

      break;



    case STATE_BREAKOUT:

      Breakout::loopRun();

      break;



    case STATE_TETRIS:

      Tetris::loopGame();

      break;
}
}
