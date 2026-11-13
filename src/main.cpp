#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include "raylib.h"

// ==========================================
// GLOBAL CONSTANTS AND INITIAL SETUP
// ==========================================

// Default screen width and height used to initialize the Raylib window
constexpr int SCREEN_WIDTH = 800;
constexpr int SCREEN_HEIGHT = 600;

// Name of the external configuration file
const std::string PET_CONF_FILE = "pet.conf";

// ==========================================
// ENUMERATIONS AND DATA STRUCTURES
// ==========================================

// Enumerates the sequential indices where configuration parameters are stored after loading pet.conf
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

// Defines the possible states the virtual pet can be in
enum StatePet {
    STANDBY = 0, // Idle / resting state
    WALK,        // Walking state
    JUMP         // Jumping state
};

// Struct to group texture assets loaded into GPU memory
struct PetTextures {
    Texture2D standby;
    Texture2D walk;
    Texture2D jump;
};

// Struct to store numerical configuration parameters and the pet name parsed from text
struct PetParameters {
    std::string name;
    float speed;
    float scale;
    int framesStandby;
    int framesWalk;
    int framesJump;
};

// ==========================================
// FUNCTION DECLARATIONS (PROTOTYPES)
// ==========================================
std::string trim(const std::string &str);

void loadConfig(const std::string &filename, std::vector<std::string> &petConfigurations);

PetParameters parseParameters(const std::vector<std::string> &config);

PetTextures loadPetTextures(const std::vector<std::string> &config);

void unloadPetTextures(PetTextures &textures);

void initializePetWindow(const PetTextures &textures, const PetParameters &params);

bool processDragging(Vector2 &position, StatePet &stateCurrent, float frameWidth, float frameHeight, float scale);

void processBehaviorAndAnimation(StatePet &stateCurrent, int &direction, float &actionTimer, float &actionDuration, float &animTimer, float frameTime, int totalFrames, int &currentFrame);

void processMovement(Vector2 &position, StatePet stateCurrent, float speed, int &direction, float frameWidth, float scale);

void drawPet(Texture2D currentTex, int currentFrame, float frameWidth, float frameHeight, float scale, int direction);

