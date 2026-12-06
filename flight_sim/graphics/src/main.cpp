#include "raylib.h"
#include "raymath.h"
#include <vector>
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

int main(void) {
    const int screenWidth = 1600;
    const int screenHeight = 900;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);

    InitWindow(screenWidth, screenHeight, "SlayterHIL - Flight Sim");

    SetTargetFPS(60);

    Camera3D camera = { 0 };
    camera.position = (Vector3){ 10.0f, 10.0f, 10.0f };
    camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };      
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

	float angle_hori = 0; 
	float angle_vert = PI/3.0; 
    float radius = 10.0;

    Model droneModel = LoadModelFromMesh(GenMeshCube(1.0f, 0.5f, 1.0f));
    // Sample positions and rotations
    std::vector<Vector3> dronePositions = {
        { 0.0f, 0.0f, 0.0f },
        { 0.5f, 0.2f, 0.0f },
        { 1.5f, 0.5f, 0.0f },
        { 2.5f, 0.8f, 0.5f },
        { 3.0f, 1.0f, 1.5f },
        { 2.5f, 1.5f, 2.5f },
        { 1.5f, 1.8f, 3.0f },
        { 0.5f, 1.5f, 2.5f },
        { -0.5f, 1.0f, 1.5f },
        { -1.0f, 0.5f, 0.5f },
    };
    // Rotation axis and angle (degrees)
    std::vector<std::pair<Vector3, float>> droneRotations = {
        {{ 0.0f, 1.0f, 0.0f },   0.0f},
        {{ 1.0f, 0.0f, 0.0f },   2.0f},
        {{ 0.0f, 1.0f, 0.0f },   5.0f},
        {{ 0.0f, 0.0f, 1.0f },  -2.0f},
        {{ 0.0f, 1.0f, 0.0f },  10.0f},
        {{ 1.0f, 0.0f, 0.0f },   1.0f},
        {{ 0.0f, 1.0f, 0.0f },  15.0f},
        {{ 0.0f, 0.0f, 1.0f },   2.0f},
        {{ 0.0f, 1.0f, 0.0f },  12.0f},
        {{ 0.0f, 1.0f, 0.0f },   5.0f},
    };
    float timestep = 0.2;
    int stepCount = dronePositions.size();
    float time = 0;
    float maxTime = timestep * (stepCount-1);
	
    SetTargetFPS(60);
	
    // Main loop
    while (!WindowShouldClose()) {
        // Handle Input
        if (IsKeyDown(KEY_RIGHT)) angle_hori -= 0.05;
		if (IsKeyDown(KEY_LEFT)) angle_hori += 0.05;

		if (IsKeyDown(KEY_UP)) angle_vert = fmax(0.01, angle_vert - 0.05);
        if (IsKeyDown(KEY_DOWN)) angle_vert = fmin(PI - 0.01, angle_vert + 0.05);

        if (IsKeyDown(KEY_EQUAL)) radius = fmax(1, radius - 0.5);
        if (IsKeyDown(KEY_MINUS)) radius = fmin(100, radius + 0.5);

        // Update Camera
		camera.position = (Vector3){ radius * cos(angle_hori) * sin(angle_vert), 
                                     radius * cos(angle_vert), 
                                     radius * sin(angle_hori) * sin(angle_vert)};

        if (IsKeyPressed(KEY_Z)) camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };

        if (IsKeyPressed(KEY_SPACE)) time = 0.0;
        
        // Update drone position and rotation
        time += GetFrameTime();
        int index = (int)(time/timestep);
        int next = index + 1;
        if (index >= (stepCount-1)) {
            index = stepCount-1;
            next = stepCount-1;
        }
        float remainder = fmod(time,timestep);
        Vector3 dronePosition = Vector3Scale(Vector3Add(
                                            Vector3Scale(dronePositions[index], (timestep-remainder)), 
                                            Vector3Scale(dronePositions[next], remainder)), 1.0/timestep);
        Vector3 droneRotationAxis = Vector3Scale(Vector3Add(
                                            Vector3Scale(droneRotations[index].first, (timestep-remainder)), 
                                            Vector3Scale(droneRotations[next].first, remainder)), 1.0/timestep);
        float droneRotationAngle = (droneRotations[index].second * (timestep-remainder) + 
                                    droneRotations[next].second * remainder) * 1.0/timestep;
    
        
        // Draw
        BeginDrawing();
            ClearBackground(RAYWHITE);
            
            BeginMode3D(camera);
            

            DrawModelEx(droneModel, dronePosition, droneRotationAxis, droneRotationAngle, {1.0, 1.0, 1.0}, DARKGRAY);
            DrawModelWiresEx(droneModel, dronePosition, droneRotationAxis, droneRotationAngle, {1.0, 1.0, 1.0}, BLACK);
            
            DrawGrid(10, 1.0f);
            
            EndMode3D();
            
            // UI
            int screenWidth = GetScreenWidth();
            int screenHeight = GetScreenHeight();

            float scale = fminf(screenWidth / 1280.0f, screenHeight / 720.0f);

            scale = Clamp(scale, 0.7f, 1.5f);

            float padding = 15.0f * scale;

            float sliderHeight = 30.0f * scale;
            float sliderWidth = screenWidth - (padding * 2);

            GuiSlider(
                (Rectangle){
                    padding,
                    padding,
                    sliderWidth,
                    sliderHeight},
                "",
                "",
                &time,
                0.0f,
                maxTime
            );

        EndDrawing();

    }

    CloseWindow();

    return 0;
}