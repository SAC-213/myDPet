#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <memory>
#include "raylib.h"
#include "menuSrc/menuWidgets.hpp"
#include "widgets/test.hpp"
#include "widgets/pcRev.hpp"
#include "widgets/cursorChase.hpp"

constexpr int SCREEN_WIDTH = 800;
constexpr int SCREEN_HEIGHT = 600;
const std::string PET_CONF_FILE = "pet.conf";

enum ConfigIndex {
    PET_NAME = 0,
    PET_SCALE,
    PET_SPEED,
    PET_FRAMES_STANDBY,
    PET_FRAMES_WALK,
    PET_FRAMES_JUMP,
    PET_SPRITE_STANDBY,
    PET_SPRITE_WALK,
    PET_SPRITE_JUMP
};

enum StatePet {
    STANDBY = 0,
    WALK,
    JUMP
};

struct PetTextures {
    Texture2D standby;
    Texture2D walk;
    Texture2D jump;
};

struct PetParameters {
    std::string name;
    float speed;
    float scale;
    int framesStandby;
    int framesWalk;
    int framesJump;
};

std::string trim(const std::string &str);
void loadConfig(const std::string &filename, std::vector<std::string> &petConfigurations);
PetParameters parseParameters(const std::vector<std::string> &config);
PetTextures loadPetTextures(const std::vector<std::string> &config);
void unloadPetTextures(PetTextures &textures);
bool processDragging(Vector2 &position, Vector2 petDrawOffset, StatePet &stateCurrent, float frameWidth, float frameHeight, float scale);
void processBehaviorAndAnimation(StatePet &stateCurrent, int &direction, float &actionTimer, float &actionDuration, float &animTimer, float frameTime, int totalFrames, int &currentFrame);
void processMovement(Vector2 &position, StatePet stateCurrent, float speed, int &direction, float frameWidth, float scale, int currentWinW);
void drawPet(Texture2D currentTex, int currentFrame, float frameWidth, float frameHeight, float scale, int direction, Vector2 petDrawOffset);

