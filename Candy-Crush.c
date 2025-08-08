#include "raylib.h"
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Ses değişkenlerini global olarak tanımla
Sound matchSound;          // Normal eşleşme sesi
Sound buttonClickSound;    // Buton tıklama sesi
Sound levelCompleteSound;  // Seviye tamamlama sesi
Sound stripedSound;        // Çizgili şeker sesi
Sound wrappedSound;        // Paketli şeker sesi
Music bgMusic;             // Arka plan müziği

void StartLevel(int level);
int unlockedLevel = 1; // Varsayılan olarak sadece seviye 1 açık
Texture2D levelSelectBackground;
int frameCount = 0;
Texture2D levelCompleteBackground;
Texture2D gameWonBackground;




#define GRID_SIZE 8
#define CELL_SIZE 70
#define COLOR_COUNT 6
#define MAX_MOVES 20
#define FALL_SPEED 600
#define CELL_PADDING 6
#define MAX_ATTEMPTS 100

// Özel şeker tipleri (normal şekerler 0-5 arası, özel şekerler 6-9)
#define HORIZONTAL_STRIPED 6
#define VERTICAL_STRIPED 7
#define WRAPPED 8
#define UI_PANEL_HEIGHT 170
#define UI_MARGIN 15
#define UI_BORDER_RADIUS 10
#define SCREEN_WIDTH (GRID_SIZE * CELL_SIZE)
#define SCREEN_HEIGHT (GRID_SIZE * CELL_SIZE + UI_PANEL_HEIGHT)
Texture2D scoreIcon;
Texture2D movesIcon;
Texture2D lockIcon;
Texture2D menuBackground; 

// Particle yapısı (diğer global tanımların yanına ekleyin)
typedef struct Particle {
    Vector2 position;
    Vector2 velocity;
    Color color;
    float lifetime;
    float size;
} Particle;

#define MAX_PARTICLES 500
Particle particles[MAX_PARTICLES];
int activeParticles = 0;


typedef struct {
    int x1, y1, x2, y2;  // Değişecek şekerlerin koordinatları
    bool isSwapping;      // Animasyon devam ediyor mu?
    float progress;       // Animasyon ilerleme oranı (0-1)
    int candy1, candy2;   // Değişen şekerlerin değerleri
} SwapAnimation;

SwapAnimation swapAnimation = {0};

typedef enum {
    MENU,
    LEVEL_SELECT,
    LEVEL_1,
    LEVEL_2,
    LEVEL_3,
    LEVEL_COMPLETE,
    GAME_OVER,
    GAME_WON
} GameState;

Color candyColors[COLOR_COUNT] = {
    RED, GREEN, BLUE, ORANGE, PURPLE, SKYBLUE
};

int board[GRID_SIZE][GRID_SIZE];
bool toRemove[GRID_SIZE][GRID_SIZE] = { 0 };
float candyY[GRID_SIZE][GRID_SIZE];

int selectedX = -1, selectedY = -1;
int score = 0;
int movesLeft = MAX_MOVES;
bool isDropping = false;
GameState gameState = MENU;
int currentLevel = 1;
int targetScores[3] = {750, 1000, 1250};
bool gameInProgress = false;
float matchDisplayTimer = 0.0f;
bool showingMatches = false;
bool timedMode = false;
float timeLeft = 60.0f;

typedef struct {
    Rectangle rect;
    Color color;
    const char *text;
} Button;

Button newGameButton;
Button continueButton;
Button exitButton;
Button nextLevelButton;
Button menuButton;
Button timedModeButton;


Button level1Button, level2Button, level3Button;
void InitLevelSelectScreen() {
    int buttonWidth = 200;
    int buttonHeight = 50;
    int centerX = GetScreenWidth()/2 - buttonWidth/2;
    levelSelectBackground = LoadTexture("background.png");
    lockIcon = LoadTexture("lock.png");


    level1Button = (Button){ .rect = {centerX, 200, buttonWidth, buttonHeight}, .color = SKYBLUE, .text = "SEVIYE 1"};
    level2Button = (Button){ .rect = {centerX, 270, buttonWidth, buttonHeight}, .color = ORANGE, .text = "SEVIYE 2"};
    level3Button = (Button){ .rect = {centerX, 340, buttonWidth, buttonHeight}, .color = PURPLE, .text = "SEVIYE 3"};
}
void DrawLevelSelectScreen() {
    // Arka plan
    if (levelSelectBackground.id != 0) {
        DrawTexture(levelSelectBackground, 0, 0, WHITE);
    } else {
        ClearBackground((Color){30, 30, 80, 255});
    }

    DrawText("SEVIYE SECIMI", GetScreenWidth()/2 - MeasureText("SEVIYE SECIMI", 40)/2, 100, 40, GOLD);

    Button buttons[] = {level1Button, level2Button, level3Button};

    for (int i = 0; i < 3; i++) {
        bool unlocked = unlockedLevel >= (i + 1);
        Color btnColor = unlocked ? buttons[i].color : DARKGRAY;

        // 🎯 Gölge efekti (önce çizilir)
        DrawRectangleRec((Rectangle){
            buttons[i].rect.x + 4,
            buttons[i].rect.y + 4,
            buttons[i].rect.width,
            buttons[i].rect.height
        }, Fade(BLACK, 0.3f));

        // 🔷 Ana buton
        DrawRectangleRec(buttons[i].rect, btnColor);
        DrawRectangleLinesEx(buttons[i].rect, 2, WHITE);

        // 🏷 Buton metni veya kilitli yazısı
        const char *text = unlocked ? buttons[i].text : "KILITLI";
        int fontSize = unlocked ? 20 : 18;
        Color textColor = unlocked ? WHITE : GRAY;

        DrawText(text,
                 buttons[i].rect.x + buttons[i].rect.width / 2 - MeasureText(text, fontSize) / 2,
                 buttons[i].rect.y + buttons[i].rect.height / 2 - 10,
                 fontSize, textColor);

        // 🔒 Kilit ikonu
        if (!unlocked && lockIcon.id != 0) {
            const float iconSize = 24;

            DrawTexturePro(
                lockIcon,
                (Rectangle){0, 0, (float)lockIcon.width, (float)lockIcon.height},  // Kaynak (tüm görsel)
                (Rectangle){                  // Hedef: Sol üst köşe
                    buttons[i].rect.x + 6,   // Soldan 6px içeri
                    buttons[i].rect.y + 6,   // Yukarıdan 6px aşağı
                    iconSize, iconSize
                },
                (Vector2){0, 0}, 0, WHITE);
        }



    }

    DrawText("ESC ile geri dön", 20, GetScreenHeight() - 40, 20, LIGHTGRAY);
}

