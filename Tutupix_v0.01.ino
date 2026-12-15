/*
 * TUTUPIX - 5-in-1 Handheld Game Box
 * Board: ESP8266 D1 Mini (LOLIN WEMOS D1 R2 & mini)
 * Display: 0.96" OLED SSD1306 128x64 I2C
 * Games: Flappy Bird, Dino Run, Snake, Pong, Reaction Test
 */


#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ESP8266 D1 MINI PINS
#define BUTTON_PIN 12  // D6 -> Button -> GND
#define BUZZER_PIN 14  // D5 -> Buzzer +
#define SDA_PIN 4      // D2 -> OLED SDA
#define SCL_PIN 5      // D1 -> OLED SCL

#define GAME_COUNT 5
#define GAME_MENU 0
#define GAME_FLAPPY 1
#define GAME_DINO 2
#define GAME_SNAKE 3
#define GAME_PONG 4
#define GAME_REACTION 5

#define EE_MAGIC 900
#define EE_FLAPPY 2
#define EE_DINO 4
#define EE_SNAKE 6
#define EE_PONG 8
#define EE_REACTION 10

int gameMode = GAME_MENU;
int menuSelect = 0;
bool buttonWasPressed = false;
unsigned long pressStart = 0;
bool gameOver = false;
bool gameStarted = false;

// FLAPPY
int birdY = 30, birdVel = 0, pipeX = 128, pipeTop = 15, flappyScore = 0;
int flappyBest = 0;
// DINO
int dinoY = 44, dinoVel = 0, cactusX = 128, dinoScore = 0, cactusSpeed = 2;
bool dinoJumping = false;
unsigned long dinoJumpStart = 0;
int dinoBest = 0;
// SNAKE
int snakeX[60], snakeY[60], snakeLen = 5, snakeDir = 0;
int foodX = 60, foodY = 30, snakeScore = 0;
unsigned long lastSnakeMove = 0;
int snakeBest = 0;
// PONG
int pongBallX = 64, pongBallY = 32;
int pongBallVX = 2, pongBallVY = 1;
int pongPlayerY = 28, pongAiY = 28;
int pongPlayerScore = 0, pongAiScore = 0;
int pongBest = 0;
unsigned long lastPongMove = 0;
// REACTION
int reactionState = 0;
unsigned long reactionStart = 0, reactionGoTime = 0;
int reactionScore = 0;
int reactionBest = 0;
int reactionDelay = 0;

void beep(int freq, int dur) { tone(BUZZER_PIN, freq, dur); }

void loadHighScores() {
  int magic = 0; EEPROM.get(0, magic);
  if (magic != EE_MAGIC) {
    magic = EE_MAGIC; EEPROM.put(0, magic);
    flappyBest = 0; dinoBest = 0; snakeBest = 0; pongBest = 0; reactionBest = 0;
    EEPROM.put(EE_FLAPPY, flappyBest); EEPROM.put(EE_DINO, dinoBest);
    EEPROM.put(EE_SNAKE, snakeBest); EEPROM.put(EE_PONG, pongBest);
    EEPROM.put(EE_REACTION, reactionBest); EEPROM.commit();
  } else {
    EEPROM.get(EE_FLAPPY, flappyBest); EEPROM.get(EE_DINO, dinoBest);
    EEPROM.get(EE_SNAKE, snakeBest); EEPROM.get(EE_PONG, pongBest);
    EEPROM.get(EE_REACTION, reactionBest);
  }
}

void saveHighScore(int addr, int score, int &best) {
  if (score > best) {
    best = score; EEPROM.put(addr, best); EEPROM.commit();
    beep(1800, 150); delay(150); beep(2400, 200);
  }
}

