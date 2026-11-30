#include <SFML/Graphics.hpp>            //Owner A
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <optional>
using namespace std;

//Values and data used by all

const int rows = 20;
const int cols = 10;
const float cell = 30.f;                 //cell 30 x 30 pixels
const float boardx = 20.f;              //top-left of board
const float boardy = 20.f;

const int menuscr = 0, playscr = 1, overscr = 2;     //game states
const int newgame = 0, cont = 1, quit = 2;     //menu choices

int  board[rows][cols];      //1-7 = locked piece (piece number + 1)
char pieces[7][4][4];
char shape[4][4];

int  shapeid = 0;       //0 to 6
int  nextid = 0;       //0 to 6
int  prow = 0;       //topleft of the 4x4 box on the board
int  pcol = 3;

int  f_counter = 0;
int  speed = 30;      // frames per row, level 1
bool dead = false;

int  pts = 0, lines = 0, lvl = 1;
int  state = menuscr;

//Only for draw and input
sf::Color colors[8] = { sf::Color(25, 25, 45),   // 0: empty cell
                        sf::Color::Cyan,         // 1: I
                        sf::Color::Yellow,       // 2: O
                        sf::Color(170, 90, 255), // 3: T (purple)
                        sf::Color::Green,        // 4: S
                        sf::Color::Red,          // 5: Z
                        sf::Color::Blue,         // 6: J
                        sf::Color(255, 150, 0) };// 7: L (orange)
sf::Font fnt;
bool   loaded = false;     // false if pieces.txt could not be read
char   lastkey = 0;
int    pick = newgame;
string msg = "";

// a new level every 10 lines; every level the piece falls
// Used by lockPiece (after clearing lines) and by loadGame.

void updateLevel() {
    lvl = 1 + lines / 10;
    speed = 35 - (lvl) * 5;      //from this 30 - (lvl - 1) * 5
    if (speed < 5) speed = 5;
}

//Owner C

// clearLines: after every lock, remove the full rows (all 10 cells not 0).
// Go from the bottom row up, and check the same row again after a removal.

int clearLines() {
    int rowsRemoved = 0;
    int r = rows - 1;                          // start at the bottom row

    while (r >= 0) {
        bool full = true;                      
        for (int c = 0; c < cols; c++)
            if (board[r][c] == 0) {
                full = false;
                break;
            }

        if (full) {
            for (int rr = r; rr > 0; rr--)     // every row above moves down by one
                for (int c = 0; c < cols; c++)
                    board[rr][c] = board[rr - 1][c];
            for (int c = 0; c < cols; c++)     // the top row becomes empty
                board[0][c] = 0;
            rowsRemoved++;                         
        }
        else
            r--;                               // not full: go one row up
    }

    int lineScoreTable[5] = { 0, 100, 300, 500, 800 }; // points for 0, 1, 2, 3, 4 rows
    pts += lineScoreTable[rowsRemoved];
    lines += rowsRemoved;

    return rowsRemoved;
}
 
void saveGame() {
    ofstream fout("savegame.txt");
    if (!fout) return;

    fout << pts << " " << lines << " " << lvl << "\n";
    fout << nextid << "\n";
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            fout << board[r][c];
            if (c < cols - 1) fout << " ";
        }
        fout << "\n";
    }
}


// loadGame Continue. Read savegame.txt back. Return false if there is no saved game.

bool loadGame() {
    ifstream fin("savegame.txt");
    if (!fin) return false;                    // no file

    int s, l, lv, np;
    fin >> s >> l >> lv >> np;
    if (fin.fail()) return false;              // empty file = no saved game
    if (np < 0 || np > 6) return false;

    int temp[rows][cols];
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            fin >> temp[r][c];
    if (fin.fail()) return false;              // file was too short

    pts = s;
    lines = l;
    lvl = lv;
    nextid = np;
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            board[r][c] = temp[r][c];
    updateLevel();                             // set speed from the level
    return true;
}

//when a game ends, empty savegame.txt

void clearSaveFile() {                         // Owner A
    ofstream fout("savegame.txt");             // opening for writing empties the file
}

