
struct DacOut
{
  uint8_t cs;
  uint8_t chan;
  uint8_t gain;
};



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