int getBestForGame(int game) {
  if (game == GAME_FLAPPY) return flappyBest;
  if (game == GAME_DINO) return dinoBest;
  if (game == GAME_SNAKE) return snakeBest;
  if (game == GAME_PONG) return pongBest;
  if (game == GAME_REACTION) return reactionBest;
  return 0;
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  Wire.begin(SDA_PIN, SCL_PIN);
  EEPROM.begin(512);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    tone(BUZZER_PIN, 200, 1000); delay(1500);
    display.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  }
  display.clearDisplay(); display.setTextColor(SSD1306_WHITE); display.setTextSize(1);
  randomSeed(analogRead(A0));
  loadHighScores();
  beep(800, 100); delay(120); beep(1200, 100); delay(120); beep(1600, 150);
}

void resetFlappy() { birdY = 30; birdVel = 0; pipeX = 128; pipeTop = random(8, 30); flappyScore = 0; gameOver = false; gameStarted = false; }
void resetDino() { dinoY = 44; dinoVel = 0; cactusX = 128; dinoScore = 0; cactusSpeed = 2; dinoJumping = false; gameOver = false; }
void resetSnake() { snakeLen = 5; snakeDir = 0; snakeScore = 0; gameOver = false; gameStarted = false; for (int i = 0; i < snakeLen; i++) { snakeX[i] = 40 - i * 4; snakeY[i] = 32; } foodX = random(0, 30) * 4; foodY = random(2, 14) * 4; lastSnakeMove = millis(); }
void resetPong() { pongBallX = 64; pongBallY = 32; pongBallVX = random(0, 2) == 0 ? 2 : -2; pongBallVY = random(0, 2) == 0 ? 1 : -1; pongPlayerY = 28; pongAiY = 28; pongPlayerScore = 0; pongAiScore = 0; gameOver = false; gameStarted = false; lastPongMove = millis(); }
void resetReaction() { reactionState = 0; reactionScore = 0; gameOver = false; gameStarted = false; reactionStart = millis(); reactionDelay = random(1500, 4000); }
void resetGame(int g) { if (g == GAME_FLAPPY) resetFlappy(); else if (g == GAME_DINO) resetDino(); else if (g == GAME_SNAKE) resetSnake(); else if (g == GAME_PONG) resetPong(); else if (g == GAME_REACTION) resetReaction(); }

void drawMenu() {
  display.clearDisplay(); display.setTextSize(2); display.setCursor(6, 0); display.print(F("TUTUPIX"));
  display.drawLine(0, 17, 128, 17, SSD1306_WHITE); display.setTextSize(1);
  const char *games[] = {"FLAPPY BIRD", "DINO RUN", "SNAKE", "PONG", "REACTION TEST"};
  int start = menuSelect; if (menuSelect > 2) start = menuSelect - 2; if (start > GAME_COUNT - 3) start = GAME_COUNT - 3; if (start < 0) start = 0;
  for (int i = 0; i < 3; i++) { int idx = start + i; if (idx >= GAME_COUNT) break; int y = 22 + i * 12;
    if (idx == menuSelect) { display.setCursor(2, y); display.print(F(">")); }
    display.setCursor(14, y); display.print(games[idx]); display.setCursor(100, y); display.print(getBestForGame(idx + 1));
  }
  display.setCursor(0, 58); display.print(F("TAP:NEXT HOLD:PLAY")); display.display();
}

void drawGameOver(int score, int best, const char *title) {
  display.clearDisplay(); display.setTextSize(2); display.setCursor(8, 4); display.print(F("GAME OVER"));
  display.setTextSize(1); display.setCursor(0, 26); display.print(title); display.print(F(" SCORE: ")); display.print(score);
  display.setCursor(0, 38); display.print(F("BEST: ")); display.print(best);
  if (score >= best && score > 0) { display.setCursor(0, 48); display.print(F("NEW RECORD!")); }
  display.setCursor(0, 58); display.print(F("TAP:RETRY HOLD:MENU")); display.display();
}

void endGame(int score, int addr, int &best, const char *title) { gameOver = true; saveHighScore(addr, score, best); drawGameOver(score, best, title); }

