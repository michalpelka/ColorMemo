

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN   D1        // GPIO5 on WeMos D1
#define BUZZER_PIN D2 
#define NUM_LEDS  12        // change to your strip length

#define MUL_ROW_0 D8
#define MUL_ROW_1 D3
#define MUL_ROW_2 D4

#define MUL_COL_0 D0
#define MUL_COL_1 D7
#define MUL_COL_2 D6
#define MUL_COL_3 D5



const uint8_t ROWS = 3;
const uint8_t COLS = 4;

const uint8_t PixelToLedIndxMap[ROWS][COLS] = {
  {0, 1, 2, 3},
  {7, 6, 5, 4},
  {8, 9, 10, 11}
};

const uint8_t RowPins[ROWS] = {MUL_ROW_0, MUL_ROW_1, MUL_ROW_2};
const uint8_t colPins[COLS] = {MUL_COL_0, MUL_COL_1, MUL_COL_2, MUL_COL_3};

// Use NEO_GRBW for RGBW chips (4 channels per pixel) + NEO_KHZ800 for timing
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
const uint8_t RED[4]   = {255, 0, 0, 0};
const uint8_t GREEN[4] = {0, 255, 0, 0};
const uint8_t BLUE[4]  = {0, 0, 255, 0};
const uint8_t PURPLE[4] = {128, 0, 128, 0};
const uint8_t YELLOW[4] = {255, 255, 0, 0};
const uint8_t CYAN[4]   = {0, 255, 255, 0};
const uint8_t WHITE[4] = {255, 255, 255, 0};

const uint8_t ORANGE[4] = {255, 165, 0, 0};
const uint8_t HOTPINK[4] = {255, 105, 180, 0};
const uint8_t MAGENTA[4] = {255, 0, 255, 0};
const uint8_t VIOLET[4]  = {238, 130, 238, 0};
const uint8_t PINK[4]    = {255, 192, 203, 0};

const uint8_t OFF[4]   = {0, 0, 0, 0};

const uint8_t ColorCount = 6;
const uint8_t* COLORS[ColorCount] = {RED, GREEN, BLUE, PURPLE, YELLOW, WHITE};

const unsigned int TONES[ColorCount] = {261, 329, 392, 523, 659, 784}; // C4, E4, G4, C5, E5, G5, C6

// Starting hint timing (total ~8 s: 12 tiles * HINT_STEP_MS + HINT_HOLD_MS)
const unsigned long HINT_STEP_MS = 400;   // delay between revealing consecutive tiles
const unsigned long HINT_HOLD_MS = 3000;  // time the full board stays visible before hiding
// Time a mismatched pair stays visible after the error sound
const unsigned long MISMATCH_HOLD_MS = 500;

struct Pixel{
  uint8_t m_buttonStateRaw = LOW;
  uint8_t const * m_color = nullptr;
};

Pixel pixels[ROWS][COLS];


void swap(uint8_t &a, uint8_t &b) {
  uint8_t temp = a;
  a = b;
  b = temp;
}

void shuffleArray(uint8_t *array, size_t n) {
  for (size_t i = n - 1; i > 0; i--) {
    size_t j = random(0, i + 1); // pick random index 0..i
    swap(array[i], array[j]);
  }
}


void renderPixelState(){

  // render pixel state to stip


  for (uint8_t r = 0; r < ROWS; r++) {
    for (uint8_t c = 0; c < COLS; c++) {
      uint8_t idx = PixelToLedIndxMap[r][c];
      if (pixels[r][c].m_color == nullptr) {
        strip.setPixelColor(idx, OFF[0], OFF[1], OFF[2], OFF[3]);
        continue;
      }
      strip.setPixelColor(idx, pixels[r][c].m_color[0], pixels[r][c].m_color[1], pixels[r][c].m_color[2], pixels[r][c].m_color[3]);
    }
  }
  strip.show();
}
static uint32_t ColorToGuess[ROWS][COLS];


unsigned long randomSeed() {
  unsigned long seed = 0;
  for (int i = 0; i < 32; i++) {
    seed ^= (analogRead(A0) & 0x01) << i; // use only least significant bit
    delay(1); // small delay so noise changes
  }
  return seed ^ millis(); // also mix in timer
}


