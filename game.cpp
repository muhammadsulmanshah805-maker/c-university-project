// ============================================================
//  game.cpp  –  Rush Hour Game
//  Department of Computing
//
//  HOW TO BUILD AND RUN:
//    1. bash install-libraries.sh   (only needed once)
//    2. make
//    3. ./game
//
//  This is the main file you will edit to build your game.
//  Read the comments carefully – every section is explained.
// ============================================================

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.

using namespace std;


// ============================================================
//  GLOBAL VARIABLES
//  Variables declared here are accessible from every function.
//  Think of them as the "memory" of your game.
// ============================================================

// Position of the player's car (x = horizontal, y = vertical).
// (0, 0) is the bottom-left corner of the window.
int carX = 400;
int carY = 400;

// The player's score (increases as the game progresses).
int score = 0;

// Controls which direction the demo car is moving.
// true  -> moving left
// false -> moving right
bool movingLeft = true;

// MEMBER B: Movement, passengers, traffic, AUTO and route preview.
const int PEOPLE = 4;
const int MAX_CARS = 65;
// Traffic car information
const int CAR_BLOCK = 0;
const int CAR_CORNER = 1;
const int CAR_TURN = 2;
const int CAR_DIRECTION = 3;
const int CAR_PASS_SIDE = 4;
int waiting[PEOPLE];
int cars[MAX_CARS][5];
int carCount = 0;
int heldDirection = -1;
int nextTaxiMove = 0;
int nextTrafficMove = 0;
int lastHit = -1;
// Directions: 0 = up, 1 = right, 2 = down, 3 = left.
const int rowChange[4] = {-1, 0, 1, 0};
const int colChange[4] = {0, 1, 0, -1};

// Function Working Start Here

int neighbour(int cell, int direction) {
    int row = cell / SIDE + rowChange[direction];
    int col = cell % SIDE + colChange[direction];

    if (row < 0 || row >= SIDE || col < 0 || col >= SIDE) {
        return -1;
    }
    return row * SIDE + col;
}

int directionBetween(int first, int second) {
    if (second == first - SIDE) return 0;
    if (second == first + 1) return 1;
    if (second == first + SIDE) return 2;
    return 3;
}

int blockOf(int cell) {
    return (cell / SIDE / 2) * 10 + (cell % SIDE / 2);
}

int blockCell(int block, int corner) {
    const int rowOffset[4] = {0, 0, 1, 1};
    const int colOffset[4] = {0, 1, 1, 0};

    int row = (block / 10) * 2 + rowOffset[corner];
    int col = (block % 10) * 2 + colOffset[corner];
    return row * SIDE + col;
}

int carCell(int index) {
    return blockCell(cars[index][CAR_BLOCK], cars[index][CAR_CORNER]);
}

int passengerAt(int cell) {
    for (int i = 0; i < PEOPLE; i++) {
        if (waiting[i] == cell) {
            return i;
        }
    }
    return -1;
}

int carAt(int cell) {
    for (int i = 0; i < carCount; i++) {
        if (carCell(i) == cell) {
            return i;
        }
    }
    return -1;
}

bool trafficUsesBlock(int block) {
    for (int i = 0; i < carCount; i++) {
        if (cars[i][CAR_BLOCK] == block) {
            return true;
        }
    }
    return false;
}

int trafficDelay() {
    return 3500 / (5 + trips / 2);
}

void cleanUpGame() {
    delete[] board;
    board = nullptr;
}

int arrowDirection(int key) {
    switch (key) {
        case GLUT_KEY_UP:    return 0;
        case GLUT_KEY_RIGHT: return 1;
        case GLUT_KEY_DOWN:  return 2;
        case GLUT_KEY_LEFT:  return 3;
        default:            return -1;
    }
}

void releaseArrow(int key, int, int) {
    if (heldDirection == arrowDirection(key)) {
        heldDirection = -1;
        lastHit = -1;
    }
}

int findObjectCell(int avoid) {
    int first = rand() % 100;

    for (int i = 0; i < 100; i++) {
        int block = (first + i) % 100;
        int cell = blockCell(block, 2);

        // Keep three cells of each road block free of fixed objects.
        if (board[cell] == ROAD && cell != CELLS - 1 && cell != taxi
            && cell != target && cell != avoid && passengerAt(cell) == -1
            && !trafficUsesBlock(block)) {
            return cell;
        }
    }

    return -1;
}

