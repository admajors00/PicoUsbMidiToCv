

#include <Arduino.h>
#include <Control_Surface.h>
#include <SPI.h>


// Configuraable varibles
#define GATE 28
#define TRIG 27
#define CLOCK 26
#define DAC1 9
#define DAC2 8
#define LED 25
#define MISO_pin 4
#define MOSI_pin 3
#define SCK_pin 2

DacOut dacNote  = {DAC2, 0, 1};
DacOut dacCont  = {DAC1, 1, 1};
DacOut dacPitch = {DAC1, 0, 0};
DacOut dacVel   = {DAC2, 1, 1};

// if gain of op amp is non linear use look up table

const uint8_t  GAIN_LUT_SIZE = 9;
float gain_lut[[GAIN_LUT_SIZE], [2]] = {{  0.0, 2},
                                        { 12.0, 1.8761},
                                        { 24.0, 1.8168},
                                        { 36.0, 1.7992},
                                        { 48.0, 1.7872},
                                        { 60.0, 1.7831},
                                        { 72.0, 1.7785},
                                        { 84.0, 1.7754},
                                        {120.0, 1.7740}};

USBMIDI_Interface midi;
bool notes[88] = {0};
int8_t noteOrder[20] = {0}, orderIndx = {0};
unsigned long trigTimer = 0;

static unsigned long clock_timer = 0, clock_timeout = 0;
static unsigned int clock_count = 0;

// Changes pins from default
arduino::MbedSPI SPI1(MISO_pin, MOSI_pin, SCK_pin);



void setup()
{
  pinMode(GATE, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(CLOCK, OUTPUT);
  pinMode(DAC1, OUTPUT);
  pinMode(DAC2, OUTPUT);
  pinMode(LED, OUTPUT);
  digitalWrite(GATE, LOW);
  digitalWrite(TRIG, LOW);
  digitalWrite(CLOCK, LOW);
  digitalWrite(DAC1, HIGH);
  digitalWrite(DAC2, HIGH);
  digitalWrite(LED_BUILTIN, HIGH);

  SPI1.begin();

  Serial.begin(115200);        // For printing the messages
  midi.begin();                // Initialize the MIDI interface
  midi.setCallbacks(callback); // Attach the custom callback

  // Set initial pitch bend voltage to 0.5V (mid point).  With Gain = 1X, this is 1023
  // Other DAC outputs will come up as 0V, so don't need to be initialized
  setVoltage(dacPitch, 1023);
}

void loop()
{

  if ((trigTimer > 0) && (millis() - trigTimer > 20))
  {
    digitalWrite(TRIG, LOW); // Set trigger low after 20 msec
    trigTimer = 0;
  }

  if ((clock_timer > 0) && (millis() - clock_timer > 20))
  {
    digitalWrite(CLOCK, LOW); // Set clock pulse low after 20 msec
    clock_timer = 0;
  }

  midi.update(); // Continuously dispatch incoming MIDI input to the callbacks
}