void drawFlappy() {
  display.clearDisplay(); display.setTextSize(1); display.setCursor(0, 0); display.print(F("FLAPPY ")); display.print(flappyScore); display.print(F(" BEST:")); display.print(flappyBest);
  if (!gameStarted) { display.setTextSize(2); display.setCursor(8, 22); display.print(F("FLAPPY")); display.setTextSize(1); display.setCursor(10, 44); display.print(F("TAP TO START")); display.display(); return; }
  display.fillRect(pipeX, 0, 10, pipeTop, SSD1306_WHITE); display.fillRect(pipeX, pipeTop + 28, 10, 64, SSD1306_WHITE);
  display.fillRect(20, birdY, 12, 8, SSD1306_WHITE); display.fillRect(30, birdY + 2, 3, 3, SSD1306_WHITE); display.display();
}

void playFlappy(bool bp) {
  if (!gameStarted) { if (bp) { gameStarted = true; beep(1200, 80); } return; }
  if (bp) { birdVel = -3; beep(1000, 30); } else { birdVel++; if (birdVel > 4) birdVel = 4; }
  birdY += birdVel; pipeX -= 2;
  if (pipeX < -14) { pipeX = 128; pipeTop = random(8, 32); flappyScore++; beep(1500, 40); }
  if (birdY > 56 || birdY < 0) { endGame(flappyScore, EE_FLAPPY, flappyBest, "FLAPPY"); return; }
  if (pipeX < 32 && pipeX + 10 > 20) { if (birdY < pipeTop || birdY + 8 > pipeTop + 28) { endGame(flappyScore, EE_FLAPPY, flappyBest, "FLAPPY"); return; } }
  drawFlappy();
}

void drawDino() {
  display.clearDisplay(); display.setTextSize(1); display.setCursor(0, 0); display.print(F("DINO ")); display.print(dinoScore); display.print(F(" BEST:")); display.print(dinoBest);
  display.drawLine(0, 58, 128, 58, SSD1306_WHITE); display.fillRect(20, dinoY, 12, 10, SSD1306_WHITE); display.fillRect(28, dinoY - 6, 8, 8, SSD1306_WHITE); display.fillRect(cactusX, 46, 5, 12, SSD1306_WHITE); display.display();
}

void playDino(bool bp) {
  if (bp && !dinoJumping) { dinoJumping = true; dinoVel = -7; dinoJumpStart = millis(); beep(900, 40); }
  if (dinoJumping) { unsigned long jt = millis() - dinoJumpStart; if (bp && jt < 350) { dinoVel = -7; } else { dinoVel += 3; } dinoY += dinoVel; if (dinoY >= 44) { dinoY = 44; dinoJumping = false; } }
  cactusX -= cactusSpeed; if (cactusX < -10) { cactusX = 128 + random(0, 50); dinoScore++; beep(1500, 30); if (dinoScore % 5 == 0 && cactusSpeed < 6) cactusSpeed++; }
  if (cactusX < 32 && cactusX > 12 && dinoY > 34) { endGame(dinoScore, EE_DINO, dinoBest, "DINO"); return; }
  drawDino();
}

void drawSnake() {
  display.clearDisplay(); display.setTextSize(1); display.setCursor(0, 0); display.print(F("SNAKE ")); display.print(snakeScore); display.print(F(" BEST:")); display.print(snakeBest);
  display.fillRect(foodX, foodY, 4, 4, SSD1306_WHITE); for (int i = 0; i < snakeLen; i++) { display.fillRect(snakeX[i], snakeY[i], 4, 4, SSD1306_WHITE); } display.display();
}

