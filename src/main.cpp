#include <Arduino.h>
#include <M5Cardputer.h>
#include <queue>

// Define image padding to center the grid on the screen
int paddingLeft = 0;
int paddingTop = 0;
int scoreHeight = 20;
int fontScale = 1;

// Define the pixel resolution 
int pixelResolutionX = 10;
int pixelResolutionY = 10;
int resolutionX = 240;
int resolutionY = 135 - scoreHeight;
int gridwidth = resolutionX / pixelResolutionX;
int gridheight = resolutionY / pixelResolutionY;

// Define the game parameters
unsigned long lastMoveTime = 0; // Last time the snake moved
int initialdelayTime = 500; // Initial delay time in milliseconds
int initialsnakeLength = 3; // Initial length of the snake

bool running = true; // Flag to indicate if the game is running
int delayTime = 500; // Delay time in milliseconds
int snakeLength = 3; // Initial length of the snake

// Define the direction enum to represent the direction of the snake
enum Direction { UP, DOWN, LEFT, RIGHT };

// Define the snake's direction, position, and length
Direction currentDirection = RIGHT; // Initial direction of the snake
std::queue<int> snakeX; // Queue to store the x-coordinates of the snake
std::queue<int> snakeY; // Queue to store the y-coordinates of the snake

// Define the food's position
int foodX = 0; // x-coordinate of the food
int foodY = 0; // y-coordinate of the food

// Function prototypes for setting pixel colors
void setPixelColor(int x, int y, uint32_t color);
void setPixelColor(int x, int y, uint8_t r, uint8_t g, uint8_t b);

// Function prototypes for drawing
void drawSnake();
void drawFood();
void drawBorder();
void writeScore(int score);

// Function prototypes for updating the snake's direction
Direction updateDirection(Direction currentDirection, Direction newDirection);
Direction getNextDirection(Direction currentDirection);

// Function prototypes for moving the snake and placing food
void move(Direction direction);
void placeFood();

// Use the WASD keys for snake control. This avoids relying on arrow-key
// constants that are not provided by the M5Cardputer keyboard API.
const char UP_direction = 'i';
const char LEFT_direction = 'h';
const char DOWN_direction = 'j';
const char RIGHT_direction = 'k';

// Function prototype for setting the default state of the game
void setDefaultState();

void setup() {
  // Initialize the M5Cardputer library
  M5Cardputer.begin();

  // Set the font for the score display
  M5.Lcd.setFont(&fonts::Font0);

  // Calculate the target height for the score display based on the font height
  int targetHeight = scoreHeight - 2;
  float baseHeight = M5.Lcd.fontHeight(&fonts::Font0);

  // Calculate the font scale based on the target height and base height
  fontScale = (float)targetHeight / baseHeight;
  scoreHeight = baseHeight * fontScale + 2;

  paddingLeft = (resolutionX - (gridwidth * pixelResolutionX)) / 2;
  paddingTop = (resolutionY - (gridheight * pixelResolutionY)) / 2 + scoreHeight;

  M5.Lcd.fillScreen(BLACK); // Clear the screen
  M5.Lcd.setTextColor(WHITE); // Set text color to white
  M5.Lcd.setTextSize(fontScale, fontScale); // Set text size based on font scale

  M5.Lcd.setCursor(1, 1); // Set cursor position for game over message
  M5.Lcd.printf("Up: I"); // Display the up direction
  M5.Lcd.setCursor(1, 21); // Set cursor position for game over message
  M5.Lcd.printf("Left: H"); // Display the left direction
  M5.Lcd.setCursor(1, 41); // Set cursor position for game over message
  M5.Lcd.printf("Down: J"); // Display the down direction
  M5.Lcd.setCursor(1, 61); // Set cursor position for game over message
  M5.Lcd.printf("Right: K"); // Display the right direction

  delay(4000); // Wait for 4 seconds before starting the game
  setDefaultState(); // Set the default state of the game
}

