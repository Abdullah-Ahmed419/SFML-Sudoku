#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>
#include <algorithm> // for swap
#include <ctime>     // for time
#include <cstdlib>   // for rand
#include <cmath>     // for abs

using namespace std;
using namespace sf;

int main() {
    srand(static_cast<unsigned>(time(0)));

    // --- Core Window Setup ---
    RenderWindow window(VideoMode(900, 750), "Sudoku");  // lenght wdth of the app  and the title 
    window.setFramerateLimit(60);  // refresh rate

    // --- Assets ---
    Font font;
    if (!font.loadFromFile("assets/arial.ttf"))   // if font not foun  enter the (if)
    { 
        cout << "Error: arial.ttf not found." << endl;
        return -1;
    }

    // --- Constants ---
    const int N = 9;       //size of sudoko 
    const float CELL_SIZE = 60.f; // each cell is 60*60 px
    const float OFF_X = 50.f;   //padding X
    const float OFF_Y = 120.f;  //padding Y

    // --- State Variables ---
    
    int appState = 0;  //current pages   0--> welcome page 1-->menu  2--> board
    string playerName = "";
    int difficulty = 40; // Default Easy

    // --- Game Data ---
    int grid[9][9] = {0};   // what player see
    int solution[9][9] = {0};   //correct soulution
    bool fixedMask[9][9] = {false};  //original games number 
    
    int mistakes = 0;  
    bool won = false;
    bool lost = false;
    int selR = -1;
    int selC = -1;

    // --- Logic Flags ---
    bool triggerNewGame = false;

    // --- Reusable Graphic Objects ---
    Text txtCommon;
    txtCommon.setFont(font);
    RectangleShape rectCommon;

    // --- Colors ---
    Color cSel(187, 222, 251);
    Color cLight(226, 235, 243);
    Color cSame(195, 215, 234);
    Color cErrBg(250, 210, 210);
    Color cErrTxt(230, 0, 0);
    Color cBlue(33, 85, 205);

    while (window.isOpen())
    {
        
        // ==========================================
        //         GAME GENERATION LOGIC
        // ==========================================
        if (triggerNewGame) {
            // 1. Reset Game State
            mistakes = 0;
            selR = -1;
            selC = -1;
            won = false;
            lost = false;

      
            // Initialize empty solution
            for(int i=0; i<9; i++) for(int j=0; j<9; j++) solution[i][j] = 0;

            // Arrays to mimic stack for backtracking
            // candidates[cellIndex][0..8] holds numbers 1-9 in random order
            int candidates[81][9];
            int candidateIdx[81]; // Which candidate are we trying for this cell?

            // Pre-fill candidates with shuffled numbers for randomness
            for(int i=0; i<81; i++) 
            {
                candidateIdx[i] = 0;

                for(int k=0; k<9; k++)
                {
                     candidates[i][k] = k + 1;
                }
                // Shuffle candidates for this cell
                for(int k=0; k<9; k++)
                 {
                    int r = rand() % 9;
                    int temp = candidates[i][k];
                    candidates[i][k] = candidates[i][r];
                    candidates[i][r] = temp;
                }
            }

            int curr = 0; // Current cell index (0 to 80)
            
            while (curr < 81) {
                if (curr < 0) {
                    // Should not happen if logic is correct
                    break; 
                }

                int r = curr / 9;
                int c = curr % 9;
                bool found = false;

                // Try numbers from the pre-shuffled list
                while (candidateIdx[curr] < 9) {
                    int num = candidates[curr][candidateIdx[curr]];
                    
                    // --- Inline isSafe Check ---
                    bool safe = true;
                    // Row & Col Check
                    for (int k = 0; k < 9; k++)
                    {
                        if (solution[r][k] == num) safe = false;
                        if (solution[k][c] == num) safe = false;
                    }
                    // 3x3 Box Check
                    int startR = r - r % 3;
                    int startC = c - c % 3;
                    for (int i = 0; i < 3; i++) {
                        for (int j = 0; j < 3; j++) {
                            if (solution[i + startR][j + startC] == num) safe = false;
                        }
                    }
                    // ---------------------------

                    if (safe) {
                        solution[r][c] = num;
                        found = true;
                        candidateIdx[curr]++; // Prepare next index for future backtrack
                        break;
                    } else {
                        candidateIdx[curr]++; // Try next number
                    }
                }

                if (found) {
                    curr++; // Move to next cell
                    if (curr < 81) candidateIdx[curr] = 0; // Reset index for new cell
                } else {
                    // Backtrack
                    solution[r][c] = 0;
                    curr--;
                }
            }

            // 3. Create Playable Grid
            for(int i=0; i<9; i++) for(int j=0; j<9; j++) grid[i][j] = solution[i][j];

            // 4. Remove Digits based on difficulty
            int removeCount = 81 - difficulty;
            while(removeCount > 0) {
                int r = rand() % 9;
                int c = rand() % 9;
                if (grid[r][c] != 0) {
                    grid[r][c] = 0;
                    removeCount--;
                }
            }

            // 5. Set Fixed Mask
            for(int i=0; i<9; i++) for(int j=0; j<9; j++) fixedMask[i][j] = (grid[i][j] != 0);

            triggerNewGame = false;
        }


        // ==========================================
        //            EVENT HANDLING
        // ==========================================
        Vector2i mousePos = Mouse::getPosition(window);
        Event e;
        
        while (window.pollEvent(e)) {
            if (e.type == Event::Closed) window.close();

            // Global Exit
            if (e.type == Event::KeyPressed && e.key.code == Keyboard::Escape) {
                window.close();
            }

            // --- NAME INPUT STATE ---
            if (appState == 0) { 
                if (e.type == Event::TextEntered) {
                    // Backspace
                    if (e.text.unicode == 8 && playerName.size() > 0) {
                        playerName.pop_back();
                    }
                    // Enter
                    else if (e.text.unicode == 13 && !playerName.empty()) {
                        appState = 1; // Go to Menu
                    }
                    // Normal Typing
                    else if (e.text.unicode >= 32 && e.text.unicode < 128 && playerName.size() < 15) {
                        playerName += static_cast<char>(e.text.unicode);
                    }
                }
            }
            // --- MENU STATE ---
            else if (appState == 1) { 
                if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left) {
                    int mx = mousePos.x;
                    int my = mousePos.y;
                    
                    // Button Bounds Check (Hardcoded positions match drawing below)
                    // Easy
                    if (abs(mx - 450) < 80 && abs(my - 250) < 25) { 
                        difficulty = 40; 
                        triggerNewGame = true; 
                        appState = 2; 
                    } 
                    // Medium
                    else if (abs(mx - 450) < 80 && abs(my - 320) < 25) { 
                        difficulty = 32; 
                        triggerNewGame = true; 
                        appState = 2; 
                    } 
                    // Hard
                    else if (abs(mx - 450) < 80 && abs(my - 390) < 25) { 
                        difficulty = 26; 
                        triggerNewGame = true; 
                        appState = 2; 
                    }
                }
            }
            // --- PLAYING STATE ---
            else if (appState == 2) {
                if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left) {
                    if (mousePos.x >= OFF_X && mousePos.x < OFF_X + 9 * CELL_SIZE &&
                        mousePos.y >= OFF_Y && mousePos.y < OFF_Y + 9 * CELL_SIZE) {
                        selC = (mousePos.x - OFF_X) / CELL_SIZE;
                        selR = (mousePos.y - OFF_Y) / CELL_SIZE;
                    } else {
                        selR = -1; selC = -1; // Deselect
                    }
                }

                if (e.type == Event::KeyPressed) {
                    if (e.key.code == Keyboard::M) appState = 1; // Back to Menu
                    if (e.key.code == Keyboard::R) triggerNewGame = true; // Restart
                    
                    if (!lost && !won) {
                        // Hint [H]
                        if (e.key.code == Keyboard::H) {
                            // If cell selected and empty
                            if (selR != -1 && grid[selR][selC] == 0) {
                                grid[selR][selC] = solution[selR][selC];
                            } else {
                                // Find first empty
                                bool hinted = false;
                                for(int i=0; i<9 && !hinted; i++) {
                                    for(int j=0; j<9 && !hinted; j++) {
                                        if (grid[i][j] == 0) {
                                            grid[i][j] = solution[i][j];
                                            hinted = true;
                                        }
                                    }
                                }
                            }
                        }

                        // Solve [S]
                        if (e.key.code == Keyboard::S) {
                            for(int i=0; i<9; i++) 
                                for(int j=0; j<9; j++) 
                                    grid[i][j] = solution[i][j];
                            won = true;
                        }

                        // Number Input
                        int num = -1;
                        if (e.key.code >= Keyboard::Num1 && e.key.code <= Keyboard::Num9) 
                            num = e.key.code - Keyboard::Num0;
                        if (e.key.code >= Keyboard::Numpad1 && e.key.code <= Keyboard::Numpad9) 
                            num = e.key.code - Keyboard::Numpad0;
                        if (e.key.code == Keyboard::Backspace || e.key.code == Keyboard::Delete) 
                            num = 0;

                        if (num != -1 && selR != -1 && !fixedMask[selR][selC]) {
                            grid[selR][selC] = num;
                            
                            // Check Mistake
                            if (num != 0 && num != solution[selR][selC]) {
                                mistakes++;
                                if (mistakes >= 5) lost = true;
                            }

                            // Check Win (Full Board Match)
                            bool full = true;
                            for(int i=0; i<9; i++) 
                                for(int j=0; j<9; j++) 
                                    if(grid[i][j] != solution[i][j]) full = false;
                            
                            if (full) won = true;
                        }
                    }
                }
            }
        }

        // ==========================================
        //               DRAWING
        // ==========================================
        window.clear(Color::White);

        // --- DRAW: NAME INPUT ---
        if (appState == 0) {
            // Label
            txtCommon.setString("Enter your name:");
            txtCommon.setCharacterSize(30);
            txtCommon.setFillColor(Color(50,50,50));
            FloatRect b = txtCommon.getLocalBounds();
            txtCommon.setOrigin(b.left + b.width/2.0f, b.top + b.height/2.0f);
            txtCommon.setPosition(450, 300);
            window.draw(txtCommon);

            // Name
            txtCommon.setString(playerName + "_");
            txtCommon.setCharacterSize(40);
            txtCommon.setFillColor(cBlue);
            b = txtCommon.getLocalBounds();
            txtCommon.setOrigin(b.left + b.width/2.0f, b.top + b.height/2.0f);
            txtCommon.setPosition(450, 350);
            window.draw(txtCommon);

            // Instruction
            if (!playerName.empty()) {
                txtCommon.setString("Press ENTER");
                txtCommon.setCharacterSize(20);
                txtCommon.setFillColor(Color(128,128,128));
                b = txtCommon.getLocalBounds();
                txtCommon.setOrigin(b.left + b.width/2.0f, b.top + b.height/2.0f);
                txtCommon.setPosition(450, 450);
                window.draw(txtCommon);
            }
        }
        // --- DRAW: MENU ---
        else if (appState == 1) {
            // Welcome
            txtCommon.setString("Welcome, " + playerName);
            txtCommon.setCharacterSize(35);
            txtCommon.setFillColor(Color::Black);
            FloatRect b = txtCommon.getLocalBounds();
            txtCommon.setOrigin(b.left + b.width/2.0f, b.top + b.height/2.0f);
            txtCommon.setPosition(450, 150);
            window.draw(txtCommon);

            // Buttons (Inline loop for 3 buttons)
            string labels[3] = {"Easy", "Medium", "Hard"};
            int yPos[3] = {250, 320, 390};
            
            for(int i=0; i<3; i++) {
                bool hover = abs(mousePos.x - 450) < 80 && abs(mousePos.y - yPos[i]) < 25;
                
                rectCommon.setSize(Vector2f(160, 50));
                rectCommon.setOrigin(80, 25);
                rectCommon.setPosition(450, yPos[i]);
                rectCommon.setFillColor(hover ? Color(52, 107, 235) : cBlue);
                window.draw(rectCommon);

                txtCommon.setString(labels[i]);
                txtCommon.setCharacterSize(24);
                txtCommon.setFillColor(Color::White);
                b = txtCommon.getLocalBounds();
                txtCommon.setOrigin(b.left + b.width/2.0f, b.top + b.height/2.0f);
                txtCommon.setPosition(450, yPos[i]);
                window.draw(txtCommon);
            }
        }
        // --- DRAW: PLAYING ---
        else if (appState == 2) {
            // Text: Header
            txtCommon.setString("Mistakes: " + to_string(mistakes) + "/3");
            txtCommon.setCharacterSize(20);
            txtCommon.setFillColor(Color(128,128,128));
            FloatRect b = txtCommon.getLocalBounds();
            txtCommon.setOrigin(b.left + b.width/2.f, b.top + b.height/2.f);
            txtCommon.setPosition(200, 60);
            window.draw(txtCommon);

            // Status Message
            string status = won ? "YOU WON!" : (lost ? "GAME OVER" : "Difficulty: " + to_string(difficulty));
            Color stColor = won ? Color::Green : (lost ? Color::Red : cBlue);
            
            txtCommon.setString(status);
            txtCommon.setCharacterSize(25);
            txtCommon.setFillColor(stColor);
            b = txtCommon.getLocalBounds();
            txtCommon.setOrigin(b.left + b.width/2.f, b.top + b.height/2.f);
            txtCommon.setPosition(450, 60);
            window.draw(txtCommon);

            // Instructions
            txtCommon.setString("[H] Hint   [S] Solve   [R] Restart   [M] Menu   [Esc] Exit");
            txtCommon.setCharacterSize(18);
            txtCommon.setFillColor(Color(80,80,80));
            b = txtCommon.getLocalBounds();
            txtCommon.setOrigin(b.left + b.width/2.f, b.top + b.height/2.f);
            txtCommon.setPosition(450, 700);
            window.draw(txtCommon);

            // Draw Cells
            rectCommon.setSize(Vector2f(CELL_SIZE, CELL_SIZE));
            rectCommon.setOrigin(0,0);

            for (int r = 0; r < 9; r++) {
                for (int c = 0; c < 9; c++) {
                    float x = OFF_X + c * CELL_SIZE;
                    float y = OFF_Y + r * CELL_SIZE;

                    // Logic for cell color
                    rectCommon.setFillColor(Color::White);
                    
                    bool isSel = (r == selR && c == selC);
                    bool inGrp = (selR != -1 && (r == selR || c == selC || (r/3==selR/3 && c/3==selC/3)));
                    bool sameNum = (selR != -1 && grid[r][c] != 0 && grid[r][c] == grid[selR][selC]);
                    bool isErr = (grid[r][c] != 0 && grid[r][c] != solution[r][c]);

                    if (inGrp) rectCommon.setFillColor(cLight);
                    if (sameNum) rectCommon.setFillColor(cSame);
                    if (isSel) rectCommon.setFillColor(cSel);
                    if (isErr) rectCommon.setFillColor(cErrBg);

                    rectCommon.setPosition(x, y);
                    window.draw(rectCommon);

                    // Draw Number
                    if (grid[r][c] != 0) {
                        Color tColor = fixedMask[r][c] ? Color::Black : cBlue;
                        if (isErr) tColor = cErrTxt;
                        
                        txtCommon.setString(to_string(grid[r][c]));
                        txtCommon.setCharacterSize(32);
                        txtCommon.setFillColor(tColor);
                        b = txtCommon.getLocalBounds();
                        txtCommon.setOrigin(b.left + b.width/2.f, b.top + b.height/2.f);
                        txtCommon.setPosition(x + CELL_SIZE/2.f, y + CELL_SIZE/2.f);
                        window.draw(txtCommon);
                    }
                }
            }

            // Draw Grid Lines
            RectangleShape line;
            for (int i = 0; i <= 9; i++) {
                // Vertical
                line.setSize(i % 3 == 0 ? Vector2f(3, 9 * CELL_SIZE) : Vector2f(1, 9 * CELL_SIZE));
                line.setFillColor(i % 3 == 0 ? Color::Black : Color(180,180,180));
                line.setPosition(OFF_X + i * CELL_SIZE - (i%3==0?1:0), OFF_Y);
                window.draw(line);
                
                // Horizontal
                line.setSize(i % 3 == 0 ? Vector2f(9 * CELL_SIZE, 3) : Vector2f(9 * CELL_SIZE, 1));
                line.setPosition(OFF_X, OFF_Y + i * CELL_SIZE - (i%3==0?1:0));
                window.draw(line);
            }
        }

        window.display();
    }

    return 0;
}