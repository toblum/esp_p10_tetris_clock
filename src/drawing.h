// *********************************************************************
// Functions for drawing on the matrix
// *********************************************************************


// *********************************************************************
// Helper function that draws a letter at a given position of the matric in a given color
// *********************************************************************
void drawChar(String letter, uint8_t x, uint8_t y, uint16_t color)
{
  display.setTextColor(color);
  display.setCursor(x, y);
  display.print(letter);
}

// *********************************************************************
// Draws the intro screen
// *********************************************************************
void drawIntro()
{
  drawChar("T", 0, 0, myCYAN);
  drawChar("e", 5, 0, myMAGENTA);
  drawChar("t", 11, 0, myYELLOW);
  drawChar("r", 17, 0, myGREEN);
  drawChar("i", 22, 0, myBLUE);
  drawChar("s", 26, 0, myRED);

  drawChar("T", 6, 9, myRED);
  drawChar("i", 11, 9, myWHITE);
  drawChar("m", 16, 9, myCYAN);
  drawChar("e", 22, 9, myMAGENTA);
}

// *********************************************************************
// Compact lookup tables for tetromino pixel offsets and digit instruction arrays
// *********************************************************************
static const int8_t shape_offsets[7][4][4][2] = {
    // 0: Square (rotation-invariant)
    {{{0, 0}, {1, 0}, {0, -1}, {1, -1}},
     {{0, 0}, {1, 0}, {0, -1}, {1, -1}},
     {{0, 0}, {1, 0}, {0, -1}, {1, -1}},
     {{0, 0}, {1, 0}, {0, -1}, {1, -1}}},
    // 1: L-Shape
    {{{0, 0}, {1, 0}, {0, -1}, {0, -2}},
     {{0, 0}, {0, -1}, {1, -1}, {2, -1}},
     {{1, 0}, {1, -1}, {1, -2}, {0, -2}},
     {{0, 0}, {1, 0}, {2, 0}, {2, -1}}},
    // 2: L-Shape (reverse)
    {{{0, 0}, {1, 0}, {1, -1}, {1, -2}},
     {{0, 0}, {1, 0}, {2, 0}, {0, -1}},
     {{0, 0}, {0, -1}, {0, -2}, {1, -2}},
     {{0, -1}, {1, -1}, {2, -1}, {2, 0}}},
    // 3: I-Shape
    {{{0, 0}, {1, 0}, {2, 0}, {3, 0}},
     {{0, 0}, {0, -1}, {0, -2}, {0, -3}},
     {{0, 0}, {1, 0}, {2, 0}, {3, 0}},
     {{0, 0}, {0, -1}, {0, -2}, {0, -3}}},
    // 4: S-Shape
    {{{1, 0}, {0, -1}, {1, -1}, {0, -2}},
     {{0, 0}, {1, 0}, {1, -1}, {2, -1}},
     {{1, 0}, {0, -1}, {1, -1}, {0, -2}},
     {{0, 0}, {1, 0}, {1, -1}, {2, -1}}},
    // 5: S-Shape (reversed)
    {{{0, 0}, {0, -1}, {1, -1}, {1, -2}},
     {{1, 0}, {2, 0}, {0, -1}, {1, -1}},
     {{0, 0}, {0, -1}, {1, -1}, {1, -2}},
     {{1, 0}, {2, 0}, {0, -1}, {1, -1}}},
    // 6: Half cross
    {{{0, 0}, {1, 0}, {2, 0}, {1, -1}},
     {{0, 0}, {0, -1}, {0, -2}, {1, -1}},
     {{1, 0}, {0, -1}, {1, -1}, {2, -1}},
     {{1, 0}, {0, -1}, {1, -1}, {1, -2}}}};

static fall_instr *const num_tables[10] = {
    num_0, num_1, num_2, num_3, num_4,
    num_5, num_6, num_7, num_8, num_9};

static const int num_sizes[10] = {
    SIZE_NUM_0, SIZE_NUM_1, SIZE_NUM_2, SIZE_NUM_3, SIZE_NUM_4,
    SIZE_NUM_5, SIZE_NUM_6, SIZE_NUM_7, SIZE_NUM_8, SIZE_NUM_9};