void ClearDisplay() {
  for (uint8_t r = 0; r < ROWS; r++) {
    for (uint8_t c = 0; c < COLS; c++) {
      pixels[r][c].m_color = nullptr;
    }
  }
  renderPixelState();
}
void StartNewGame() {
  // clear all pixels
  for (uint8_t r = 0; r < ROWS; r++) {
    for (uint8_t c = 0; c < COLS; c++) {
      pixels[r][c].m_color = nullptr;
      pixels[r][c].m_buttonStateRaw = LOW;
    }
  }
  renderPixelState();

  // randomize seed
  int seed = randomSeed();
  randomSeed(seed);

  uint8_t colorIndexes [2*ColorCount];
  for (uint8_t i = 0; i < 2*ColorCount; i++) {
    colorIndexes[i] = i;
  }
  shuffleArray(colorIndexes, 2*ColorCount);

  for (uint8_t r = 0; r < ROWS; r++) {
    for (uint8_t c = 0; c < COLS; c++) {
      const uint8_t pixelIndex = r*COLS + c;
      uint8_t colorIndex = colorIndexes[pixelIndex] % ColorCount;
      ColorToGuess[r][c] = colorIndex;
    }
  }

  // starting hint: reveal tiles one by one, hold, then hide
  for (uint8_t r = 0; r < ROWS; r++) {
    for (uint8_t c = 0; c < COLS; c++) {
        pixels[r][c].m_color = COLORS[ColorToGuess[r][c]];
        tone(BUZZER_PIN, TONES[ColorToGuess[r][c]], 150);
        renderPixelState();
        delay(HINT_STEP_MS);
    }
  }
  delay(HINT_HOLD_MS);
  ClearDisplay();
}

void setup() {
  // setup buzzer pin
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  //setup cols pins to digital input with pull-up resistors
  for (uint8_t c = 0; c < COLS; c++) {
    pinMode(colPins[c], INPUT_PULLUP);
  }
  // setup rows pins to output
  for (uint8_t r = 0; r < ROWS; r++) {
    pinMode(RowPins[r], OUTPUT);
    digitalWrite(RowPins[r], HIGH); // set all rows to HIGH (not active)
  }

  strip.begin();
  strip.setBrightness(180);
  strip.show();

  StartNewGame();
}

struct RowCol {
  uint8_t row = 255;
  uint8_t col = 255;
  void reset() {
    row = 255;
    col = 255;
  }
  bool isSet() const {
    return row != 255 && col != 255;
  }
};

void BlockingTone(uint8_t pin, unsigned int frequency, unsigned long duration) {
  // update the display
  renderPixelState();
  delay(10);
  tone(pin, frequency);
  delay(duration + 20);
  noTone(pin);
}

Pixel& getPixel(const RowCol &rc) {
  return pixels[rc.row][rc.col];
}


// ---------------------------------------------------------------------------
// Sounds & animations
// ---------------------------------------------------------------------------

struct Note {
  uint16_t freq;  // Hz, 0 = rest
  uint16_t ms;
};

// Plays a melody (tone() is non-blocking) while calling frame(t) every ~15 ms,
// where t is milliseconds since the melody started. frame() draws into the strip.
template <typename FrameFn>
void PlayWithAnimation(const Note *notes, size_t n, FrameFn frame) {
  const unsigned long start = millis();
  for (size_t i = 0; i < n; i++) {
    const unsigned long noteStart = millis();
    if (notes[i].freq) tone(BUZZER_PIN, notes[i].freq); else noTone(BUZZER_PIN);
    bool released = false;
    while (millis() - noteStart < notes[i].ms) {
      // short gap at the end of each note so repeated notes are distinct
      if (!released && millis() - noteStart + 20 >= notes[i].ms) {
        noTone(BUZZER_PIN);
        released = true;
      }
      frame(millis() - start);
      strip.show();
      delay(15);
    }
  }
  noTone(BUZZER_PIN);
}

void SetTile(uint8_t r, uint8_t c, uint32_t color) {
  strip.setPixelColor(PixelToLedIndxMap[r][c], color);
}

void FillTiles(uint32_t color) {
  for (uint8_t r = 0; r < ROWS; r++)
    for (uint8_t c = 0; c < COLS; c++)
      SetTile(r, c, color);
}

uint32_t Rainbow(uint16_t hue, uint8_t val = 255) {
  return strip.gamma32(strip.ColorHSV(hue, 255, val));
}

// Very short "correct pair" chime: two quick rising notes (~150 ms).
void MatchSound() {
  renderPixelState();
  tone(BUZZER_PIN, 1568);  // G6
  delay(55);
  tone(BUZZER_PIN, 2093);  // C7
  delay(95);
  noTone(BUZZER_PIN);
}

