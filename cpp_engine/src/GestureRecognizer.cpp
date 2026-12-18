
#include "../include/GestureRecognizer.h"

#include <algorithm>
#include <cmath>

using namespace std;


// ==========================================
// 1. DISTANCE BETWEEN TWO LANDMARKS
// ==========================================

static double distanceBetween(
    const Landmark& a,
    const Landmark& b
) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    double dz = a.z - b.z;

    return sqrt(dx * dx + dy * dy + dz * dz);
}


// ==========================================
// 2. ANGLE BETWEEN THREE LANDMARKS
// ==========================================

static double calculateAngle(
    const Landmark& a,
    const Landmark& b,
    const Landmark& c
) {
    double v1x = a.x - b.x;
    double v1y = a.y - b.y;
    double v1z = a.z - b.z;

    double v2x = c.x - b.x;
    double v2y = c.y - b.y;
    double v2z = c.z - b.z;

    double dot =
        v1x * v2x +
        v1y * v2y +
        v1z * v2z;

    double mag1 = sqrt(
        v1x * v1x +
        v1y * v1y +
        v1z * v1z
    );

    double mag2 = sqrt(
        v2x * v2x +
        v2y * v2y +
        v2z * v2z
    );

    if (mag1 < 0.000001 || mag2 < 0.000001) {
        return 0.0;
    }

    double cosine = dot / (mag1 * mag2);
    cosine = max(-1.0, min(1.0, cosine));

    return acos(cosine) * 180.0 / 3.141592653589793;
}


// ==========================================
// 3. PALM SIZE
// ==========================================

static double getPalmLength(const Hand& hand) {

    return distanceBetween(
        hand.getLandmark(0),
        hand.getLandmark(9)
    );
}


static double getPalmWidth(const Hand& hand) {

    return distanceBetween(
        hand.getLandmark(5),
        hand.getLandmark(17)
    );
}


// ==========================================
// 4. FOUR-FINGER DETECTION
// ==========================================

static bool isFingerExtended(
    const Hand& hand,
    int mcp,
    int pip,
    int dip,
    int tip
) {

    double pipAngle = calculateAngle(
        hand.getLandmark(mcp),
        hand.getLandmark(pip),
        hand.getLandmark(dip)
    );

    double dipAngle = calculateAngle(
        hand.getLandmark(pip),
        hand.getLandmark(dip),
        hand.getLandmark(tip)
    );

    return pipAngle > 150.0 && dipAngle > 135.0;
}


static bool isFingerFolded(
    const Hand& hand,
    int mcp,
    int pip,
    int dip,
    int tip,
    double palmLength
) {

    double pipAngle = calculateAngle(
        hand.getLandmark(mcp),
        hand.getLandmark(pip),
        hand.getLandmark(dip)
    );

    double tipToPalm = distanceBetween(
        hand.getLandmark(tip),
        hand.getLandmark(0)
    );

    bool curledAngle = pipAngle < 150.0;
    bool closeToPalm = tipToPalm < palmLength * 0.90;

    return curledAngle || closeToPalm;
}


// ==========================================
// 5. ORIGINAL THUMB DETECTION
// ==========================================

// These two functions preserve the existing
// OPEN PALM and FIST recognition rules.

static bool isThumbExtended(
    const Hand& hand,
    double palmWidth
) {

    double thumbTipToIndex = distanceBetween(
        hand.getLandmark(4),
        hand.getLandmark(5)
    );

    return thumbTipToIndex > palmWidth * 0.35;
}


static bool isThumbFolded(
    const Hand& hand,
    double palmWidth
) {

    double thumbTipToIndex = distanceBetween(
        hand.getLandmark(4),
        hand.getLandmark(5)
    );

    return thumbTipToIndex < palmWidth * 0.90;
}


// ==========================================
// 6. IMPROVED INDIVIDUAL THUMB DETECTION
// ==========================================

