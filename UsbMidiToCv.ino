

#include <Arduino.h>
#include <Control_Surface.h>
#include <SPI.h>

#define GATE 28
#define TRIG 27
#define CLOCK 26
#define DAC1 9
#define DAC2 8
#define LED 25
#define MISO_pin 4
#define MOSI_pin 3
#define SCK_pin 2

arduino::MbedSPI SPI1(MISO_pin, MOSI_pin, SCK_pin);

USBMIDI_Interface midi;
bool notes[88] = {0};
int8_t noteOrder[20] = {0}, orderIndx = {0};
unsigned long trigTimer = 0;

struct DacOut
{
  uint8_t cs;
  uint8_t chan;
  uint8_t gain;
};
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


float gain(uint8_t note){
  float n_low, n_high, g_low, g_high;
  for(int i=0; i < GAIN_LUT_SIZE-1; i++){

    n_low  = gain_lut[i  , 0];
    n_high = gain_lut[i+1, 0];
    g_low  = gain_lut[i  , 1];
    g_high = gain_lut[i+1, 1];

    if(note > n_low && note <= n_high){
      
      return gain_lut[i, 1] + (((note - n_low)/(n_high - n_low))*(g_high - g_low));
    }

  }
}

DacOut dacNote  = {DAC2, 0, 1};
DacOut dacCont  = {DAC1, 1, 1};
DacOut dacPitch = {DAC1, 0, 0};
DacOut dacVel   = {DAC2, 1, 1};

void commandTopNote()
{
  int topNote = 0;
  bool noteActive = false;

  for (int i = 0; i < 88; i++)
  {
    if (notes[i])
    {
      topNote = i;
      noteActive = true;
    }
  }

  if (noteActive)
    commandNote(topNote);
  else // All notes are off, turn off gate
    digitalWrite(GATE, LOW);
}

void commandBottomNote()
{
  int bottomNote = 0;
  bool noteActive = false;

  for (int i = 87; i >= 0; i--)
  {
    if (notes[i])
    {
      bottomNote = i;
      noteActive = true;
    }
  }

  if (noteActive)
    commandNote(bottomNote);
  else // All notes are off, turn off gate
    digitalWrite(GATE, LOW);
}

void commandLastNote()
{

  int8_t noteIndx;

  for (int i = 0; i < 20; i++)
  {
    noteIndx = noteOrder[mod(orderIndx - i, 20)];
    if (notes[noteIndx])
    {
      commandNote(noteIndx);
      return;
    }
  }
  digitalWrite(GATE, LOW); // All notes are off
}

// Rescale 88 notes to 4096 mV:
//    noteMsg = 0 -> 0 mV
//    noteMsg = 87 -> 4096 mV
// DAC output will be (4095/87) = 47.069 mV per note, and 564.9655 mV per octive
// Note that DAC output will need to be amplified by 1.77X for the standard 1V/octave

#define NOTE_SF 47.096f // This value can be tuned if CV output isn't exactly 1V/octave

void commandNote(int noteMsg)
{
  digitalWrite(GATE, HIGH);
  digitalWrite(TRIG, HIGH);
  trigTimer = millis();

  unsigned int mV = (unsigned int)noteMsg*(1000.0 / (12.0 * gain(noteMsg)));
  setVoltage(dacNote, mV); // DAC1, channel 0, gain = 2X
}

// setVoltage -- Set DAC voltage output
// dacpin: chip select pin for DAC.  Note and velocity on DAC1, pitch bend and CC on DAC2
// channel: 0 (A) or 1 (B).  Note and pitch bend on 0, velocity and CC on 2.
// gain: 0 = 1X, 1 = 2X.
// mV: integer 0 to 4095.  If gain is 1X, mV is in units of half mV (i.e., 0 to 2048 mV).
// If gain is 2X, mV is in units of mV

void setVoltage(DacOut signal, unsigned int mV)
{
  unsigned int command = signal.chan ? 0x9000 : 0x1000;

  command |= signal.gain ? 0x0000 : 0x2000;
  command |= (mV & 0x0FFF);

  SPI1.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  digitalWrite(signal.cs, LOW);
  SPI1.transfer(command >> 8);
  SPI1.transfer(command & 0xFF);
  digitalWrite(signal.cs, HIGH);
  SPI1.endTransaction();
}

int mod(int a, int b)
{
  int r = a % b;
  return r < 0 ? r + b : r;
}
static unsigned long clock_timer = 0, clock_timeout = 0;
static unsigned int clock_count = 0;

// Custom MIDI callback that prints incoming MIDI note messages.
struct MyMIDI_Callbacks : FineGrainedMIDI_Callbacks<MyMIDI_Callbacks>
{

  void onChannelMessage(MIDI_Interface &, ChannelMessage msg) override
  {
    auto type = msg.getMessageType();
    if (type == MIDIMessageType::NOTE_ON || type == MIDIMessageType::NOTE_OFF)
    {
      onNoteMessage(msg);
    }
  }

  void onNoteMessage(ChannelMessage msg)
  {
    auto type = msg.getMessageType();
    auto channel = msg.getChannel();
    auto note = msg.getData1();
    auto velocity = msg.getData2();
    if ((note > 0) || (note <= 87))
    {
      if (type == MIDIMessageType::NOTE_ON)
      {
        notes[note] = true;
        // setVoltage(dacVel, velocity<<5);
      }
      else if (type == MIDIMessageType::NOTE_OFF)
      {
        notes[note] = false;
        // setVoltage(dacVel, 0);
      }
      commandBottomNote();
    }
  }

  void onClock(Cable cable)
  {
    if (millis() > clock_timeout + 300)
    {
      clock_count = 0; // Prevents Clock from starting in between quarter notes after clock is restarted!
    }
    clock_timeout = millis();
    if (clock_count == 0)
    {
      digitalWrite(CLOCK, HIGH); // Start clock pulse
      clock_timer = millis();
    }
    clock_count++;
    if (clock_count == 24)
    { // MIDI timing clock sends 24 pulses per quarter note.  Sent pulse only once every 24 pulses
      clock_count = 0;
    }
  }

  void onControlChange(Channel channel, uint8_t controller, uint8_t value, Cable cable)
  {
    setVoltage(dacCont, value << 5);
  }

  void onPitchBend(Channel channel, uint16_t bend, Cable cable)
  {
    setVoltage(dacPitch, bend << 4);
  }
} callback; // Instantiate a callback

void setup()
{
  // put your setup code here, to run once:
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
  int type, noteMsg, velocity, channel, d1, d2;

  bool S1, S2;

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