// ==========================================
// MAIN FUNCTION
// ==========================================
int main(int argc, char const *argv[])
{
    // Vector that will store text string data extracted from the configuration file
    std::vector<std::string> petConfigurations;
    
    // Loads configuration data from the .conf file into the vector
    loadConfig(PET_CONF_FILE, petConfigurations);

    // Parses and converts vector text values into structured numerical types and pet name
    PetParameters params = parseParameters(petConfigurations);

    SetConfigFlags(FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TOPMOST);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, params.name.c_str());
    SetTargetFPS(60);
    
    PetTextures textures = loadPetTextures(petConfigurations); 

    // Calculate maximum width by dividing each texture's width by its corresponding frame count
    int maxWidth = std::max({
        textures.standby.width / params.framesStandby, 
        textures.walk.width / params.framesWalk, 
        textures.jump.width / params.framesJump
    });
    
    // Calculate maximum height by comparing the heights of all three textures
    int maxHeight = std::max({
        textures.standby.height, 
        textures.walk.height, 
        textures.jump.height
    });

    // Resize operating system window applying the scale defined in configuration
    SetWindowSize(static_cast<int>(maxWidth * params.scale), static_cast<int>(maxHeight * params.scale));
    
    // Locks frame refresh rate to a stable 60 frames per second
    SetTargetFPS(60);

    // Boolean flag to track whether the user is dragging the window with the mouse
    bool isDragging = false;
    
    // Horizontal movement direction: 1 for right, -1 for left
    int direction = 1;
    
    // Initial pet state set to STANDBY (idle)
    StatePet stateCurrent = STANDBY;

    // Cumulative timer to measure elapsed time before changing actions
    float actionTimer = 0.0f;
    
    // Initial random duration for the current action (in seconds)
    float actionDuration = 2.0f;

    // Cumulative timer to control frame switching speed (animation)
    float animTimer = 0.0f;
    
    // Time each animation frame stays on screen before advancing (150 milliseconds)
    float frameTime = 0.15f;
    
    // Numerical index of the current animation frame being drawn
    int currentFrame = 0;

    // Initializes random number generator seed based on current system time
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    // Gets current primary monitor height to position the pet at the bottom of the screen
    float monitorHeight = static_cast<float>(GetMonitorHeight(GetCurrentMonitor()));
    
    // Initial 2D position vector (X, Y) of the window on the operating system screen
    Vector2 position = { 0.0f, monitorHeight - (static_cast<float>(textures.standby.height) * params.scale) };

    // Main application loop: runs continuously until the window is closed
    while (!WindowShouldClose())
    {
        // Temporary texture pointing by default to the standby sprite
        Texture2D currentTex = textures.standby;
        
        // Default total frame count corresponding to the STANDBY state
        int totalFrames = params.framesStandby;
        
        // Conditional to switch texture and frame count if the pet is walking
        if (stateCurrent == WALK)
        {
            currentTex = textures.walk;
            totalFrames = params.framesWalk;
        }
        // Conditional to switch texture and frame count if the pet is jumping
        else if (stateCurrent == JUMP)
        {
            currentTex = textures.jump;
            totalFrames = params.framesJump;
        }

        // Calculates single animation frame width; defaults to 40.0f if texture is invalid
        float frameWidth = (currentTex.id != 0) ? (static_cast<float>(currentTex.width) / totalFrames) : 40.0f;
        
        // Calculates single animation frame height; defaults to 40.0f if texture is invalid
        float frameHeight = (currentTex.id != 0) ? static_cast<float>(currentTex.height) : 40.0f;

        // Processes mouse input to determine if the user is dragging the pet
        isDragging = processDragging(position, stateCurrent, frameWidth, frameHeight, params.scale);

        // Conditional: if the pet is NOT being dragged, run AI behavior, animations, and movement
        if (!isDragging)
        {
            // Gets time elapsed between the previous frame and the current frame (Delta Time)
            float deltaTime = GetFrameTime();
            
            // Accumulates delta time into action and animation timers
            actionTimer += deltaTime;
            animTimer += deltaTime;

            // Updates random state machine and advances animation frames
            processBehaviorAndAnimation(stateCurrent, direction, actionTimer, actionDuration, animTimer, frameTime, totalFrames, currentFrame);

            // Updates horizontal displacement if the pet is walking
            processMovement(position, stateCurrent, params.speed, direction, frameWidth, params.scale);
        }

        // Physically updates the floating window position in the operating system
        SetWindowPosition(static_cast<int>(position.x), static_cast<int>(position.y));

        // Begins Raylib graphical rendering cycle
        BeginDrawing();
        
        // Clears window background with a fully transparent color
        ClearBackground(BLANK);

        // Draws the current pet frame or a red fallback rectangle if texture loading failed
        drawPet(currentTex, currentFrame, frameWidth, frameHeight, params.scale, direction);

        // Ends the drawing cycle on screen
        EndDrawing();
    }

    // Unloads all loaded textures from GPU video memory
    unloadPetTextures(textures);
    
    // Closes window and shuts down Raylib contexts
    CloseWindow();

    return 0;
}

// ==========================================
// FUNCTIONS IMPLEMENTATION
// ==========================================

// Remove leading/trailing whitespaces and carriage returns (\r)
std::string trim(const std::string &str)
{
    // Find the first position that is NOT a space, tab, or carriage return
    size_t first = str.find_first_not_of(" \t\r");
    
    // Conditional: if the entire string consists of empty spaces, return an empty string
    if (first == std::string::npos)
        return "";
        
    // Find the last valid position from the end containing no spaces or returns
    size_t last = str.find_last_not_of(" \t\r");
    
    // Return the trimmed substring with clean characters
    return str.substr(first, (last - first + 1));
}