// Really unpleasant "wrong pair" sound (~1 s): crunchy static burst,
// two clashing semitone honks, then a jittery downward growl.
void ErrorSound() {
  renderPixelState();  // make sure the second pick is visible

  // 1) static crunch: random low pitches flicked every 3 ms
  for (uint8_t i = 0; i < 50; i++) {
    tone(BUZZER_PIN, (unsigned int)random(70, 400));
    delay(3);
  }

  // 2) two dissonant honks: rapid flip between pitches a semitone apart
  for (uint8_t i = 0; i < 40; i++) {      // ~200 ms, Bb3 vs B3
    tone(BUZZER_PIN, (i % 2) ? 233 : 247);
    delay(5);
  }
  noTone(BUZZER_PIN);
  delay(40);
  for (uint8_t i = 0; i < 60; i++) {      // ~300 ms, F#3 vs G3
    tone(BUZZER_PIN, (i % 2) ? 185 : 196);
    delay(5);
  }

  // 3) sagging growl with jitter, ending in a low rattle
  for (int f = 170; f >= 55; f -= 3) {
    tone(BUZZER_PIN, (unsigned int)(f + random(-15, 16)));
    delay(8);
  }
  noTone(BUZZER_PIN);
}

// Perimeter of the 3x4 grid, clockwise from top-left
const uint8_t PERIM_LEN = 10;
const uint8_t PERIM[PERIM_LEN][2] = {
  {0,0},{0,1},{0,2},{0,3},{1,3},{2,3},{2,2},{2,1},{2,0},{1,0}
};

void WinAnim() {
  ClearDisplay();

  // Phase 1: rainbow comet racing around the edge, rising arpeggios
  static const Note arp[] = {
    {523,90},{659,90},{784,90},{1047,90},{1319,90},{1568,90},{2093,90},   // C major up
    {587,90},{740,90},{880,90},{1175,90},{1480,90},{1760,90},{2349,90},   // D major up
  };
  PlayWithAnimation(arp, sizeof(arp)/sizeof(arp[0]), [](unsigned long t) {
    strip.clear();
    const uint8_t head = (t / 55) % PERIM_LEN;
    for (uint8_t k = 0; k < 4; k++) {  // head + fading tail
      const uint8_t p = (head + PERIM_LEN - k) % PERIM_LEN;
      SetTile(PERIM[p][0], PERIM[p][1], Rainbow(t * 60 + k * 3000, 255 >> k));
    }
    // center tiles: slow rainbow glow that swells up and back down
    // (no white, no hard cut at the end of the phase)
    const uint8_t v = (uint8_t)(160.0f * sinf(PI * min(t, 1260UL) / 1260.0f));
    const uint32_t w = Rainbow(t * 20 + 32768, v);
    SetTile(1, 1, w);
    SetTile(1, 2, w);
  });

  // Phase 2: gentle sparkles with a fanfare. Each tile fades in and out
  // smoothly (no instant flashes), and only a few ignite per second.
  static uint8_t age[ROWS * COLS];     // 255 = idle
  static uint16_t hue[ROWS * COLS];
  memset(age, 255, sizeof(age));
  static const Note fanfare[] = {
    {784,110},{784,110},{784,110},{1047,380},{0,60},{880,130},{1047,550},
  };
  PlayWithAnimation(fanfare, sizeof(fanfare)/sizeof(fanfare[0]), [](unsigned long) {
    if (random(10) == 0) {             // ~5 new sparkles per second
      const uint8_t k = random(ROWS * COLS);
      if (age[k] == 255) {
        age[k] = 0;
        hue[k] = random(65536);
      }
    }
    for (uint8_t r = 0; r < ROWS; r++)
      for (uint8_t c = 0; c < COLS; c++) {
        const uint8_t k = r * COLS + c;
        uint8_t v = 0;
        if (age[k] != 255) {
          // ~0.3 s fade in, ~0.6 s fade out, peak 200
          v = age[k] < 16 ? age[k] * 12 : (age[k] < 48 ? 192 - (age[k] - 16) * 6 : 0);
          age[k] = age[k] < 48 ? age[k] + 1 : 255;
        }
        SetTile(r, c, Rainbow(hue[k], v));
      }
  });

  // Phase 3: diagonal rainbow wave sweeping across the board
  static const Note wave[] = {
    {1319,150},{1175,150},{1047,150},{1175,150},{1319,150},{1568,150},{1319,150},{1568,150},{2093,600},
  };
  PlayWithAnimation(wave, sizeof(wave)/sizeof(wave[0]), [](unsigned long t) {
    for (uint8_t r = 0; r < ROWS; r++)
      for (uint8_t c = 0; c < COLS; c++)
        SetTile(r, c, Rainbow(t * 50 + (r + c) * 9000));
  });

  // Phase 4: one slow, smooth swell in the game colors, then a gradual fade-out.
  // No strobing: brightness changes gradually (well under 3 changes per second).
  static const Note finale[] = {
    {1047,300},{1319,300},{1568,300},{2093,700},
  };
  PlayWithAnimation(finale, sizeof(finale)/sizeof(finale[0]), [](unsigned long t) {
    // sine swell 80 -> 220 -> 160 over 1.6 s
    const float x = t / 1600.0f;
    const uint8_t v = 80 + (uint8_t)(140.0f * sinf(x * PI * 0.8f));
    for (uint8_t r = 0; r < ROWS; r++)
      for (uint8_t c = 0; c < COLS; c++) {
        const uint8_t *col = COLORS[ColorToGuess[r][c]];
        SetTile(r, c, strip.gamma32(strip.Color(col[0] * v / 255, col[1] * v / 255, col[2] * v / 255)));
      }
  });
  for (int v = 160; v >= 0; v -= 2) {  // ~1.4 s fade-out
    for (uint8_t r = 0; r < ROWS; r++)
      for (uint8_t c = 0; c < COLS; c++) {
        const uint8_t *col = COLORS[ColorToGuess[r][c]];
        SetTile(r, c, strip.gamma32(strip.Color(col[0] * v / 255, col[1] * v / 255, col[2] * v / 255)));
      }
    strip.show();
    delay(17);
  }

  ClearDisplay();
}