static string detectThumbState(
    const Hand& hand,
    double palmWidth
) {

    // Thumb landmarks:
    // 1 = CMC
    // 2 = MCP
    // 3 = IP
    // 4 = TIP

    // Middle finger MCP = landmark 9.
    // It acts as a reference point inside the palm.

    double thumbTipToPalmCenter = distanceBetween(
        hand.getLandmark(4),
        hand.getLandmark(9)
    );


    // Thumb IP joint angle.
    double thumbIPAngle = calculateAngle(
        hand.getLandmark(2),
        hand.getLandmark(3),
        hand.getLandmark(4)
    );


    // Condition 1:
    // Thumb tip has moved close to the palm center.

    bool thumbInsidePalm =
        thumbTipToPalmCenter < palmWidth * 0.65;


    // Condition 2:
    // Thumb is curled at its IP joint.

    bool thumbCurled =
        thumbIPAngle < 140.0;


    // If either condition indicates a tucked thumb,
    // classify it as CLOSED.

    if (thumbInsidePalm || thumbCurled) {
        return "CLOSED";
    }


    // Otherwise classify it as OPEN.
    return "OPEN";
}


// ==========================================
// 7. DETECT ALL FIVE FINGERS
// ==========================================

FingerStates GestureRecognizer::detectFingers(
    const Hand& hand
) const {

    FingerStates result;

    double palmLength = getPalmLength(hand);
    double palmWidth = getPalmWidth(hand);

    if (
        palmLength < 0.000001 ||
        palmWidth < 0.000001
    ) {

        result.states = {
            "UNCERTAIN",
            "UNCERTAIN",
            "UNCERTAIN",
            "UNCERTAIN",
            "UNCERTAIN"
        };

        result.openPalm = false;
        result.fist = false;

        return result;
    }


    // --------------------------------------
    // THUMB
    // --------------------------------------

    bool thumbOpen = isThumbExtended(
        hand,
        palmWidth
    );

    bool thumbClosed = isThumbFolded(
        hand,
        palmWidth
    );


    // Improved individual thumb display.
    string thumbDisplayState = detectThumbState(
        hand,
        palmWidth
    );


    // --------------------------------------
    // INDEX
    // --------------------------------------

    bool indexOpen = isFingerExtended(
        hand, 5, 6, 7, 8
    );

    bool indexClosed = isFingerFolded(
        hand, 5, 6, 7, 8, palmLength
    );


    // --------------------------------------
    // MIDDLE
    // --------------------------------------

    bool middleOpen = isFingerExtended(
        hand, 9, 10, 11, 12
    );

    bool middleClosed = isFingerFolded(
        hand, 9, 10, 11, 12, palmLength
    );


    // --------------------------------------
    // RING
    // --------------------------------------

    bool ringOpen = isFingerExtended(
        hand, 13, 14, 15, 16
    );

    bool ringClosed = isFingerFolded(
        hand, 13, 14, 15, 16, palmLength
    );


    // --------------------------------------
    // PINKY
    // --------------------------------------

    bool pinkyOpen = isFingerExtended(
        hand, 17, 18, 19, 20
    );

    bool pinkyClosed = isFingerFolded(
        hand, 17, 18, 19, 20, palmLength
    );


    // ======================================
    // 8. CONVERT FINGER STATES TO DISPLAY TEXT
    // ======================================

    // Thumb uses improved detection.
    result.states[0] = thumbDisplayState;


    // Other fingers preserve original detection.
    result.states[1] = indexOpen
        ? "OPEN"
        : indexClosed ? "CLOSED" : "UNCERTAIN";


    result.states[2] = middleOpen
        ? "OPEN"
        : middleClosed ? "CLOSED" : "UNCERTAIN";


    result.states[3] = ringOpen
        ? "OPEN"
        : ringClosed ? "CLOSED" : "UNCERTAIN";


    result.states[4] = pinkyOpen
        ? "OPEN"
        : pinkyClosed ? "CLOSED" : "UNCERTAIN";


    // ======================================
    // 9. OVERALL GESTURE RECOGNITION
    // ======================================

    // Preserve original OPEN PALM logic.
    result.openPalm =
        thumbOpen &&
        indexOpen &&
        middleOpen &&
        ringOpen &&
        pinkyOpen;


    // Preserve original FIST logic.
    result.fist =
        thumbClosed &&
        indexClosed &&
        middleClosed &&
        ringClosed &&
        pinkyClosed;

    return result;
}


// ==========================================
// 10. RECOGNIZE OPEN PALM AND FIST
// ==========================================

string GestureRecognizer::recognize(
    const Hand& hand
) const {

    FingerStates fingers = detectFingers(hand);

    if (fingers.openPalm) {
        return "OPEN PALM";
    }

    if (fingers.fist) {
        return "FIST";
    }

    return "UNKNOWN";
}