int main(int argc, char const *argv[])
{
    std::vector<std::string> petConfigurations;
    loadConfig(PET_CONF_FILE, petConfigurations);

    PetParameters params = parseParameters(petConfigurations);

    SetConfigFlags(FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TOPMOST);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, params.name.c_str());
    SetTargetFPS(60);
    
    PetTextures textures = loadPetTextures(petConfigurations); 

    int maxWidth = std::max({
        textures.standby.width / params.framesStandby, 
        textures.walk.width / params.framesWalk, 
        textures.jump.width / params.framesJump
    });
    
    int maxHeight = std::max({
        textures.standby.height, 
        textures.walk.height, 
        textures.jump.height
    });

    const int petWinW = std::max(1, static_cast<int>(maxWidth * params.scale));
    const int petWinH = std::max(1, static_cast<int>(maxHeight * params.scale));

    const int expandedW = std::max(petWinW, 800);
    const int expandedH = std::max(petWinH, 250);

    SetWindowSize(petWinW, petWinH);

    bool isDragging = false;
    bool wasExpanded = false;
    int direction = 1;
    StatePet stateCurrent = STANDBY;
    float actionTimer = 0.0f;
    float actionDuration = 2.0f;
    float animTimer = 0.0f;
    float frameTime = 0.15f;
    int currentFrame = 0;

    //================================================================================================
    //WIDGET REGISTER
    //================================================================================================
    widgetMenu menu;
    menu.registerWidget("Circulo", std::make_shared<CircleTestWidget>(220.0f, 30.0f, 260.0f, 240.0f));
    menu.registerWidget("Sistema PC", std::make_shared<SystemCheckWidget>(500.0f, 10.0f, 290.0f, 230.0f));
    //================================================================================================

    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    int currentMonitor = GetCurrentMonitor();
    float monitorWidth = static_cast<float>(GetMonitorWidth(currentMonitor));
    float monitorHeight = static_cast<float>(GetMonitorHeight(currentMonitor));

    Vector2 position = { 0.0f, monitorHeight - static_cast<float>(petWinH) };
    Vector2 petDrawOffset = { 0.0f, 0.0f };

    CursorChaseController cursorChase;
    CursorChaseConfig chaseConfig;

    while (!WindowShouldClose())
    {
        Texture2D currentTex = textures.standby;
        int totalFrames = params.framesStandby;
        
        if (stateCurrent == WALK)
        {
            currentTex = textures.walk;
            totalFrames = params.framesWalk;
        }
        else if (stateCurrent == JUMP)
        {
            currentTex = textures.jump;
            totalFrames = params.framesJump;
        }

        float frameWidth = (currentTex.id != 0) ? (static_cast<float>(currentTex.width) / totalFrames) : 40.0f;
        float frameHeight = (currentTex.id != 0) ? static_cast<float>(currentTex.height) : 40.0f;

        isDragging = processDragging(position, petDrawOffset, stateCurrent, frameWidth, frameHeight, params.scale);

        bool ctrlPressed = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        if (ctrlPressed && IsKeyPressed(KEY_P) && IsKeyPressed(KEY_C))
        {
            chaseConfig.maxSpeed = std::max(140.0f, params.speed * 60.0f);
            cursorChase.setCommand(PetCommand::GO_TO_CURSOR);
            stateCurrent = WALK;
            currentFrame = 0;
            animTimer = 0.0f;
        }

        if (ctrlPressed && IsKeyPressed(KEY_P) && IsKeyPressed(KEY_S) && cursorChase.isActive())
        {
            cursorChase.setCommand(PetCommand::NONE);
            stateCurrent = STANDBY;
            currentFrame = 0;
            animTimer = 0.0f;
            actionTimer = 0.0f;
        }

        if (!isDragging)
        {
            float deltaTime = GetFrameTime();
            actionTimer += deltaTime;
            animTimer += deltaTime;

            processBehaviorAndAnimation(stateCurrent, direction, actionTimer, actionDuration, animTimer, frameTime, totalFrames, currentFrame);

            int activeWinW = wasExpanded ? expandedW : petWinW;
            processMovement(position, stateCurrent, params.speed, direction, frameWidth, params.scale, activeWinW);

            int activeWinW = wasExpanded ? expandedW : petWinW;
            int activeWinH = wasExpanded ? expandedH : petWinH;

            if (cursorChase.isActive()){
                Vector2 mouseLocal = GetMousePosition();
                Vector2 cursorScreen = { position.x + mouseLocal.x, position.y + mouseLocal.y };
            
                float spriteDrawW = frameWidth * params.scale;
                float spriteDrawH = frameHeight * params.scale;
            
                Vector2 petCenter = {
                    position.x + petDrawOffset.x + spriteDrawW * 0.5f,
                    position.y + petDrawOffset.y + spriteDrawH * 0.5f
                };

                Vector2 nextCenter = cursorChase.update(petCenter, cursorScreen, deltaTime, chaseConfig);
                position.x = nextCenter.x - (petDrawOffset.x + spriteDrawW * 0.5f);
                position.y = nextCenter.y - (petDrawOffset.y + spriteDrawH * 0.5f);

                position.x = std::clamp(position.x, 0.0f, std::max(0.0f, monitorWidth - activeWinW));
                position.y = std::clamp(position.y, 0.0f, std::max(0.0f, monitorHeight - activeWinH));

                Vector2 vel = cursorChase.getVelocity();
                if (vel.x > 1.0f) direction = 1;
                else if (vel.x < -1.0f) direction = -1;

                stateCurrent = WALK;

                if (animTimer >= frameTime){
                    animTimer = 0.0f;
                    currentFrame = (currentFrame + 1) % totalFrames;
                }
    
                if (!cursorChase.isActive()){
                    stateCurrent = STANDBY;
                    currentFrame = 0;
                    animTimer = 0.0f;
                    actionTimer = 0.0f;
                }
            }
            else{
                processBehaviorAndAnimation(stateCurrent, direction, actionTimer, actionDuration, animTimer, frameTime, totalFrames, currentFrame);
                processMovement(position, stateCurrent, params.speed, direction, frameWidth, params.scale, activeWinW);
            }
        }

        menu.update();

        bool wantExpanded = menu.hasActiveOverlay();
        if (wantExpanded != wasExpanded)
        {
            if (wantExpanded)
            {
                Vector2 nextOffset = { 0.0f, static_cast<float>(expandedH - petWinH) };
                position.y -= (nextOffset.y - petDrawOffset.y);

                if (position.x + expandedW > monitorWidth)
                {
                    position.x = std::max(0.0f, monitorWidth - expandedW);
                }
                if (position.y + expandedH > monitorHeight)
                {
                    position.y = std::max(0.0f, monitorHeight - expandedH);
                }

                petDrawOffset = nextOffset;
                SetWindowSize(expandedW, expandedH);
            }
            else
            {
                position.y += petDrawOffset.y;
                petDrawOffset = { 0.0f, 0.0f };
                SetWindowSize(petWinW, petWinH);
            }
            wasExpanded = wantExpanded;
        }

        SetWindowPosition(static_cast<int>(position.x), static_cast<int>(position.y));

        BeginDrawing();
        ClearBackground(BLANK);

        drawPet(currentTex, currentFrame, frameWidth, frameHeight, params.scale, direction, petDrawOffset);

        menu.renderAndHandleMenu();

        EndDrawing();
    }

    unloadPetTextures(textures);
    CloseWindow();

    return 0;
}

std::string trim(const std::string &str)
{
    size_t first = str.find_first_not_of(" \t\r");
    if (first == std::string::npos)
        return "";
    size_t last = str.find_last_not_of(" \t\r");
    return str.substr(first, (last - first + 1));
}