void addCar() {
    if (carCount == MAX_CARS) {
        return;
    }

    int first = rand() % 100;
    for (int i = 0; i < 100; i++) {
        int block = (first + i) % 100;
        int corner = blockCell(block, 2);

        if (board[corner] == ROAD && passengerAt(corner) == -1
            && block != blockOf(taxi) && !trafficUsesBlock(block)) {
            cars[carCount][CAR_BLOCK] = block;
            cars[carCount][CAR_CORNER] = rand() % 4;
            if (rand() % 2 == 0) {
                cars[carCount][CAR_TURN] = 1;
            } else {
                cars[carCount][CAR_TURN] = -1;
            }
            cars[carCount][CAR_DIRECTION] = -1;
            cars[carCount][CAR_PASS_SIDE] = 0;
            carCount++;
            return;
        }
    }
}

void startGame() {
    makeBoard();
    taxi = 0;
    target = -1;
    score = 0;
    trips = 0;
    carCount = 0;
    heldDirection = -1;
    lastHit = -1;
    autoOn = false;
    showRoute = false;

    for (int i = 0; i < PEOPLE; i++) {
        waiting[i] = -1;
    }

    for (int i = 0; i < 6; i++) {
        int cell = findObjectCell(-1);
        if (cell != -1) {
            if (i % 2 == 0) {
                board[cell] = TREE;
            } else {
                board[cell] = BOX;
            }
        }
    }

    for (int i = 0; i < PEOPLE; i++) {
        waiting[i] = findObjectCell(-1);
    }
    for (int i = 0; i < 5; i++) {
        addCar();
    }

    startTime = glutGet(GLUT_ELAPSED_TIME);
    nextTaxiMove = startTime;
    nextTrafficMove = startTime + trafficDelay();
    page = PLAYING;
}

bool gameRunning() {
    if (page != PLAYING) {
        return false;
    }

    if (glutGet(GLUT_ELAPSED_TIME) - startTime >= ROUND_TIME) {
        page = RESULT;
        heldDirection = -1;
        saveScore();
        return false;
    }

    return true;
}
void moveTraffic() {
    for (int i = 0; i < carCount; i++) {
        int old = carCell(i);
        int block = cars[i][CAR_BLOCK];
        int corner = cars[i][CAR_CORNER];
        int next = (corner + cars[i][CAR_TURN] + 4) % 4;

        if (blockCell(block, next) == taxi) {
            cars[i][CAR_TURN] = -cars[i][CAR_TURN];
            next = (corner + cars[i][CAR_TURN] + 4) % 4;
        }

        cars[i][CAR_CORNER] = next;
        cars[i][CAR_DIRECTION] = directionBetween(old, carCell(i));
        cars[i][CAR_PASS_SIDE] = 0;

        if (old == lastHit) lastHit = -1;
    }
}

void checkOvertake(int next, int direction) {
    if (target == -1) return;

    for (int i = 0; i < carCount; i++) {
        if (cars[i][CAR_DIRECTION] != direction) {
            cars[i][CAR_PASS_SIDE] = 0;
            continue;
        }

        int other = carCell(i);
        int rowGap = next / SIDE - other / SIDE;
        int colGap = next % SIDE - other % SIDE;
        int ahead, side;

        if (direction == 0 || direction == 2) {
            ahead = rowGap * rowChange[direction];
            side = colGap;
        } else {
            ahead = colGap * colChange[direction];
            side = rowGap;
        }

        if (ahead == 0 && abs(side) == 1)
            cars[i][CAR_PASS_SIDE] = side;
        else {
            if (ahead == 1 && abs(side) == 1 &&
                cars[i][CAR_PASS_SIDE] == side)
                score++;

            cars[i][CAR_PASS_SIDE] = 0;
        }
    }
}

