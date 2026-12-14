#include "raylib.h"

int main(){
    InitWindow(800, 600, "World Generation");
    
    Camera3D camera = { 0 };
    camera.position = {0.0f, 10.0f, 10.0f};
    camera.target = { 0.0f, 0.0f, 0.0f}; 
    camera.up = { 0.0f, 1.0f, 0.0f};  
    camera.fovy = 45.0f;                      
    camera.projection = CAMERA_PERSPECTIVE;    
    
    Vector3 cubePos = {0.0f, 0.0f, 0.0f};
    DisableCursor();

    SetTargetFPS(60);

    while(WindowShouldClose() == false){
        UpdateCamera(&camera, CAMERA_FREE);

        BeginDrawing();
        ClearBackground(WHITE);

            BeginMode3D(camera);

            DrawCube(cubePos, 3.0f, 3.0f, 3.0f, RED);

            DrawGrid(10, 1.0f);
            EndMode3D();

        EndDrawing();
    }
    CloseWindow();
}