void playSnake(bool bp, bool bjp) {
  if (!gameStarted) { if (bjp) { gameStarted = true; beep(1200, 80); } drawSnake(); return; }
  if (bjp) { snakeDir++; if (snakeDir > 3) snakeDir = 0; beep(800, 25); }
  if (millis() - lastSnakeMove > 150) { lastSnakeMove = millis(); for (int i = snakeLen - 1; i > 0; i--) { snakeX[i] = snakeX[i - 1]; snakeY[i] = snakeY[i - 1]; }
    if (snakeDir == 0) snakeX[0] += 4; else if (snakeDir == 1) snakeY[0] += 4; else if (snakeDir == 2) snakeX[0] -= 4; else if (snakeDir == 3) snakeY[0] -= 4;
    if (snakeX[0] == foodX && snakeY[0] == foodY) { if (snakeLen < 60) snakeLen++; snakeScore++; beep(1500, 50); foodX = random(0, 30) * 4; foodY = random(2, 14) * 4; }
    if (snakeX[0] < 0 || snakeX[0] > 124 || snakeY[0] < 8 || snakeY[0] > 60) { endGame(snakeScore, EE_SNAKE, snakeBest, "SNAKE"); return; }
    for (int i = 1; i < snakeLen; i++) { if (snakeX[0] == snakeX[i] && snakeY[0] == snakeY[i]) { endGame(snakeScore, EE_SNAKE, snakeBest, "SNAKE"); return; } }
  }
  drawSnake();
}

void drawPong() {
  display.clearDisplay(); display.setTextSize(1); display.setCursor(0, 0); display.print(F("YOU:")); display.print(pongPlayerScore); display.print(F(" CPU:")); display.print(pongAiScore); display.print(F(" BEST:")); display.print(pongBest);
  display.drawLine(64, 8, 64, 64, SSD1306_WHITE); display.fillRect(4, pongPlayerY, 3, 16, SSD1306_WHITE); display.fillRect(121, pongAiY, 3, 16, SSD1306_WHITE); display.fillRect(pongBallX, pongBallY, 3, 3, SSD1306_WHITE); display.display();
}

void playPong(bool bp) {
  if (!gameStarted) { if (bp) { gameStarted = true; beep(1200, 80); } drawPong(); return; }
  if (bp) pongPlayerY -= 3; else pongPlayerY += 2; if (pongPlayerY < 8) pongPlayerY = 8; if (pongPlayerY > 48) pongPlayerY = 48;
  if (millis() - lastPongMove > 30) { lastPongMove = millis(); pongBallX += pongBallVX; pongBallY += pongBallVY;
    if (pongBallY <= 8 || pongBallY >= 61) { pongBallVY = -pongBallVY; beep(900, 20); }
    if (pongBallX <= 7 && pongBallX >= 4) { if (pongBallY >= pongPlayerY && pongBallY <= pongPlayerY + 16) { pongBallVX = 2; pongBallVY += random(-1, 2); beep(1400, 30); } }
    if (pongBallX >= 118 && pongBallX <= 124) { if (pongBallY >= pongAiY && pongBallY <= pongAiY + 16) { pongBallVX = -2; pongBallVY += random(-1, 2); beep(1000, 30); } }
    if (pongBallVY == 0) pongBallVY = 1;
    if (pongBallX < 0) { pongAiScore++; beep(300, 200); pongBallX = 64; pongBallY = 32; pongBallVX = 2; pongBallVY = random(-1, 2); if (pongBallVY == 0) pongBallVY = 1; }
    if (pongBallX > 128) { pongPlayerScore++; beep(1800, 100); pongBallX = 64; pongBallY = 32; pongBallVX = -2; pongBallVY = random(-1, 2); if (pongBallVY == 0) pongBallVY = 1; }
    if (pongAiY + 8 < pongBallY) pongAiY += 2; else if (pongAiY + 8 > pongBallY) pongAiY -= 2; if (pongAiY < 8) pongAiY = 8; if (pongAiY > 48) pongAiY = 48;
    if (pongPlayerScore >= 5 || pongAiScore >= 5) { int fs = pongPlayerScore * 10 - pongAiScore * 2; if (fs < 0) fs = 0; endGame(fs, EE_PONG, pongBest, "PONG"); return; }
  }
  drawPong();
}