void moveTaxi(int direction) {
    int now = glutGet(GLUT_ELAPSED_TIME);

    if (now < nextTaxiMove) return;

    nextTaxiMove = now + (yellowTaxi ? 150 : 230);

    int next = neighbour(taxi, direction);

    if (next == -1 || board[next] == BUILDING) {
        lastHit = -1;
        return;
    }

    int penalty = 0;

    if (passengerAt(next) != -1) penalty = 5;
    else if (board[next] == TREE || board[next] == BOX)
        penalty = yellowTaxi ? 4 : 2;
    else if (carAt(next) != -1)
        penalty = yellowTaxi ? 2 : 3;

    if (penalty > 0) {
        if (lastHit != next) {
            score -= penalty;
            lastHit = next;
        }
        return;
    }

    checkOvertake(next, direction);
    taxi = next;
    lastHit = -1;
}

int findTarget(int pickup) {
    int first = rand() % CELLS;

    for (int i = 0; i < CELLS; i++) {
        int cell = (first + i) % CELLS;

        if (board[cell] == ROAD &&
            cell != pickup &&
            passengerAt(cell) == -1 &&
            distanceBetween(taxi, cell) >= 15)
            return cell;
    }

    return -1;
}

void pickOrDrop() {
    if (target != -1) {
        if (taxi == target) {
            target = -1;
            score += 10;
            trips++;

            if (trips % 2 == 0) {
                addCar();
                nextTrafficMove =
                    glutGet(GLUT_ELAPSED_TIME) + trafficDelay();
            }
        }
        return;
    }

    for (int i = 0; i < PEOPLE; i++) {
        if (waiting[i] == -1 ||
            distanceBetween(taxi, waiting[i]) != 1)
            continue;

        int pickup = waiting[i];
        target = findTarget(pickup);

        if (target == -1) return;

        int replacement = findObjectCell(pickup);

        if (replacement == -1) {
            target = -1;
            return;
        }

        waiting[i] = replacement;
        lastHit = -1;

        for (int car = 0; car < carCount; car++)
            cars[car][CAR_PASS_SIDE] = 0;

        return;
    }
}

bool pathGoal(int cell) {
    if (target != -1) {
        return cell == target;
    }

    for (int i = 0; i < PEOPLE; i++) {
        if (waiting[i] != -1 &&
            distanceBetween(cell, waiting[i]) == 1) {
            return true;
        }
    }

    return false;
}

// BFS uses an ordinary array as a queue.
int findPath(int path[]) {
    int queue[CELLS];
    int parent[CELLS];

    for (int i = 0; i < CELLS; i++) {
        parent[i] = -1;
    }

    int front = 0;
    int back = 0;

    queue[back] = taxi;
    back++;
    parent[taxi] = taxi;

    while (front < back) {
        int cell = queue[front];
        front++;

        if (pathGoal(cell)) {
            int length = 0;

            while (cell != taxi) {
                path[length] = cell;
                length++;
                cell = parent[cell];
            }

            return length;
        }

        for (int direction = 0; direction < 4; direction++) {
            int next = neighbour(cell, direction);

            if (next != -1 && parent[next] == -1 &&
                board[next] == ROAD &&
                passengerAt(next) == -1 &&
                carAt(next) == -1) {

                parent[next] = cell;
                queue[back] = next;
                back++;
            }
        }
    }

    return -1;
}

void autoStep() {
    if (glutGet(GLUT_ELAPSED_TIME) < nextTaxiMove) {
        return;
    }

    int path[CELLS];
    int length = findPath(path);

    if (length == 0) {
        pickOrDrop();
    } else if (length > 0) {
        moveTaxi(directionBetween(taxi, path[length - 1]));
    }
}

void drawGameplay() {
    if (showRoute) {
        int path[CELLS];
        int length = findPath(path);

        for (int i = 0; i < length; i++) {
            DrawCircle(cellX(path[i]) + 18,
                       cellY(path[i]) + 18,
                       4, colors[CYAN]);
        }
    }

    for (int i = 0; i < PEOPLE; i++) {
        if (waiting[i] != -1) {
            int x = cellX(waiting[i]) + 18;
            int y = cellY(waiting[i]) + 7;

            DrawCircle(x, y + 22, 4, colors[BLACK]);
            DrawLine(x, y + 17, x, y + 8, 2, colors[BLACK]);
            DrawLine(x - 6, y + 14, x + 6, y + 14, 2, colors[BLUE]);
            DrawLine(x, y + 8, x - 5, y, 2, colors[BLACK]);
            DrawLine(x, y + 8, x + 5, y, 2, colors[BLACK]);
        }
    }

    const int colours[3] = {BLUE, CYAN, PURPLE};

    for (int i = 0; i < carCount; i++) {
        drawVehicle(carCell(i), colours[i % 3]);
    }
}

