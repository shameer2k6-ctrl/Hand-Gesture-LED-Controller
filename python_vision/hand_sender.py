
import cv2
import mediapipe as mp
import socket
import time
from pathlib import Path

from mediapipe.tasks import python
from mediapipe.tasks.python import vision


# ==========================================
# 1. CONFIGURATION
# ==========================================

SERVER_HOST = "127.0.0.1"
SERVER_PORT = 5000

CAMERA_INDEX = 0

MODEL_PATH = (
    Path(__file__).resolve().parent
    / "models"
    / "hand_landmarker.task"
)

FINGER_NAMES = [
    "Thumb",
    "Index",
    "Middle",
    "Ring",
    "Pinky"
]


# ==========================================
# 2. MEDIAPIPE HAND CONNECTIONS
# ==========================================

HAND_CONNECTIONS = [
    # Thumb
    (0, 1), (1, 2), (2, 3), (3, 4),

    # Index
    (0, 5), (5, 6), (6, 7), (7, 8),

    # Middle
    (0, 9), (9, 10), (10, 11), (11, 12),

    # Ring
    (0, 13), (13, 14), (14, 15), (15, 16),

    # Pinky
    (0, 17), (17, 18), (18, 19), (19, 20),

    # Palm
    (5, 9), (9, 13), (13, 17)
]


# ==========================================
# 3. RECEIVE ONE COMPLETE RESPONSE
# ==========================================

response_buffer = bytearray()


def receive_response(sock):

    while b"\n" not in response_buffer:

        chunk = sock.recv(1024)

        if not chunk:
            raise ConnectionError(
                "C++ server disconnected."
            )

        response_buffer.extend(chunk)

    line, _, remaining = response_buffer.partition(b"\n")

    response_buffer.clear()
    response_buffer.extend(remaining)

    return line.decode("utf-8").strip()


# ==========================================
# 4. DRAW INDIVIDUAL FINGER STATUS PANEL
# ==========================================

def draw_finger_panel(frame, hand_side, finger_states):

    height, width, _ = frame.shape

    panel_width = 195
    panel_height = 180

    panel_y = 55

    # Right panel on the left side of the screen.
    if hand_side == "Right":
        panel_x = 10

    # Left panel on the right side of the screen.
    else:
        panel_x = width - panel_width - 10

    panel_x = max(
        5,
        min(panel_x, width - panel_width - 5)
    )

    # Dark panel background.
    cv2.rectangle(
        frame,
        (panel_x, panel_y),
        (
            panel_x + panel_width,
            panel_y + panel_height
        ),
        (30, 30, 30),
        -1
    )

    # Panel border.
    cv2.rectangle(
        frame,
        (panel_x, panel_y),
        (
            panel_x + panel_width,
            panel_y + panel_height
        ),
        (180, 180, 180),
        1
    )

    # Panel title.
    title = f"{hand_side} Hand Fingers"

    cv2.putText(
        frame,
        title,
        (panel_x + 10, panel_y + 25),
        cv2.FONT_HERSHEY_SIMPLEX,
        0.55,
        (255, 255, 255),
        2
    )

    # Separator line.
    cv2.line(
        frame,
        (panel_x + 8, panel_y + 35),
        (panel_x + panel_width - 8, panel_y + 35),
        (150, 150, 150),
        1
    )

    # Display each finger.
    for i, finger_name in enumerate(FINGER_NAMES):

        state = finger_states[i]

        if state == "OPEN":
            color = (0, 255, 0)

        elif state == "CLOSED":
            color = (0, 165, 255)

        else:
            color = (0, 255, 255)

        text_y = panel_y + 60 + (i * 24)

        # Finger name.
        cv2.putText(
            frame,
            finger_name,
            (panel_x + 10, text_y),
            cv2.FONT_HERSHEY_SIMPLEX,
            0.48,
            (255, 255, 255),
            1
        )

        # Finger state.
        cv2.putText(
            frame,
            state,
            (panel_x + 105, text_y),
            cv2.FONT_HERSHEY_SIMPLEX,
            0.48,
            color,
            2
        )


