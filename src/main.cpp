#include <Arduino.h>
#include <MIDI.h>
#include <array>
#include "Bounce2.h"
#include "JoystickMapping.h"

#define DEBUG 1

#ifdef DEBUG
#define LOG(...) Serial.printf(__VA_ARGS__)
#else
#define LOG(...) ;
#endif

#define PIN_BUTTON_1 2
#define PIN_BUTTON_JOYSTICK 12
#define PIN_JOYSTICK_X 15
#define PIN_JOYSTICK_Y 14

static constexpr int s_debounceIntervalMs = 5;

static int joystickCenterX = 0;
static int joystickCenterY = 0;
static Bounce joystickButton;

struct MidiCommand {
  uint8_t channel;
  uint8_t note;
};

static std::array<Bounce, 10> buttons;
constexpr std::array<MidiCommand, 10> s_buttonsToMidiCommands {
  MidiCommand{6, 61}, // AB rec
  MidiCommand{6, 62}, // CD rec
  MidiCommand{7, 61}, // AB rec
  MidiCommand{7, 62}, // CD rec

  MidiCommand{4, 63}, // SRC3 rec
  MidiCommand{1, 1},
  MidiCommand{1, 1},

  MidiCommand{5, 60}, // Combo rec
  MidiCommand{5, 64}, // Pickup play/stop
  MidiCommand{5, 71}  // SEQ sync + start
};

MIDI_CREATE_INSTANCE(HardwareSerial, Serial1, MIDI);
constexpr int s_midiChannel = 9;

static bool midiClock_isRunning = false;
static uint8_t midiClock_clocks = 0;
static uint8_t midiClock_quarterNotes = 0;
static uint8_t midiClock_bars = 0;

std::function<void(uint8_t, uint8_t, uint8_t)> s_sendCC = [](uint8_t cc, uint8_t value, uint8_t channel) {
  if (cc > 0)
    MIDI.sendControlChange(cc, value, channel);
};

std::array<JoystickMapping, 4> joysticks {
  JoystickMapping(JoystickDirection::Left,  s_sendCC, 0, {}),
  JoystickMapping(JoystickDirection::Right, s_sendCC, 0, {}),
  JoystickMapping(JoystickDirection::Down,  s_sendCC, 35, {8}, true), // Master filter width
  JoystickMapping(JoystickDirection::Up,    s_sendCC, 34, {8}), // Master filter base
};

void playStartupSequence()
{
  for (size_t i = 0; i < buttons.size(); ++i) {
    pinMode(PIN_BUTTON_1 + i, OUTPUT_OPENDRAIN);
    delayMicroseconds(1000*100);
  }

  for (size_t i = 0; i < buttons.size(); ++i) {
    pinMode(PIN_BUTTON_1 + i, INPUT_PULLUP);
    delayMicroseconds(1000*100);
  }
}

void setup()
{
  playStartupSequence();

  for (size_t i = 0; i < buttons.size(); ++i) {
    buttons[i].attach(2 + i, INPUT_PULLUP);
    buttons[i].interval(s_debounceIntervalMs);
  }
  joystickButton.attach(PIN_BUTTON_JOYSTICK, INPUT_PULLUP);
  joystickButton.interval(s_debounceIntervalMs);

  pinMode(PIN_JOYSTICK_X, INPUT);
  pinMode(PIN_JOYSTICK_Y, INPUT);

  delayMicroseconds(1000);

  joystickCenterX = analogRead(PIN_JOYSTICK_X);
  joystickCenterY = analogRead(PIN_JOYSTICK_Y);

  Serial.begin(115200);
  while (!Serial && millis() < 5000)
    ;

  LOG("Joystick center values\nX: %d, Y: %d\n", joystickCenterX, joystickCenterY);

  MIDI.begin();
}

void loop()
{
  // Read MIDI clock messages and flash lights
  if (MIDI.read()) {
    const auto type = MIDI.getType();
    
    if (type == midi::MidiType::Clock) {
      if (midiClock_isRunning) {
        midiClock_clocks = (midiClock_clocks + 1) % 24;

        if (midiClock_clocks == 12) {
          pinMode(PIN_BUTTON_1 + 6 - midiClock_quarterNotes + 1, INPUT_PULLUP);
        }
        if (midiClock_clocks == 0) {
          midiClock_quarterNotes = ((midiClock_quarterNotes + 1) % 4);

          pinMode(PIN_BUTTON_1 + 6, midiClock_quarterNotes > 0 ? OUTPUT_OPENDRAIN : INPUT_PULLUP);
          pinMode(PIN_BUTTON_1 + 5, midiClock_quarterNotes > 1 ? OUTPUT_OPENDRAIN : INPUT_PULLUP);
          pinMode(PIN_BUTTON_1 + 4, midiClock_quarterNotes > 2 ? OUTPUT_OPENDRAIN : INPUT_PULLUP);

          LOG("Beat\n");
          if (midiClock_quarterNotes == 0) {
            midiClock_bars = ((midiClock_bars + 1) % 4);

            pinMode(PIN_BUTTON_1 + 0, midiClock_bars >= 0 ? OUTPUT_OPENDRAIN : INPUT_PULLUP);
            pinMode(PIN_BUTTON_1 + 1, midiClock_bars >= 1 ? OUTPUT_OPENDRAIN : INPUT_PULLUP);
            pinMode(PIN_BUTTON_1 + 2, midiClock_bars >= 2 ? OUTPUT_OPENDRAIN : INPUT_PULLUP);
            pinMode(PIN_BUTTON_1 + 3, midiClock_bars >= 3 ? OUTPUT_OPENDRAIN : INPUT_PULLUP);

            LOG("Bar\n");
            if (midiClock_bars == 0) {
              LOG("4 Bar\n");
            }
          }
        }
      }
    } else if (type == midi::MidiType::Start) {
      LOG("MIDI Start received\n");
      midiClock_isRunning = true;
      midiClock_clocks = 0;
      midiClock_quarterNotes = 0;
      midiClock_bars = 0;
      pinMode(PIN_BUTTON_1 + midiClock_quarterNotes, OUTPUT_OPENDRAIN);
    } else if (type == midi::MidiType::Continue) {
      LOG("MIDI Continue received\n");
      midiClock_isRunning = true;
    } else if (type == midi::MidiType::Stop) {
      LOG("MIDI Stop received\n");

      if (!midiClock_isRunning) {
        for (size_t i = 0; i < buttons.size(); ++i) {
          pinMode(PIN_BUTTON_1 + i, INPUT_PULLUP);
        }
      }
      midiClock_isRunning = false;
    }
  }
}