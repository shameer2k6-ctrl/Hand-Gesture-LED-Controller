
import cv2
import mediapipe as mp
import serial
import time

# ==========================================
# 1. ARDUINO CONNECTION
# ==========================================

arduino = serial.Serial('COM6', 9600, timeout=1)
time.sleep(2)

# ==========================================
# 2. MEDIAPIPE HAND LANDMARKER
# ==========================================

BaseOptions = mp.tasks.BaseOptions
Vision = mp.tasks.vision

options = Vision.HandLandmarkerOptions(
    base_options=BaseOptions(
        model_asset_path="hand_landmarker.task"
    ),
    running_mode=Vision.RunningMode.VIDEO,
    num_hands=1,
    min_hand_detection_confidence=0.7,
    min_hand_presence_confidence=0.7,
    min_tracking_confidence=0.6
)

landmarker = Vision.HandLandmarker.create_from_options(options)

# Hand landmark connections
connections = [
    (0,1), (1,2), (2,3), (3,4),
    (0,5), (5,6), (6,7), (7,8),
    (5,9), (9,10), (10,11), (11,12),
    (9,13), (13,14), (14,15), (15,16),
    (13,17), (17,18), (18,19), (19,20),
    (0,17)
]

# ==========================================
# 3. FINGER DETECTION
# ==========================================

def detect_fingers(lm, label):

    states = [0, 0, 0, 0, 0]

    # Thumb
    if label == "Right":
        states[0] = 1 if lm[4].x > lm[3].x else 0
    else:
        states[0] = 1 if lm[4].x < lm[3].x else 0

    # Index, Middle, Ring, Pinky
    for i, tip in enumerate([8, 12, 16, 20]):
        states[i + 1] = 1 if lm[tip].y < lm[tip - 2].y else 0

    return states

# ==========================================
# 4. CAMERA
# ==========================================

cap = cv2.VideoCapture(0)

last_sent = None

try:

    while cap.isOpened():

        ok, frame = cap.read()

        if not ok:
            break

        frame = cv2.flip(frame, 1)

        rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)

        mp_image = mp.Image(
            image_format=mp.ImageFormat.SRGB,
            data=rgb
        )

        timestamp_ms = int(time.monotonic() * 1000)

        results = landmarker.detect_for_video(
            mp_image, timestamp_ms
        )

        # ==================================
        # 5. PROCESS HAND
        # ==================================

        if results.hand_landmarks:

            lm = results.hand_landmarks[0]

            label = results.handedness[0][0].category_name

            h, w, _ = frame.shape

            # Draw landmarks
            for start, end in connections:

                x1 = int(lm[start].x * w)
                y1 = int(lm[start].y * h)

                x2 = int(lm[end].x * w)
                y2 = int(lm[end].y * h)

                cv2.line(
                    frame, (x1, y1), (x2, y2),
                    (0, 255, 0), 2
                )

            for point in lm:

                x = int(point.x * w)
                y = int(point.y * h)

                cv2.circle(
                    frame, (x, y), 5,
                    (0, 0, 255), -1
                )

            # Detect fingers
            states = detect_fingers(lm, label)

            # Send only when gesture changes
            if states != last_sent:

                message = "".join(map(str, states)) + "\n"

                arduino.write(message.encode())

                last_sent = states.copy()

                print("Fingers:", states)

            cv2.putText(
                frame,
                "Fingers: " + str(states),
                (10, 40),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.8,
                (0, 255, 0),
                2
            )

        # Display
        cv2.imshow("Hand Gesture Controller", frame)

        if cv2.waitKey(5) & 0xFF == 27:
            break

finally:

    cap.release()
    cv2.destroyAllWindows()

    landmarker.close()
    arduino.close()
