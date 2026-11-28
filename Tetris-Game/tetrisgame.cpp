#include <SFML/Graphics.hpp>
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