//Owner B

// canPlace: would this shape fit with its 4x4 box at (row, col)?
// Only reads data, never changes anything.

bool canPlace(char s[4][4], int row, int col) {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++) {
            if (s[r][c] != '#') continue;
            int br = row + r;
            int bc = col + c;
            if (bc < 0 || bc >= cols || br >= rows)
                return false;                      // outside the walls or floor
            if (board[br][bc] != 0)
                return false;                      // already a locked block
        }
    return true;
}

//copy piece n's design into the live shape

void loadShape(int n) {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            shape[r][c] = pieces[n][r][c];
}

// spawnPiece: next piece becomes shaperent, pick a new next, start at top middle

void spawnPiece() {
    shapeid = nextid;
    nextid = rand() % 7;
    loadShape(shapeid);
    prow = 0;
    pcol = 3;

    if (!canPlace(shape, prow, pcol))
        dead = true;                           // no space for new piece
}

//copy the piece's blocks into the board and start the next piece

void lockPiece() {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (shape[r][c] == '#')
                board[prow + r][pcol + c] = shapeid + 1;
    clearLines();  
    updateLevel();                 // levels and speed
    spawnPiece();
}

//rotate 90 degrees clockwise into a copy, keep it only if it fits

void rotatePiece() {
    char temp[4][4];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            temp[r][c] = shape[3 - c][r];

    if (canPlace(temp, prow, pcol)) {
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++)
                shape[r][c] = temp[r][c];
    }
}

// hardDrop (Space): fall as far as possible, then lock at once

void hardDrop() {                                // Owner A
    while (canPlace(shape, prow + 1, pcol))
        prow++;
    f_counter = 0;                              // new piece does not fall instantly
    lockPiece();
}

//'L' left, 'R' right, 'D' down, 'U' rotate, ' ' hard drop

void handleKey(char key) {
    if (key == 'L' && canPlace(shape, prow, pcol - 1))
        pcol--;
    else if (key == 'R' && canPlace(shape, prow, pcol + 1))
        pcol++;
    else if (key == 'D' && canPlace(shape, prow + 1, pcol))
        prow++;
    else if (key == 'U')
        rotatePiece();
    else if (key == ' ')
        hardDrop();
}

//call once per frame. Every speed frames the piece drops
//one row, or locks if it cannot move down.

void updateFalling() {
    f_counter++;
    if (f_counter >= speed) {
        f_counter = 0;
        if (canPlace(shape, prow + 1, pcol))
            prow++;
        else
            lockPiece();
    }
}


//Owner A

//read pieces.txt into pieces[7][4][4]

bool loadPieces() {
    ifstream fin("pieces.txt");
    if (!fin) return false;                        //file is missing

    int pieceCount;
    fin >> pieceCount;
    if (pieceCount != 7) return false;

    for (int p = 0; p < 7; p++)
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++)
                fin >> pieces[p][r][c];

    return !fin.fail();                            //if the file was too short
}

// startNewGame: score 0, lines 0, level 1, empty board, first piece

void startNewGame() {
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            board[r][c] = 0;
    pts = 0;
    lines = 0;
    lvl = 1;
    f_counter = 0;
    dead = false;
    nextid = rand() % 7;
    state = playscr;
    spawnPiece();
}

//load the saved game, or show "No saved game"

void continueGame() {
    if (!loadGame()) {
        msg = "No saved game";
        return;
    }
    f_counter = 0;
    dead = false;
    state = playscr;
    spawnPiece();                  // the saved next piece starts falling
}

//B's code says the game is over (a new piece does not fit)

void endGame() {
    dead = false;
    state = overscr;
    clearSaveFile();               //finished game cannot continue
}

//read the window events and keep the pressed key in lastkey

