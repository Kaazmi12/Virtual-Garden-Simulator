#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>
    using namespace std;
using namespace sf;

// GAME STATES

enum GameState { INTRO, MENU, SETTINGS, SELECTION, GAME, CONTROLS }; // Enum defining all possible states of the game


// COLORS

const Color BTN_NORMAL(180, 120, 70);// Normal button color
const Color BTN_HOVER(210, 150, 90); // Button color when hovered by mouse
const Color BTN_SELECTED(230, 190, 120); // Button color when selected
const Color BTN_DISABLED(90, 70, 50, 200); // Button color when disabled
const Color PANEL_DARK(20, 20, 20, 120);   // panels
const Color HUD_PANEL(PANEL_DARK);  // HUD panel color
const Color TITLE_PANEL(BTN_NORMAL);       // match buttons
const Color HUD_TEXT(Color::White);


// PLANT GENETICS STRUCTURE

// Struct that stores all biological properties of a plant
struct PlantGenetics {
    float idealWater;   // Ideal water level for the plant
    bool needsSun;      // Whether the plant needs sunlight
    float nutrientSensitivity; // How sensitive the plant is to fertilizer
    float growthRate;       // How fast the plant grows
    string plantName;       // Name of the plant
};


// PARTICLE SYSTEM (Visual Effects)
// Struct representing a single visual particle
struct Particle {
    Vector2f position;      // Current position of the particle
    Vector2f velocity;      // Movement direction and speed
    float lifetime;         // Remaining life time
    float maxLifetime;      // Initial lifetime value
    Color color;            // Particle color
    float size;             // Particle size
};

// Class that manages all particles
class ParticleSystem {
public:
    vector<Particle> particles;
    // Emit generic particles (used for growth/fertilizer effects)
    void emit(Vector2f pos, int count, Color color, float speed) {
        for (int i = 0; i < count; i++) {
            Particle p;             // Create a particle
            p.position = pos;       // Set start position
            float angle = (rand() % 360) * 3.14159f / 180.f;            // Random direction
            float spread = (rand() % 100) / 100.f * speed;              // Random speed
            p.velocity = Vector2f(cos(angle) * spread, sin(angle) * spread);    // Velocity
            p.lifetime = 1.0f + static_cast<float>(rand() % 10) / 10.0f;        // Life duration
            p.maxLifetime = p.lifetime;         // Save max lifetime
            p.color = color;            // Set color
            p.size = static_cast<float>((rand() % 5) + 2);      // Random size
            particles.push_back(p);         // Add particle to list
        }
    }
    // Emit rain particles for watering effect
    void emitRain(Vector2f pos, int count) {
        for (int i = 0; i < count; i++) {
            Particle p;
            p.position = pos;                           // Base position
            p.position.x += (rand() % 16) - 8;          // Slight horizontal spread
            p.velocity = Vector2f(0, static_cast<float>((rand() % 5) + 8));     // Falling speed
            p.lifetime = 0.8f;          // Rain life duration
            p.maxLifetime = 0.8f;       // Max lifetime
            p.color = Color(100, 200, 255);         // Light blue rain color
            p.size = 4;         // Thin rain drop size
            particles.push_back(p);         // Store particle
        }
    }
    // Update all particles every frame
    void update(float dt) {
        for (auto& p : particles) {
            p.lifetime -= dt;       // Reduce lifetime
            p.position += p.velocity;       // Move particle
            if (p.color != Color(100, 200, 255)) p.velocity.y += 0.1f;      // Gravity for non-rain
        }
        // Remove particles that are dead
        particles.erase(remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return p.lifetime <= 0; }), particles.end());
    }

    void draw(RenderWindow& window) {
        for (const auto& p : particles) {
            CircleShape s(p.size);      // Draw particle as a circle
            s.setPosition(p.position);  // Set position
            Color c = p.color;          // Copy color
            c.a = static_cast<Uint8>(255 * (p.lifetime / p.maxLifetime));       // Fade out
            s.setFillColor(c);          // Apply color
            window.draw(s);             // Render particle
        }
    }
};

// ==========================================
// UI HELPERS
// ==========================================
void drawRoundedPanel(RenderWindow & win, FloatRect area, float radius, Color fill, Color outline = Color::Transparent, float outlineThick = 0.f)    // Draw a rounded rectangle panel
{
    RectangleShape body(Vector2f(area.width - 2 * radius, area.height));     // Horizontal body   
    body.setPosition(area.left + radius, area.top);         // Positioning
    body.setFillColor(fill);   // Fill color
    body.setOutlineColor(outline);      // Outline color
    body.setOutlineThickness(outlineThick);             // Outline thickness
    win.draw(body);         // Draw horizontal body

    //BodyV is used to draw the vertical part of the rounded rectangle
    RectangleShape bodyV(Vector2f(area.width, area.height - 2 * radius));           // Vertical body   
    bodyV.setPosition(area.left, area.top + radius);            // Positioning
    bodyV.setFillColor(fill);       // Fill color
    bodyV.setOutlineColor(outline);     // Outline color
    bodyV.setOutlineThickness(outlineThick);        // Outline thickness
    win.draw(bodyV);            // Draw vertical body

    //CircleShape is used to draw the four corner circles of the rounded rectangle

    CircleShape c(radius);      // Corner circle
    c.setFillColor(fill);       //  Fill color
    c.setOutlineColor(outline);     // Outline color
    c.setOutlineThickness(outlineThick);        // Outline thickness

    c.setPosition(area.left, area.top); win.draw(c);        // Top-left corner
    c.setPosition(area.left + area.width - 2 * radius, area.top); win.draw(c);  // Top-right corner
    c.setPosition(area.left, area.top + area.height - 2 * radius); win.draw(c);     // Bottom-left corner
    c.setPosition(area.left + area.width - 2 * radius, area.top + area.height - 2 * radius); win.draw(c); //Bottom-right corner
}
//Roundedprogressbar draws a rounded progress bar at specified location with given value and max value
void drawRoundedProgressBar(RenderWindow & win, float x, float y, float w, float h,
    float val, float maxVal, Color fillColor) {
    float radius = h / 2.f;
    FloatRect area(x, y, w, h);
    drawRoundedPanel(win, area, radius, Color(0, 0, 0, 120), Color::Transparent, 0.f);  // Background panel

    float ratio = std::max(0.f, std::min(val / maxVal, 1.f));   // Clamp ratio between 0 and 1
    float fillW = ratio * w;
    if (fillW > 0.f && fillW < h) fillW = h;    // Ensure minimum width for rounded ends
    if (fillW > 0.f) {
        drawRoundedPanel(win, FloatRect(x, y, fillW, h), radius, fillColor, Color::Transparent, 0.f);
    }
}

// ==========================================
// UI BUTTON CLASS (Wood Theme)
// ==========================================
  // Class representing a rounded button with text
class RoundedButton {
public: // Public members
    RectangleShape rectH, rectV;
    CircleShape cTL, cTR, cBL, cBR;
    Text text;
    bool isDisabled = false;
    bool isSelected = false;
    float posX, posY, width, height;

    RoundedButton() : posX(0), posY(0), width(0), height(0) {}// Default constructor

