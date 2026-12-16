#include "raylib.h"
#include <cstddef>

#include <filesystem>
#include <iostream>
#include <cmath>

void SetFogShaderValues(Shader shader){
    int maxFogLoc = GetShaderLocation(shader, "maxFog");
    float maxFog = 300.0f;

    SetShaderValue(shader, maxFogLoc, &maxFog, SHADER_UNIFORM_FLOAT);

    int densityLoc = GetShaderLocation(shader, "density");
    float density = 0.02f;

    SetShaderValue(shader, densityLoc, &density, SHADER_UNIFORM_FLOAT);
}

void SetMapShaderValues(Shader shader){
    SetFogShaderValues(shader);

    
    int ambientStrengthLoc = GetShaderLocation(shader, "ambientStrength");
    float ambientStrength = 0.3f;
    SetShaderValue(shader, ambientStrengthLoc, &ambientStrength, SHADER_UNIFORM_FLOAT);
}

int main(){
    std::cout << "Working directory: "
              << std::filesystem::current_path() << std::endl;

    const int screenWidth = 1000;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "World Generation");
    
    Shader shader = LoadShader("../../shaders/distance-based-fog/vs.glsl", "../../shaders/distance-based-fog/fs.glsl");
    Shader mapshader = LoadShader("../../shaders/mapshader/vs.glsl", "../../shaders/mapshader/fs.glsl");
    SetFogShaderValues(shader);
    SetMapShaderValues(mapshader);

    int lightDirectionLoc = GetShaderLocation(mapshader, "lightDirection");    
    Vector3 lightDirection = {1.0, 1.0, 0.0};

    Camera3D camera = { 0 };
    camera.position = {0.0f, 10.0f, 10.0f};
    camera.target = { 0.0f, 0.0f, 0.0f}; 
    camera.up = { 0.0f, 1.0f, 0.0f};  
    camera.fovy = 45.0f;                      
    camera.projection = CAMERA_PERSPECTIVE;    

    Image perlin = GenImagePerlinNoise(screenWidth, screenHeight, 150, 132, 4.0f);
    Image fallOff = GenImageGradientRadial(screenWidth, screenHeight, 0.6f, WHITE, BLACK);

    // Create an empty destination image
    Image island = GenImageColor(screenWidth, screenHeight, BLACK);
    Image islandColors = GenImageColor(screenWidth, screenHeight, WHITE);

    for (int x = 0; x < screenWidth; x++) {
        for (int y = 0; y < screenHeight; y++) {

            Color perlinColor = GetImageColor(perlin, x, y);
            Color fallOffColor = GetImageColor(fallOff, x, y);

            float intensity = (fallOffColor.r / 255.0f) * (perlinColor.r / 255.0f);

            float grassStart = 100.0f / 255.0f;
            float grassEnd = 140.0f / 255.0f;
            float mountainStart = 180.0f / 255.0f;

            if (intensity > grassStart && intensity < mountainStart) {
                float t = (intensity - grassStart) / (mountainStart - grassStart);

                // Compress the grass elevation range
                intensity = grassStart + t * (grassEnd - grassStart);
            } else if (intensity >= mountainStart) {
                // Preserve mountain elevations
                intensity = grassEnd + (intensity - mountainStart) *
                            ((1.0f - grassEnd) / (1.0f - mountainStart));
            }

            unsigned char result = (unsigned char)(intensity * 255.0f);

            Color terrainColor;

            if (result < 80){
                terrainColor = BLUE;
            } else if (result < 100){
                terrainColor = BEIGE;
            } else if (result < 130) {
                terrainColor = GREEN;
            } else if (result < 160) {
                terrainColor = DARKGREEN;
            } else if (result < 180){
                terrainColor = GRAY;
            } else{
                terrainColor = RAYWHITE;
            }

            Color newColor = { result, result, result, 255 };

            ImageDrawPixel(&island, x, y, newColor);
            ImageDrawPixel(&islandColors, x, y, terrainColor);
        }
    }

    // Upload the resulting image to the GPU
    Texture2D islandTexture = LoadTextureFromImage(islandColors);

    Mesh mesh = GenMeshHeightmap(island, {50, 6, 50});
    Model model = LoadModelFromMesh(mesh);

    model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = islandTexture;
    model.materials[0].shader = mapshader;

    Vector3 mapPosition = { -8.0f, 0.0f, -8.0f }; 

    Mesh waterMeshPlane = GenMeshPlane(300, 300, 100, 100);
    Model waterModelPlane = LoadModelFromMesh(waterMeshPlane);

    Image image = GenImageColor(1, 1, BLUE);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);

    waterModelPlane.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;
    waterModelPlane.materials[0].shader = shader;

    DisableCursor();

    UnloadImage(island);

    SetTargetFPS(60);

    while(WindowShouldClose() == false){
        UpdateCamera(&camera, CAMERA_FREE);
        
        float time = (float)GetTime();

        lightDirection = {
            std::cos(time),
            1.0f,
            std::sin(time)
        };
        
        SetShaderValue(mapshader, lightDirectionLoc, &lightDirection, SHADER_UNIFORM_VEC3);

        BeginDrawing();
        ClearBackground({ 179, 204, 255, 255 });

            BeginMode3D(camera);

                DrawModel(model, mapPosition, 1.0f, WHITE);
                DrawModel(waterModelPlane, {17.0f, 1.8f, 17.0f}, 1.0f, BLUE);

            EndMode3D();

        EndDrawing();
    }
    UnloadTexture(islandTexture); 
    UnloadModel(model);  
    UnloadImage(perlin);
    UnloadImage(fallOff);    
    UnloadShader(shader);
    UnloadShader(mapshader);

    CloseWindow();

    return 0;
}