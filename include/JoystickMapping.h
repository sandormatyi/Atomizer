#pragma once

#include <utility>
#include <cstdint>
#include <vector>
#include <functional>

enum JoystickDirection {
    Left,
    Right,
    Down,
    Up,
};

class JoystickMapping
{
public:
    JoystickMapping(JoystickDirection direction, std::function<void(uint8_t, uint8_t, uint8_t)> midiCallback, uint8_t cc, std::vector<uint8_t> channels, bool invert = false);

    void processAndSendCC(int rawValue, int centerValue);

private:
    uint8_t getMappedJoystickValue(int rawValue, int centerValue);

    JoystickDirection m_direction;
    uint8_t m_cc;
    std::vector<uint8_t> m_channels;
    std::function<void(uint8_t, uint8_t, uint8_t)> m_midiCallback;
    bool m_invert;

    uint8_t m_lastValue = 0;
};