    RoundedButton(float x, float y, float w, float h, string t, Font& font)
        : posX(x), posY(y), width(w), height(h) {
        float r = 15.0f;
        rectH.setSize(Vector2f(w - 2 * r, h));
        rectH.setPosition(x + r, y);
        rectV.setSize(Vector2f(w, h - 2 * r));
        rectV.setPosition(x, y + r);
        cTL.setRadius(r);  cTL.setPosition(x, y);
        cTR.setRadius(r);  cTR.setPosition(x + w - 2 * r, y);
        cBL.setRadius(r);  cBL.setPosition(x, y + h - 2 * r);
        cBR.setRadius(r);  cBR.setPosition(x + w - 2 * r, y + h - 2 * r);
        setColor(BTN_NORMAL);
        text.setFont(font);
        text.setString(t);
        text.setCharacterSize(20);
        text.setFillColor(Color::White);
        centerText(x, y, w, h);
    }
    // Center the text within the button
    void centerText(float x, float y, float w, float h) {
        FloatRect textRect = text.getLocalBounds();
        text.setOrigin(textRect.left + textRect.width / 2.0f, textRect.top + textRect.height / 2.0f);
        text.setPosition(x + w / 2.0f, y + h / 2.0f);
    }
    void setColor(Color c) {
        rectH.setFillColor(c);
        rectV.setFillColor(c);
        cTL.setFillColor(c);
        cTR.setFillColor(c);
        cBL.setFillColor(c);
        cBR.setFillColor(c);
    }
    bool isMouseOver(RenderWindow& window) { // Check if mouse is over the button
        if (isDisabled) return false;
        Vector2i mousePos = Mouse::getPosition(window);         // Get mouse position
        Vector2f m(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
        FloatRect bounds(rectV.getPosition().x, rectH.getPosition().y, rectV.getSize().x, rectH.getSize().y);
        if (bounds.contains(m)) { setColor(BTN_HOVER); return true; } // Hover color
        if (!isSelected) setColor(BTN_NORMAL); // Normal color
        return false;
    }
    void setSelected(bool selected) {
        isSelected = selected; // Update selection state
        if (isSelected) { setColor(BTN_SELECTED); text.setFillColor(Color::Black); }   // Selected color
        else { setColor(BTN_NORMAL); text.setFillColor(Color::White); }  // Normal color
    }
    void setDisabled(bool disabled) {
        isDisabled = disabled;  // Update disabled state
        if (isDisabled) { setColor(BTN_DISABLED); text.setFillColor(Color(150, 150, 150)); }   // Disabled color
        else { setColor(BTN_NORMAL); text.setFillColor(Color::White); }         // Normal color
    }
    void draw(RenderWindow& window) {   // Draw the button
        window.draw(rectH);
        window.draw(rectV);
        window.draw(cTL);
        window.draw(cTR);
        window.draw(cBL);
        window.draw(cBR);
        window.draw(text);
    }
};

// ==========================================
// PLANT DATABASE
// ==========================================
// 
//Vector of predefined plant genetics, It is stored in a dynamic array for easy access and modification

vector<PlantGenetics> createPlantDatabase() {
    return {
        {50.0f, true, 1.0f, 0.05f, "Daisy"},
        {70.0f, true, 0.8f, 0.06f, "Red Rose"},
        {30.0f, false, 1.2f, 0.04f, "Pink Tulip"},
        {60.0f, true, 0.9f, 0.07f, "Purple Rose"},
        {90.0f, true, 1.5f, 0.03f, "Cactus"},
        {55.0f, true, 1.1f, 0.05f, "Orange Rose"},
        {65.0f, true, 0.7f, 0.08f, "Yellow Rose"},
        {35.0f, false, 1.3f, 0.04f, "Yellow Daisy"},
        {75.0f, true, 0.6f, 0.09f, "Sunflower"},
        {45.0f, false, 1.4f, 0.03f, "Pink Rose"}
    };
}

// ==========================================
// MAIN GAME ENGINE
// ==========================================

// Entry point of the application
int main() {
    RenderWindow window(VideoMode(1600, 900), "Virtual Garden Simulator");
    window.setFramerateLimit(60);

    // --- RESOURCES ---
    //Fonts to be used in the game  
    Font font, titleFont, statsFont;
    if (!font.loadFromFile("Fonts/arial.ttf")) cout << "Error: arial.ttf missing" << endl;
    if (!titleFont.loadFromFile("Fonts/fancy.ttf")) titleFont = font;
    if (!statsFont.loadFromFile("Fonts/stats.ttf")) statsFont = font;
    //Music and sound effects used in the game
    Music bgMusic;
    if (bgMusic.openFromFile("Audio/bgmusic.mp3")) {
        bgMusic.setLoop(true);
        bgMusic.play();
        bgMusic.setVolume(30.0f);
    }
    // Load sound effects
    SoundBuffer clickBuffer, waterBuffer, bloomBuffer, deathBuffer;
    Sound clickSound, waterSound, bloomSound, deathSound;
    if (clickBuffer.loadFromFile("Audio/click.wav")) clickSound.setBuffer(clickBuffer);
    if (waterBuffer.loadFromFile("Audio/water.mp3")) waterSound.setBuffer(waterBuffer);
    if (bloomBuffer.loadFromFile("Audio/bloom.wav")) bloomSound.setBuffer(bloomBuffer);
    if (deathBuffer.loadFromFile("Audio/dead.mp3")) deathSound.setBuffer(deathBuffer);

    // --- TEXTURES ---
    // Load all necessary textures
    Texture menuBgTex, soilTex, potTex, sunTex, seedTex, sproutTex;
    menuBgTex.loadFromFile("Resources/bg.jpg");
    soilTex.loadFromFile("Resources/soil.png");
    potTex.loadFromFile("Resources/pot.png");
    sunTex.loadFromFile("Resources/sun.png");
    seedTex.loadFromFile("Resources/seed.png");
    sproutTex.loadFromFile("Resources/sprout.png");
    //Load flower textures into a vector through a loop 
    vector<Texture> flowerTextures(10);
    for (int i = 0; i < 10; i++) {
        if (!flowerTextures[i].loadFromFile("Flowers/flower_" + to_string(i) + ".png")) {
            flowerTextures[i].create(100, 100);
        }
    }

    // --- PLANT DATABASE ---
    vector<PlantGenetics> plantDB = createPlantDatabase();

    // --- SPRITE SETUP ---
    // Background sprite 
    Sprite backgroundSprite(menuBgTex);
    backgroundSprite.setScale(1600.0f / menuBgTex.getSize().x, 900.0f / menuBgTex.getSize().y);

    // --- SOIL SETUP ---
    // soil sprite setup with scaling and positioning   
    Sprite soilSprite(soilTex);
    float soilTextureWidth = static_cast<float>(soilTex.getSize().x); //   Original texture dimensions
    float soilTextureHeight = static_cast<float>(soilTex.getSize().y); //   Original texture dimensions
    float soilScaleX = 1600.0f / soilTextureWidth;  // Scale to fit width
    float targetSoilHeight = 300.0f;  // Desired soil height
    float soilScaleY = targetSoilHeight / soilTextureHeight;// Scale to desired height
    soilSprite.setScale(soilScaleX, soilScaleY);  // Apply scaling
    const float groundLevelY = 900.0f - targetSoilHeight; // ground level
    const float soilYOffset = 45.0f; // lower soil 
    soilSprite.setPosition(0, groundLevelY + soilYOffset);  //  Position soil at bottom
    const float grassTopY = groundLevelY + soilYOffset + 12.0f; // shallow embed

    Sprite gamePlantSprite;    // Plant sprite (will be updated dynamically)
    Sprite potSprite(potTex);   // Pot sprite setup
    potSprite.setOrigin(potSprite.getLocalBounds().width / 2.0f, potSprite.getLocalBounds().height / 2.0f);         // Center origin
    potSprite.setScale(0.4f, 0.4f);  // Scale down

    Sprite sunSprite(sunTex);   // Sun sprite setup
    sunSprite.setOrigin(sunSprite.getLocalBounds().width / 2, sunSprite.getLocalBounds().height / 2);   // Center origin
    sunSprite.setScale(0.6f, 0.6f);   // Scale down

    // --- CONSTANTS ---
    //Constants for positioning and scaling
    const float centerX = 800.0f;
    const float targetPlantHeight = 200.0f;
    float seedScale = seedTex.getSize().y > 0 ? targetPlantHeight / static_cast<float>(seedTex.getSize().y) : 1.0f;
    float sproutScale = sproutTex.getSize().y > 0 ? targetPlantHeight / static_cast<float>(sproutTex.getSize().y) : 1.0f;

    // --- UI BUTTONS ---
    // Create all UI buttons    
    RoundedButton btnStart(centerX - 100, 380, 200, 60, "Start", font);
    RoundedButton btnSettings(centerX - 100, 460, 200, 60, "Settings", font);
    RoundedButton btnControls(centerX - 100, 540, 200, 60, "Controls", font);
    RoundedButton btnExit(centerX - 100, 620, 200, 60, "Exit", font);
    RoundedButton btnVolUp(centerX + 170, 340, 60, 60, "+", font);
    RoundedButton btnVolDown(centerX - 230, 340, 60, 60, "-", font);
    RoundedButton btnBack(60, 60, 120, 50, "Back", font);
    RoundedButton btnSunToggle(1160, grassTopY + 40, 120, 50, "SUN: OFF", font);
    RoundedButton btnFert(1300, grassTopY + 40, 150, 50, "FERTILIZER", font);
    RoundedButton btnWater(1470, grassTopY + 40, 120, 50, "WATER", font);
    RoundedButton btnNewPlant(centerX - 250, 520, 240, 60, "Plant New Flower", font);
    RoundedButton btnWinExit(centerX + 10, 520, 240, 60, "Exit", font);
    // Exit confirmation buttons
    RoundedButton btnExitYes(centerX - 170, 520, 160, 60, "Yes", font);
    RoundedButton btnExitNo(centerX + 10, 520, 160, 60, "No", font);

    vector<RoundedButton*> menuButtons = { &btnStart, &btnSettings, &btnControls, &btnExit }; // Menu buttons for navigation
    int selectedMenuIndex = 0;   // Currently selected menu button index

    // --- GAME VARIABLES ---
    //All game variables needed for simulation
    ParticleSystem particles;
    GameState currentState = INTRO;
    float volume = 30.0f;
    bool musicOn = true, sfxOn = true;
    int selectedFlowerIndex = 0;         // selection index for plants
    int keyboardFlowerIndex = 0;         // keyboard-driven selection
    int growthStage = 0;
    float growthProgress = 0.0f;
    float dayCycle = 0.0f;
    bool isRaining = false, isSunny = false;
    float plantHealth = 100.0f, waterLevel = 50.0f, fertilizerLevel = 0.0f;
    bool isDead = false, deathSoundPlayed = false, bloomSoundPlayed = false;
    float deathFade = 0.0f;
    PlantGenetics currentGenetics = plantDB[0];  // Currently selected plant genetics
    Text needsText;
    needsText.setFont(statsFont);
    needsText.setCharacterSize(18);
    needsText.setFillColor(Color::Yellow);

    Clock gameClock;        // Day timer
    int elapsedDays = 1;    // Days passed
    float dayTimer = 0.0f;      // Timer for day progression

    Clock dtClock;

    // --- ALERT STATE ---
    string alertMessage;
    bool alertActive = false;

    // --- EXIT PROMPT STATE ---
    bool exitPrompt = false;
    bool storedRain = false;

    //Lambda function is used for Critical alert computation for plant needs
    auto computeCriticalAlert = [&](float water, float health, bool sunNeeded, bool sunny, float dayPhase) -> string {
        const float WATER_CRIT = 20.0f;
        const float HEALTH_CRIT = 45.0f;
        if (health < HEALTH_CRIT) return "Critical Health! Balance resources!";
        if (water < WATER_CRIT) return "Water the Plant!";
        if (sunNeeded && !sunny && dayPhase < 0.5f) return "Provide Sunlight!";
        if (!sunNeeded && sunny) return "Provide Shade (turn Sun OFF)!";
        return "";
        };
    // Lambda function to restore control buttons after prompt
    auto restoreControls = [&]() {
        if (!isDead && growthStage < 2) {
            btnFert.setDisabled(false);
            btnWater.setDisabled(false);
            btnSunToggle.setDisabled(dayCycle >= 0.5f);
        }
        };
    // Lambda function to pause the game for exit prompt
    auto pauseForPrompt = [&]() {
        exitPrompt = true;
        storedRain = isRaining;
        isRaining = false;
        btnSunToggle.setDisabled(true);
        btnFert.setDisabled(true);
        btnWater.setDisabled(true);
        };
    // Lambda function to resume game from exit prompt
    auto resumeFromPrompt = [&]() {
        exitPrompt = false;
        if (!isDead && growthStage < 2) {
            isRaining = storedRain;
            restoreControls();
        }
        };

    // ==========================================
    // MAIN GAME LOOP
    // ==========================================
    // Main application loop for handling events and rendering
    while (window.isOpen()) {
        Time dtTime = dtClock.restart();
        float dt = dtTime.asSeconds();

        // Update menu button selection visuals
        if (currentState == MENU) {
            for (int i = 0; i < static_cast<int>(menuButtons.size()); i++) {
                menuButtons[i]->setSelected(i == selectedMenuIndex);
            }
        }
        //Events handling loop
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) window.close();

            // --- KEYBOARD INPUT ---
            // Global key handling
            if (event.type == Event::KeyPressed) {
                if (event.key.code == Keyboard::Escape) {
                    if (currentState == GAME) {
                        // Only show prompt while planting (alive and not bloomed)
                        if (isDead) {
                            exitPrompt = false;
                            currentState = MENU;
                            selectedMenuIndex = 0;
                            isRaining = false;
                            if (musicOn) bgMusic.play();
                            continue;
                        }
                        if (growthStage == 2) {
                            exitPrompt = false;
                            currentState = MENU;
                            selectedMenuIndex = 0;
                            isRaining = false;
                            if (musicOn) bgMusic.play();
                            continue;
                        }
                        if (!exitPrompt) pauseForPrompt();
                        else resumeFromPrompt();
                    }
                    else if (currentState == INTRO || currentState == MENU) {
                        window.close();
                    }
                    else {
                        currentState = MENU;
                        selectedMenuIndex = 0;
                    }
                    continue;
                }

                // Exit prompt shortcuts (Enter = Yes, Backspace = No) -- only during planting
                if (currentState == GAME && exitPrompt) {
                    if (event.key.code == Keyboard::Return) {
                        exitPrompt = false;
                        currentState = MENU;
                        selectedMenuIndex = 0;
                        isRaining = false;
                        if (musicOn) bgMusic.play();
                        continue;
                    }
                    if (event.key.code == Keyboard::BackSpace) {
                        resumeFromPrompt();
                        continue;
                    }
                }
                // Intro screen skip
                if (currentState == INTRO && event.key.code == Keyboard::Space) {
                    if (sfxOn) clickSound.play();
                    currentState = MENU;
                    continue;
                }
                // Menu navigation
                if (currentState == MENU) {
                    if (event.key.code == Keyboard::Up) {
                        selectedMenuIndex--;
                        if (selectedMenuIndex < 0) selectedMenuIndex = static_cast<int>(menuButtons.size()) - 1;
                    }
                    if (event.key.code == Keyboard::Down) {
                        selectedMenuIndex++;
                        if (selectedMenuIndex >= static_cast<int>(menuButtons.size())) selectedMenuIndex = 0;
                    }
                    if (event.key.code == Keyboard::Return || event.key.code == Keyboard::Space) {
                        if (sfxOn) clickSound.play();
                        switch (selectedMenuIndex) {
                        case 0: currentState = SELECTION; break;
                        case 1: currentState = SETTINGS; break;
                        case 2: currentState = CONTROLS; break;
                        case 3: window.close(); break;
                        }
                        continue;
                    }
                }
                // Back to menu from settings or controls
                if ((currentState == SETTINGS || currentState == CONTROLS) &&
                    (event.key.code == Keyboard::BackSpace)) {
                    currentState = MENU;
                    selectedMenuIndex = 0;
                }
                // Flower selection navigation
                if (currentState == SELECTION) {
                    if (event.key.code == Keyboard::Left) {
                        keyboardFlowerIndex = (keyboardFlowerIndex + 9) % 10;
                        selectedFlowerIndex = keyboardFlowerIndex;
                    }
                    if (event.key.code == Keyboard::Right) {
                        keyboardFlowerIndex = (keyboardFlowerIndex + 1) % 10;
                        selectedFlowerIndex = keyboardFlowerIndex;
                    }
                    if (event.key.code == Keyboard::Up) {
                        keyboardFlowerIndex = (keyboardFlowerIndex + 5) % 10;
                        selectedFlowerIndex = keyboardFlowerIndex;
                    }
                    if (event.key.code == Keyboard::Down) {
                        keyboardFlowerIndex = (keyboardFlowerIndex + 5) % 10;
                        selectedFlowerIndex = keyboardFlowerIndex;
                    }
                    // Confirm flower selection
                    if (event.key.code == Keyboard::Return || event.key.code == Keyboard::Space) {
                        selectedFlowerIndex = keyboardFlowerIndex;
                        currentGenetics = plantDB[selectedFlowerIndex];
                        growthStage = 0;
                        growthProgress = 0.0f;
                        fertilizerLevel = 0;
                        plantHealth = 100;
                        waterLevel = 50;
                        isDead = false;
                        deathFade = 0;
                        dayCycle = 0;
                        deathSoundPlayed = false;
                        bloomSoundPlayed = false;
                        elapsedDays = 1;
                        dayTimer = 0.0f;
                        gameClock.restart();
                        if (musicOn) bgMusic.play();
                        particles.emit(Vector2f(centerX, grassTopY - 50), 30, Color::Yellow, 5.0f);
                        currentState = GAME;
                    }
                }
                // In-game controls for watering, sun toggle, and fertilizing
                if (currentState == GAME && !exitPrompt && !isDead && growthStage < 2) {
                    if (event.key.code == Keyboard::W) {
                        isRaining = true;
                        if (sfxOn) waterSound.play();
                    }
                    if (event.key.code == Keyboard::S && dayCycle < 0.5f) {
                        isSunny = !isSunny;
                        btnSunToggle.text.setString(isSunny ? "SUN: ON" : "SUN: OFF");
                    }
                    if (event.key.code == Keyboard::F) {
                        fertilizerLevel = min(100.0f, fertilizerLevel + 20.0f);
                        if (growthStage < 2) growthProgress += 15.0f;
                        particles.emit(Vector2f(centerX, grassTopY - 20), 20, Color::Green, 3.0f);
                    }
                }
            }
            // Stop watering on key release
            if (event.type == Event::KeyReleased) {
                if (currentState == GAME && !exitPrompt && event.key.code == Keyboard::W) {
                    isRaining = false;
                }
            }

            // --- MOUSE INPUT ---
            // Handle mouse button presses
            if (event.type == Event::MouseButtonPressed && event.mouseButton.button == Mouse::Left) {

                // If prompt is open, only handle prompt buttons
                if (currentState == GAME && exitPrompt) {
                    if (btnExitYes.isMouseOver(window)) {
                        exitPrompt = false;
                        currentState = MENU;
                        selectedMenuIndex = 0;
                        isRaining = false;
                        if (musicOn) bgMusic.play();
                    }
                    else if (btnExitNo.isMouseOver(window)) {
                        resumeFromPrompt();
                    }
                    continue;
                }
                // Handle buttons based on current game state
                if (currentState == INTRO) {
                    currentState = MENU;
                }

                else if (currentState == MENU) {
                    if (btnStart.isMouseOver(window)) { if (sfxOn) clickSound.play(); currentState = SELECTION; continue; }
                    else if (btnSettings.isMouseOver(window)) { if (sfxOn) clickSound.play(); currentState = SETTINGS; continue; }
                    else if (btnControls.isMouseOver(window)) { if (sfxOn) clickSound.play(); currentState = CONTROLS; continue; }
                    else if (btnExit.isMouseOver(window)) { if (sfxOn) clickSound.play(); window.close(); }
                }

                else if (currentState == SETTINGS) {
                    if (btnBack.isMouseOver(window)) { currentState = MENU; continue; }
                    if (btnVolUp.isMouseOver(window)) { volume = min(100.0f, volume + 10.0f); bgMusic.setVolume(volume); }
                    if (btnVolDown.isMouseOver(window)) { volume = max(0.0f, volume - 10.0f); bgMusic.setVolume(volume); }
                    int mx = event.mouseButton.x, my = event.mouseButton.y;
                    if (mx > centerX - 150 && mx < centerX + 150 && my > 440 && my < 500) { musicOn = !musicOn; musicOn ? bgMusic.play() : bgMusic.pause(); }
                    if (mx > centerX - 150 && mx < centerX + 150 && my > 530 && my < 590) { sfxOn = !sfxOn; }
                }
                else if (currentState == CONTROLS) {
                    if (btnBack.isMouseOver(window)) { currentState = MENU; continue; }
                }
                else if (currentState == SELECTION) {
                    if (btnBack.isMouseOver(window)) { currentState = MENU; continue; }
                    float startX = 280, startY = 300;
                    for (int i = 0; i < 10; i++) {
                        float x = startX + (i % 5) * 240;
                        float y = startY + (i / 5) * 240;
                        if (event.mouseButton.x >= x && event.mouseButton.x <= x + 130 &&
                            event.mouseButton.y >= y && event.mouseButton.y <= y + 130) {
                            selectedFlowerIndex = i;
                            keyboardFlowerIndex = i;
                            currentGenetics = plantDB[i];
                            growthStage = 0;
                            growthProgress = 0.0f;
                            fertilizerLevel = 0;
                            plantHealth = 100;
                            waterLevel = 50;
                            isDead = false;
                            deathFade = 0;
                            dayCycle = 0;
                            deathSoundPlayed = false;
                            bloomSoundPlayed = false;
                            elapsedDays = 1;
                            dayTimer = 0.0f;
                            gameClock.restart();
                            if (musicOn) bgMusic.play();
                            particles.emit(Vector2f(centerX, grassTopY - 50), 30, Color::Yellow, 5.0f);
                            currentState = GAME;
                            break;
                        }
                    }
                }
                // In-game buttons
                else if (currentState == GAME && !isDead && growthStage < 2) {
                    if (btnSunToggle.isMouseOver(window) && !btnSunToggle.isDisabled) {
                        isSunny = !isSunny;
                        btnSunToggle.text.setString(isSunny ? "SUN: ON" : "SUN: OFF");
                    }
                    if (btnWater.isMouseOver(window) && !btnWater.isDisabled) {
                        isRaining = true;
                        if (sfxOn) waterSound.play();
                    }
                    if (btnFert.isMouseOver(window) && !btnFert.isDisabled) {
                        fertilizerLevel = min(100.0f, fertilizerLevel + 20.0f);
                        if (growthStage < 2) growthProgress += 15.0f;
                        particles.emit(Vector2f(centerX, grassTopY - 20), 20, Color::Green, 3.0f);
                    }
                }
                // Win screen buttons
                if (currentState == GAME && growthStage == 2) {
                    if (btnNewPlant.isMouseOver(window)) {
                        currentState = SELECTION;
                        if (musicOn) bgMusic.play();
                    }
                    if (btnWinExit.isMouseOver(window)) window.close();
                }
            }
            // Handle mouse button releases
            if (event.type == Event::MouseButtonReleased) {
                if (currentState == GAME && growthStage < 2 && !isDead && !exitPrompt) isRaining = false;
            }
        }