void readEvents(sf::RenderWindow& gameWindow) {
    lastkey = 0;
    while (const optional windowEvent = gameWindow.pollEvent()) {
        if (windowEvent->is<sf::Event::Closed>())
            gameWindow.close();                        // X ends the program
        else if (const auto* key = windowEvent->getIf<sf::Event::KeyPressed>()) {
            sf::Keyboard::Key k = key->code;
            if (k == sf::Keyboard::Key::Left || k == sf::Keyboard::Key::A)
                lastkey = 'L';
            else if (k == sf::Keyboard::Key::Right || k == sf::Keyboard::Key::D)
                lastkey = 'R';
            else if (k == sf::Keyboard::Key::Down || k == sf::Keyboard::Key::S)
                lastkey = 'D';
            else if (k == sf::Keyboard::Key::Up || k == sf::Keyboard::Key::W)
                lastkey = 'U';
            else if (k == sf::Keyboard::Key::Space)
                lastkey = ' ';
            else if (k == sf::Keyboard::Key::Enter)
                lastkey = 'E';
            else if (k == sf::Keyboard::Key::Escape)
                lastkey = 'X';
        }
    }
}

//Up/Down choose, Enter selects

void handleMenuInput(sf::RenderWindow& gameWindow) {
    if (lastkey == 'U') {
        pick = (pick + 2) % 3;
        msg = "";
    }
    else if (lastkey == 'D') {
        pick = (pick + 1) % 3;
        msg = "";
    }
    else if (lastkey == 'E') {
        if (pick == newgame) startNewGame();
        else if (pick == cont) continueGame();
        else gameWindow.close();
    }
}

// handleInput: the input step of the game loop. Each state does its own work.

void handleInput(sf::RenderWindow& gameWindow) {
    readEvents(gameWindow);
    if (!loaded) return;

    switch (state) {
    case menuscr:
        handleMenuInput(gameWindow);
        break;
    case playscr:
        if (lastkey == 'X') {
            saveGame();
            msg = "";
            state = menuscr;
        }
        else if (lastkey != 0)
            handleKey(lastkey);                 // B's move, rotate, drop
        break;
    case overscr:
        if (lastkey == 'E') {
            msg = "";
            state = menuscr;
        }
        break;
    }
}

//the update step of the game loop

void updateGame() {
    if (!loaded) return;

    switch (state) {
    case playscr:
        updateFalling();                           // B's function
        if (dead)                              // B says: a new piece does not fit
            endGame();
        break;
    }
}

// drawText / drawBlock

void drawText(sf::RenderWindow& gameWindow, string str, float x, float y, int size, sf::Color textColor) {
    sf::Text text(fnt, str, size);
    text.setFillColor(textColor);
    text.setPosition({ x, y });
    gameWindow.draw(text);
}

// one square, 2 pixels smaller than the cell so the board shows
void drawBlock(sf::RenderWindow& gameWindow, float x, float y, float size, sf::Color blockColor) {
    sf::RectangleShape squareShape({ size - 2, size - 2 });
    squareShape.setFillColor(blockColor);
    squareShape.setPosition({ x + 1, y + 1 });
    gameWindow.draw(squareShape);
}

// border, then every cell with two nested loops

void drawBoard(sf::RenderWindow& gameWindow) {
    sf::RectangleShape boardFrame({ cols * cell, rows * cell });
    boardFrame.setPosition({ boardx, boardy });
    boardFrame.setFillColor(sf::Color::Transparent);
    boardFrame.setOutlineThickness(2);
    boardFrame.setOutlineColor(sf::Color(120, 120, 180));
    gameWindow.draw(boardFrame);

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            drawBlock(gameWindow, boardx + c * cell, boardy + r * cell, cell, colors[board[r][c]]);
}

// drawPiece: the falling piece on top of the board

void drawPiece(sf::RenderWindow& gameWindow) {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (shape[r][c] == '#')
                drawBlock(gameWindow, boardx + (pcol + c) * cell,
                          boardy + (prow + r) * cell, cell, colors[shapeid + 1]);
}

// drawSidePanel: score, lines, level and the next piece