void gameTick() {
    if (!gameRunning()) {
        return;
    }

    int now = glutGet(GLUT_ELAPSED_TIME);

    if (now >= nextTrafficMove) {
        moveTraffic();
        nextTrafficMove = now + trafficDelay();
    }

    if (autoOn) {
        autoStep();
    } else if (heldDirection != -1) {
        moveTaxi(heldDirection);
    }
}

// ============================================================
//  SetCanvasSize
//
//  Sets up the coordinate system for the game window.
//  After this call, positions go from (0,0) at the
//  bottom-left to (width-1, height-1) at the top-right.
//
//  You do NOT need to change this function.
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);  // map pixels to screen coordinates
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}


// ============================================================
//  drawCar
//
//  Draws the player's car as a white square at (carX, carY).
//  To change the car's appearance, modify what's inside here.
// ============================================================
void drawCar() {
    DrawSquare(carX, carY, 20, colors[WHITE]);
}


// ============================================================
//  moveDemoCar
//
//  Automatically bounces the car left and right across the
//  screen to demonstrate the Timer function.
//  This is just an example – you can replace it with your
//  own movement logic.
// ============================================================
void moveDemoCar() {
    if (movingLeft) {
        carX -= 10;             // move left by 10 pixels
        if (carX < 100) {
            movingLeft = false; // reverse direction at the left edge
        }
    } else {
        carX += 10;             // move right by 10 pixels
        if (carX > 900) {
            movingLeft = true;  // reverse direction at the right edge
        }
    }
}


// ============================================================
//  GameDisplay
//
//  This function is called automatically every frame to draw
//  everything on screen.
//
//  ORDER MATTERS: things drawn later appear on top of things
//  drawn earlier (like layers of paper).
//
//  To add new objects, call drawing functions from util.h here.
// ============================================================
void GameDisplay() {

    // --- Set background color (Red, Green, Blue, Alpha) ---
    // All values are between 0.0 (dark) and 1.0 (bright).
    // Currently set to solid black.
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);   // apply the background color

    // --- Draw game objects ---

    // A red square near the bottom center (x=400, y=20, size=40)
    DrawSquare(400, 20, 40, colors[RED]);

    // A green square in the middle area
    DrawSquare(250, 250, 20, colors[GREEN]);

    // Display the player's score in the top-left area
    DrawString(50, 800, "Score = " + Num2Str(score), colors[MISTY_ROSE]);

    // A triangle: three corner points, then a color
    DrawTriangle(300, 450,   // vertex 1 (x1, y1)
                 340, 450,   // vertex 2 (x2, y2)
                 320, 490,   // vertex 3 (x3, y3)
                 colors[MISTY_ROSE]);

    // A vertical line from (550, 50) to (550, 480) with thickness 10
    DrawLine(550, 50, 550, 480, 10, colors[MISTY_ROSE]);

    // Three red circles in a row (like traffic lights or lives)
    DrawCircle(50, 670, 10, colors[RED]);
    DrawCircle(70, 670, 10, colors[RED]);
    DrawCircle(90, 670, 10, colors[RED]);

    // Some rounded rectangles – (x, y, width, height, color, corner_radius)
    DrawRoundRect(500, 200,  50, 100, colors[DARK_SEA_GREEN],   70);
    DrawRoundRect(100, 200, 100,  50, colors[DARK_OLIVE_GREEN],  20);
    DrawRoundRect(100, 100,  50, 100, colors[DARK_OLIVE_GREEN],  30);
    DrawRoundRect(200, 100, 100,  50, colors[LIME_GREEN],        40);
    DrawRoundRect(350, 100, 100,  50, colors[LIME_GREEN],        20);

    // Draw the player's car
    drawCar();

    // Show everything on screen (do not remove this line)
    glutSwapBuffers();
}


// ============================================================
//  NonPrintableKeys
//
//  Called automatically when an arrow key (or similar
//  non-letter key) is pressed.
//
//  key  -> which key was pressed (e.g. GLUT_KEY_LEFT)
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
   void NonPrintableKeys(int key, int x, int y) {

    if (gameRunning() && !autoOn) {
        int direction = arrowDirection(key);

        if (direction != -1) {
            heldDirection = direction;
            moveTaxi(direction);
        }
    }

    glutPostRedisplay();
}