// Load and validate configuration file sequentially into a vector
void loadConfig(const std::string &filename, std::vector<std::string> &petConfigurations)
{
    // Opens input file stream
    std::ifstream file(filename);
    
    // Conditional: if the file fails to open, log a critical error and terminate the program
    if (!file.is_open())
    {
        std::cerr << "Error 0: Configuration file: '" << filename << "' was not found." << '\n';
        std::exit(EXIT_FAILURE);
    }

    std::string line;
    
    // While loop: reads file line by line until reaching end of file (EOF)
    while (std::getline(file, line))
    {
        std::string trimmedLine = trim(line);
        
        // Conditional: skip empty lines, comments (#), or opening/closing brackets ({ })
        if (trimmedLine.empty() || trimmedLine[0] == '#' || trimmedLine == "{" || trimmedLine == "}")
        {
            continue; // Skip to the next loop iteration
        }

        // Find position of equals sign (=) to separate key and value
        size_t eqPos = trimmedLine.find('=');
        
        // Conditional: if equals sign is found, extract value and push it into the vector
        if (eqPos != std::string::npos)
        {
            std::string value = trimmedLine.substr(eqPos + 1);
            petConfigurations.push_back(trim(value));
        }
    }

    // Conditional: validate that at least the 9 mandatory required parameters were loaded
    if (petConfigurations.size() < 9)
    {
        std::cerr << "Error: Configuration file: '" << filename << "' must define all 9 configuration parameters." << '\n';
        std::exit(EXIT_FAILURE);
    }
}

// Parse configuration vector strings into structured numerical parameters and name
PetParameters parseParameters(const std::vector<std::string> &config)
{
    PetParameters params;
    
    // Assign pet name string from config vector index
    params.name = config[PET_NAME];

    // Convert and assign movement speed text to float type
    params.speed = std::stof(config[PET_SPEED]);
    
    // Convert and assign size scale text to float type
    params.scale = std::stof(config[PET_SCALE]);
    
    // Convert and assign standby frame count to int type
    params.framesStandby = std::stoi(config[PET_FRAMES_STANDBY]);
    
    // Convert and assign walk frame count to int type
    params.framesWalk = std::stoi(config[PET_FRAMES_WALK]);
    
    // Convert and assign jump frame count to int type
    params.framesJump = std::stoi(config[PET_FRAMES_JUMP]);
    
    return params;
}

// Load texture assets into GPU memory using file paths from configuration vector
PetTextures loadPetTextures(const std::vector<std::string> &config)
{
    PetTextures textures;
    
    // Load standby texture by converting string path to const char*
    textures.standby = LoadTexture(config[PET_SPRITE_STANDBY].c_str());
    
    // Load walk texture
    textures.walk = LoadTexture(config[PET_SPRITE_WALK].c_str());
    
    // Load jump texture
    textures.jump = LoadTexture(config[PET_SPRITE_JUMP].c_str());
    
    return textures;
}

// Unload all loaded textures from GPU memory safely
void unloadPetTextures(PetTextures &textures)
{
    UnloadTexture(textures.standby);
    UnloadTexture(textures.walk);
    UnloadTexture(textures.jump);
}

// Handle mouse click and drag input to move the pet window around the screen
bool processDragging(Vector2 &position, StatePet &stateCurrent, float frameWidth, float frameHeight, float scale)
{
    // Local static variable that preserves dragging state across consecutive frames
    static bool isDragging = false;
    
    // Get current mouse cursor position within the window
    Vector2 mousePosition = GetMousePosition();

    // Conditional: check if left mouse button was just pressed
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        // Nested conditional: check if cursor is within visual bounding box of the pet
        if (mousePosition.x >= 0 && mousePosition.x <= frameWidth * scale && 
            mousePosition.y >= 0 && mousePosition.y <= frameHeight * scale)
        {
            isDragging = true; // Activate dragging mode
        }
    }

    // Conditional: detect when user releases left mouse button
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        isDragging = false; // Deactivate dragging mode
    }

    // Conditional: if actively dragging, stop the pet and offset window position
    if (isDragging) 
    {
        stateCurrent = STANDBY; // Force pet into standby mode when lifted
        
        // Get relative mouse movement delta since last frame
        Vector2 mouseDelta = GetMouseDelta();
        
        // Add mouse movement to current window position coordinates
        position.x += mouseDelta.x;
        position.y += mouseDelta.y;
    }

    return isDragging;
}