void loop() {
  if (!running) {
    M5.Lcd.fillScreen(BLACK); // Clear the screen
    M5.Lcd.setTextColor(WHITE); // Set text color to white
    M5.Lcd.setTextSize(fontScale, fontScale); // Set text size based on font scale

    M5.Lcd.setCursor(1, resolutionY / 2 - 9); // Set cursor position for game over message
    M5.Lcd.printf("Game Over"); // Display game over message
    M5.Lcd.setCursor(1, resolutionY / 2 + 11); // Set cursor position for score display
    M5.Lcd.printf("Score: %d", snakeLength - initialsnakeLength); // Display score

    delay(5000); // Wait for 2 seconds before restarting the game
    setDefaultState(); // Reset the game state

    return; // Exit the loop if the game is not running
  }

  // Continuously scan keyboard
  M5Cardputer.update();

  // Read keyboard input
  currentDirection = getNextDirection(currentDirection);

  // Calculate movement interval
  delayTime = initialdelayTime -
      (snakeLength - initialsnakeLength) * 5;

  // Move only when enough time has passed
  if (millis() - lastMoveTime >= delayTime) {
      lastMoveTime = millis();

      move(currentDirection);

      M5.Lcd.fillScreen(BLACK);
      drawSnake();
      drawFood();
      drawBorder();
      writeScore(snakeLength - initialsnakeLength);
  }
}

void setDefaultState() {
    // Reset game variables
    snakeLength = initialsnakeLength;
    delayTime = initialdelayTime;
    currentDirection = RIGHT;

    // Reset movement timer
    lastMoveTime = millis();

    // Clear snake coordinates
    snakeX = std::queue<int>();
    snakeY = std::queue<int>();

    // Calculate starting position
    int startX = gridwidth / 2;
    int startY = gridheight / 2;

    // Initialise snake
  for (int i = 0; i < snakeLength; ++i) {
    snakeX.push(startX - (snakeLength - 1) + i);
    snakeY.push(startY);
  }

    // Place new food
    placeFood();

    // Start game
    running = true;
}

/// @brief Sets the color of a pixel at the specified coordinates
/// @param x The x-coordinate of the pixel
/// @param y The y-coordinate of the pixel
/// @param color The color to set the pixel to set in 16-bit format (565)
void setPixelColor(int x, int y, uint32_t color) {
  // Fill a rectangle on the LCD to represent a pixel at (x, y) with the specified color
  M5.Lcd.fillRect(x * pixelResolutionX + paddingLeft, y * pixelResolutionY + paddingTop, pixelResolutionX, pixelResolutionY, color);
}

/// @brief Sets the color of a pixel at the specified coordinates
/// @param x The x-coordinate of the pixel
/// @param y The y-coordinate of the pixel
/// @param r The red component of the color
/// @param g The green component of the color
/// @param b The blue component of the color
void setPixelColor(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
  // Convert RGB values to a 16-bit color format (565)
  uint16_t color = M5.Lcd.color565(r, g, b);
  setPixelColor(x, y, color);
}

/// @brief Draws the border of the game area on the LCD
void drawBorder(){
  // Draw the border of the game area
  M5.Lcd.drawRect(paddingLeft, paddingTop, gridwidth * pixelResolutionX, gridheight * pixelResolutionY, WHITE);
}

/// @brief Writes the score on the LCD at a fixed position
/// @param score The current score to display
void writeScore(int score) {
    M5.Lcd.setFont(&fonts::Font0);
    M5.Lcd.setCursor(1, 1);
    M5.Lcd.setTextColor(WHITE);
    M5.Lcd.setTextSize(fontScale, fontScale);
    M5.Lcd.printf("Score: %d", score);
}

/// @brief Draws the snake on the LCD by iterating through its coordinates
void drawSnake() {
  // Draw the snake on the LCD by iterating through its coordinates
  std::queue<int> tempX = snakeX; // Temporary queue for x-coordinates
  std::queue<int> tempY = snakeY; // Temporary queue for y-coordinates

  while (!tempX.empty() && !tempY.empty()) {
    int x = tempX.front(); // Get the front x-coordinate
    int y = tempY.front(); // Get the front y-coordinate
    setPixelColor(x, y, 0, 255, 0); // Set the pixel color to green (snake color)
    tempX.pop(); // Remove the front element from the x-coordinate queue
    tempY.pop(); // Remove the front element from the y-coordinate queue
  }
}

/// @brief Draws the food on the LCD at its coordinates
void drawFood() {
  // Draw the food on the LCD at its coordinates
  setPixelColor(foodX, foodY, 255, 0, 0); // Set the pixel color to red (food color)
}

