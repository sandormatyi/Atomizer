#include "JoystickMapping.h"
#include <Arduino.h> // abs() and map()
#include <MIDI.h>

const char* getDirectionName(JoystickDirection direction)
{
    switch(direction) {
        case Left: return "Left";
        case Right: return "Right";
        case Down: return "Down";
        case Up: return "Up";
    }
}

JoystickMapping::JoystickMapping(JoystickDirection direction, std::function<void(uint8_t, uint8_t, uint8_t)> midiCallback, uint8_t cc, std::vector<uint8_t> channels, bool invert /*= false*/)
    : m_direction(direction)
    , m_midiCallback(midiCallback)
    , m_cc(cc)
    , m_channels(channels)
    , m_invert(invert)
{
}

void JoystickMapping::processAndSendCC(int rawValue, int centerValue)
{
    if (m_midiCallback == nullptr)
        return;

    auto mappedValue = getMappedJoystickValue(rawValue, centerValue);
    if (m_invert)
        mappedValue = 127 - mappedValue;

    if (mappedValue != m_lastValue) {
        m_lastValue = mappedValue;
    
        Serial.printf("%s CC: %d (raw: %d)\n", getDirectionName(m_direction), mappedValue, rawValue);
        for (int channel : m_channels) {
            m_midiCallback(m_cc, mappedValue, channel);
        }
      }
}

uint8_t JoystickMapping::getMappedJoystickValue(int rawValue, int centerValue)
{
  constexpr int s_joystickCenterZone = 2;

    if (abs(rawValue - centerValue) <= s_joystickCenterZone) {
      // Joystick is in the neutral position
      return 0;
    } else if (rawValue < centerValue) {
        if (m_direction == JoystickDirection::Left || m_direction == JoystickDirection::Down) {
            const auto mappedValue = map(rawValue, 0, centerValue - s_joystickCenterZone, 0, 127);
            return (127 - uint8_t(max(mappedValue, 0)));
        } else {
            return 0;
        }
    } else {
        if (m_direction == JoystickDirection::Left || m_direction == JoystickDirection::Down) {
            return 0;
        } else {
            const auto mappedValue = map(rawValue, centerValue + s_joystickCenterZone, 1023, 0, 127);
            return uint8_t(min(mappedValue, 127));
        }
    }
}