#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <cmath>
#include <vector>

struct Building {
    Vector3 pos;
    Vector3 size;
    Color color;
};

// Vytvori BoundingBox (neviditelnou krabici pro kolize) z pozice a velikosti budovy
BoundingBox GetBuildingBox(const Building& b) {
    return {
        { b.pos.x - b.size.x * 0.5f, b.pos.y - b.size.y * 0.5f, b.pos.z - b.size.z * 0.5f },
        { b.pos.x + b.size.x * 0.5f, b.pos.y + b.size.y * 0.5f, b.pos.z + b.size.z * 0.5f }
    };
}

// Zkontroluje, zda objekt na pozici `pos` s polomerem `radius` nenarazi do zadne budovy
bool CheckCollisionWithBuildings(Vector3 pos, float radius, const std::vector<Building>& buildings) {
    for (const auto& b : buildings) {
        if (CheckCollisionBoxSphere(GetBuildingBox(b), pos, radius)) {
            return true;
        }
    }
    return false;
}

int main(void) {
    InitWindow(1280, 720, "GRO 5 v1 - Open World Prototype");
    SetTargetFPS(60);

    // Seznam budov (pozice, velikost, barva)
    std::vector<Building> buildings = {
        { {  22.0f, 10.0f,  22.0f }, { 14.0f, 20.0f, 14.0f }, LIGHTGRAY },
        { { -24.0f, 14.0f,  20.0f }, { 16.0f, 28.0f, 12.0f }, { 180, 120, 80, 255 } },
        { {  25.0f,  8.0f, -24.0f }, { 18.0f, 16.0f, 14.0f }, { 90, 120, 150, 255 } },
        { { -22.0f, 18.0f, -26.0f }, { 14.0f, 36.0f, 14.0f }, { 140, 140, 160, 255 } },
        { {  22.0f,  6.0f,  52.0f }, { 12.0f, 12.0f, 18.0f }, BEIGE },
        { { -22.0f, 11.0f, -58.0f }, { 16.0f, 22.0f, 16.0f }, { 110, 100, 95, 255 } }
    };

    // Hrac (pohyb pesky)
    Vector3 playerPos = { 0.0f, 1.0f, 6.0f };
    float playerAngle = 0.0f;
    bool inCar = false;

    // Auto
    Vector3 carPos = { 4.0f, 0.7f, 0.0f };
    float carAngle = 0.0f;
    float carSpeed = 0.0f;

    // Rezim kamery: 0 = Blizka (3. osoba), 1 = Daleka, 2 = 1. osoba
    int camMode = 0;

    Camera3D camera = { 0 };
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // Prepinani kamery klavesou C
        if (IsKeyPressed(KEY_C)) {
            camMode = (camMode + 1) % 3;
        }

        // Nastupovani / vystupovani z auta (klavesa E)
        if (IsKeyPressed(KEY_E)) {
            if (!inCar && Vector3Distance(playerPos, carPos) < 4.5f) {
                inCar = true;
            } else if (inCar) {
                Vector3 exitPos = { carPos.x - cosf(carAngle) * 2.5f, 1.0f, carPos.z + sinf(carAngle) * 2.5f };
                if (!CheckCollisionWithBuildings(exitPos, 0.6f, buildings)) {
                    inCar = false;
                    playerPos = exitPos;
                }
            }
        }

        if (inCar) {
            // Rizeni auta
            if (IsKeyDown(KEY_W)) carSpeed += 18.0f * dt;
            else if (IsKeyDown(KEY_S)) carSpeed -= 14.0f * dt;
            else carSpeed *= 0.96f;

            carSpeed = Clamp(carSpeed, -10.0f, 28.0f);

            if (fabsf(carSpeed) > 0.2f) {
                float turnDir = (carSpeed > 0) ? 1.0f : -1.0f;
                if (IsKeyDown(KEY_A)) carAngle += 2.2f * dt * turnDir;
                if (IsKeyDown(KEY_D)) carAngle -= 2.2f * dt * turnDir;
            }

            // Vypocet nove pozice auta a kontrola kolize
            Vector3 nextCarPos = carPos;
            nextCarPos.x += sinf(carAngle) * carSpeed * dt;
            nextCarPos.z += cosf(carAngle) * carSpeed * dt;

            if (!CheckCollisionWithBuildings(nextCarPos, 1.8f, buildings)) {
                carPos = nextCarPos;
            } else {
                // Pri narazu do budovy se auto zastavi
                carSpeed = 0.0f;
            }
            playerPos = carPos;

            // Vypocet kamery podle rezimu (v aute)
            if (camMode == 0) {
                Vector3 offset = { sinf(carAngle) * -9.0f, 4.2f, cosf(carAngle) * -9.0f };
                camera.position = Vector3Lerp(camera.position, Vector3Add(carPos, offset), 0.15f);
                camera.target = Vector3Add(carPos, { 0.0f, 1.0f, 0.0f });
            } else if (camMode == 1) {
                Vector3 offset = { sinf(carAngle) * -15.0f, 7.5f, cosf(carAngle) * -15.0f };
                camera.position = Vector3Lerp(camera.position, Vector3Add(carPos, offset), 0.15f);
                camera.target = Vector3Add(carPos, { 0.0f, 1.0f, 0.0f });
            } else {
                Vector3 offset = { sinf(carAngle) * 1.2f, 1.4f, cosf(carAngle) * 1.2f };
                Vector3 lookAhead = { sinf(carAngle) * 15.0f, 1.2f, cosf(carAngle) * 15.0f };
                camera.position = Vector3Add(carPos, offset);
                camera.target = Vector3Add(carPos, lookAhead);
            }
        } else {
            // Chuze pesky
            float moveSpeed = IsKeyDown(KEY_LEFT_SHIFT) ? 10.0f : 5.5f;
            if (IsKeyDown(KEY_A)) playerAngle += 2.8f * dt;
            if (IsKeyDown(KEY_D)) playerAngle -= 2.8f * dt;

            Vector3 nextPlayerPos = playerPos;
            if (IsKeyDown(KEY_W)) {
                nextPlayerPos.x += sinf(playerAngle) * moveSpeed * dt;
                nextPlayerPos.z += cosf(playerAngle) * moveSpeed * dt;
            }
            if (IsKeyDown(KEY_S)) {
                nextPlayerPos.x -= sinf(playerAngle) * moveSpeed * dt * 0.7f;
                nextPlayerPos.z -= cosf(playerAngle) * moveSpeed * dt * 0.7f;
            }

            // Kontrola kolize pro hrace
            if (!CheckCollisionWithBuildings(nextPlayerPos, 0.6f, buildings)) {
                playerPos = nextPlayerPos;
            }

            // Vypocet kamery podle rezimu (pesky)
            if (camMode == 0) {
                Vector3 offset = { sinf(playerAngle) * -6.0f, 3.2f, cosf(playerAngle) * -6.0f };
                camera.position = Vector3Lerp(camera.position, Vector3Add(playerPos, offset), 0.15f);
                camera.target = Vector3Add(playerPos, { 0.0f, 1.2f, 0.0f });
            } else if (camMode == 1) {
                Vector3 offset = { sinf(playerAngle) * -11.0f, 6.0f, cosf(playerAngle) * -11.0f };
                camera.position = Vector3Lerp(camera.position, Vector3Add(playerPos, offset), 0.15f);
                camera.target = Vector3Add(playerPos, { 0.0f, 1.2f, 0.0f });
            } else {
                Vector3 offset = { 0.0f, 0.9f, 0.0f };
                Vector3 lookAhead = { sinf(playerAngle) * 10.0f, 0.8f, cosf(playerAngle) * 10.0f };
                camera.position = Vector3Add(playerPos, offset);
                camera.target = Vector3Add(playerPos, lookAhead);
            }
        }

        BeginDrawing();
            ClearBackground({ 110, 180, 240, 255 });

            BeginMode3D(camera);
                DrawPlane({ 0.0f, 0.0f, 0.0f }, { 300.0f, 300.0f }, { 60, 110, 60, 255 });

                // Silnice (krizovatka)
                DrawCube({ 0.0f, 0.02f, 0.0f }, 12.0f, 0.05f, 240.0f, DARKGRAY);
                DrawCube({ 0.0f, 0.02f, 0.0f }, 240.0f, 0.05f, 12.0f, DARKGRAY);

                // Pruhy na silnici
                for (int i = -100; i <= 100; i += 10) {
                    DrawCube({ 0.0f, 0.05f, (float)i }, 0.3f, 0.02f, 4.0f, YELLOW);
                    DrawCube({ (float)i, 0.05f, 0.0f }, 4.0f, 0.02f, 0.3f, YELLOW);
                }

                // Vykresleni vsech budov ze seznamu
                for (const auto& b : buildings) {
                    DrawCube(b.pos, b.size.x, b.size.y, b.size.z, b.color);
                    DrawCubeWires(b.pos, b.size.x, b.size.y, b.size.z, DARKGRAY);
                }

                // Auto
                rlPushMatrix();
                    rlTranslatef(carPos.x, carPos.y, carPos.z);
                    rlRotatef(carAngle * RAD2DEG, 0.0f, 1.0f, 0.0f);
                    DrawCube({ 0.0f, 0.0f, 0.0f }, 2.2f, 1.0f, 4.4f, RED);
                    DrawCube({ 0.0f, 0.7f, -0.3f }, 1.9f, 0.7f, 2.2f, MAROON);
                    DrawCube({ -0.7f, 0.1f, 2.21f }, 0.4f, 0.2f, 0.05f, YELLOW);
                    DrawCube({ 0.7f, 0.1f, 2.21f }, 0.4f, 0.2f, 0.05f, YELLOW);
                rlPopMatrix();

                // Hrac (skryje se pri pohledu z 1. osoby)
                if (!inCar && camMode != 2) {
                    rlPushMatrix();
                        rlTranslatef(playerPos.x, playerPos.y, playerPos.z);
                        rlRotatef(playerAngle * RAD2DEG, 0.0f, 1.0f, 0.0f);
                        DrawCube({ 0.0f, 0.0f, 0.0f }, 0.7f, 1.4f, 0.4f, BLUE);
                        DrawCube({ 0.0f, 1.0f, 0.0f }, 0.45f, 0.45f, 0.45f, { 240, 200, 170, 255 });
                    rlPopMatrix();
                }
            EndMode3D();

            // HUD a napoveda
            const char* camName = (camMode == 0) ? "Blizka (3. osoba)" : (camMode == 1) ? "Daleka (3. osoba)" : "1. osoba";
            DrawText("GRO 5 v1", 20, 20, 26, BLACK);
            DrawText(inCar ? "V AUTE: W/S plyn, A/D zataceni, E vystoupit, C kamera"
                           : "PESKY: W/S chuze, A/D otaceni, SHIFT beh, E nastoupit, C kamera",
                     20, 52, 18, DARKBLUE);
            DrawText(TextFormat("Kamera: %s", camName), 20, 78, 18, DARKGREEN);

            // Minimapa vlevo dole
            int mapX = 30, mapY = 540, mapSize = 150;
            DrawRectangle(mapX, mapY, mapSize, mapSize, Fade(BLACK, 0.6f));
            DrawRectangleLines(mapX, mapY, mapSize, mapSize, WHITE);
            int cx = mapX + mapSize / 2;
            int cy = mapY + mapSize / 2;
            DrawLine(mapX, cy, mapX + mapSize, cy, GRAY);
            DrawLine(cx, mapY, cx, mapY + mapSize, GRAY);
            DrawCircle(cx + (int)(carPos.x * 0.6f), cy + (int)(carPos.z * 0.6f), 4, RED);
            if (!inCar) DrawCircle(cx + (int)(playerPos.x * 0.6f), cy + (int)(playerPos.z * 0.6f), 3, SKYBLUE);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