void UpdateLevelSelectScreen() {
    Vector2 mousePos = GetMousePosition();

    // Seviye 1 her zaman açık
    if (CheckCollisionPointRec(mousePos, level1Button.rect)) {
        level1Button.color = LIME;
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            StartLevel(1);
        }
    } else {
        level1Button.color = SKYBLUE;
    }

    // Seviye 2 ancak unlockedLevel >= 2 ise açık
    if (CheckCollisionPointRec(mousePos, level2Button.rect)) {
        level2Button.color = unlockedLevel >= 2 ? LIME : DARKGRAY;
        if (unlockedLevel >= 2 && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            StartLevel(2);
        }
    } else {
        level2Button.color = unlockedLevel >= 2 ? ORANGE : DARKGRAY;
    }

    // Seviye 3 ancak unlockedLevel >= 3 ise açık
    if (CheckCollisionPointRec(mousePos, level3Button.rect)) {
        level3Button.color = unlockedLevel >= 3 ? LIME : DARKGRAY;
        if (unlockedLevel >= 3 && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            StartLevel(3);
        }
    } else {
        level3Button.color = unlockedLevel >= 3 ? PURPLE : DARKGRAY;
    }

    // ESC ile menüye dön
    if (IsKeyPressed(KEY_ESCAPE)) {
        gameState = MENU;
    }
}


void InitBoard();
void EnsureValidMoves();
bool CheckMatches();
void RemoveMatches();
void DropCandies();
bool UpdateCandyPositions(float delta);
void UpdateGame(float delta);
bool IsAdjacent(int x1, int y1, int x2, int y2);
void DrawGame();
void InitMenu();
void DrawMenu();
void UpdateMenu();
void InitLevelCompleteScreen();
void DrawLevelCompleteScreen();
void UpdateLevelCompleteScreen();
void DrawGameWonScreen();
void UpdateGameWonScreen();
void SaveGame();
void LoadGame();
void CreateSpecialCandy(int x, int y, int type);
void ActivateSpecialCandy(int x, int y);

void DrawGameUI() {
    // Panel boyut ve konum ayarları
    const int panelStartY = GRID_SIZE * CELL_SIZE;
    const int firstRowY = panelStartY + 10;
    const int secondRowY = panelStartY + UI_PANEL_HEIGHT/2 + 5;
    const int panelHeight = (UI_PANEL_HEIGHT/2) - 15;
    const int panelWidth = (SCREEN_WIDTH - UI_MARGIN*4) / 3; // 3 eşit panel

    // Arka plan paneli
    DrawRectangle(0, panelStartY, SCREEN_WIDTH, UI_PANEL_HEIGHT, (Color){50, 50, 80, 220});

    // 1. SATIR - TEMEL BİLGİLER
    // Skor Paneli
    DrawRectangleRounded(
        (Rectangle){UI_MARGIN, firstRowY, panelWidth, panelHeight},
        UI_BORDER_RADIUS, 10, (Color){80, 80, 120, 255}
    );
    DrawText("SKOR", UI_MARGIN + panelWidth/2 - MeasureText("SKOR", 20)/2, firstRowY + 10, 20, GOLD);
    DrawText(TextFormat("%d", score), UI_MARGIN + panelWidth/2 - MeasureText(TextFormat("%d", score), 30)/2, firstRowY + 35, 30, WHITE);

    // Hamle Paneli
    DrawRectangleRounded(
        (Rectangle){UI_MARGIN*2 + panelWidth, firstRowY, panelWidth, panelHeight},
        UI_BORDER_RADIUS, 10, (Color){80, 80, 120, 255}
    );
    DrawText("HAMLE", UI_MARGIN*2 + panelWidth + panelWidth/2 - MeasureText("HAMLE", 20)/2, firstRowY + 10, 20, GOLD);
    DrawText(TextFormat("%d", movesLeft), UI_MARGIN*2 + panelWidth + panelWidth/2 - MeasureText(TextFormat("%d", movesLeft), 30)/2, firstRowY + 35, 30, WHITE);

    // Hedef Paneli
    DrawRectangleRounded(
        (Rectangle){UI_MARGIN*3 + panelWidth*2, firstRowY, panelWidth, panelHeight},
        UI_BORDER_RADIUS, 10, (Color){80, 80, 120, 255}
    );
    DrawText("HEDEF", UI_MARGIN*3 + panelWidth*2 + panelWidth/2 - MeasureText("HEDEF", 20)/2, firstRowY + 10, 20, GOLD);
    DrawText(TextFormat("%d", targetScores[currentLevel-1]), UI_MARGIN*3 + panelWidth*2 + panelWidth/2 - MeasureText(TextFormat("%d", targetScores[currentLevel-1]), 30)/2, firstRowY + 35, 30, WHITE);

    // 2. SATIR - ZAMAN ve MENÜ
    if (timedMode) {
        // Zaman Paneli (tüm genişlik - menü butonu)
        int timePanelWidth = SCREEN_WIDTH - UI_MARGIN*2 - 110;
        DrawRectangleRounded(
            (Rectangle){UI_MARGIN, secondRowY, timePanelWidth, panelHeight},
            UI_BORDER_RADIUS, 10, (Color){120, 80, 80, 255}
        );
        
        // Zaman Bilgisi
        Color timeColor = timeLeft > 10.0f ? WHITE : (fmodf(timeLeft, 1.0f) > 0.5f ? RED : WHITE);
        const char* timeText = TextFormat("KALAN ZAMAN: %.1f", timeLeft);
        DrawText(timeText, 
                UI_MARGIN + timePanelWidth/2 - MeasureText(timeText, 24)/2,
                secondRowY + 15,
                24, timeColor);

        // Zaman Çubuğu
        float timeBarWidth = timePanelWidth - 40;
        DrawRectangleRounded(
            (Rectangle){UI_MARGIN + 20, secondRowY + 45, timeBarWidth, 8},
            4, 10, (Color){100, 100, 100, 200}
        );
        DrawRectangleRounded(
            (Rectangle){UI_MARGIN + 20, secondRowY + 45, timeBarWidth * (timeLeft/60.0f), 8},
            4, 10, timeLeft > 10.0f ? GREEN : RED
        );
    }

    // Menü Butonu (her durumda göster)
    menuButton.rect = (Rectangle){
        SCREEN_WIDTH - UI_MARGIN - 100, 
        secondRowY,
        100, 
        panelHeight
    };
    DrawRectangleRounded(menuButton.rect, UI_BORDER_RADIUS, 10, menuButton.color);
    DrawRectangleRoundedLines(menuButton.rect, UI_BORDER_RADIUS, 10, WHITE);
    DrawText(menuButton.text,
            menuButton.rect.x + menuButton.rect.width/2 - MeasureText(menuButton.text, 20)/2,
            menuButton.rect.y + menuButton.rect.height/2 - 10,
            20, WHITE);
}
void StartSwapAnimation(int x1, int y1, int x2, int y2) {
    if (x1 == x2 && y1 == y2) return; // Aynı hücre seçildiyse animasyon başlatma
    if (board[y1][x1] == board[y2][x2]) return; // Aynı şeker türü ise değişim yapma

    // Önce orijinal şeker değerlerini kaydet
    swapAnimation.x1 = x1;
    swapAnimation.y1 = y1;
    swapAnimation.x2 = x2;
    swapAnimation.y2 = y2;
    swapAnimation.candy1 = board[y1][x1];
    swapAnimation.candy2 = board[y2][x2];
    swapAnimation.isSwapping = true;
    swapAnimation.progress = 0.0f;
    
    // Şekerleri hemen değiştir (oyuncunun hamlesini göster)
    board[y1][x1] = swapAnimation.candy2;
    board[y2][x2] = swapAnimation.candy1;
}
bool UpdateSwapAnimation(float delta) {
    if (!swapAnimation.isSwapping) return false;

    swapAnimation.progress += delta * 4.0f;

    if (swapAnimation.progress >= 1.0f) {
        // Animasyon tamamlandı
        if (board[swapAnimation.y1][swapAnimation.x1] == swapAnimation.candy2 &&
            board[swapAnimation.y2][swapAnimation.x2] == swapAnimation.candy1) {
            // Bu ilk takas: kontrol yapalım
            if (CheckMatches()) {
                // Geçerli hamle
                swapAnimation.isSwapping = false;
                movesLeft--;
                showingMatches = true;
                matchDisplayTimer = 0.5f;
                SaveGame();
            } else {
                // Geçersiz hamle → geri al
                int tmp = board[swapAnimation.y1][swapAnimation.x1];
                board[swapAnimation.y1][swapAnimation.x1] = board[swapAnimation.y2][swapAnimation.x2];
                board[swapAnimation.y2][swapAnimation.x2] = tmp;

                // Geri alma animasyonu başlat
                swapAnimation.progress = 0.0f;
                // candy1 ve candy2 sabit kalıyor
            }
        } else {
            // Geri alma animasyonu tamamlandı
            swapAnimation.isSwapping = false;
        }
    }

    return true;
}