// ============================================================
//  PrintableKeys
//
//  Called automatically when a regular key (a letter, number,
//  Enter, Escape, etc.) is pressed.
//
//  key  -> ASCII code of the key pressed
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================

   void PrintableKeys(unsigned char key, int x, int y) {

    // Press Escape to close the game
    if (key == 27) {
        exit(0);
    }

    if (page == PLAYING) {
        if (gameRunning()) {
            switch (key) {
                case ' ':
                    pickOrDrop();
                    break;

                case 'a':
                case 'A':
                    autoOn = !autoOn;
                    heldDirection = -1;
                    break;

                case 'p':
                case 'P':
                    showRoute = !showRoute;
                    break;
            }
        }
    } else {
        menuKey(key);
    }

    glutPostRedisplay();
}

// ============================================================
//  Timer
//
//  Called automatically at a regular interval (every 100 ms
//  by default, which is about 10 times per second).
//
//  Use this function to:
//    - Move objects automatically
//    - Check for collisions
//    - Update the score
//    - Spawn enemies
//
//  Do NOT remove the glutTimerFunc call at the bottom –
//  it schedules the next Timer call.
// ============================================================

void Timer(int unused) {

    gameTick();

    glutPostRedisplay();

    glutTimerFunc(25, Timer, 0);
}


// ============================================================
//  MouseMoved
//
//  Called automatically when the mouse moves inside the window
//  WITHOUT any button being held down.
//
//  x, y -> current mouse position in window pixels
//  Note: y = 0 is the TOP of the window (opposite of drawing coords)
// ============================================================
void MouseMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Mouse at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MousePressedAndMoved
//
//  Called automatically when the mouse moves inside the window
//  WITH a button held down (i.e. click-and-drag).
//
//  x, y -> current mouse position in window pixels
// ============================================================
void MousePressedAndMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Dragging at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MouseClicked
//
//  Called automatically when a mouse button is pressed or
//  released inside the game window.
//
//  button -> which button: GLUT_LEFT_BUTTON or GLUT_RIGHT_BUTTON
//  state  -> GLUT_DOWN (pressed) or GLUT_UP (released)
//  x, y   -> mouse position when the click happened (pixels)
// ============================================================
void MouseClicked(int button, int state, int x, int y) {

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        cout << "Left click at (" << x << ", " << y << ")" << endl;
    }
    else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        cout << "Right click at (" << x << ", " << y << ")" << endl;
    }

    glutPostRedisplay();
}


// ============================================================
//  main
//
//  This is where the program starts.
//  It sets up the window and registers all the callback
//  functions above so the library knows which function to call
//  for drawing, key presses, mouse events, and the timer.
//
//  You generally do NOT need to change this function.
// ============================================================
int main(int argc, char* argv[]) {

    int windowWidth  = 1020;
    int windowHeight = 840;

    InitRandomizer();                              // seed the random number generator
    std::atexit(cleanUpGame);
    glutInit(&argc, argv);                         // initialize the graphics library
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);  // use double-buffering for smooth animation
    glutInitWindowPosition(50, 50);                // position of the window on screen
    glutInitWindowSize(windowWidth, windowHeight); // size of the window in pixels
    glutCreateWindow("Rush Hour - Department of Computing"); // window title bar text
    SetCanvasSize(windowWidth, windowHeight);      // set up the coordinate system

    // Tell the library which functions to call for each event:
    glutDisplayFunc(GameDisplay);           // draw the scene
    glutSpecialFunc(NonPrintableKeys);      // arrow keys, F-keys, etc.

    glutSpecialUpFunc(releaseArrow);
    glutIgnoreKeyRepeat(1);
    
    glutKeyboardFunc(PrintableKeys);        // letters, numbers, Escape, etc.
    glutMouseFunc(MouseClicked);            // mouse button clicks
    glutPassiveMotionFunc(MouseMoved);      // mouse movement (no button held)
    glutMotionFunc(MousePressedAndMoved);   // mouse movement (button held down)
    glutTimerFunc(100, Timer, 0);           // start the timer (fires every 100 ms)

    // Hand control to the library – it will call our functions as needed.
    // This line never returns.
    glutMainLoop();

    return 0;
}
