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