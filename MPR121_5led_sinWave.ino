#include <Wire.h>
#include <Adafruit_MPR121.h>

#ifndef _BV
#define _BV(bit) (1 << (bit)) 
#endif
#define NUM_LED 5

//define LEDS as array with arrays, easyer to access later
int ledPins[NUM_LED] = {11,10,9,6,3};
int brightness[NUM_LED] = {0, 0, 0, 0, 0};
bool ledActive[NUM_LED] = {false, false, false, false, false};

// Sine wave fun
float t = 0.0;        
float speed = 0.25;   
float freq[5] = {1.0, 1.25, 1.5, 0.75, 2.0};
Adafruit_MPR121 cap = Adafruit_MPR121();

// Keeps track of the last pins touched
// so we know when buttons are 'released'
uint16_t lasttouched = 0;
uint16_t currtouched = 0;

void setup() {

  delay(1000);
  Serial.begin(115200);

  // == LED SETUP ==
  for(int i = 0; i< NUM_LED; i++){
    pinMode(ledPins[i], OUTPUT);
  }

  // == MPR121 SETUP ==
  MPR121_setup();
}

void loop() {
  // Update time
  t += speed;

  // Generate 5 waveform brightness values (0–255)
  brightness[0] = sineWave(t * freq[0]);
  brightness[1] = squareWave(t * freq[1]);
  brightness[2] = triangleWave(t * freq[2]);
  brightness[3] = sawtoothWave(t * freq[3]);
  brightness[4] = noiseWave(t * freq[4]);

  // Get the currently touched pads
  currtouched = cap.touched();
  
  for (uint8_t i=0; i<NUM_LED; i++) {
    // it if *is* touched and *wasnt* touched before, alert!
    if ((currtouched & _BV(i)) && !(lasttouched & _BV(i)) ) {
      Serial.print(i); Serial.println(" touched");
      Serial.print(i); Serial.println(clean_data(i, cap.filteredData(i)));
      ledActive[i] = true;   
    }
    // if it *was* touched and now *isnt*, alert!
    if (!(currtouched & _BV(i)) && (lasttouched & _BV(i)) ) {
      Serial.print(i); Serial.println(" released");
      ledActive[i] = false; 
      analogWrite(ledPins[i], LOW);
    }
  }

  for (uint8_t i=0; i<NUM_LED; i++) {
    if (ledActive[i]) {
      analogWrite(ledPins[i], brightness[i]);
    }
    else {
      analogWrite(ledPins[i], LOW);
    }
  }

  // reset our state
  lasttouched = currtouched;
}

// ==== SIN WAVE FUNCTION ====
int sineWave(float x) {
  // Smooth periodic fade
  return (sin(x) * 0.5 + 0.5) * 255;
}

int squareWave(float x) {
  return (sin(x) >= 0) ? 255 : 0;
}

int triangleWave(float x) {
  float phase = fmod(x / PI, 2.0);
  float value = (phase < 1.0) ? phase : 2.0 - phase;
  return value * 255;
}

int sawtoothWave(float x) {
  float phase = fmod(x / TWO_PI, 1.0);
  return phase * 255;
}

int noiseWave(float x) {
  return random(0, 256);
}

// ==== HELPER FUNCTION ====
void MPR121_setup() {
  // Startup sequence from the exemple code.
  while (!Serial);
  Serial.println("MPR121 Autoconfiguration Test. (MPR121-AutoConfig.ino)");
  Serial.println("startup `Wire`");
  Wire.begin();
  Serial.println("startup `Wire` done.");
  delay(100);
  
  Serial.println("cap.begin..");
  if (!cap.begin(0x5A, &Wire)) {
    Serial.println("MPR121 not found, check wiring?");
    while (1);
  }
  Serial.println("MPR121 found!");
  delay(100);

  Serial.println("Initial CDC/CDT values:");
  dump_regs();

  cap.setAutoconfig(true);

  Serial.println("After autoconfig CDC/CDT values:");
  dump_regs();
}

void dump_regs() {
  Serial.println("========================================");
  Serial.println("CHAN 00 01 02 03 04 05 06 07 08 09 10 11");
  Serial.println("     -- -- -- -- -- -- -- -- -- -- -- --"); 
  // CDC
  Serial.print("CDC: ");
  for (int chan=0; chan<12; chan++) {
    uint8_t reg = cap.readRegister8(0x5F+chan);
    if (reg < 10) Serial.print(" ");
    Serial.print(reg);
    Serial.print(" ");
  }
  Serial.println();
  // CDT
  Serial.print("CDT: ");
  for (int chan=0; chan<6; chan++) {
    uint8_t reg = cap.readRegister8(0x6C+chan);
    uint8_t cdtx = reg & 0b111;
    uint8_t cdty = (reg >> 4) & 0b111;
    if (cdtx < 10) Serial.print(" ");
    Serial.print(cdtx);
    Serial.print(" ");
    if (cdty < 10) Serial.print(" ");
    Serial.print(cdty);
    Serial.print(" ");
  }
  Serial.println();
  Serial.println("========================================");
}

int clean_data(int i, int data){
  int result = data - 1*1000;
  return result;
}