        // ==========================================
        // GAME LOGIC UPDATE
        // ==========================================
        // Update game state only if in GAME state and not in exit prompt
        if (currentState == GAME && !exitPrompt) {
            if (!isDead && growthStage < 2) {
                dayTimer += dt;
                if (dayTimer >= 20.0f) { elapsedDays++; dayTimer = 0.0f; }
                dayCycle += 0.0002f;
                if (dayCycle > 1.0f) dayCycle = 0.0f;
                // Update water and fertilizer levels
                if (waterLevel > 0) waterLevel -= 0.04f;
                if (fertilizerLevel > 0) fertilizerLevel -= 0.02f;
                // Handle raining effects
                if (isRaining) {
                    waterLevel = min(100.f, waterLevel + 0.4f);
                    particles.emitRain(Vector2f(centerX - 10, grassTopY - 250), 5);
                }
                // Calculate plant stress based on conditions
                float stress = 0.0f;
                float waterDiff = abs(waterLevel - currentGenetics.idealWater);
                if (waterDiff > 30.0f) stress += 0.1f;
                if (waterDiff > 50.0f) stress += 0.2f;
                // Sunlight stress calculation
                if (currentGenetics.needsSun) {
                    if (!isSunny && dayCycle < 0.5f) stress += 0.05f;
                }
                else {
                    if (isSunny) stress += 0.2f;
                }
                // Fertilizer stress calculation
                if (fertilizerLevel > 80.0f) {
                    stress += 0.3f * currentGenetics.nutrientSensitivity;
                }
                // Update plant health based on stress
                if (stress > 0) {
                    plantHealth -= stress;
                }
                else {
                    plantHealth = min(100.0f, plantHealth + 0.05f);
                }
                // Handle growth progression
                if (growthStage < 2 && stress < 0.1f) {
                    float growthMultiplier = 1.0f;
                    if (fertilizerLevel > 20.0f && fertilizerLevel < 80.0f) {
                        growthMultiplier = 2.5f;
                    }
                    bool lightConditionMet = (currentGenetics.needsSun == isSunny);
                    if (lightConditionMet && waterLevel > 10.0f) {
                        growthProgress += currentGenetics.growthRate * growthMultiplier;
                    }
                    if (growthProgress >= 100.0f) {
                        growthStage++;
                        growthProgress = 0.0f;
                        particles.emit(Vector2f(centerX, grassTopY - 50), 50, Color(255, 215, 0), 6.0f);
                    }
                }
                // Night sun toggle lock
                if (dayCycle >= 0.5f) {
                    btnSunToggle.setDisabled(true);
                    isSunny = false;
                    btnSunToggle.text.setString("SUN: OFF");
                }
                else {
                    btnSunToggle.setDisabled(false);
                }
                // Death handling
                if (plantHealth <= 0) {
                    isDead = true;
                    if (!deathSoundPlayed && sfxOn) {
                        deathSound.play();
                        bgMusic.pause();
                        deathSoundPlayed = true;
                    }
                }
            }
            // Disable controls on full growth or death
            if (growthStage == 2) {
                btnSunToggle.setDisabled(true);
                btnFert.setDisabled(true);
                btnWater.setDisabled(true);
                isSunny = false;
                isRaining = false;
            }
            // Disable controls on death
            if (isDead) {
                deathFade += 2.0f;
                btnSunToggle.setDisabled(true);
                btnFert.setDisabled(true);
                btnWater.setDisabled(true);
                isSunny = false;
                isRaining = false;
            }
            // Update plant sprite based on growth stage
            alertMessage.clear();
            alertActive = false;
            if (!isDead && growthStage < 2) {
                string msg = computeCriticalAlert(waterLevel, plantHealth, currentGenetics.needsSun, isSunny, dayCycle);
                if (!msg.empty()) { alertActive = true; alertMessage = msg; }
            }

            particles.update(dt);
        }

