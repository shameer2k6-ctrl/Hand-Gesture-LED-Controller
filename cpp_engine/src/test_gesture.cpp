
#include "../include/Hand.h"
#include "../include/GestureRecognizer.h"

#include <iostream>
using namespace std;

int main() {

    Hand myHand("Right");

    // Create a simple test hand with 21 landmarks.
    // These coordinates are synthetic, not webcam measurements.

    myHand.setLandmark(0, 0.5, 0.9, 0.0);  // Wrist

    // Thumb
    myHand.setLandmark(1, 0.4, 0.8, 0.0);
    myHand.setLandmark(2, 0.3, 0.7, 0.0);
    myHand.setLandmark(3, 0.2, 0.6, 0.0);
    myHand.setLandmark(4, 0.1, 0.5, 0.0);

    // Index finger
    myHand.setLandmark(5, 0.4, 0.7, 0.0);
    myHand.setLandmark(6, 0.4, 0.5, 0.0);
    myHand.setLandmark(7, 0.4, 0.3, 0.0);
    myHand.setLandmark(8, 0.4, 0.1, 0.0);

    // Middle finger
    myHand.setLandmark(9, 0.5, 0.7, 0.0);
    myHand.setLandmark(10, 0.5, 0.5, 0.0);
    myHand.setLandmark(11, 0.5, 0.3, 0.0);
    myHand.setLandmark(12, 0.5, 0.1, 0.0);

    // Ring finger
    myHand.setLandmark(13, 0.6, 0.7, 0.0);
    myHand.setLandmark(14, 0.6, 0.5, 0.0);
    myHand.setLandmark(15, 0.6, 0.3, 0.0);
    myHand.setLandmark(16, 0.6, 0.1, 0.0);

    // Little finger
    myHand.setLandmark(17, 0.7, 0.7, 0.0);
    myHand.setLandmark(18, 0.7, 0.5, 0.0);
    myHand.setLandmark(19, 0.7, 0.3, 0.0);
    myHand.setLandmark(20, 0.7, 0.1, 0.0);

    GestureRecognizer recognizer;

    cout << "Detected Gesture: "
         << recognizer.recognize(myHand)
         << endl;

    return 0;
}