// Partikülleri başlatma
void InitParticles() {
    activeParticles = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].lifetime = 0;
    }
}

// Yeni partikül ekleme
void CreateParticles(Vector2 position, Color color, int count) {
    for (int i = 0; i < count && activeParticles < MAX_PARTICLES; i++) {
        if (particles[activeParticles].lifetime <= 0) {
            particles[activeParticles] = (Particle){
                .position = position,
                .velocity = (Vector2){
                    GetRandomValue(-100, 100) / 10.0f,
                    GetRandomValue(-150, -50) / 10.0f
                },
                .color = color,
                .lifetime = GetRandomValue(10, 30) / 10.0f,
                .size = GetRandomValue(2, 6)
            };
            activeParticles++;
        }
    }
    if (activeParticles >= MAX_PARTICLES) activeParticles = 0;
}

// Partikülleri güncelleme
void UpdateParticles(float delta) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].lifetime > 0) {
            particles[i].position.x += particles[i].velocity.x;
            particles[i].position.y += particles[i].velocity.y;
            particles[i].velocity.y += 0.1f; // Yerçekimi
            particles[i].lifetime -= delta;
            particles[i].color.a = particles[i].lifetime * 255; // Yavaşça kaybolma
        }
    }
}

// Partikülleri çizme
void DrawParticles() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].lifetime > 0) {
            DrawCircleV(particles[i].position, particles[i].size, particles[i].color);
        }
    }
}

void EnsureValidMoves() {
    int attempts = 0;
    
    while (attempts++ < MAX_ATTEMPTS) {
        bool hasMatch = false;
        
        for (int y = 0; y < GRID_SIZE; y++) {
            for (int x = 0; x < GRID_SIZE - 2; x++) {
                if (board[y][x] == board[y][x+1] && board[y][x] == board[y][x+2]) {
                    hasMatch = true;
                    break;
                }
            }
            if (hasMatch) break;
        }
        
        if (!hasMatch) {
            for (int x = 0; x < GRID_SIZE; x++) {
                for (int y = 0; y < GRID_SIZE - 2; y++) {
                    if (board[y][x] == board[y+1][x] && board[y][x] == board[y+2][x]) {
                        hasMatch = true;
                        break;
                    }
                }
                if (hasMatch) break;
            }
        }
        
        if (!hasMatch) {
            for (int y = 0; y < GRID_SIZE; y++) {
                for (int x = 0; x < GRID_SIZE - 1; x++) {
                    int temp = board[y][x];
                    board[y][x] = board[y][x+1];
                    board[y][x+1] = temp;
                    
                    bool matchFound = false;
                    
                    if (x >= 1 && board[y][x-1] == board[y][x] && board[y][x] == board[y][x+1]) {
                        matchFound = true;
                    }
                    if (x+2 < GRID_SIZE && board[y][x] == board[y][x+1] && board[y][x+1] == board[y][x+2]) {
                        matchFound = true;
                    }
                    
                    if (y >= 1 && board[y-1][x] == board[y][x] && board[y][x] == board[y+1][x]) {
                        matchFound = true;
                    }
                    if (y >= 1 && board[y-1][x+1] == board[y][x+1] && board[y][x+1] == board[y+1][x+1]) {
                        matchFound = true;
                    }
                    
                    board[y][x+1] = board[y][x];
                    board[y][x] = temp;
                    
                    if (matchFound) {
                        hasMatch = true;
                        break;
                    }
                }
                if (hasMatch) break;
            }
        }
        
        if (!hasMatch) {
            for (int x = 0; x < GRID_SIZE; x++) {
                for (int y = 0; y < GRID_SIZE - 1; y++) {
                    int temp = board[y][x];
                    board[y][x] = board[y+1][x];
                    board[y+1][x] = temp;
                    
                    bool matchFound = false;
                    
                    if (y >= 1 && board[y-1][x] == board[y][x] && board[y][x] == board[y+1][x]) {
                        matchFound = true;
                    }
                    if (y+2 < GRID_SIZE && board[y][x] == board[y+1][x] && board[y+1][x] == board[y+2][x]) {
                        matchFound = true;
                    }
                    
                    if (x >= 1 && board[y][x-1] == board[y][x] && board[y][x] == board[y][x+1]) {
                        matchFound = true;
                    }
                    if (x >= 1 && board[y+1][x-1] == board[y+1][x] && board[y+1][x] == board[y+1][x+1]) {
                        matchFound = true;
                    }
                    
                    board[y+1][x] = board[y][x];
                    board[y][x] = temp;
                    
                    if (matchFound) {
                        hasMatch = true;
                        break;
                    }
                }
                if (hasMatch) break;
            }
        }
        
        if (!hasMatch) {
            for (int y = 0; y < GRID_SIZE; y++) {
                for (int x = 0; x < GRID_SIZE; x++) {
                    board[y][x] = GetRandomValue(0, COLOR_COUNT - 1);
                }
            }
        } else {
            break;
        }
    }
}

void CreateSpecialCandy(int x, int y, int type) {
    board[y][x] = type;
}