        // ==========================================
        // RENDERING
        // ==========================================
        window.clear();

        // --- INTRO SCREEN ---
        // Render intro screen
        if (currentState == INTRO) {
            window.draw(backgroundSprite);
            drawRoundedPanel(window, FloatRect(centerX - 500, 150, 1000, 600), 28.f, PANEL_DARK, Color::Transparent, 0.f);

            Text title("GARDEN GUIDE", titleFont, 85);
            FloatRect tr = title.getLocalBounds();
            title.setOrigin(tr.width / 2, tr.height / 2);
            title.setPosition(centerX, 220);
            title.setFillColor(Color(255, 228, 181));
            title.setOutlineColor(Color(139, 69, 19));
            title.setOutlineThickness(3);
            window.draw(title);

            Text mission;
            mission.setFont(font);
            mission.setCharacterSize(26);
            mission.setFillColor(Color::White);
            string msg = " Welcome, Gardener! Your goal is to grow \n\n"
                "the perfect plant by balancing nature's forces.\n\n"
                "      Every plant has unique genetics.\n\n"
                "Some love the Shade, others need Sun. ";
            mission.setString(msg);
            FloatRect mr = mission.getLocalBounds();
            mission.setOrigin(mr.left + mr.width / 2.0f, mr.top);
            mission.setPosition(centerX, 320);
            window.draw(mission);

            int listY = 540;
            int gap = 40;
            auto drawItem = [&](string txt, Color c, int offset) {
                Text t(txt, font, 28);
                FloatRect bounds = t.getLocalBounds();
                t.setOrigin(bounds.width / 2, 0);
                t.setPosition(centerX, static_cast<float>(listY + (offset * gap)));
                t.setFillColor(c);
                window.draw(t);
                };
            // List of plant needs
            drawItem("- WATER hydrates the soil (Cyan) -", Color::Cyan, 0);
            drawItem("- SUNLIGHT warms the plant (Yellow) -", Color::Yellow, 1);
            drawItem("- FERTILIZER boosts growth (Orange) -", Color(255, 165, 0), 2);
            // Start prompt with pulsing effect
            Text startText("PRESS SPACE OR CLICK TO START", titleFont, 42);
            FloatRect sr = startText.getLocalBounds();
            startText.setOrigin(sr.width / 2, sr.height / 2);
            startText.setPosition(centerX, 700);
            static Clock pulseClock;
            float time = pulseClock.getElapsedTime().asSeconds();
            float alpha = (sin(time * 3.0f) + 1.0f) / 2.0f;
            int opacity = 50 + static_cast<int>(alpha * 205);
            startText.setFillColor(Color(255, 255, 255, opacity));
            window.draw(startText);

            // ESC hint
            Text escHint("[ESC] Exit", font, 20);
            escHint.setPosition(20, 860);
            escHint.setFillColor(Color(200, 200, 200));
            window.draw(escHint);
        }