# ==========================================
# 5. CHECK MODEL
# ==========================================

if not MODEL_PATH.exists():

    raise FileNotFoundError(
        f"MediaPipe model not found: {MODEL_PATH}"
    )

print("MediaPipe model found!")


# ==========================================
# 6. CONNECT TO C++ SERVER
# ==========================================

print("Connecting to C++ Landmark Server...")

client = socket.create_connection(
    (SERVER_HOST, SERVER_PORT),
    timeout=10
)

client.settimeout(3)

print("Connected to C++ server successfully!")


# ==========================================
# 7. INITIALIZE MEDIAPIPE
# ==========================================

base_options = python.BaseOptions(
    model_asset_path=str(MODEL_PATH)
)

options = vision.HandLandmarkerOptions(
    base_options=base_options,
    running_mode=vision.RunningMode.VIDEO,
    num_hands=2,
    min_hand_detection_confidence=0.5,
    min_hand_presence_confidence=0.5,
    min_tracking_confidence=0.5
)

landmarker = vision.HandLandmarker.create_from_options(
    options
)

print("MediaPipe HandLandmarker initialized!")


# ==========================================
# 8. INITIALIZE WEBCAM
# ==========================================

camera = cv2.VideoCapture(CAMERA_INDEX)

if not camera.isOpened():

    landmarker.close()
    client.close()

    raise RuntimeError("Could not open webcam!")

print("Webcam started!")
print("Show one or both hands.")
print("Press Q to quit.")


# ==========================================
# 9. MAIN DETECTION LOOP
# ==========================================

frame_count = 0
start_time = time.monotonic_ns()