void ActivateSpecialCandy(int x, int y) {
    int type = board[y][x];
    if (type < HORIZONTAL_STRIPED) return;

    switch(type) {
        case HORIZONTAL_STRIPED:
        case VERTICAL_STRIPED:
            PlaySound(stripedSound); // Çizgili şeker sesi
            break;
            
        case WRAPPED:
            PlaySound(wrappedSound); // Paketli şeker sesi
            break;
    }

     type = board[y][x];
    if (type < HORIZONTAL_STRIPED) return;

    switch(type) {
        case HORIZONTAL_STRIPED:
            for (int i = 0; i < GRID_SIZE; i++) {
                if (i != x) toRemove[y][i] = true;
            }
            break;
            
        case VERTICAL_STRIPED:
            for (int i = 0; i < GRID_SIZE; i++) {
                if (i != y) toRemove[i][x] = true;
            }
            break;
            
        case WRAPPED:
            for (int i = y-1; i <= y+1; i++) {
                for (int j = x-1; j <= x+1; j++) {
                    if (i >= 0 && i < GRID_SIZE && j >= 0 && j < GRID_SIZE && !(i == y && j == x)) {
                        toRemove[i][j] = true;
                    }
                }
            }
            break;
            
    }
    
    toRemove[y][x] = true;

    // Büyük patlama efekti
    Vector2 pos = {x * CELL_SIZE + CELL_SIZE/2, y * CELL_SIZE + CELL_SIZE/2};
    CreateParticles(pos, (Color){255, 255, 0, 255}, 30); // Sarı parçacıklar
}

void InitBoard() {
    bool validBoard = false;

    while (!validBoard) {
        for (int y = 0; y < GRID_SIZE; y++) {
            for (int x = 0; x < GRID_SIZE; x++) {
                board[y][x] = GetRandomValue(0, COLOR_COUNT - 1);
                candyY[y][x] = y * CELL_SIZE;
            }
        }

        // Eşleşme varsa tekrar kur
        if (!CheckMatches()) {
            validBoard = true;
        }
    }

    EnsureValidMoves();

    score = 0;
    movesLeft = MAX_MOVES;
    selectedX = -1;
    selectedY = -1;
    isDropping = false;
    showingMatches = false;
    if (timedMode) timeLeft = 60.0f;
}


bool CheckMatches() {
    bool matched = false;
    memset(toRemove, 0, sizeof(toRemove));

    // Yatay eşleşmeleri kontrol et
    for (int y = 0; y < GRID_SIZE; y++) {
        for (int x = 0; x < GRID_SIZE - 2; ) {
            if (board[y][x] != -1 && board[y][x] == board[y][x+1] && board[y][x] == board[y][x+2]) {
                int matchLength = 3;
                while (x + matchLength < GRID_SIZE && board[y][x] == board[y][x+matchLength]) {
                    matchLength++;
                }
                
                // Özel şeker oluştur (4'lü veya 5+)
                if (matchLength >= 4) {
                    int specialX = x + matchLength/2;
                    int specialY = y;
                    int specialType;
                    
                    if (matchLength == 4) {
                        // Yatay 4'lü ise HORIZONTAL_STRIPED oluştur
                        specialType = HORIZONTAL_STRIPED;
                    } else {
                        // 5+ şeker ise WRAPPED oluştur
                        specialType = WRAPPED;
                    }
                    CreateSpecialCandy(specialX, specialY, specialType);
                }
                
                // Eşleşenleri işaretle
                for (int i = 0; i < matchLength; i++) {
                    toRemove[y][x+i] = true;
                }
                
                matched = true;
                x += matchLength;
            } else {
                x++;
            }
        }
    }

    // Dikey eşleşmeleri kontrol et
    for (int x = 0; x < GRID_SIZE; x++) {
        for (int y = 0; y < GRID_SIZE - 2; ) {
            if (board[y][x] != -1 && board[y][x] == board[y+1][x] && board[y][x] == board[y+2][x]) {
                int matchLength = 3;
                while (y + matchLength < GRID_SIZE && board[y][x] == board[y+matchLength][x]) {
                    matchLength++;
                }
                
                // Özel şeker oluştur (4'lü veya 5+)
                if (matchLength >= 4) {
                    int specialX = x;
                    int specialY = y + matchLength/2;
                    int specialType;
                    
                    if (matchLength == 4) {
                        // Dikey 4'lü ise VERTICAL_STRIPED oluştur
                        specialType = VERTICAL_STRIPED;
                    } else {
                        // 5+ şeker ise WRAPPED oluştur
                        specialType = WRAPPED;
                    }
                    CreateSpecialCandy(specialX, specialY, specialType);
                }
                
                // Eşleşenleri işaretle
                for (int i = 0; i < matchLength; i++) {
                    toRemove[y+i][x] = true;
                }
                
                matched = true;
                y += matchLength;
            } else {
                y++;
            }
        }
    }

    // Özel şekerleri aktif et
    for (int y = 0; y < GRID_SIZE; y++) {
        for (int x = 0; x < GRID_SIZE; x++) {
            if (board[y][x] >= HORIZONTAL_STRIPED && toRemove[y][x]) {
                ActivateSpecialCandy(x, y);
                matched = true;
            }
        }
    }

    return matched;
}

void RemoveMatches() {
for (int y = 0; y < GRID_SIZE; y++) {
        for (int x = 0; x < GRID_SIZE; x++) {
            if (toRemove[y][x]) {
                // Normal eşleşme sesi
                PlaySound(matchSound);
                
            }
        }
    }

     for (int y = 0; y < GRID_SIZE; y++) {
        for (int x = 0; x < GRID_SIZE; x++) {
            if (toRemove[y][x]) {
                // Patlama efekti (şeker renginde)
                Vector2 pos = {
                    x * CELL_SIZE + CELL_SIZE/2,
                    y * CELL_SIZE + CELL_SIZE/2
                };
                CreateParticles(pos, candyColors[board[y][x]], 15);
                
                board[y][x] = -1;
            }
        }
    }
    int removedCount = 0;
    
    for (int y = 0; y < GRID_SIZE; y++) {
        for (int x = 0; x < GRID_SIZE; x++) {
            if (toRemove[y][x]) {
                board[y][x] = -1;
                removedCount++;
            }
        }
    }
    
    if (removedCount > 0) {
        score += removedCount * 10;
        
        if (score >= targetScores[currentLevel-1]) {
            PlaySound(levelCompleteSound);
            if (currentLevel == 3) {
                gameState = GAME_WON;
            } else {
                gameState = LEVEL_COMPLETE;
            }
            SaveGame();
            return;
        }
        
        DropCandies();
    } else {
        if (movesLeft <= 0) {
            gameState = GAME_OVER;
            SaveGame();
        }
    }
}

void DropCandies() {
    bool needNewCandies = false;
    
    for (int x = 0; x < GRID_SIZE; x++) {
        int emptyY = GRID_SIZE - 1;
        
        for (int y = GRID_SIZE - 1; y >= 0; y--) {
            if (board[y][x] != -1) {
                if (y != emptyY) {
                    board[emptyY][x] = board[y][x];
                    candyY[emptyY][x] = candyY[y][x];
                    board[y][x] = -1;
                }
                emptyY--;
            }
        }
        
        for (int y = emptyY; y >= 0; y--) {
            board[y][x] = GetRandomValue(0, COLOR_COUNT - 1);
            candyY[y][x] = -(CELL_SIZE * (emptyY - y + 1));
            needNewCandies = true;
        }
    }
    
    if (needNewCandies) {
        isDropping = true;
    } else {
        if (CheckMatches()) {
            showingMatches = true;
            matchDisplayTimer = 0.5f;
        } else {
            EnsureValidMoves();
            
            if (movesLeft <= 0) {
                gameState = GAME_OVER;
                SaveGame();
            }
        }
    }
}