        // --- MENU ---
        // Render main menu
        else if (currentState == MENU) {
            window.draw(backgroundSprite);
            drawRoundedPanel(window, FloatRect(centerX - 550, 90, 1100, 120), 22.f, TITLE_PANEL, Color::Transparent, 0.f);
            // Title text
            Text title("VIRTUAL GARDEN SIMULATOR", titleFont, 72);
            FloatRect tr = title.getLocalBounds();
            title.setOrigin(tr.width / 2.0f, tr.height / 2.0f);
            title.setPosition(centerX, 140);
            window.draw(title);
            // Navigation hint
            Text navHint("Use UP / DOWN to navigate • ENTER/SPACE to select • ESC to exit", font, 24);
            navHint.setStyle(Text::Bold);
            navHint.setFillColor(Color(255, 230, 150));
            navHint.setOutlineColor(Color(0, 0, 0));
            navHint.setOutlineThickness(2);
            FloatRect nhb = navHint.getLocalBounds();
            navHint.setPosition(centerX - nhb.width / 2, 220);
            window.draw(navHint);
            // Draw menu buttons
            btnStart.isMouseOver(window);
            btnStart.draw(window);
            btnSettings.isMouseOver(window);
            btnSettings.draw(window);
            btnControls.isMouseOver(window);
            btnControls.draw(window);
            btnExit.isMouseOver(window);
            btnExit.draw(window);
        }

