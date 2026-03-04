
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