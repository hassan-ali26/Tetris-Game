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