        // --- SETTINGS ---
        // Render settings screen
        else if (currentState == SETTINGS) {
            window.draw(backgroundSprite);
            drawRoundedPanel(window, FloatRect(centerX - 250, 75, 500, 100), 22.f, TITLE_PANEL, Color::Transparent, 0.f);

            Text title("SETTINGS", titleFont, 60);
            FloatRect tr = title.getLocalBounds();
            title.setOrigin(tr.width / 2, tr.height / 2);
            title.setPosition(centerX, 115);
            title.setFillColor(Color::White);
            title.setOutlineColor(Color::Black);
            title.setOutlineThickness(2);
            window.draw(title);

            btnBack.isMouseOver(window);
            btnBack.draw(window);

            drawRoundedPanel(window, FloatRect(centerX - 300, 310, 600, 380), 20.f, PANEL_DARK, Color::Transparent, 0.f);
            // Settings panel
            Text txt;
            txt.setFont(font);
            txt.setCharacterSize(36);
            txt.setFillColor(Color::White);
            txt.setOutlineColor(Color::Black);
            txt.setOutlineThickness(2);
            // Volume control
            txt.setString("Volume: " + to_string((int)volume) + "%");
            FloatRect vr = txt.getLocalBounds();
            txt.setOrigin(vr.width / 2, vr.height / 2);
            txt.setPosition(centerX, 370);
            window.draw(txt);
            // Volume buttons
            btnVolDown.isMouseOver(window);
            btnVolDown.draw(window);
            btnVolUp.isMouseOver(window);
            btnVolUp.draw(window);
            // Music toggle
            drawRoundedPanel(window, FloatRect(centerX - 150, 440, 300, 60), 18.f, BTN_NORMAL, Color::Transparent, 0.f);
            txt.setString("Music: " + string(musicOn ? "ON" : "OFF"));
            FloatRect mmr = txt.getLocalBounds();
            txt.setOrigin(mmr.width / 2, mmr.height / 2);
            txt.setPosition(centerX, 470);
            window.draw(txt);
            // SFX toggle
            drawRoundedPanel(window, FloatRect(centerX - 150, 530, 300, 60), 18.f, BTN_NORMAL, Color::Transparent, 0.f);
            txt.setString("SFX: " + string(sfxOn ? "ON" : "OFF"));
            FloatRect sfxr = txt.getLocalBounds();
            txt.setOrigin(sfxr.width / 2, sfxr.height / 2);
            txt.setPosition(centerX, 560);
            window.draw(txt);
            // Back hint
            drawRoundedPanel(window, FloatRect(centerX - 200, 713, 400, 35), 12.f, Color(0, 0, 0, 140), Color::Transparent, 0.f);
            Text backHint("[ESC] or [BACKSPACE] to go back", font, 18);
            FloatRect bh = backHint.getLocalBounds();
            backHint.setOrigin(bh.width / 2, bh.height / 2);
            backHint.setPosition(centerX, 728);
            backHint.setFillColor(Color::White);
            window.draw(backHint);
        }

        // Render controls screen

        else if (currentState == CONTROLS) {
            window.draw(backgroundSprite);

            drawRoundedPanel(window, FloatRect(centerX - 250, 75, 500, 100), 22.f, TITLE_PANEL, Color::Transparent, 0.f);

            Text title("CONTROLS", titleFont, 60);
            FloatRect tr = title.getLocalBounds();
            title.setOrigin(tr.width / 2, tr.height / 2);
            title.setPosition(centerX, 115);
            title.setFillColor(Color::White);
            title.setOutlineColor(Color::Black);
            title.setOutlineThickness(2);
            window.draw(title);

            btnBack.isMouseOver(window);
            btnBack.draw(window);

            drawRoundedPanel(window, FloatRect(centerX - 400, 230, 800, 500), 22.f, PANEL_DARK, Color::Transparent, 0.f);

            // Controls panel
            float startY = 280.0f;
            float lineHeight = 38.0f;
            // Menu Controls
            Text menuHeader("--- MENU CONTROLS ---", font, 24);
            FloatRect mhr = menuHeader.getLocalBounds();
            menuHeader.setOrigin(mhr.width / 2, mhr.height / 2);
            menuHeader.setPosition(centerX, startY);
            menuHeader.setFillColor(Color(255, 200, 100));
            menuHeader.setStyle(Text::Bold);
            window.draw(menuHeader);

            // List of menu controls

            vector<pair<string, string>> menuControls = {
                {"[SPACE]", "Start game / Confirm selection"},
                {"[ESC]", "Exit game / Return to menu"},
                {"[UP / DOWN]", "Navigate menu options"},
                {"[ENTER]", "Confirm menu selection"},
                {"[BACKSPACE]", "Go back to previous screen"}
            };

            // Display menu controls

            for (size_t i = 0; i < menuControls.size(); i++) {
                float yPos = startY + 40 + i * lineHeight;

                Text keyText(menuControls[i].first, font, 22);
                keyText.setPosition(centerX - 350, yPos);
                keyText.setFillColor(Color::Cyan);
                keyText.setStyle(Text::Bold);
                window.draw(keyText);

                Text actionText(menuControls[i].second, font, 22);
                actionText.setPosition(centerX - 150, yPos);
                actionText.setFillColor(Color::White);
                window.draw(actionText);
            }
            // In-Game Controls
            Text gameHeader("--- IN GAME CONTROLS ---", font, 24);
            FloatRect ghr = gameHeader.getLocalBounds();
            gameHeader.setOrigin(ghr.width / 2, ghr.height / 2);
            gameHeader.setPosition(centerX, startY + 250);
            gameHeader.setFillColor(Color(255, 200, 100));
            gameHeader.setStyle(Text::Bold);
            window.draw(gameHeader);
            // List of in-game controls
            vector<pair<string, string>> gameControls = {
                {"[W]", "Water the plant (hold)"},
                {"[S]", "Toggle sunlight (daytime only)"},
                {"[F]", "Add fertilizer"},
                {"[ESC]", "Return to main menu"}
            };
            // Display in-game controls
            for (size_t i = 0; i < gameControls.size(); i++) {
                float yPos = startY + 290 + i * lineHeight;

                Text keyText(gameControls[i].first, font, 22);
                keyText.setPosition(centerX - 350, yPos);
                keyText.setFillColor(Color::Yellow);
                keyText.setStyle(Text::Bold);
                window.draw(keyText);

                Text actionText(gameControls[i].second, font, 22);
                actionText.setPosition(centerX - 150, yPos);
                actionText.setFillColor(Color::White);
                window.draw(actionText);
            }
            // Back hint
            Text mouseTitle("Mouse:  Click buttons to interact | Hold WATER button to water", font, 18);
            FloatRect mt = mouseTitle.getLocalBounds();
            mouseTitle.setOrigin(mt.width / 2, 0);
            mouseTitle.setPosition(centerX, 710);
            mouseTitle.setFillColor(Color(200, 200, 200));
            window.draw(mouseTitle);
        }

