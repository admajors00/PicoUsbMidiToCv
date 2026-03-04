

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


void commandNote(int noteMsg)
{
  digitalWrite(GATE, HIGH);
  digitalWrite(TRIG, HIGH);
  trigTimer = millis();

  unsigned int mV = (unsigned int)noteMsg*(1000.0 / (12.0 * gain(noteMsg)));
  setVoltage(dacNote, mV); // DAC1, channel 0, gain = 2X
}