// *********************************************************************
// Draws a brick shape at a given position
// *********************************************************************
void drawShape(int blocktype, uint16_t color, int x_pos, int y_pos, int num_rot)
{
  if ((unsigned int)blocktype >= 7u)
  {
    return;
  }
  if (blocktype != 0 && (unsigned int)num_rot >= 4u)
  {
    return;
  }

  const int rot = (blocktype == 0) ? 0 : num_rot;
  const int8_t (*pts)[2] = shape_offsets[blocktype][rot];
  display.drawPixel(x_pos + pts[0][0], y_pos + pts[0][1], color);
  display.drawPixel(x_pos + pts[1][0], y_pos + pts[1][1], color);
  display.drawPixel(x_pos + pts[2][0], y_pos + pts[2][1], color);
  display.drawPixel(x_pos + pts[3][0], y_pos + pts[3][1], color);
}

// *********************************************************************
// Helper function that returns the falling instruction for a given number
// *********************************************************************
fall_instr getFallinstrByNum(int num, int blockindex)
{
  if ((unsigned int)num < 10u)
  {
    return num_tables[num][blockindex];
  }
  return num_0[0];
}

// *********************************************************************
// Helper function that returns the number of bricks for a given number
// *********************************************************************
int getBocksizeByNum(int num)
{
  if ((unsigned int)num < 10u)
  {
    return num_sizes[num];
  }
  return 0;
}

// *********************************************************************
// Main function that handles the drawing of all numbers
// *********************************************************************
void drawNumbers()
{
  // For each number position
  for (int numpos = 0; numpos < SIZE_NUM_STATES; numpos++)
  {
    const int num = numstates[numpos].num_to_draw;
    const int x_shift = numstates[numpos].x_shift;
    const int num_size = getBocksizeByNum(num);
    const fall_instr *const instrs = ((unsigned int)num < 10u) ? num_tables[num] : num_0;

    // Draw falling shape
    if (numstates[numpos].blockindex < num_size)
    {
      fall_instr current_fall = instrs[numstates[numpos].blockindex];

      // Handle variations of rotations
      uint8_t rotations = current_fall.num_rot;
      if (rotations == 1)
      {
        if (numstates[numpos].fallindex < (int)(current_fall.y_stop / 2))
        {
          rotations = 0;
        }
      }
      else if (rotations == 2)
      {
        if (numstates[numpos].fallindex < (int)(current_fall.y_stop / 3))
        {
          rotations = 0;
        }
        if (numstates[numpos].fallindex < (int)(current_fall.y_stop / 3 * 2))
        {
          rotations = 1;
        }
      }
      else if (rotations == 3)
      {
        if (numstates[numpos].fallindex < (int)(current_fall.y_stop / 4))
        {
          rotations = 0;
        }
        if (numstates[numpos].fallindex < (int)(current_fall.y_stop / 4 * 2))
        {
          rotations = 1;
        }
        if (numstates[numpos].fallindex < (int)(current_fall.y_stop / 4 * 3))
        {
          rotations = 2;
        }
      }

      drawShape(current_fall.blocktype, current_fall.color, current_fall.x_pos + x_shift, numstates[numpos].fallindex - 1, rotations);
      numstates[numpos].fallindex++;

      if (numstates[numpos].fallindex > current_fall.y_stop)
      {
        numstates[numpos].fallindex = 0;
        numstates[numpos].blockindex++;
      }
    }

    // Draw already dropped shapes
    if (numstates[numpos].blockindex > 0)
    {
      for (int i = 0; i < numstates[numpos].blockindex; i++)
      {
        fall_instr fallen_block = instrs[i];
        drawShape(fallen_block.blocktype, fallen_block.color, fallen_block.x_pos + x_shift, fallen_block.y_stop - 1, fallen_block.num_rot);
      }
    }
  }

  // Hour / minutes divider (blinking)
  if (seconds_odd)
  {
    display.fillRect(15, 12, 2, 2, myWHITE);
    display.fillRect(15, 8, 2, 2, myWHITE);
  }
}

// *********************************************************************
// Handler for the display refresh ticker
// *********************************************************************
void display_updater()
{
  // ISR for display refresh
  display.display(60);
}

// *********************************************************************
// Handler for the number refresh ticker
// *********************************************************************
void number_updater()
{
  display.fillScreen(myBLACK);
  drawNumbers();
  display.showBuffer();
}