void OnButtonPress(uint8_t row, uint8_t col) {
  static RowCol firstPick;
  static RowCol secondPick;
  if (pixels[row][col].m_color != nullptr) {
    // already revealed
    return;
  }
  
  // FIRST PICK
  if (!firstPick.isSet() && !secondPick.isSet()) {
    // both picks are set, reset
   firstPick = {row, col};
   getPixel(firstPick).m_color = COLORS[ColorToGuess[row][col]];
   BlockingTone(BUZZER_PIN, TONES[ColorToGuess[row][col]], 100);

   return;
  }

  // SECOND PICK
  if (firstPick.isSet() && !secondPick.isSet()) {
    if (firstPick.row == row && firstPick.col == col) {
      // same pixel, ignore
      return;
    }
    secondPick = {row, col};
    getPixel(secondPick).m_color = COLORS[ColorToGuess[row][col]];
 
    BlockingTone(BUZZER_PIN, TONES[ColorToGuess[row][col]], 100);
    // check for match
    if (ColorToGuess[firstPick.row][firstPick.col] == ColorToGuess[secondPick.row][secondPick.col]) {
  
      // match, leave revealed
      MatchSound();
      firstPick.reset();
      secondPick.reset();
      if (std::all_of(&pixels[0][0], &pixels[0][0] + ROWS*COLS, [](const Pixel &p){ return p.m_color != nullptr; })) {
        // all pixels revealed, win
        WinAnim();
        StartNewGame();
        return;
      }
  
    } else {
      // no match: error sound, then hide
      ErrorSound();
      delay(MISMATCH_HOLD_MS);
      getPixel(firstPick).m_color = nullptr;
      getPixel(secondPick).m_color = nullptr;
      firstPick.reset();
      secondPick.reset();
    }
    renderPixelState();
  }

  // check for matches

}

void loop() {
  static uint8_t currentRow = 2;
  for (uint8_t r = 0; r < ROWS; r++) {
    digitalWrite(RowPins[r], (r == currentRow) ? LOW : HIGH);
  }

  // read columns
  for (uint8_t c = 0; c < COLS; c++) {
    uint8_t buttonState = digitalRead(colPins[c]);
   
    if (buttonState != pixels[currentRow][c].m_buttonStateRaw) {
      // button state changed
      pixels[currentRow][c].m_buttonStateRaw = buttonState;
      if (buttonState == LOW) {
        OnButtonPress(currentRow, c);
        
        //pixels[currentRow][c].m_color = WHITE;
      }
    }
  }
  //Serial.printf("Row %d c1 : %d c2 : %d c3 : %d c4 : %d\n", currentRow, digitalRead(colPins[0]), digitalRead(colPins[1]), digitalRead(colPins[2]), digitalRead(colPins[3]));
  currentRow = (currentRow + 1) % ROWS;

  renderPixelState();

  

}