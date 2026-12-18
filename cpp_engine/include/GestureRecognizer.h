
#ifndef GESTURE_RECOGNIZER_H
#define GESTURE_RECOGNIZER_H

#include "Hand.h"

#include <string>
#include <array>

using namespace std;

struct FingerStates {
    // Thumb, Index, Middle, Ring, Pinky
    array<string, 5> states;

    bool openPalm = false;
    bool fist = false;
};

class GestureRecognizer {
public:
    FingerStates detectFingers(const Hand& hand) const;
    string recognize(const Hand& hand) const;
};

#endif