        // Render flower selection screen
        else if (currentState == SELECTION) {
            window.clear(Color(40, 44, 52));
            // Selection screen
            Text header("Select a Plant to Grow", titleFont, 50);
            FloatRect tr = header.getLocalBounds();
            header.setOrigin(tr.width / 2.0f, tr.height / 2.0f);
            header.setPosition(centerX, 100);
            header.setFillColor(Color::White);
            window.draw(header);

            btnBack.isMouseOver(window);
            btnBack.draw(window);

            float selStartX = 280, selStartY = 300;
            Vector2i mousePos = Mouse::getPosition(window);
            //  Determine hover index based on mouse position
            int hoverIndex = -1; // -1 means no hover
            for (int i = 0; i < 10; i++) { // check each flower thumbnail
                float x = selStartX + (i % 5) * 240;
                float y = selStartY + (i / 5) * 240;
                if (mousePos.x >= x && mousePos.x <= x + 120 && mousePos.y >= y && mousePos.y <= y + 120) {
                    hoverIndex = i;
                }
            }
            // Draw flower thumbnails
            for (int i = 0; i < 10; i++) {
                Sprite thumb(flowerTextures[i]);
                thumb.setScale(120.f / thumb.getLocalBounds().width, 120.f / thumb.getLocalBounds().height);
                float x = selStartX + (i % 5) * 240;
                float y = selStartY + (i / 5) * 240;
                thumb.setPosition(x, y);

                RectangleShape box(Vector2f(140, 140));
                box.setPosition(x - 10, y - 10);
                box.setFillColor(Color(255, 255, 255, 20));
                box.setOutlineColor(Color::White);
                box.setOutlineThickness(2);

                // Single outline: hover has priority; if no hover, show keyboard selection
                if (i == hoverIndex || (hoverIndex == -1 && i == selectedFlowerIndex)) {
                    box.setOutlineColor(Color::Yellow);
                    box.setOutlineThickness(4);
                    // tooltip aligned based on position
                    Text info;
                    info.setFont(font);
                    info.setCharacterSize(20);
                    info.setFillColor(Color::Yellow);
                    info.setString(plantDB[i].plantName + "\nWater: ~" + to_string((int)plantDB[i].idealWater) + "%\n" +
                        string(plantDB[i].needsSun ? "Needs:  Sun" : "Needs:  Shade"));
                    FloatRect ib = info.getLocalBounds();
                    int col = i % 5;
                    int row = i / 5;
                    if (col == 0) { // leftmost: place to the left
                        info.setOrigin(ib.width, 0);
                        info.setPosition(x - 26, y);
                    }
                    else if (col == 4) { // rightmost: place to the right
                        info.setOrigin(0, 0);
                        info.setPosition(x + 140 + 12, y);
                    }
                    else if (row == 0) { // top row: place above
                        info.setOrigin(ib.width / 2, ib.height);
                        info.setPosition(x + 60, y - 30);
                    }
                    else { // bottom row: place below
                        info.setOrigin(ib.width / 2, 0);
                        info.setPosition(x + 60, y + 140 + 30);
                    }
                    window.draw(info);
                }
                // Draw thumbnail and box
                window.draw(box);
                window.draw(thumb);

                // Plant name label
                Text label(plantDB[i].plantName, font, 18);
                FloatRect lr = label.getLocalBounds();
                label.setOrigin(lr.width / 2, 0);
                label.setPosition(x + 60, y + 145);
                label.setFillColor(Color::White);
                window.draw(label);
            }

            // Hint text
            Text hint("Use ESC to go Back to Menu  |  Use LEFT/RIGHT to Select | ENTER/SPACE to Confirm", font, 18);
            hint.setPosition(20, 860);
            hint.setFillColor(Color(200, 200, 200));
            window.draw(hint);

            particles.draw(window);
        }
        // --- GAMEPLAY ---
        // Render gameplay screen
        else if (currentState == GAME) {
            bool freezeEnv = (growthStage == 2);
            if (freezeEnv || isDead) {
                isRaining = false;
                btnSunToggle.setDisabled(true);
                btnFert.setDisabled(true);
                btnWater.setDisabled(true);
                isSunny = false;
            }
            else {
                btnFert.setDisabled(false);
                btnWater.setDisabled(false);
            }

            // Sky gradient - fills entire screen behind soil
            // Dynamic colors based on dayCycle
            VertexArray sky(Quads, 4);
            sky[0].position = Vector2f(0, 0);
            sky[1].position = Vector2f(1600, 0);
            sky[2].position = Vector2f(1600, 900);
            sky[3].position = Vector2f(0, 900);
            // Determine sky colors based on time of day
            Color topColor, bottomColor;
            if (dayCycle < 0.2f) {
                topColor = Color(100, 150, 255);
                bottomColor = Color(200, 230, 255);
            }

            else if (dayCycle < 0.5f) {
                topColor = Color(0, 100, 200);
                bottomColor = Color(135, 206, 235);
            }
            else if (dayCycle < 0.7f) {
                topColor = Color(50, 0, 100);
                bottomColor = Color(255, 150, 50);
            }
            else {
                topColor = Color(10, 10, 30);
                bottomColor = Color(20, 20, 50);
            }
            // Apply colors to sky vertices
            sky[0].color = topColor;
            sky[1].color = topColor;
            sky[2].color = bottomColor;
            sky[3].color = bottomColor;
            window.draw(sky);

            // Sun position and rendering
            float sunX = 100 + (dayCycle * 2.0f * 1400);
            float sunY = 120 + (sin(dayCycle * 3.14159f) * 60);
            if (dayCycle < 0.6f) {
                sunSprite.setPosition(sunX, sunY);
                sunSprite.setColor(Color(255, 255, 255, 255));
                window.draw(sunSprite);
                // Sun rays
                if (isSunny && !freezeEnv) {
                    VertexArray rays(Triangles, 3);
                    rays[0].position = Vector2f(sunX, sunY);
                    rays[0].color = Color(255, 255, 0, 100);
                    rays[1].position = Vector2f(centerX - 50, grassTopY);
                    rays[1].color = Color::Transparent;
                    rays[2].position = Vector2f(centerX + 50, grassTopY);
                    rays[2].color = Color::Transparent;
                    window.draw(rays);
                }
            }

            // Soil - positioned at bottom
            Uint8 darkness = static_cast<Uint8>(255 - (waterLevel * 1.0f));
            if (darkness < 120) darkness = 120;
            soilSprite.setColor(Color(darkness, darkness, darkness));
            window.draw(soilSprite);

            // Plant - positioned on/in soil 
            Texture* currentTex = nullptr;
            float scale = 0.5f;
            // Determine plant texture and scale based on growth stage
            if (growthStage == 0) {
                currentTex = &seedTex;
                scale = seedScale;
            }

            else if (growthStage == 1) {
                currentTex = &sproutTex;
                scale = sproutScale;
            }
            else {
                currentTex = &flowerTextures[selectedFlowerIndex];
                if (currentTex->getSize().y > 0) {
                    scale = 280.0f / static_cast<float>(currentTex->getSize().y);
                }
            }
            // Draw plant sprite
            gamePlantSprite.setTexture(*currentTex, true);
            gamePlantSprite.setScale(scale, scale);
            FloatRect bounds = gamePlantSprite.getLocalBounds();
            gamePlantSprite.setOrigin(bounds.width / 2.0f, bounds.height);
            gamePlantSprite.setPosition(centerX, grassTopY + 270);
            window.draw(gamePlantSprite);

            // Watering can
            if (isRaining) {
                potSprite.setPosition(centerX + 70, grassTopY - 300);
                potSprite.setRotation(-30);
                window.draw(potSprite);
            }
            // Particles (rain, fertilizer effects)
            particles.draw(window);

            // Night overlay
            if (dayCycle > 0.6f) {
                RectangleShape night(Vector2f(1600, 900));
                night.setFillColor(Color(0, 0, 0, 150));
                window.draw(night);
            }

            // HUD Panel (longer + outlined labels)
            drawRoundedPanel(window, FloatRect(20, 20, 520, 240), 18.f, HUD_PANEL, Color::Transparent, 0.f);
            // Stats labels and bars
            Text label;
            label.setFont(statsFont);
            label.setCharacterSize(20);
            label.setFillColor(HUD_TEXT);
            label.setOutlineColor(Color::White);
            label.setOutlineThickness(0.75f);

            float barX = 160.f;
            float barW = 320.f; // longer bars

            label.setString("Health");
            label.setPosition(40, 35);
            window.draw(label);
            drawRoundedProgressBar(window, barX, 40, barW, 18, plantHealth, 100.0f, Color::Red);

            label.setString("Water");
            label.setPosition(40, 70);
            window.draw(label);
            drawRoundedProgressBar(window, barX, 75, barW, 18, waterLevel, 100.0f, Color::Cyan);

            label.setString("Fertilizer");
            label.setPosition(40, 105);
            window.draw(label);
            drawRoundedProgressBar(window, barX, 110, barW, 18, fertilizerLevel, 100.0f, Color(139, 69, 19));

            label.setString("Growth");
            label.setPosition(40, 140);
            window.draw(label);
            drawRoundedProgressBar(window, barX, 145, barW, 18, min(growthProgress, 100.0f), 100.0f, Color::Green);

            // Plant info
            string bio = "Plant: " + currentGenetics.plantName + " | Needs: " +
                string(currentGenetics.needsSun ? "Sun" : "Shade") +
                " | Water: ~" + to_string((int)currentGenetics.idealWater) + "%";
            needsText.setString(bio);
            needsText.setPosition(40, 175);
            needsText.setCharacterSize(15);
            needsText.setFillColor(Color::Yellow);
            window.draw(needsText);

            // Controls hint in HUD

            Text controlHint("[W] Water  [S] Sun  [F] Fertilizer  [ESC] Menu", font, 13);
            controlHint.setPosition(40, 195);
            controlHint.setFillColor(Color(180, 180, 180));
            window.draw(controlHint);

            // Day counter (top right)
            Text dayCounter;
            dayCounter.setFont(statsFont);
            dayCounter.setCharacterSize(32);
            dayCounter.setFillColor(Color::White);
            dayCounter.setOutlineColor(Color::Black);
            dayCounter.setOutlineThickness(2);
            dayCounter.setString("Day:  " + to_string(elapsedDays));
            FloatRect dr = dayCounter.getLocalBounds();
            dayCounter.setPosition(1500 - dr.width, 40);
            window.draw(dayCounter);

            // Control buttons - disable hover when exitPrompt is true
            if (!exitPrompt) {
                btnSunToggle.isMouseOver(window);
                btnWater.isMouseOver(window);
                btnFert.isMouseOver(window);
            }
            btnSunToggle.draw(window);
            btnWater.draw(window);
            btnFert.draw(window);

            // --- ALERT RENDER ---
            // Critical alerts with pulsing effect
            if (alertActive) {
                static Clock alertPulseClock;
                float pulse = 0.08f * sin(alertPulseClock.getElapsedTime().asSeconds() * 6.0f);
                Text alert;
                alert.setFont(statsFont);
                alert.setString(alertMessage);
                alert.setCharacterSize(30);
                alert.setFillColor(Color::Red);
                alert.setOutlineColor(Color::Black);
                alert.setOutlineThickness(2);
                FloatRect ab = alert.getLocalBounds();
                alert.setOrigin(ab.width / 2, ab.height / 2);
                alert.setPosition(centerX, grassTopY - 220);
                alert.setScale(1.0f + pulse, 1.0f + pulse);
                window.draw(alert);
            }

            // Win screen
            // Plant fully grown
            if (growthStage == 2) {
                if (!bloomSoundPlayed && sfxOn) {
                    bgMusic.pause();
                    bloomSound.play();
                    bloomSoundPlayed = true;
                }
                // Semi-transparent overlay
                RectangleShape winOverlay(Vector2f(1600, 900));
                winOverlay.setFillColor(Color(0, 0, 0, 150));
                window.draw(winOverlay);
                // Win text
                Text winText("PLANT BLOOMED!", titleFont, 95);
                winText.setFillColor(Color::Green);
                winText.setOutlineColor(Color::White);
                winText.setOutlineThickness(4);
                FloatRect wtr = winText.getLocalBounds();
                winText.setOrigin(wtr.width / 2, wtr.height / 2);
                winText.setPosition(centerX, 320);
                window.draw(winText);
                // Plant name and days taken
                Text plantNameText(currentGenetics.plantName + " has reached full maturity!", font, 36);
                FloatRect pr = plantNameText.getLocalBounds();
                plantNameText.setOrigin(pr.width / 2, pr.height / 2);
                plantNameText.setPosition(centerX, 410);
                plantNameText.setFillColor(Color::Yellow);
                window.draw(plantNameText);

                Text daysText("Completed in " + to_string(elapsedDays) + " days!", font, 28);
                FloatRect dtr = daysText.getLocalBounds();
                daysText.setOrigin(dtr.width / 2, dtr.height / 2);
                daysText.setPosition(centerX, 470);
                daysText.setFillColor(Color::White);
                window.draw(daysText);
                // New Plant and Exit buttons
                btnNewPlant.isMouseOver(window);
                btnNewPlant.draw(window);
                btnWinExit.isMouseOver(window);
                btnWinExit.draw(window);
            }

            // Death screen

            if (isDead) {       // Plant has died
                RectangleShape fade(Vector2f(1600, 900));
                fade.setFillColor(Color(0, 0, 0, static_cast<Uint8>(min(255.f, deathFade))));
                window.draw(fade);

                if (deathFade > 150) {      // show death text after fade-in
                    Text deadTxt("PLANT DIED", titleFont, 85);
                    deadTxt.setFillColor(Color::Red);
                    deadTxt.setOutlineColor(Color::Black);
                    deadTxt.setOutlineThickness(3);
                    FloatRect deadtr = deadTxt.getLocalBounds();
                    deadTxt.setOrigin(deadtr.width / 2, deadtr.height / 2);
                    deadTxt.setPosition(centerX, 400);
                    window.draw(deadTxt);

                    Text reason("Health reached zero. Try balancing water, sunlight, and fertilizer!", font, 28);       // death reason
                    FloatRect rr = reason.getLocalBounds();
                    reason.setOrigin(rr.width / 2, rr.height / 2);
                    reason.setPosition(centerX, 500);
                    reason.setFillColor(Color::White);
                    window.draw(reason);

                    Text escHint("Press [ESC] to return to menu", font, 24);        // exit hint
                    FloatRect eh = escHint.getLocalBounds();
                    escHint.setOrigin(eh.width / 2, eh.height / 2);
                    escHint.setPosition(centerX, 580);
                    escHint.setFillColor(Color(200, 200, 200));
                    window.draw(escHint);
                }
            }

            // Exit confirmation overlay (only when alive and not fully grown)
            if (exitPrompt && !isDead && growthStage < 2) {
                RectangleShape overlay(Vector2f(1600, 900)); // full screen
                overlay.setFillColor(Color(0, 0, 0, 180));  // semi-transparent dark overlay  
                window.draw(overlay); // draw overlay first

                FloatRect dialogArea(centerX - 320, 320, 640, 260); // centered dialog
                drawRoundedPanel(window, dialogArea, 18.f, Color(40, 40, 40, 230), Color::White, 2.f); //draw dialog box

                Text prompt("Are you sure you want to exit?", titleFont, 42); // centered prompt
                FloatRect pr = prompt.getLocalBounds(); //  get bounds
                prompt.setOrigin(pr.width / 2, pr.height / 2);  // center origin
                prompt.setPosition(centerX, 390); // position below top of dialog
                prompt.setFillColor(Color::White); // white text
                window.draw(prompt); // draw prompt

                btnExitYes.isMouseOver(window); // check hover
                btnExitYes.draw(window);        // draw Yes button
                btnExitNo.isMouseOver(window);      // check hover
                btnExitNo.draw(window);     // draw No button
            }
        }

        window.display();
    }

    return 0;
}