bool UpdateCandyPositions(float delta) {
    bool allReached = true;

    for (int y = 0; y < GRID_SIZE; y++) {
        for (int x = 0; x < GRID_SIZE; x++) {
            float targetY = y * CELL_SIZE;
            if (candyY[y][x] < targetY) {
                candyY[y][x] += FALL_SPEED * delta;
                if (candyY[y][x] > targetY)
                    candyY[y][x] = targetY;
                allReached = false;
            }
        }
    }

    return allReached;
}

void UpdateGame(float delta) {
    // Zaman modu kontrolü
    if (timedMode) {
        timeLeft -= delta;
        if (timeLeft <= 0.0f) {
            timeLeft = 0.0f;
            gameState = GAME_OVER;
            SaveGame();
        }
    }

    // Eşleşme gösterim süresi
    if (showingMatches) {
        matchDisplayTimer -= delta;
        if (matchDisplayTimer <= 0.0f) {
            showingMatches = false;
            RemoveMatches();
            SaveGame();
        }
        return;
    }

    // Kayma animasyonu kontrolü
    if (swapAnimation.isSwapping) {
        bool stillAnimating = UpdateSwapAnimation(delta);
        if (!stillAnimating && !CheckMatches()) {
            // Eşleşme yoksa ve animasyon bittiyse
            EnsureValidMoves();
            
            if (movesLeft <= 0) {
                gameState = GAME_OVER;
                SaveGame();
            }
        }
        return;
    }

    // Şekerlerin düşme animasyonu
    if (isDropping) {
        bool allReached = UpdateCandyPositions(delta);
        
        if (allReached) {
            isDropping = false;
            SaveGame();
            
            if (CheckMatches()) {
                showingMatches = true;
                matchDisplayTimer = 0.5f;
            } else {
                EnsureValidMoves();
                
                if (movesLeft <= 0) {
                    gameState = GAME_OVER;
                    SaveGame();
                }
            }
        }
        return;
    }

    // Oyun tahtasında geçerli hamle kontrolü
    if (!isDropping && !showingMatches && !swapAnimation.isSwapping) {
        EnsureValidMoves();
        
        if (movesLeft <= 0) {
            gameState = GAME_OVER;
            SaveGame();
        }
    }
}

bool IsAdjacent(int x1, int y1, int x2, int y2) {
    return (abs(x1 - x2) == 1 && y1 == y2 || (abs(y1 - y2) == 1 && x1 == x2));
}

void SaveGame() {
    FILE *file = fopen("savegame.dat", "wb");
    if (file) {
        fwrite(&gameState, sizeof(GameState), 1, file);
        fwrite(&currentLevel, sizeof(int), 1, file);
        fwrite(&score, sizeof(int), 1, file);
        fwrite(&movesLeft, sizeof(int), 1, file);
        fwrite(&isDropping, sizeof(bool), 1, file);
        fwrite(&showingMatches, sizeof(bool), 1, file);
        fwrite(&matchDisplayTimer, sizeof(float), 1, file);
        fwrite(&timedMode, sizeof(bool), 1, file);
        fwrite(&timeLeft, sizeof(float), 1, file);
        fwrite(board, sizeof(int), GRID_SIZE * GRID_SIZE, file);
        fwrite(toRemove, sizeof(bool), GRID_SIZE * GRID_SIZE, file);
        fwrite(candyY, sizeof(float), GRID_SIZE * GRID_SIZE, file);
        fclose(file);
        fwrite(&unlockedLevel, sizeof(int), 1, file);

    }
}

void LoadGame() {
    FILE *file = fopen("savegame.dat", "rb");
    if (file) {
        fread(&gameState, sizeof(GameState), 1, file);
        fread(&currentLevel, sizeof(int), 1, file);
        fread(&score, sizeof(int), 1, file);
        fread(&movesLeft, sizeof(int), 1, file);
        fread(&isDropping, sizeof(bool), 1, file);
        fread(&showingMatches, sizeof(bool), 1, file);
        fread(&matchDisplayTimer, sizeof(float), 1, file);
        fread(&timedMode, sizeof(bool), 1, file);
        fread(&timeLeft, sizeof(float), 1, file);
        fread(board, sizeof(int), GRID_SIZE * GRID_SIZE, file);
        fread(toRemove, sizeof(bool), GRID_SIZE * GRID_SIZE, file);
        fread(candyY, sizeof(float), GRID_SIZE * GRID_SIZE, file);
        fclose(file);
        fread(&unlockedLevel, sizeof(int), 1, file);
        selectedX = -1;
        selectedY = -1;
    }
}

void InitMenu() {
    int buttonWidth = 200;
    int buttonHeight = 50;
    int centerX = GetScreenWidth()/2 - buttonWidth/2;
    
    newGameButton = (Button){
        .rect = {centerX, 200, buttonWidth, buttonHeight},
        .color = GREEN,
        .text = "YENI OYUN"
    };
    
    continueButton = (Button){
        .rect = {centerX, 270, buttonWidth, buttonHeight},
        .color = BLUE,
        .text = "DEVAM ET"
    };
    
    exitButton = (Button){
        .rect = {centerX, 350, buttonWidth, buttonHeight},
        .color = RED,
        .text = "CIKIS"
    };

    timedModeButton = (Button){
        .rect = {centerX, 455, buttonWidth, buttonHeight},
        .color = PURPLE,
        .text = timedMode ? "NORMAL MOD" : "ZAMAN MODU"
    };

    menuButton = (Button){
        .rect = {10, GetScreenHeight() - 50, 100, 40},
        .color = BLUE,
        .text = "MENU"
    };

     menuBackground = LoadTexture("background.png");
    if (menuBackground.id == 0) {
        TraceLog(LOG_ERROR, "HATA: background.png bulunamadi! Dosya yolu: %s", GetWorkingDirectory());
    }
   
}

void InitLevelCompleteScreen() {
    int buttonWidth = 200;
    int buttonHeight = 50;
    int centerX = GetScreenWidth()/2 - buttonWidth/2;
    
    continueButton = (Button){
        .rect = {centerX, 300, buttonWidth, buttonHeight},
        .color = GREEN,
        .text = "DEVAM"
    };
    
    exitButton = (Button){
        .rect = {centerX, 380, buttonWidth, buttonHeight},
        .color = RED,
        .text = "CIKIS"
    };
    levelCompleteBackground = LoadTexture("background.png");

}