// Handle autonomous AI state transitions and animation frame progression
void processBehaviorAndAnimation(StatePet &stateCurrent, int &direction, float &actionTimer, float &actionDuration, float &animTimer, float frameTime, int totalFrames, int &currentFrame)
{
    // Conditional: check if current action duration timer has expired
    if (actionTimer >= actionDuration)
    {
        actionTimer = 0.0f; // Reset action timer
        
        // Assign a new random action duration between 1 and 3 seconds (0 to 2 + 1)
        actionDuration = static_cast<float>(std::rand() % 3 + 1);

        // Generate pseudorandom number between 0 and 99 to decide next behavior
        int choice = std::rand() % 100;
        StatePet previousState = stateCurrent; // Save previous state to check for changes

        // Cascading conditionals to distribute action probabilities
        if (choice < 50) // 50% chance to walk
        {
            stateCurrent = WALK;
            // Assign random horizontal direction: 1 (right) or -1 (left)
            direction = (std::rand() % 2 == 0) ? 1 : -1;
        }
        else if (choice < 80) // 30% chance to stay in standby (from 50 to 79)
        {
            stateCurrent = STANDBY;
        }
        else // Remaining 20% chance to jump (from 80 to 99)
        {
            stateCurrent = JUMP;
        }
    
        // Conditional: if state changed compared to previous, reset animation from start
        if (previousState != stateCurrent)
        {
            currentFrame = 0;
            animTimer = 0.0f;
        }
    }

    // Conditional: check if enough time has passed to advance to the next frame
    if (animTimer >= frameTime)
    {
        animTimer = 0.0f; // Reset animation timer
        
        // Advance to next frame cyclically using modulo operator (%)
        currentFrame = (currentFrame + 1) % totalFrames;
    }
}

// Handle horizontal movement and screen boundary collision checks
void processMovement(Vector2 &position, StatePet stateCurrent, float speed, int &direction, float frameWidth, float scale)
{
    // Conditional: pet only moves horizontally if it is in WALK state
    if (stateCurrent == WALK)
    {
        // Update X position by adding speed multiplied by current direction
        position.x += speed * direction;
        
        // Get total width of current primary monitor
        int monitorWidth = GetMonitorWidth(GetCurrentMonitor());
        
        // Conditional: if pet hits left screen boundary (less than 0)
        if (position.x < 0)
        {
            position.x = 0;          // Fix position at 0 limit
            direction = 1;           // Reverse direction to walk right
        }
        
        // Conditional: if pet hits right screen boundary
        if (position.x > monitorWidth - (frameWidth * scale))
        {
            position.x = static_cast<float>(monitorWidth) - (frameWidth * scale); // Clamp to border
            direction = -1; // Reverse direction to walk left
        }
    }
}

// Draw the current animation frame texture or a red rectangle fallback
void drawPet(Texture2D currentTex, int currentFrame, float frameWidth, float frameHeight, float scale, int direction)
{
    // Conditional: verify texture is loaded properly in memory (id is not 0)
    if (currentTex.id != 0)
    {
        // Source rectangle: defines source texture slicing crop; negative width flips image horizontally
        Rectangle sourceRec = { static_cast<float>(currentFrame) * frameWidth, 0.0f, frameWidth * direction, frameHeight };
        
        // Destination rectangle: defines final size and scaling applied to the rendered window
        Rectangle destRec = { 0.0f, 0.0f, frameWidth * scale, frameHeight * scale };

        // Raylib native function drawing textures with advanced transformations
        DrawTexturePro(currentTex, sourceRec, destRec, { 0, 0 }, 0.0f, WHITE);
    }
    else
    {
        // Fallback block: if texture failed loading, draw a warning red rectangle
        DrawRectangle(0, 0, static_cast<int>(frameWidth * scale), static_cast<int>(frameHeight * scale), RED);
    }
}