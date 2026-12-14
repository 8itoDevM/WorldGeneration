#include "raylib.h"
#include <cstddef>

#include <filesystem>
#include <iostream>

int main(){
    std::cout << "Working directory: "
              << std::filesystem::current_path() << std::endl;

    const int screenWidth = 800;
    const int screenHeight = 600;

    InitWindow(screenWidth, screenHeight, "World Generation");
    
    Camera3D camera = { 0 };
    camera.position = {0.0f, 10.0f, 10.0f};
    camera.target = { 0.0f, 0.0f, 0.0f}; 
    camera.up = { 0.0f, 1.0f, 0.0f};  
    camera.fovy = 45.0f;                      
    camera.projection = CAMERA_PERSPECTIVE;    

    //Image image = LoadImage("../../resources/heightmap.png");
    Image image = GenImagePerlinNoise(screenWidth, screenHeight, 50, 50, 4.0f);

    Texture2D texture = LoadTextureFromImage(image);    // VRAM

    Mesh mesh = GenMeshHeightmap(image, {50, 5, 50});
    Model model = LoadModelFromMesh(mesh);

    model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;
    Vector3 mapPosition = { -8.0f, 0.0f, -8.0f }; 

    DisableCursor();

    UnloadImage(image);

    SetTargetFPS(60);

    while(WindowShouldClose() == false){
        UpdateCamera(&camera, CAMERA_FREE);

        BeginDrawing();
        ClearBackground(WHITE);

            BeginMode3D(camera);

            DrawModel(model, mapPosition, 1.0f, RED);

            DrawGrid(10, 1.0f);
            EndMode3D();

        EndDrawing();
    }
    UnloadTexture(texture); 
    UnloadModel(model);  

    CloseWindow();

    return 0;
}