void loadConfig(const std::string &filename, std::vector<std::string> &petConfigurations)
{
    std::ifstream file(filename);
    if (!file.is_open())
    {
        std::cerr << "Error 0: Configuration file: '" << filename << "' was not found." << '\n';
        std::exit(EXIT_FAILURE);
    }

    std::string line;
    while (std::getline(file, line))
    {
        std::string trimmedLine = trim(line);
        if (trimmedLine.empty() || trimmedLine[0] == '#' || trimmedLine == "{" || trimmedLine == "}")
        {
            continue;
        }

        size_t eqPos = trimmedLine.find('=');
        if (eqPos != std::string::npos)
        {
            std::string value = trimmedLine.substr(eqPos + 1);
            petConfigurations.push_back(trim(value));
        }
    }

    if (petConfigurations.size() < 9)
    {
        std::cerr << "Error: Configuration file: '" << filename << "' must define all 9 configuration parameters." << '\n';
        std::exit(EXIT_FAILURE);
    }
}

PetParameters parseParameters(const std::vector<std::string> &config)
{
    PetParameters params;
    params.name = config[PET_NAME];
    params.speed = std::stof(config[PET_SPEED]);
    params.scale = std::stof(config[PET_SCALE]);
    params.framesStandby = std::stoi(config[PET_FRAMES_STANDBY]);
    params.framesWalk = std::stoi(config[PET_FRAMES_WALK]);
    params.framesJump = std::stoi(config[PET_FRAMES_JUMP]);
    return params;
}

PetTextures loadPetTextures(const std::vector<std::string> &config)
{
    PetTextures textures;
    textures.standby = LoadTexture(config[PET_SPRITE_STANDBY].c_str());
    textures.walk = LoadTexture(config[PET_SPRITE_WALK].c_str());
    textures.jump = LoadTexture(config[PET_SPRITE_JUMP].c_str());
    return textures;
}

void unloadPetTextures(PetTextures &textures)
{
    UnloadTexture(textures.standby);
    UnloadTexture(textures.walk);
    UnloadTexture(textures.jump);
}

bool processDragging(Vector2 &position, Vector2 petDrawOffset, StatePet &stateCurrent, float frameWidth, float frameHeight, float scale)
{
    static bool isDragging = false;
    Vector2 mousePosition = GetMousePosition();

    float petLeft = petDrawOffset.x;
    float petTop = petDrawOffset.y;
    float petRight = petLeft + (frameWidth * scale);
    float petBottom = petTop + (frameHeight * scale);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (mousePosition.x >= petLeft && mousePosition.x <= petRight && 
            mousePosition.y >= petTop && mousePosition.y <= petBottom)
        {
            isDragging = true;
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        isDragging = false;
    }

    if (isDragging) 
    {
        stateCurrent = STANDBY;
        Vector2 mouseDelta = GetMouseDelta();
        position.x += mouseDelta.x;
        position.y += mouseDelta.y;
    }

    return isDragging;
}

void processBehaviorAndAnimation(StatePet &stateCurrent, int &direction, float &actionTimer, float &actionDuration, float &animTimer, float frameTime, int totalFrames, int &currentFrame)
{
    if (actionTimer >= actionDuration)
    {
        actionTimer = 0.0f;
        actionDuration = static_cast<float>(std::rand() % 3 + 1);

        int choice = std::rand() % 100;
        StatePet previousState = stateCurrent;

        if (choice < 50)
        {
            stateCurrent = WALK;
            direction = (std::rand() % 2 == 0) ? 1 : -1;
        }
        else if (choice < 80)
        {
            stateCurrent = STANDBY;
        }
        else
        {
            stateCurrent = JUMP;
        }
    
        if (previousState != stateCurrent)
        {
            currentFrame = 0;
            animTimer = 0.0f;
        }
    }

    if (animTimer >= frameTime)
    {
        animTimer = 0.0f;
        currentFrame = (currentFrame + 1) % totalFrames;
    }
}

void processMovement(Vector2 &position, StatePet stateCurrent, float speed, int &direction, float frameWidth, float scale, int currentWinW)
{
    if (stateCurrent == WALK)
    {
        position.x += speed * direction;
        int monitorWidth = GetMonitorWidth(GetCurrentMonitor());
        
        if (position.x < 0)
        {
            position.x = 0;
            direction = 1;
        }
        
        if (position.x > monitorWidth - currentWinW)
        {
            position.x = static_cast<float>(monitorWidth - currentWinW);
            direction = -1;
        }
    }
}

void drawPet(Texture2D currentTex, int currentFrame, float frameWidth, float frameHeight, float scale, int direction, Vector2 petDrawOffset)
{
    if (currentTex.id != 0)
    {
        Rectangle sourceRec = { static_cast<float>(currentFrame) * frameWidth, 0.0f, frameWidth * direction, frameHeight };
        Rectangle destRec = { petDrawOffset.x, petDrawOffset.y, frameWidth * scale, frameHeight * scale };
        DrawTexturePro(currentTex, sourceRec, destRec, { 0, 0 }, 0.0f, WHITE);
    }
    else
    {
        DrawRectangle(static_cast<int>(petDrawOffset.x), static_cast<int>(petDrawOffset.y), static_cast<int>(frameWidth * scale), static_cast<int>(frameHeight * scale), RED);
    }
}