void DrawMenu() {
    if (menuBackground.id != 0) {
        DrawTexture(menuBackground, 0, 0, WHITE); // Saydamlık için WHITE şart!
    } else {
        ClearBackground(BLACK); // Resim yoksa siyah
    }

    // 2. YARI SAYDAM KATMAN (butonlar okunabilsin diye)
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.3f));

    // 3. MENÜ İÇERİĞİ (orijinal kodunuz)
    DrawText("CANDY CRUSH", GetScreenWidth()/2 - MeasureText("CANDY CRUSH", 50)/2, 100, 50, GOLD);
    
    DrawText("CANDY CRUSH", GetScreenWidth()/2 - MeasureText("CANDY CRUSH", 50)/2, 100, 50, GOLD);
    
    DrawRectangleRec(newGameButton.rect, newGameButton.color);
    DrawRectangleLinesEx(newGameButton.rect, 2, WHITE);
    DrawText(newGameButton.text, 
             newGameButton.rect.x + newGameButton.rect.width/2 - MeasureText(newGameButton.text, 20)/2,
             newGameButton.rect.y + newGameButton.rect.height/2 - 10, 
             20, WHITE);
    
    if (gameInProgress) {
        DrawRectangleRec(continueButton.rect, continueButton.color);
        DrawRectangleLinesEx(continueButton.rect, 2, WHITE);
        DrawText(continueButton.text, 
                 continueButton.rect.x + continueButton.rect.width/2 - MeasureText(continueButton.text, 20)/2,
                 continueButton.rect.y + continueButton.rect.height/2 - 10, 
                 20, WHITE);
    }

    DrawRectangleRec(exitButton.rect, exitButton.color);
    DrawRectangleLinesEx(exitButton.rect, 2, WHITE);
    DrawText(exitButton.text, 
             exitButton.rect.x + exitButton.rect.width/2 - MeasureText(exitButton.text, 20)/2,
             exitButton.rect.y + exitButton.rect.height/2 - 10, 
             20, WHITE);
             
    DrawRectangleRec(timedModeButton.rect, timedModeButton.color);
    DrawRectangleLinesEx(timedModeButton.rect, 2, WHITE);
    DrawText(timedModeButton.text, 
             timedModeButton.rect.x + timedModeButton.rect.width/2 - MeasureText(timedModeButton.text, 20)/2,
             timedModeButton.rect.y + timedModeButton.rect.height/2 - 10, 
             20, WHITE);
}

void DrawLevelCompleteScreen() {
    if (levelCompleteBackground.id != 0) {
    DrawTexture(levelCompleteBackground, 0, 0, WHITE);
        } else {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){30, 30, 60, 230});
        }

    // Arka planı koyulaştır
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){30, 30, 60, 230});

    // Başlık
    char levelText[50];
    sprintf(levelText, "SEVIYE %d TAMAMLANDI!", currentLevel);
    DrawText(levelText, GetScreenWidth()/2 - MeasureText(levelText, 48)/2, 100, 48, GOLD);

    // Skor
    char scoreText[50];
    sprintf(scoreText, "Puan: %d", score);
    DrawText(scoreText, GetScreenWidth()/2 - MeasureText(scoreText, 28)/2, 180, 28, WHITE);

    // Devam butonu
    if (currentLevel < 3) {
        DrawRectangleRec(continueButton.rect, continueButton.color);
        DrawRectangleLinesEx(continueButton.rect, 2, WHITE);
        DrawText(continueButton.text,
                continueButton.rect.x + continueButton.rect.width / 2 - MeasureText(continueButton.text, 22) / 2,
                continueButton.rect.y + continueButton.rect.height / 2 - 12,
                22, WHITE);
    }

    // Çıkış butonu
    DrawRectangleRec(exitButton.rect, exitButton.color);
    DrawRectangleLinesEx(exitButton.rect, 2, WHITE);
    DrawText(exitButton.text,
            exitButton.rect.x + exitButton.rect.width / 2 - MeasureText(exitButton.text, 22) / 2,
            exitButton.rect.y + exitButton.rect.height / 2 - 12,
            22, WHITE);

    // Kutlama animasyonu (isteğe bağlı)
    DrawText("TEBRIKLER!", GetScreenWidth()/2 - MeasureText("TEBRIKLER!", 40)/2, 250, 40, YELLOW);

    if (frameCount % 5 == 0) {
    Vector2 pos = {GetRandomValue(100, SCREEN_WIDTH - 100), GetRandomValue(100, SCREEN_HEIGHT - 100)};
    Color c = (Color){ GetRandomValue(200, 255), GetRandomValue(200, 255), GetRandomValue(100, 255), 255 };
    CreateParticles(pos, c, 5);
}
    DrawRectangleRec(exitButton.rect, exitButton.color);
    DrawRectangleLinesEx(exitButton.rect, 2, WHITE);
    DrawText(exitButton.text, 
             exitButton.rect.x + exitButton.rect.width/2 - MeasureText(exitButton.text, 20)/2,
             exitButton.rect.y + exitButton.rect.height/2 - 10, 
             20, WHITE);

}
void DrawGameWonScreen() {
    if (gameWonBackground.id != 0) {
    DrawTexture(gameWonBackground, 0, 0, WHITE);
        } else {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 10, 40, 240});
        }

    // Arka planı koyu ve saydam yap
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 10, 40, 240});

    // Başlık
    DrawText("🎉 OYUNU KAZANDINIZ! 🎉", GetScreenWidth()/2 - MeasureText("🎉 OYUNU KAZANDINIZ! 🎉", 40)/2, 120, 40, GOLD);

    // Skor
    char scoreText[50];
    sprintf(scoreText, "Toplam Puan: %d", score);
    DrawText(scoreText, GetScreenWidth()/2 - MeasureText(scoreText, 28)/2, 190, 28, WHITE);

    // Çıkış butonu
    DrawRectangleRec(exitButton.rect, exitButton.color);
    DrawRectangleLinesEx(exitButton.rect, 2, WHITE);
    DrawText(exitButton.text,
            exitButton.rect.x + exitButton.rect.width / 2 - MeasureText(exitButton.text, 22) / 2,
            exitButton.rect.y + exitButton.rect.height / 2 - 12,
            22, WHITE);

    // Kapanış mesajı
    DrawText("Tüm seviyeleri tamamladin!", GetScreenWidth()/2 - MeasureText("Tüm seviyeleri tamamladin!", 24)/2, 250, 24, SKYBLUE);

    if (frameCount % 5 == 0) {
    Vector2 pos = {GetRandomValue(100, SCREEN_WIDTH - 100), GetRandomValue(100, SCREEN_HEIGHT - 100)};
    Color c = (Color){ GetRandomValue(200, 255), GetRandomValue(200, 255), GetRandomValue(100, 255), 255 };
    CreateParticles(pos, c, 5);
}

}