try:

    while True:

        success, frame = camera.read()

        if not success:

            print("Failed to capture frame.")
            break

        # Mirror webcam display.
        frame = cv2.flip(frame, 1)

        height, width, _ = frame.shape

        # Convert BGR to RGB.
        rgb_frame = cv2.cvtColor(
            frame,
            cv2.COLOR_BGR2RGB
        )

        mp_image = mp.Image(
            image_format=mp.ImageFormat.SRGB,
            data=rgb_frame
        )

        timestamp_ms = (
            time.monotonic_ns() - start_time
        ) // 1_000_000

        results = landmarker.detect_for_video(
            mp_image,
            timestamp_ms
        )


        # ==================================
        # 10. PROCESS BOTH HANDS
        # ==================================

        if results.hand_landmarks:

            for hand_index, landmarks in enumerate(
                results.hand_landmarks
            ):

                # ----------------------------------
                # IDENTIFY HAND SIDE
                # ----------------------------------

                hand_side = "Unknown"

                if (
                    results.handedness
                    and len(results.handedness) > hand_index
                    and results.handedness[hand_index]
                ):

                    detected_side = (
                        results.handedness[hand_index][0]
                        .category_name
                    )

                    # Correct labels for mirrored display.
                    if detected_side == "Left":
                        hand_side = "Right"

                    elif detected_side == "Right":
                        hand_side = "Left"


                # ----------------------------------
                # DRAW SKELETON CONNECTIONS
                # ----------------------------------

                for start_idx, end_idx in HAND_CONNECTIONS:

                    start_point = (
                        int(landmarks[start_idx].x * width),
                        int(landmarks[start_idx].y * height)
                    )

                    end_point = (
                        int(landmarks[end_idx].x * width),
                        int(landmarks[end_idx].y * height)
                    )

                    cv2.line(
                        frame,
                        start_point,
                        end_point,
                        (255, 255, 255),
                        2
                    )


                # ----------------------------------
                # DRAW LANDMARK POINTS
                # ----------------------------------

                for landmark_id, landmark in enumerate(
                    landmarks
                ):

                    x = int(landmark.x * width)
                    y = int(landmark.y * height)

                    cv2.circle(
                        frame,
                        (x, y),
                        4,
                        (0, 255, 0),
                        -1
                    )

                    # Highlight index fingertip.
                    if landmark_id == 8:

                        cv2.circle(
                            frame,
                            (x, y),
                            9,
                            (0, 0, 255),
                            -1
                        )


                # ----------------------------------
                # FORMAT LANDMARK DATA
                # ----------------------------------

                coordinates = []

                for landmark in landmarks:

                    coordinates.extend([
                        f"{landmark.x:.6f}",
                        f"{landmark.y:.6f}",
                        f"{landmark.z:.6f}"
                    ])


                # ----------------------------------
                # SEND LANDMARKS TO C++
                # ----------------------------------

                message = (
                    f"HAND,{hand_side},21,"
                    + ",".join(coordinates)
                    + "\n"
                )

                client.sendall(
                    message.encode("utf-8")
                )


                # ----------------------------------
                # RECEIVE RESULTS FROM C++
                # ----------------------------------

                response = receive_response(client)

                parts = response.split(",")

                if (
                    len(parts) == 8
                    and parts[0] == "RESULT"
                    and parts[1] == hand_side
                ):

                    gesture = parts[2]
                    finger_states = parts[3:8]

                else:

                    gesture = "UNKNOWN"

                    finger_states = [
                        "UNCERTAIN",
                        "UNCERTAIN",
                        "UNCERTAIN",
                        "UNCERTAIN",
                        "UNCERTAIN"
                    ]


                frame_count += 1


                # ----------------------------------
                # DRAW HAND AND GESTURE LABEL
                # ----------------------------------

                wrist = landmarks[0]

                label_x = int(wrist.x * width)
                label_y = int(wrist.y * height) - 30

                label_x = max(
                    10,
                    min(label_x, width - 240)
                )

                label_y = max(
                    35,
                    min(label_y, height - 10)
                )

                label = f"{hand_side}: {gesture}"

                if gesture == "OPEN PALM":

                    label_color = (0, 255, 0)

                elif gesture == "FIST":

                    label_color = (0, 165, 255)

                else:

                    label_color = (0, 255, 255)


                # Dark background behind gesture label.
                text_size = cv2.getTextSize(
                    label,
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.75,
                    2
                )[0]

                cv2.rectangle(
                    frame,
                    (label_x - 5, label_y - 27),
                    (
                        label_x + text_size[0] + 8,
                        label_y + 8
                    ),
                    (30, 30, 30),
                    -1
                )

                cv2.putText(
                    frame,
                    label,
                    (label_x, label_y),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.75,
                    label_color,
                    2
                )


                # ----------------------------------
                # DRAW INDIVIDUAL FINGER PANEL
                # ----------------------------------

                if hand_side in ("Left", "Right"):

                    draw_finger_panel(
                        frame,
                        hand_side,
                        finger_states
                    )


            # ----------------------------------
            # DISPLAY NUMBER OF HANDS
            # ----------------------------------

            cv2.putText(
                frame,
                f"Hands detected: {len(results.hand_landmarks)}",
                (15, 35),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.7,
                (255, 255, 0),
                2
            )

        else:

            cv2.putText(
                frame,
                "No hand detected",
                (15, 35),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.8,
                (0, 0, 255),
                2
            )


        # ==================================
        # 11. DISPLAY WEBCAM
        # ==================================

        cv2.imshow(
            "Hand Gesture Recognition - Finger Detection",
            frame
        )

        if cv2.waitKey(1) & 0xFF == ord("q"):
            break


except KeyboardInterrupt:

    print("\nStopping detection...")


except (ConnectionError, OSError, TimeoutError) as error:

    print(f"\nConnection error: {error}")


finally:

    camera.release()
    cv2.destroyAllWindows()

    landmarker.close()
    client.close()

    print("\nPython Landmark Sender stopped.")
    print(f"Total hand frames sent: {frame_count}")