void drawSidePanel(sf::RenderWindow& gameWindow) {
    sf::RectangleShape infoPanel({ 160, rows * cell });
    infoPanel.setPosition({ 340, boardy });
    infoPanel.setFillColor(sf::Color(25, 25, 45));
    gameWindow.draw(infoPanel);

    sf::Color gray(150, 150, 200);
    drawText(gameWindow, "SCORE", 356, 40, 16, gray);
    drawText(gameWindow, to_string(pts), 356, 62, 26, sf::Color::White);
    drawText(gameWindow, "LINES", 356, 115, 16, gray);
    drawText(gameWindow, to_string(lines), 356, 137, 26, sf::Color::White);
    drawText(gameWindow, "LEVEL", 356, 190, 16, gray);
    drawText(gameWindow, to_string(lvl), 356, 212, 26, sf::Color::White);

    drawText(gameWindow, "NEXT", 356, 275, 16, gray);
    sf::RectangleShape box({ 100, 100 });          // box for the next piece
    box.setPosition({ 360, 300 });
    box.setFillColor(sf::Color(15, 15, 30));
    gameWindow.draw(box);
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (pieces[nextid][r][c] == '#')
                drawBlock(gameWindow, 370 + c * 20, 310 + r * 20, 20, colors[nextid + 1]);

    drawText(gameWindow, "Arrows / WASD: move", 356, 520, 12, gray);
    drawText(gameWindow, "Up / W: rotate", 356, 540, 12, gray);
    drawText(gameWindow, "Space: hard drop", 356, 560, 12, gray);
    drawText(gameWindow, "Esc: save and menu", 356, 580, 12, gray);
}

//New Game, Continue, Exit

void drawMenu(sf::RenderWindow& gameWindow) {
    drawText(gameWindow, "TETRIS", 140, 110, 64, sf::Color(45, 225, 175));

    string menuLabels[3] = { "New Game", "Continue", "Exit" };
    for (int i = 0; i < 3; i++) {
        if (i == pick)
            drawText(gameWindow, "~> " + menuLabels[i], 170, 260 + i * 60, 32, sf::Color(225, 110, 80));
        else
            drawText(gameWindow, "  " + menuLabels[i], 170, 260 + i * 60, 32, sf::Color::White);
    }

    drawText(gameWindow, msg, 170, 460, 24, sf::Color::Red);
    drawText(gameWindow, "Up / Down to choose, Enter to select", 110, 580, 16, sf::Color(125, 145, 175));
}

//message, final score and "Press Enter"

void drawGameOver(sf::RenderWindow& gameWindow) {
    drawText(gameWindow, "GAME OVER", 110, 200, 56, sf::Color::Red);
    drawText(gameWindow, "Final score: " + to_string(pts), 150, 290, 30, sf::Color::White);
    drawText(gameWindow, "Press Enter", 190, 350, 24, sf::Color::Yellow);
}

// drawGame: the draw step of the game loop

void drawGame(sf::RenderWindow& gameWindow) {
    gameWindow.clear(sf::Color(15, 15, 30));

    if (!loaded) {                               //if pieces.txt is missing
        drawText(gameWindow, "ERROR", 180, 200, 48, sf::Color::Red);
        drawText(gameWindow, "Could not read pieces.txt", 120, 280, 24, sf::Color::White);
    }
    else {
        switch (state) {
        case menuscr:
            drawMenu(gameWindow);
            break;
        case playscr:
            drawBoard(gameWindow);
            drawPiece(gameWindow);
            drawSidePanel(gameWindow);
            break;
        case overscr:
            drawGameOver(gameWindow);
            break;
        }
    }

    gameWindow.display();
}


//window, then the game loop: input, update, draw

int main() {
    srand((unsigned)time(0));

    sf::RenderWindow gameWindow(sf::VideoMode({ 520, 640 }), "Tetris");
    gameWindow.setFramerateLimit(60);                  // same speed on every laptop

    if (!fnt.openFromFile("C:/Windows/Fonts/arial.ttf") && !fnt.openFromFile("arial.ttf")) {
        cout << "Could not load a font. Copy arial.ttf next to the code.\n";
        return 1;
    }
    loaded = loadPieces();

    while (gameWindow.isOpen()) {
        handleInput(gameWindow);
        updateGame();
        drawGame(gameWindow);
    }
    return 0;
}
