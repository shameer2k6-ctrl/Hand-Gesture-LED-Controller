#include "../include/Hand.h"

int main() {

    Hand myHand("Right");

    myHand.setLandmark(0, 0.5, 0.8, 0.1);
    myHand.setLandmark(8, 0.4, 0.3, 0.2);

    myHand.displayLandmarks();

    myHand.displayGraph();

    return 0;
}