/// @brief Determines the next direction of the snake based on the current and new directions
/// @param currentDirection The current direction of the snake
/// @param newDirection The proposed new direction of the snake
/// @return The next direction of the snake
Direction updateDirection(Direction currentDirection, Direction newDirection) {
  // Prevent the snake from reversing direction
  if ((currentDirection == UP && newDirection == DOWN) ||
      (currentDirection == DOWN && newDirection == UP) ||
      (currentDirection == LEFT && newDirection == RIGHT) ||
      (currentDirection == RIGHT && newDirection == LEFT)) {
    return currentDirection; // Keep the current direction if reversing
  }
  return newDirection; // Return the new direction if valid
}

/// @brief Gets the next direction of the snake based on user input
/// @param currentDirection The current direction of the snake
/// @return The next direction of the snake
Direction getNextDirection(Direction currentDirection) {
  // Check for button presses and update the direction accordingly
  if (M5Cardputer.Keyboard.isKeyPressed(LEFT_direction)) {
    return updateDirection(currentDirection, LEFT); // Move left if left direction is pressed
  } else if (M5Cardputer.Keyboard.isKeyPressed(RIGHT_direction)) {
    return updateDirection(currentDirection, RIGHT); // Move right if right direction is pressed
  } else if (M5Cardputer.Keyboard.isKeyPressed(UP_direction)) {
    return updateDirection(currentDirection, UP); // Move up if up direction is pressed
  } else if (M5Cardputer.Keyboard.isKeyPressed(DOWN_direction)) {
    return updateDirection(currentDirection, DOWN); // Move down if down direction is pressed
  }
  return currentDirection; // Keep the current direction if no buttons are pressed
}

/// @brief Moves the snake in the specified direction
/// @param direction The direction to move the snake
void move(Direction direction) {
  // Get current head position
  int headX = snakeX.back();
  int headY = snakeY.back();

  // Calculate next position
  switch (direction) {
    case UP:    headY--; break;
    case DOWN:  headY++; break;
    case LEFT:  headX--; break;
    case RIGHT: headX++; break;
  }

  // Check wall collision
  if (headX < 0 || headX >= gridwidth ||
    headY < 0 || headY >= gridheight) {
    running = false;
    return;
  }

  // Check whether the snake will eat food
  bool eating = (headX == foodX && headY == foodY);

  // Check body collision
  std::queue<int> tempX = snakeX;
  std::queue<int> tempY = snakeY;

  int segmentsToCheck = tempX.size();

  // The tail moves away unless we're eating
  if (!eating) {
    tempX.pop();
    tempY.pop();
    segmentsToCheck--;
  }

  while (segmentsToCheck > 0) {
    if (tempX.front() == headX &&
      tempY.front() == headY) {
      running = false;
      return;
    }

    tempX.pop();
    tempY.pop();
    segmentsToCheck--;
  }

  // Add new head
  snakeX.push(headX);
  snakeY.push(headY);

  if (eating) {
    snakeLength++;
    placeFood();
  } else {
    snakeX.pop();
    snakeY.pop();
  }
}

/// @brief Places food on the grid at a random position that does not overlap with the snake
void placeFood() {
  // Randomly place food on the grid, ensuring it does not overlap with the snake
  bool validPosition = false;
  while (!validPosition) {
    foodX = random(0, gridwidth); // Generate a random x-coordinate for food
    foodY = random(0, gridheight); // Generate a random y-coordinate for food

    validPosition = true; // Assume the position is valid

    // Check if the food position overlaps with the snake's body
    std::queue<int> tempX = snakeX; // Temporary queue for x-coordinates
    std::queue<int> tempY = snakeY; // Temporary queue for y-coordinates

    while (!tempX.empty() && !tempY.empty()) {
      int x = tempX.front(); // Get the front x-coordinate
      int y = tempY.front(); // Get the front y-coordinate
      if (x == foodX && y == foodY) {
        validPosition = false; // Food overlaps with snake, position is invalid
        break; // Exit the loop early
      }
      tempX.pop(); // Remove the front element from the x-coordinate queue
      tempY.pop(); // Remove the front element from the y-coordinate queue
    }
  }
}