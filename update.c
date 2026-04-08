#include "raylib.h"
#include <math.h>
#include <stdlib.h>

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600

#define GRAVITY_INIT 900.0f
#define MAX_JUMP_POWER 800.0f
#define JUMP_CHARGE_RATE 800.0f
#define PLAYER_WIDTH 30
#define PLAYER_HEIGHT 40
#define PLATFORM_COUNT 15
#define MOVE_SPEED_INIT 300.0f
#define FALL_RECOVER_TIME 3.0f
#define EVENT_DISPLAY_TIME 2.0f // Show event message for 2 seconds


// ---------------- Game States ----------------
typedef enum {
   STATE_MENU,
   STATE_GAMEPLAY,
   STATE_PAUSE,
   STATE_SETTINGS
} GameState;

// ---------------- Structs ----------------

// Animation data structure — stores info for each animation
typedef struct {
    Texture2D *frames;     // pointer to array of textures (frames)
    int frameCount;        // number of frames
    int currentFrame;      // current frame index
    float frameTime;       // time between frame switches
    float timer;           // timer for frame updates
} Animation;

// Player structure with animation states
typedef struct {
    Vector2 pos;           // position
    Vector2 vel;           // velocity
    bool onGround;         // is player standing on a platform?
    float jumpPower;       // how strong the jump will be
    float highestY;        // highest Y reached (for score)
    int score;             // player score

    // Animation system
    Animation idleAnim;    // idle animation (e.g. 2 frames)
    Animation fallAnim;    // falling animation (3 frames)
    Animation chargeAnim;  // charging jump animation (3 frames)
    Animation jumpAnim;    // jumping animation (1 frame)
    Animation *currentAnim;// pointer to currently active animation
} Player;

typedef struct {
   Rectangle rect;
} Platform;


// ---------------- Helper: Button ----------------
bool Button(Rectangle rect, const char *text)
{
   Vector2 mouse = GetMousePosition();
   bool hovered = CheckCollisionPointRec(mouse, rect);
   bool clicked = (hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON));

   // Button colors
   Color normalColor = GRAY;
   Color hoverColor = (Color){0, 121, 241, 255}; // Raylib BLUE
   Color clickColor = (Color){0, 82, 164, 255};  // Darker blue when clicked

   Color currentColor = normalColor;
   if (hovered) currentColor = hoverColor;
   if (hovered && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) currentColor = clickColor;

   // Draw with rounded edges
   DrawRectangleRounded(rect, 0.3f, 10, currentColor);

   // Shadow effect for depth
   DrawRectangleRoundedLines((Rectangle){rect.x + 2, rect.y + 2, rect.width, rect.height}, 0.3f, 10, Fade(BLACK, 0.2f));

   // Text centering
   int fontSize = 20;
   int textWidth = MeasureText(text, fontSize);
   DrawText(text, rect.x + rect.width/2 - textWidth/2, rect.y + rect.height/2 - fontSize/2, fontSize, RAYWHITE);

   return clicked;
}

// ---------------- Random Event ----------------
const char* TriggerRandomEvent(float *gravity, float *moveSpeed)
{
   int event = GetRandomValue(0, 2);
   switch (event)
   {
       case 0:
           *gravity -= 100.0f;
           if (*gravity < 300.0f) *gravity = 300.0f;
           return "Gravity lowered!";
       case 1:
           *gravity += 100.0f;
           if (*gravity > 1500.0f) *gravity = 1500.0f;
           return "Gravity increased!";
       case 2:
           *moveSpeed += 50.0f;
           if (*moveSpeed > 500.0f) *moveSpeed = 500.0f;
           return "Speed boosted!";
   }
   return "";
}

