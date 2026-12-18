#include "raylib.h"
#include "raymath.h"

#include <cstddef>
#include <filesystem>
#include <iostream>
#include <cmath>
#include <vector>

void GenerateSmoothNormals(Mesh& mesh, int mapWidth, int mapHeight, Vector3 meshSize)
{
    // One accumulator per actual heightmap grid position
    std::vector<Vector3> accumulatedNormals(
        mapWidth * mapHeight,
        { 0.0f, 0.0f, 0.0f }
    );

    float spacingX = meshSize.x / (mapWidth - 1);
    float spacingZ = meshSize.z / (mapHeight - 1);

    // Convert a mesh vertex position into its heightmap grid index
    auto GetGridIndex = [&](int vertexIndex)
    {
        float x = mesh.vertices[vertexIndex * 3 + 0];
        float z = mesh.vertices[vertexIndex * 3 + 2];

        int gridX = (int)std::round(x / spacingX);
        int gridZ = (int)std::round(z / spacingZ);

        return gridZ * mapWidth + gridX;
    };

    // Calculate and accumulate face normals
    for (int i = 0; i < mesh.triangleCount; i++)
    {
        int index0 = i * 3 + 0;
        int index1 = i * 3 + 1;
        int index2 = i * 3 + 2;

        Vector3 v0 = {
            mesh.vertices[index0 * 3],
            mesh.vertices[index0 * 3 + 1],
            mesh.vertices[index0 * 3 + 2]
        };

        Vector3 v1 = {
            mesh.vertices[index1 * 3],
            mesh.vertices[index1 * 3 + 1],
            mesh.vertices[index1 * 3 + 2]
        };

        Vector3 v2 = {
            mesh.vertices[index2 * 3],
            mesh.vertices[index2 * 3 + 1],
            mesh.vertices[index2 * 3 + 2]
        };

        Vector3 edge1 = Vector3Subtract(v1, v0);
        Vector3 edge2 = Vector3Subtract(v2, v0);

        Vector3 faceNormal = Vector3CrossProduct(edge1, edge2);

        if (faceNormal.y < 0.0f)
            faceNormal = Vector3Negate(faceNormal);

        // Find the actual grid positions of these vertices
        int grid0 = GetGridIndex(index0);
        int grid1 = GetGridIndex(index1);
        int grid2 = GetGridIndex(index2);

        // Accumulate normals using grid positions, not vertex indices
        accumulatedNormals[grid0] = Vector3Add(accumulatedNormals[grid0], faceNormal);
        accumulatedNormals[grid1] = Vector3Add(accumulatedNormals[grid1], faceNormal);
        accumulatedNormals[grid2] = Vector3Add(accumulatedNormals[grid2], faceNormal);
    }

    // Assign the averaged normals to every duplicated vertex
    for (int i = 0; i < mesh.vertexCount; i++)
    {
        int gridIndex = GetGridIndex(i);

        Vector3 normal = accumulatedNormals[gridIndex];

        if (Vector3LengthSqr(normal) > 0.000001f)
            normal = Vector3Normalize(normal);
        else
            normal = { 0.0f, 1.0f, 0.0f };

        mesh.normals[i * 3 + 0] = normal.x;
        mesh.normals[i * 3 + 1] = normal.y;
        mesh.normals[i * 3 + 2] = normal.z;
    }

    // Update the GPU normal buffer (buffer index 2 in Raylib)
    UpdateMeshBuffer(
        mesh,
        2,
        mesh.normals,
        mesh.vertexCount * 3 * sizeof(float),
        0
    );
}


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
        
    SetShaderValue(mapshader, lightDirectionLoc, &lightDirection, SHADER_UNIFORM_VEC3);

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

    Vector3 terrainSize = {50, 6, 50};

    Mesh mesh = GenMeshHeightmap(island, terrainSize);

    GenerateSmoothNormals(mesh, island.width, island.height, terrainSize);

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