void UpdateMenu() {
    Vector2 mousePos = GetMousePosition();
    
    if (CheckCollisionPointRec(mousePos, newGameButton.rect)) {
        newGameButton.color = LIME;
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            InitLevelSelectScreen();         // ← yeni ekranı hazırla
            gameState = LEVEL_SELECT;        // ← bu ekrana geç
        }

    } else {
        newGameButton.color = GREEN;
    }
    
    if (gameInProgress) {
        if (CheckCollisionPointRec(mousePos, continueButton.rect)) {
            continueButton.color = LIME;
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlaySound(buttonClickSound);
                LoadGame();
                if (showingMatches) {
                    matchDisplayTimer = 0.5f;
                } else if (isDropping) {
                    UpdateCandyPositions(0.016f);
                } else if (CheckMatches()) {
                    showingMatches = true;
                    matchDisplayTimer = 0.5f;
                }
            }
        } else {
            continueButton.color = BLUE;
        }
    }
    
    if (CheckCollisionPointRec(mousePos, exitButton.rect)) {
        exitButton.color = PINK;
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            CloseWindow();
        }
    } else {
        exitButton.color = RED;
    }
    
    if (CheckCollisionPointRec(mousePos, timedModeButton.rect)) {
        timedModeButton.color = VIOLET;
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            timedMode = !timedMode;
            timedModeButton.text = timedMode ? "NORMAL MOD" : "ZAMAN MODU";
        }
    } else {
        timedModeButton.color = PURPLE;
    }
}

void UpdateLevelCompleteScreen() {
    Vector2 mousePos = GetMousePosition();
    
    if (currentLevel < 3) {
        if (CheckCollisionPointRec(mousePos, continueButton.rect)) {
            continueButton.color = LIME;
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlaySound(buttonClickSound);
                currentLevel++;
                StartLevel(currentLevel);
            }
        } else {
            continueButton.color = GREEN;
        }
    }
    
    if (CheckCollisionPointRec(mousePos, exitButton.rect)) {
        exitButton.color = PINK;
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            gameState = MENU;
        }
    } else {
        exitButton.color = RED;
    }
}

void UpdateGameWonScreen() {
    Vector2 mousePos = GetMousePosition();
    
    if (CheckCollisionPointRec(mousePos, exitButton.rect)) {
        exitButton.color = PINK;
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            PlaySound(buttonClickSound);
            gameState = MENU;
            gameInProgress = false;
        }
    } else {
        exitButton.color = RED;
    }
}

void StartLevel(int level) {
    if (gameState == LEVEL_1 || gameState == LEVEL_2 || gameState == LEVEL_3) {
    // Oyun hali hazırda oynanıyorsa tekrar başlatmayı engelle
    return;
}

    currentLevel = level;
    score = 0;
    movesLeft = MAX_MOVES;
    selectedX = -1;
    selectedY = -1;
    isDropping = false;
    showingMatches = false;
    matchDisplayTimer = 0.0f;
    if (timedMode) timeLeft = 60.0f;

    InitBoard();

    // Seviye durumunu ayarla
    gameState = (GameState)(LEVEL_1 + (level - 1));
    gameInProgress = true;

    // Kilit açma mantığı: önceki seviye tamamlandıysa bir sonrakini aç
    if (unlockedLevel < level) {
        unlockedLevel = level;
    }

    SaveGame();
}


void DrawGame() {
    // Arka plan
    if (menuBackground.id != 0) {
        DrawTexture(menuBackground, 0, 0, WHITE); 
    } else {
        ClearBackground(BLACK); 
    }
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.3f));

    // Şekerleri çiz (detaylarıyla birlikte)
    for (int y = 0; y < GRID_SIZE; y++) {
        for (int x = 0; x < GRID_SIZE; x++) {
            if (board[y][x] == -1) continue;

            Color c = board[y][x] < COLOR_COUNT ? candyColors[board[y][x]] : WHITE;
            float cx = x * CELL_SIZE + CELL_SIZE / 2;
            float cy = candyY[y][x] + CELL_SIZE / 2;
            float radius = (CELL_SIZE - CELL_PADDING) / 2;

            // Animasyonlu şekerler
            if (swapAnimation.isSwapping) {
                if (x == swapAnimation.x1 && y == swapAnimation.y1) {
                    float targetX = swapAnimation.x2 * CELL_SIZE + CELL_SIZE / 2;
                    float targetY = swapAnimation.y2 * CELL_SIZE + CELL_SIZE / 2;
                    cx = cx + (targetX - cx) * swapAnimation.progress;
                    cy = cy + (targetY - cy) * swapAnimation.progress;
                } else if (x == swapAnimation.x2 && y == swapAnimation.y2) {
                    float targetX = swapAnimation.x1 * CELL_SIZE + CELL_SIZE / 2;
                    float targetY = swapAnimation.y1 * CELL_SIZE + CELL_SIZE / 2;
                    cx = cx + (targetX - cx) * swapAnimation.progress;
                    cy = cy + (targetY - cy) * swapAnimation.progress;
                }
            }

            // Özel şekerleri çiz
            switch(board[y][x]) {
                case HORIZONTAL_STRIPED:
                    DrawCircle(cx, cy, radius, c);
                    DrawRectangle(cx - radius + 5, cy - 5, radius * 2 - 10, 10, WHITE);
                    break;
                    
                case VERTICAL_STRIPED:
                    DrawCircle(cx, cy, radius, c);
                    DrawRectangle(cx - 5, cy - radius + 5, 10, radius * 2 - 10, WHITE);
                    break;
                    
                case WRAPPED:
                    DrawCircle(cx, cy, radius, c);
                    DrawCircleLines(cx, cy, radius - 5, WHITE);
                    DrawCircleLines(cx, cy, radius - 15, WHITE);
                    break;
                    
                default: // Normal şekerler
                    DrawCircle(cx, cy, radius, c);
                    
                    // Normal şeker detayları 
                    switch(board[y][x]) {
                        case 0: // Kırmızı
                            DrawCircle(cx - radius/3, cy - radius/3, radius/4, (Color){255, 150, 150, 255});
                            DrawCircle(cx + radius/3, cy + radius/3, radius/4, (Color){255, 200, 200, 255});
                            break;
                        case 1: // Yeşil
                            DrawRectangleRounded((Rectangle){cx - radius/2, cy - radius/2, radius, radius}, 0.5f, 8, (Color){150, 255, 150, 200});
                            break;
                        case 2: // Mavi
                            DrawPoly((Vector2){cx, cy}, 6, radius/2, 0, (Color){200, 200, 255, 255});
                            DrawPoly((Vector2){cx, cy}, 6, radius/1.5f, 30, (Color){150, 150, 255, 200});
                            break;
                        case 3: // Turuncu
                            DrawCircleGradient(cx, cy, radius, (Color){255, 200, 100, 255}, (Color){255, 150, 50, 255});
                            DrawCircle(cx, cy, radius/2, (Color){255, 180, 80, 200});
                            break;
                        case 4: // Mor
                            DrawRing((Vector2){cx, cy}, radius/2, radius, 0, 360, 36, (Color){200, 100, 200, 255});
                            DrawCircle(cx, cy, radius/3, (Color){150, 50, 150, 255});
                            break;
                        case 5: // Açık mavi
                            DrawCircleSector((Vector2){cx, cy}, radius, 45, 135, 36, (Color){200, 230, 255, 255});
                            DrawCircleSector((Vector2){cx, cy}, radius, 225, 315, 36, (Color){150, 200, 255, 255});
                            break;
                    }
            }
            
            DrawCircleLines(cx, cy, radius, (Color){255, 255, 255, 100});
        }
    }

    // Eşleşen şekerleri vurgula
    if (showingMatches) {
        for (int y = 0; y < GRID_SIZE; y++) {
            for (int x = 0; x < GRID_SIZE; x++) {
                if (toRemove[y][x]) {
                    float cx = x * CELL_SIZE + CELL_SIZE / 2;
                    float cy = candyY[y][x] + CELL_SIZE / 2;
                    float radius = (CELL_SIZE - CELL_PADDING) / 2;
                    
                    DrawRing((Vector2){cx, cy}, radius-2, radius+2, 0, 360, 36, YELLOW);
                    DrawCircle(cx, cy, radius, Fade(WHITE, 0.3f));
                }
            }
        }
    }

    // Seçili şekeri vurgula
    if (selectedX != -1 && selectedY != -1 && !swapAnimation.isSwapping) {
        float cx = selectedX * CELL_SIZE + CELL_SIZE / 2;
        float cy = selectedY * CELL_SIZE + CELL_SIZE / 2;
        float radius = (CELL_SIZE - CELL_PADDING) / 2;
        
        DrawRing((Vector2){cx, cy}, radius-2, radius+2, 0, 360, 36, WHITE);
    }

    // Yeni UI'ı çiz
    DrawGameUI();

    // Oyun bitti ekranı
    if (gameState == GAME_OVER) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f));
        DrawText("OYUN BITTI!", 
                GetScreenWidth()/2 - MeasureText("OYUN BITTI!", 40)/2, 
                GetScreenHeight()/2 - 50, 40, RED);
        
        DrawText("Menuye donmek icin M'ye basin", 
                GetScreenWidth()/2 - MeasureText("Menuye donmek icin M'ye basin", 20)/2, 
                GetScreenHeight()/2 + 10, 20, WHITE);
    }

    // Partikülleri çiz
    DrawParticles();
}