// ===============================================================
// MAIN
// ===============================================================
int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Skybound");
    Image icon = LoadImage("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/icon.png");
    SetWindowIcon(icon);
    UnloadImage(icon);

    InitAudioDevice();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    // --- Textures ---
    Texture2D menuBackground = LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/menubglast.png");
    Texture2D settingsBackground = LoadTexture("assets/settings_bg.jpg");
    Texture2D pauseBackground = LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/menubglast.png");
    Texture2D ingameBackground = LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/ingamebg.png");
    Texture2D platformTexture = LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/platform.png");

    // ---------------- Variables ----------------
    Camera2D camera = {0};
    camera.zoom = 1.0f;

    Player player = {0};
    player.pos = (Vector2){SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT - 60};
    player.vel = (Vector2){0, 0};
    player.highestY = player.pos.y;
    player.onGround = false;
    player.jumpPower = 0;
    player.score = 0;

    // 🔹 Load animation frames (arrays need to have scope within main so we can unload later)
    Texture2D idleFrames[2] = {
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/idle1.png"),
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/idle2.png")
    };
    Texture2D fallFrames[3] = {
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/fall1.png"),
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/fall2.png"),
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/fall3.png")
    };
    Texture2D chargeFrames[3] = {
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/charge1.png"),
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/charge2.png"),
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/charge3.png")
    };
    Texture2D jumpFrames[1] = {
        LoadTexture("C:/raylib/raylib/projects/VSCode/JAZZPHER/raylib_project/raylib_project/GAME_DEV/assets/character/jump.png")
    };

    // Assign to player animations (point to the arrays above)
    player.idleAnim = (Animation){ idleFrames, 2, 0, 0.25f, 0.0f };
    player.fallAnim = (Animation){ fallFrames, 3, 0, 0.75f, 0.0f };
    player.chargeAnim = (Animation){ chargeFrames, 3, 0, 1.00f, 0.0f };
    player.jumpAnim = (Animation){ jumpFrames, 1, 0, 0.3f, 0.0f };
    player.currentAnim = &player.idleAnim;

    Platform platforms[PLATFORM_COUNT];
    platforms[0].rect = (Rectangle){SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT - 20, 200, 20};
    for (int i = 1; i < PLATFORM_COUNT; i++)
    {
        platforms[i].rect.width = 120;
        platforms[i].rect.height = 20;
        platforms[i].rect.x = GetRandomValue(100, SCREEN_WIDTH - 200);
        platforms[i].rect.y = SCREEN_HEIGHT - 120 - i * 100;
    }

    int highScore = 0;
    bool gameOver = false;
    float fallTimer = 0.0f;

    float GRAVITY = GRAVITY_INIT;
    float MOVE_SPEED = MOVE_SPEED_INIT;
    int nextEventScore = 500;
    const char* eventMessage = "";
    float eventTimer = 0.0f;

    // --- Menus ---
    GameState currentState = STATE_MENU;
    GameState previousState = STATE_MENU;
    float masterVolume = 0.5f;
    SetMasterVolume(masterVolume);

    // ===============================================================
    // GAME LOOP
    // ===============================================================
    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (currentState)
        {
            // -------------------- MAIN MENU --------------------
        case STATE_MENU:
        {
            // Draw background first
            DrawTextureEx(menuBackground, (Vector2){0, 0}, 0.0f,
                         (float)SCREEN_HEIGHT / menuBackground.height, WHITE);


            const char *title = "Skybound";
            int fontSize = 40;
            int textWidth = MeasureText(title, fontSize);
            DrawText(title, (SCREEN_WIDTH - textWidth) / 2, 100, fontSize, BLUE);

            // Buttons
            if (Button((Rectangle){SCREEN_WIDTH/2 - 80, 200, 160, 50}, "PLAY"))
            {
                // Reset player state
                player.pos = (Vector2){SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT - 60};
                player.vel = (Vector2){0, 0};
                player.onGround = false;
                player.jumpPower = 0;
                player.highestY = player.pos.y;
                player.score = 0;
                player.currentAnim = &player.idleAnim;
                player.idleAnim.currentFrame = player.idleAnim.timer = 0;
                player.fallAnim.currentFrame = player.fallAnim.timer = 0;
                player.chargeAnim.currentFrame = player.chargeAnim.timer = 0;
                player.jumpAnim.currentFrame = player.jumpAnim.timer = 0;

                // Reset gameplay state
                GRAVITY = GRAVITY_INIT;
                MOVE_SPEED = MOVE_SPEED_INIT;
                fallTimer = 0.0f;
                gameOver = false;
                nextEventScore = 500;
                eventTimer = 0.0f;
                eventMessage = "";

                // Reset platforms
                platforms[0].rect = (Rectangle){SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT - 20, 200, 20};
                for (int i = 1; i < PLATFORM_COUNT; i++)
                {
                    platforms[i].rect.width = 120;
                    platforms[i].rect.height = 20;
                    platforms[i].rect.x = GetRandomValue(100, SCREEN_WIDTH - 200);
                    platforms[i].rect.y = SCREEN_HEIGHT - 120 - i * 100;
                }

                // Start gameplay
                currentState = STATE_GAMEPLAY;
            }


            if (Button((Rectangle){SCREEN_WIDTH/2 - 80, 270, 160, 50}, "SETTINGS")) {
                previousState = STATE_MENU;
                currentState = STATE_SETTINGS;
            }

            if (Button((Rectangle){SCREEN_WIDTH/2 - 80, 340, 160, 50}, "EXIT"))
                CloseWindow();
        } break;



        // -------------------- GAMEPLAY --------------------
        case STATE_GAMEPLAY:
        {
            if (gameOver)
            {
                ClearBackground(RAYWHITE);
                DrawText("GAME OVER!", SCREEN_WIDTH / 2 - 120, SCREEN_HEIGHT / 2 - 60, 40, RED);
                DrawText(TextFormat("Score: %d", player.score), SCREEN_WIDTH / 2 - 60, SCREEN_HEIGHT / 2, 24, BLACK);
                DrawText(TextFormat("High Score: %d", highScore), SCREEN_WIDTH / 2 - 80, SCREEN_HEIGHT / 2 + 40, 24, MAROON);
                DrawText("Press [R] to Restart", SCREEN_WIDTH / 2 - 120, SCREEN_HEIGHT / 2 + 90, 22, DARKGRAY);
                DrawText("Press [ESC] for Menu", SCREEN_WIDTH / 2 - 120, SCREEN_HEIGHT / 2 + 120, 22, DARKGRAY);

                if (IsKeyPressed(KEY_R))
                {
                    // Reset everything
                    player.pos = (Vector2){SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT - 60};
                    player.vel = (Vector2){0, 0};
                    player.onGround = false;
                    player.jumpPower = 0;
                    player.highestY = player.pos.y;
                    player.score = 0;
                    fallTimer = 0.0f;
                    GRAVITY = GRAVITY_INIT;
                    MOVE_SPEED = MOVE_SPEED_INIT;
                    nextEventScore = 500;
                    eventTimer = 0.0f;
                    gameOver = false;

                    // Reset platforms
                    platforms[0].rect = (Rectangle){SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT - 20, 200, 20};
                    for (int i = 1; i < PLATFORM_COUNT; i++)
                    {
                        platforms[i].rect.width = 120;
                        platforms[i].rect.height = 20;
                        platforms[i].rect.x = GetRandomValue(100, SCREEN_WIDTH - 200);
                        platforms[i].rect.y = SCREEN_HEIGHT - 120 - i * 100;
                    }
                }

                if (IsKeyPressed(KEY_ESCAPE))
                {
                    gameOver = false;
                    currentState = STATE_MENU;
                }

                break; // stay in gameplay state
            }

            // --- Pause ---
            if (IsKeyPressed(KEY_ESCAPE))
            {
                currentState = STATE_PAUSE;
                break;
            }

            // --- Input ---
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) player.vel.x = -MOVE_SPEED;
            else if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) player.vel.x = MOVE_SPEED;
            else player.vel.x = 0;

            if (player.onGround)
            {
                if (IsKeyDown(KEY_SPACE))
                {
                    player.jumpPower += JUMP_CHARGE_RATE * dt;
                    if (player.jumpPower > MAX_JUMP_POWER) player.jumpPower = MAX_JUMP_POWER;
                }
                if (IsKeyReleased(KEY_SPACE))
                {
                    player.vel.y = -player.jumpPower;
                    player.jumpPower = 0;
                    player.onGround = false;
                }
            }

            // --- Physics ---
            player.vel.y += GRAVITY * dt;
            player.pos.x += player.vel.x * dt;
            player.pos.y += player.vel.y * dt;

            if (player.pos.x < PLAYER_WIDTH / 2) player.pos.x = PLAYER_WIDTH / 2;
            if (player.pos.x > SCREEN_WIDTH - PLAYER_WIDTH / 2) player.pos.x = SCREEN_WIDTH - PLAYER_WIDTH / 2;

            // --- Collision ---
            player.onGround = false;
            Rectangle playerRect = {player.pos.x - PLAYER_WIDTH / 2, player.pos.y - PLAYER_HEIGHT, PLAYER_WIDTH, PLAYER_HEIGHT};
            for (int i = 0; i < PLATFORM_COUNT; i++)
            {
                Rectangle plat = platforms[i].rect;
                if (CheckCollisionRecs(playerRect, plat))
                {
                    if (player.vel.y > 0 && playerRect.y + PLAYER_HEIGHT - 10 < plat.y)
                    {
                        player.pos.y = plat.y;
                        player.vel.y = 0;
                        player.onGround = true;
                    }
                }
            }

            // --- Camera ---
            camera.target = (Vector2){player.pos.x, player.pos.y - 200};
            camera.offset = (Vector2){SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f};

            // --- Infinite Platforms ---
            for (int i = 0; i < PLATFORM_COUNT; i++)
            {
                if (platforms[i].rect.y > player.pos.y + SCREEN_HEIGHT)
                {
                    platforms[i].rect.y -= PLATFORM_COUNT * 100;
                    platforms[i].rect.x = GetRandomValue(100, SCREEN_WIDTH - 200);
                }
            }

            // --- Score ---
            if (player.pos.y < player.highestY)
            {
                player.highestY = player.pos.y;
                player.score = (int)((SCREEN_HEIGHT - player.highestY) / 10);
                if (player.score > highScore) highScore = player.score;
            }

            // --- Random Events ---
            if (player.score >= nextEventScore)
            {
                eventMessage = TriggerRandomEvent(&GRAVITY, &MOVE_SPEED);
                eventTimer = EVENT_DISPLAY_TIME;
                nextEventScore += 500;
            }

            // --- Fall Recovery ---
            bool onAnyPlatform = false;
            for (int i = 0; i < PLATFORM_COUNT; i++)
            {
                Rectangle plat = platforms[i].rect;
                if (player.pos.y + PLAYER_HEIGHT >= plat.y &&
                    player.pos.y + PLAYER_HEIGHT <= plat.y + 10 &&
                    player.pos.x + PLAYER_WIDTH / 2 >= plat.x &&
                    player.pos.x - PLAYER_WIDTH / 2 <= plat.x + plat.width)
                {
                    onAnyPlatform = true;
                    break;
                }
            }

            if (!onAnyPlatform && player.vel.y > 0)
            {
                fallTimer += dt;
                if (fallTimer >= FALL_RECOVER_TIME) gameOver = true;
            }
            else fallTimer = 0.0f;

            // --- Animation state selection (must be inside loop where dt exists) ---
            if (!player.onGround && player.vel.y > 0)                  // falling
                player.currentAnim = &player.fallAnim;
            else if (IsKeyDown(KEY_SPACE) && player.onGround)          // charging jump
                player.currentAnim = &player.chargeAnim;
            else if (!player.onGround && player.vel.y < 0)             // rising (jump)
                player.currentAnim = &player.jumpAnim;
            else                                                       // idle
                player.currentAnim = &player.idleAnim;

            // --- Animate (advance frames) ---
            player.currentAnim->timer += dt;
            if (player.currentAnim->timer >= player.currentAnim->frameTime)
            {
                player.currentAnim->timer = 0.0f;
                player.currentAnim->currentFrame++;
                if (player.currentAnim->currentFrame >= player.currentAnim->frameCount)
                    player.currentAnim->currentFrame = 0;
            }

            // --- Draw gameplay ---
            ClearBackground((Color){135, 206, 235, 255});
            DrawTextureEx(ingameBackground, (Vector2){0, 0}, 0.0f,
                      (float)SCREEN_HEIGHT / ingameBackground.height, WHITE);
            BeginMode2D(camera);
                 // Draw platform textures
                 for (int i = 0; i < PLATFORM_COUNT; i++)
                 {
                     DrawTexturePro(
                         platformTexture,
                         (Rectangle){0, 0, platformTexture.width, platformTexture.height},
                         (Rectangle){platforms[i].rect.x, platforms[i].rect.y, platforms[i].rect.width, platforms[i].rect.height},
                         (Vector2){0, 0}, 0.0f, WHITE
                     );
                 }

            // Draw animated sprite frame (scaled to PLAYER_WIDTH/HEIGHT)
            // 🧍 Draw player sprite (scaled up)
        float scale = 2.0f;  // 🔹 Change this number to make sprite bigger/smaller

        Texture2D currentFrameTex = player.currentAnim->frames[player.currentAnim->currentFrame];
        DrawTexturePro(
        currentFrameTex,
        (Rectangle){0, 0, currentFrameTex.width, currentFrameTex.height}, // Source: full image
        (Rectangle){
            player.pos.x - (PLAYER_WIDTH * scale) / 2,
            player.pos.y - (PLAYER_HEIGHT * scale),
            PLAYER_WIDTH * scale,
            PLAYER_HEIGHT * scale
        }, // Destination: scaled up
        (Vector2){0, 0}, 0.0f, WHITE
        );


            EndMode2D();

            DrawText("A/D or Left/Right arrows to move | Hold SPACE to charge jump", 10, 10, 20, BLACK);
            DrawText(TextFormat("Score: %d", player.score), 10, 40, 22, BLACK);
            DrawText(TextFormat("High Score: %d", highScore), 10, 70, 22, MAROON);
            DrawText(TextFormat("Gravity: %.0f", GRAVITY), 10, 100, 20, DARKGRAY);
            DrawText(TextFormat("Move Speed: %.0f", MOVE_SPEED), 10, 130, 20, DARKGRAY);

            if (player.onGround)
            {
                DrawText("Charging Jump:", 10, 160, 18, BLACK);
                DrawRectangle(150, 162, 200, 15, LIGHTGRAY);
                DrawRectangle(150, 162, (int)(player.jumpPower / MAX_JUMP_POWER * 200), 15, GREEN);
            }

            if (fallTimer > 0 && !gameOver)
            {
                float redAlpha = 255.0f * (fallTimer / FALL_RECOVER_TIME);
                if (redAlpha > 255) redAlpha = 255;
                DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){255, 0, 0, (unsigned char)redAlpha});
                DrawText(TextFormat("Recover! %.1f", FALL_RECOVER_TIME - fallTimer),
                         SCREEN_WIDTH / 2 - 80, SCREEN_HEIGHT / 2 - 20, 30, WHITE);
            }

            if (eventTimer > 0)
            {
                DrawText(eventMessage, SCREEN_WIDTH / 2 - MeasureText(eventMessage, 30)/2, SCREEN_HEIGHT / 2 - 60, 30, YELLOW);
                eventTimer -= dt;
            }

        } break;

        // -------------------- PAUSE --------------------
        case STATE_PAUSE:
        {
            // Background and overlay
            DrawTexture(pauseBackground, 0, 0, WHITE);
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.5f));

            // Title
            DrawText("GAME PAUSED", SCREEN_WIDTH / 2 - MeasureText("GAME PAUSED", 40) / 2, 100, 40, RAYWHITE);

            // Buttons
            if (Button((Rectangle){SCREEN_WIDTH / 2 - 80, 200, 160, 50}, "RESUME"))
                currentState = STATE_GAMEPLAY;

            if (Button((Rectangle){SCREEN_WIDTH / 2 - 80, 270, 160, 50}, "SETTINGS"))
            {
                previousState = STATE_PAUSE;
                currentState = STATE_SETTINGS;
            }

            // Go back to main menu
            if (Button((Rectangle){SCREEN_WIDTH / 2 - 80, 340, 160, 50}, "MAIN MENU"))
            {
                currentState = STATE_MENU;  // Return to main menu
            }

            // Exit game
            if (Button((Rectangle){SCREEN_WIDTH / 2 - 80, 410, 160, 50}, "EXIT"))
            {
                CloseWindow();   // Close the game immediately
                return 0;        // End program
            }
        }
        break;


        // -------------------- SETTINGS --------------------
        case STATE_SETTINGS:
        {
            // Draw background image first
            DrawTexture(settingsBackground, 0, 0, WHITE);

            // Optional: overlay for contrast (dark transparent layer)
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.4f));

            // Title
            DrawText("SETTINGS", SCREEN_WIDTH/2 - MeasureText("SETTINGS", 30)/2, 100, 30, RAYWHITE);

            // Volume label
            DrawText("Master Volume", SCREEN_WIDTH/2 - 120, 180, 20, RAYWHITE);

            // Slider
            Rectangle slider = {SCREEN_WIDTH/2 - 100, 220, 200, 20};
            DrawRectangleRec(slider, Fade(LIGHTGRAY, 0.6f));

            float newVolume = (GetMousePosition().x - slider.x) / slider.width;

            if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), slider))
            {
                if (newVolume < 0) newVolume = 0;
                if (newVolume > 1) newVolume = 1;
                masterVolume = newVolume;
                SetMasterVolume(masterVolume);
            }

            DrawRectangle(slider.x + masterVolume * slider.width - 5, slider.y - 5, 10, 30, RED);
            DrawText(TextFormat("%.0f%%", masterVolume * 100), SCREEN_WIDTH/2 - 20, 250, 20, RAYWHITE);

            // Back button
            if (Button((Rectangle){SCREEN_WIDTH/2 - 80, 320, 160, 50}, "BACK"))
                currentState = previousState;
        }
        break;


        }

        EndDrawing();
    }

    // Unload animation frames
    for (int i = 0; i < 2; i++) UnloadTexture(idleFrames[i]);
    for (int i = 0; i < 3; i++) UnloadTexture(fallFrames[i]);
    for (int i = 0; i < 3; i++) UnloadTexture(chargeFrames[i]);
    UnloadTexture(jumpFrames[0]);

    CloseAudioDevice();
    UnloadTexture(settingsBackground);
    UnloadTexture(menuBackground);
    UnloadTexture(pauseBackground);
    UnloadTexture(ingameBackground);
    UnloadTexture(platformTexture);
    CloseWindow();
    return 0;
}