void drawReaction() {
  display.clearDisplay(); display.setTextSize(1); display.setCursor(0, 0); display.print(F("REACTION ")); display.print(reactionScore); display.print(F(" BEST:")); display.print(reactionBest);
  display.setTextSize(2); if (reactionState == 0) { display.setCursor(10, 25); display.print(F("WAIT...")); } else if (reactionState == 1) { display.setCursor(22, 25); display.print(F("TAP!")); } else { display.setCursor(6, 25); display.print(F("TOO FAST")); }
  display.setTextSize(1); display.setCursor(0, 58); display.print(F("TAP ONLY ON TAP!")); display.display();
}

void playReaction(bool bp, bool bjp) {
  if (!gameStarted) { if (bjp) { gameStarted = true; reactionState = 0; reactionStart = millis(); reactionDelay = random(1500, 4000); beep(800, 60); } drawReaction(); return; }
  if (reactionState == 0) { if (bjp) { reactionState = 2; beep(300, 300); delay(500); endGame(reactionScore, EE_REACTION, reactionBest, "REACTION"); return; } if (millis() - reactionStart > reactionDelay) { reactionState = 1; reactionGoTime = millis(); beep(2000, 100); } }
  else if (reactionState == 1) { if (bjp) { unsigned long rt = millis() - reactionGoTime; int pts = 1000 - rt; if (pts < 0) pts = 0; reactionScore += pts; beep(1800, 80); reactionState = 0; reactionStart = millis(); reactionDelay = random(1500, 4000); } if (millis() - reactionGoTime > 2000) { reactionState = 0; reactionStart = millis(); reactionDelay = random(1500, 4000); beep(400, 200); } }
  drawReaction();
}

void loop() {
  bool buttonPressed = (digitalRead(BUTTON_PIN) == LOW);
  bool buttonJustPressed = false;
  if (buttonPressed && !buttonWasPressed) { pressStart = millis(); buttonWasPressed = true; buttonJustPressed = true; }
  if (!buttonPressed && buttonWasPressed) {
    unsigned long pressTime = millis() - pressStart; buttonWasPressed = false;
    if (gameMode == GAME_MENU) {
      if (pressTime < 500) { menuSelect++; if (menuSelect >= GAME_COUNT) menuSelect = 0; beep(900, 40); }
      else { beep(1400, 120); gameMode = menuSelect + 1; resetGame(gameMode); } return;
    }
    if (gameOver) {
      if (pressTime > 800) { beep(500, 100); gameMode = GAME_MENU; menuSelect = 0; }
      else { beep(1200, 80); resetGame(gameMode); } return;
    }
  }
  if (gameMode == GAME_MENU) { drawMenu(); delay(20); return; }
  if (gameOver) {
    int score = 0, best = 0; const char *title = "";
    if (gameMode == GAME_FLAPPY) { score = flappyScore; best = flappyBest; title = "FLAPPY"; }
    else if (gameMode == GAME_DINO) { score = dinoScore; best = dinoBest; title = "DINO"; }
    else if (gameMode == GAME_SNAKE) { score = snakeScore; best = snakeBest; title = "SNAKE"; }
    else if (gameMode == GAME_PONG) { score = pongPlayerScore * 10 - pongAiScore * 2; if (score < 0) score = 0; best = pongBest; title = "PONG"; }
    else if (gameMode == GAME_REACTION) { score = reactionScore; best = reactionBest; title = "REACTION"; }
    drawGameOver(score, best, title); return;
  }
  if (gameMode == GAME_FLAPPY) playFlappy(buttonPressed);
  else if (gameMode == GAME_DINO) playDino(buttonPressed);
  else if (gameMode == GAME_SNAKE) playSnake(buttonPressed, buttonJustPressed);
  else if (gameMode == GAME_PONG) playPong(buttonPressed);
  else if (gameMode == GAME_REACTION) playReaction(buttonPressed, buttonJustPressed);
  delay(20);
}