int main() {
    SetRandomSeed(time(NULL));
    // Pencere yüksekliğine UI paneli için yer ekliyoruz
    InitWindow(GRID_SIZE * CELL_SIZE, GRID_SIZE * CELL_SIZE + UI_PANEL_HEIGHT, "Candy Crush");
    SetRandomSeed(time(NULL));
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Candy Crush");
    SetTargetFPS(60);
    gameWonBackground = LoadTexture("background.png");

    // Oyun başlatma
    InitMenu();
    InitLevelCompleteScreen();
    InitParticles();
    InitAudioDevice();

      // Ses efektlerini yükle
    matchSound = LoadSound("sounds/normal.mp3");
    buttonClickSound = LoadSound("sounds/buton.mp3");
    levelCompleteSound = LoadSound("sounds/yeniseviye.mp3");
    stripedSound = LoadSound("sounds/stripped.mp3");
    wrappedSound = LoadSound("sounds/bomba.mp3");
    bgMusic = LoadMusicStream("sounds/arkaplan.mp3");
    
    // Müzik ayarları
    SetMusicVolume(bgMusic, 0.5f); // Ses seviyesini %50 yap
    PlayMusicStream(bgMusic); // Müziği çalmaya başla

    // Oyun döngüsü
    while (!WindowShouldClose()) {
        frameCount++;

        UpdateMusicStream(bgMusic);
        if (GetMusicTimePlayed(bgMusic) >= GetMusicTimeLength(bgMusic)) {
                StopMusicStream(bgMusic);
                PlayMusicStream(bgMusic);
            }

        float delta = GetFrameTime();
        UpdateParticles(delta);

        switch (gameState) {
            case MENU:
                UpdateMenu();
                break;
            case LEVEL_SELECT:
                UpdateLevelSelectScreen();
                break;
                
            case LEVEL_1:
            case LEVEL_2:
            case LEVEL_3:
                // Animasyon veya özel durumlar yoksa kullanıcı girişini kontrol et
                if (!isDropping && !showingMatches && !swapAnimation.isSwapping) {
                    Vector2 mousePos = GetMousePosition();
                    
                    // Menü butonu kontrolü
                    if (CheckCollisionPointRec(mousePos, menuButton.rect) && 
                        IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        PlaySound(buttonClickSound);
                        gameState = MENU;
                        break;
                    }
                    
                    // Şeker seçimi
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        PlaySound(buttonClickSound);
                        int x = GetMouseX() / CELL_SIZE;
                        int y = GetMouseY() / CELL_SIZE;

                        if (x >= 0 && x < GRID_SIZE && y >= 0 && y < GRID_SIZE) {
                            if (selectedX == -1 && selectedY == -1) {
                                // İlk seçim
                                selectedX = x;
                                selectedY = y;
                            } else {
                                // İkinci seçim - komşu mu kontrol et
                                if (IsAdjacent(x, y, selectedX, selectedY)) {
                                    // Kayma animasyonunu başlat
                                    StartSwapAnimation(selectedX, selectedY, x, y);
                                    selectedX = -1;
                                    selectedY = -1;
                                } else {
                                    // Yeni seçim yap
                                    selectedX = x;
                                    selectedY = y;
                                }
                            }
                        }
                    }
                }

                // Klavye kontrolü
                if (IsKeyPressed(KEY_M)) {
                   
                    gameState = MENU;
                }

                UpdateGame(delta);
                break;
                
            case LEVEL_COMPLETE:
                UpdateLevelCompleteScreen();
                break;
                
            case GAME_WON:
                UpdateGameWonScreen();
                break;
                
            case GAME_OVER:
                if (IsKeyPressed(KEY_M)) {
                   
                    gameState = MENU;
                }
                break;
        }

        // Çizim işlemleri
        BeginDrawing();
        
        switch (gameState) {
            case MENU: 
                DrawMenu(); 
                break;
            case LEVEL_SELECT:
                DrawLevelSelectScreen();
                break;
            case LEVEL_1:
            case LEVEL_2:
            case LEVEL_3:
            case GAME_OVER: 
                DrawGame(); 
                break;
            case LEVEL_COMPLETE: 
                DrawLevelCompleteScreen(); 
                break;
            case GAME_WON: 
                DrawGameWonScreen(); 
                break;
        }
        
        DrawParticles();
        EndDrawing();
    }

    // Kaynakları temizle
    UnloadTexture(menuBackground);
    UnloadTexture(menuBackground);
    UnloadTexture(scoreIcon);
    UnloadTexture(movesIcon);
    UnloadSound(matchSound);
    UnloadSound(buttonClickSound);
    UnloadSound(levelCompleteSound);
    UnloadSound(stripedSound);
    UnloadSound(wrappedSound);
    UnloadMusicStream(bgMusic);
    CloseAudioDevice();
    UnloadTexture(levelSelectBackground);
    UnloadTexture(lockIcon);
    UnloadTexture(levelCompleteBackground);
    CloseWindow();
    return 0;
}