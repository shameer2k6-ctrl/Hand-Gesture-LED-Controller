# Hand Gesture LED Controller

![C++](https://img.shields.io/badge/C%2B%2B-17%20(Winsock2)-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Python](https://img.shields.io/badge/Python-3%20(OpenCV%20%2B%20MediaPipe)-3776AB?style=for-the-badge&logo=python&logoColor=white)
![Arduino](https://img.shields.io/badge/Arduino-Serial%205--LED%20Control-00979D?style=for-the-badge&logo=arduino&logoColor=white)

A real-time computer-vision hand gesture recognition and Arduino LED control project combining **Python (OpenCV + Google MediaPipe Tasks)**, a **native C++17 TCP gesture geometry engine**, and **Arduino serial LED firmware**.

This repository preserves both:
- **v1 (`legacy_v1_serial/` + `arduino_firmware/`):** Complete end-to-end **single-hand** Python → USB Serial → Arduino 5-LED controller.
- **v3 (`python_vision/` + `cpp_engine/`):** Decoupled client-server architecture supporting **up to two hands simultaneously (Left + Right)** over local TCP (`127.0.0.1:5000`), using a 21-node C++ landmark graph and 3D joint-angle geometry engine.

---

## System Architecture

### v3 Architecture (Hybrid Python Vision ↔ C++ Engine)

```mermaid
flowchart LR
    Cam["Webcam Frame"] --> Py["Python Vision Client<br/>(python_vision/hand_sender.py)<br/>OpenCV + MediaPipe (num_hands=2)"]
    Py -- "TCP 127.0.0.1:5000<br/>HAND,Left|Right,21,63 floats" --> Cpp["C++17 Winsock2 Server<br/>(cpp_engine/src/main.cpp)<br/>Hand Graph + 3D Angle Recognizer"]
    Cpp -- "RESULT,Side,Gesture,5 Finger States" --> Py
    Py --> HUD["Mirrored OpenCV HUD<br/>Dual-Hand Finger Panels"]
    Cpp -. "Planned v3 Integration<br/>(Serial Bridge)" .-> Ard["Arduino 5-LED Firmware<br/>(arduino_firmware/led_controller)"]
```

### v1 Architecture (Working End-to-End Hardware Pipeline)

```mermaid
flowchart LR
    Cam["Webcam Frame"] --> V1["legacy_v1_serial/handgesture.py<br/>MediaPipe (num_hands=1)"]
    V1 -- "USB Serial 9600 baud<br/>5-bit string e.g. '10101\\n'" --> Ard["arduino_firmware/led_controller.ino<br/>Pins D11, D10, D9, D3, D2"]
    Ard --> LEDs["5x Physical LEDs"]
```

---

## Version Comparison & Hand Support

| Component | Version | Max Hands Supported | Transport | Gesture / Finger Output | Status |
| :--- | :---: | :---: | :--- | :--- | :--- |
| `legacy_v1_serial/handgesture.py` | v1 | **1 hand** (`num_hands=1`) | USB Serial (`COM6`, 9600 baud) | 5 binary finger states → Arduino LEDs | **Working End-to-End** |
| `arduino_firmware/led_controller/` | v1 / Shared | 1 hand (5-bit frame) | USB Serial (9600 baud) | Drives 5 LEDs (`D11, D10, D9, D3, D2`) | **Working** |
| `python_vision/hand_sender.py` + `cpp_engine/` | v3 | **Up to 2 hands** (`num_hands=2`, Left + Right) | Local TCP (`127.0.0.1:5000`) | Per-finger (`OPEN`/`CLOSED`/`UNCERTAIN`) + `OPEN PALM` / `FIST` / `UNKNOWN` | **Core Engine Working; Hardware Bridge Pending** |

---

## Key Technical Features

- **21-Node Hand Landmark Graph (`cpp_engine/include/Hand.h`):** Stores 21 3D landmarks (`x, y, z`) and builds an undirected adjacency-list representation of finger and palm kinematic connections.
- **Scale-Invariant 3D Gesture Geometry (`cpp_engine/src/GestureRecognizer.cpp`):**
  - Evaluates 3D vector dot-product angles at PIP (`> 150°`) and DIP (`> 135°`) joints for Index, Middle, Ring, and Pinky fingers.
  - Uses palm-normalized distances (`wrist → middle MCP` and `index MCP → pinky MCP`) for fold detection.
  - Dedicated thumb detector combining IP joint angle (`< 140°`) and thumb-tip-to-palm-center proximity (`< 0.65 × palmWidth`).
- **Bidirectional Line-Delimited TCP Protocol (`127.0.0.1:5000`):**
  - Request: `HAND,<Left|Right>,21,<x0,y0,z0,...,x20,y20,z20>\n`
  - Response: `RESULT,<Left|Right>,<GESTURE>,<Thumb>,<Index>,<Middle>,<Ring>,<Pinky>\n`
- **Synthetic Unit Tests:** `test_hand.cpp` and `test_gesture.cpp` validate the graph structure and gesture classifier without requiring a webcam.

---

## Repository Structure

```text
Hand-Gesture-LED-Controller/
├── cpp_engine/
│   ├── include/
│   │   ├── Hand.h                   # 21-landmark data structure & adjacency-list graph
│   │   └── GestureRecognizer.h      # FingerStates struct & recognizer interface
│   └── src/
│       ├── GestureRecognizer.cpp    # 3D joint-angle & palm-normalized finger/gesture classifier
│       ├── main.cpp                 # Windows Winsock2 TCP landmark server (port 5000)
│       ├── test_hand.cpp            # Standalone Hand graph verification test
│       └── test_gesture.cpp         # Synthetic 21-landmark gesture classification test
├── python_vision/
│   ├── hand_sender.py               # v3 MediaPipe dual-hand tracker, TCP client & live HUD
│   └── models/                      # Place downloaded MediaPipe hand_landmarker.task here
├── arduino_firmware/
│   └── led_controller/
│       └── led_controller.ino       # Serial 5-character binary receiver driving 5 LEDs
├── legacy_v1_serial/
│   └── handgesture.py               # v1 single-hand MediaPipe-to-Arduino direct serial script
├── docs/
│   └── media/                       # Placeholder for HUD screenshots, wiring diagram & demo GIF
├── requirements.txt
└── .gitignore
```

---

## Setup, Build & Run

### 1. Prerequisites
- **Python 3.10+** (`pip install -r requirements.txt`)
- **MinGW-w64 / MSYS2 `g++`** (Windows, for Winsock2 `ws2_32`)
- **Arduino IDE** (for flashing `arduino_firmware/led_controller/led_controller.ino`)
- **MediaPipe Hand Landmarker Model (`hand_landmarker.task`):**
  Download the official float16 model from Google MediaPipe ([official documentation](https://ai.google.dev/edge/mediapipe/solutions/vision/hand_landmarker)):
  ```powershell
  # Official MediaPipe float16 Hand Landmarker model
  curl -L -o python_vision/models/hand_landmarker.task https://storage.googleapis.com/mediapipe-models/hand_landmarker/hand_landmarker/float16/1/hand_landmarker.task
  ```
  - For **v3**, place `hand_landmarker.task` at `python_vision/models/hand_landmarker.task`.
  - For **v1 (`legacy_v1_serial`)**, also copy `hand_landmarker.task` into `legacy_v1_serial/hand_landmarker.task` (or run from the folder containing the model).

### 2. Running v3 (Python Vision + C++ Gesture Engine)

**Compile the C++ TCP Server (Windows / MinGW):**
```powershell
g++ -std=c++17 cpp_engine/src/main.cpp cpp_engine/src/GestureRecognizer.cpp -Icpp_engine/include -lws2_32 -o cpp_engine/receiver.exe
```

**Start in Two Terminals:**
```powershell
# Terminal 1 — Start C++ Landmark Server
.\cpp_engine\receiver.exe

# Terminal 2 — Start Python MediaPipe Vision Client
python .\python_vision\hand_sender.py
```
Press **`Q`** in the webcam window to quit.

### 3. Building & Running the C++ Unit Tests

Verify the 21-node `Hand` graph and 3D `GestureRecognizer` logic offline using synthetic landmarks (no webcam required):

```powershell
# Build & run Hand landmark graph test
g++ -std=c++17 cpp_engine/src/test_hand.cpp -Icpp_engine/include -o cpp_engine/test_hand.exe
.\cpp_engine\test_hand.exe

# Build & run synthetic 21-landmark GestureRecognizer test
g++ -std=c++17 cpp_engine/src/test_gesture.cpp cpp_engine/src/GestureRecognizer.cpp -Icpp_engine/include -o cpp_engine/test_gesture.exe
.\cpp_engine\test_gesture.exe
```

### 4. Running v1 (`legacy_v1_serial/handgesture.py` → Arduino 5 LEDs)

1. Wire 5 LEDs (with series resistors) to Arduino digital pins **`11` (Thumb), `10` (Index), `9` (Middle), `3` (Ring), `2` (Pinky)**.
2. Flash `arduino_firmware/led_controller/led_controller.ino` to the Arduino.
3. **Important notes before running:**
   - `legacy_v1_serial/handgesture.py` hardcodes **`COM6`** at `9600` baud (line 11) — edit `serial.Serial('COM6', 9600, timeout=1)` to match your Arduino's COM port.
   - It loads **`hand_landmarker.task`** via a relative path from the current working directory (`model_asset_path="hand_landmarker.task"`), so make sure `hand_landmarker.task` is placed inside `legacy_v1_serial/` and run the script from that directory:
   ```powershell
   cd legacy_v1_serial
   python handgesture.py
   ```
   Press **`ESC`** to exit.

---

## Current Limitations & Planned Work (v3)

The v3 hybrid architecture is actively in development. The following features are **not yet implemented**:
- **`GestureStabilizer` (Temporal Debouncing):** Planned multi-frame smoothing/hysteresis module to prevent gesture flicker during rapid finger transitions (originally stubbed as empty files, omitted from this clean source tree until implemented).
- **v3 Arduino Serial Integration:** While the standalone Arduino firmware (`arduino_firmware/led_controller/led_controller.ino`) and v1 serial script (`legacy_v1_serial/handgesture.py`) work end-to-end, `cpp_engine/src/main.cpp` and `python_vision/hand_sender.py` do not yet forward detected finger states over Serial to the Arduino.
- **Cross-Platform Sockets:** `cpp_engine/src/main.cpp` currently uses Windows Winsock2 (`winsock2.h` / `ws2_32.lib`); POSIX socket portability is not yet implemented.

---

## Gallery & Media

> **[Placeholder — Visual Assets Pending]**  
> Add screenshots, circuit wiring diagrams, and hardware demos to `docs/media/`:
> - `docs/media/hud-dual-hand.png` — Live v3 OpenCV dual-hand skeleton & finger state panel screenshot
> - `docs/media/arduino-led-wiring.png` — Arduino 5-LED breadboard wiring diagram
> - `docs/media/hardware-demo.gif` — Real-time hand gesture controlling the 5 physical LEDs

---

## Author

**Shameer Hasan Riar** — Mechatronics Engineering Student, UET Taxila ([GitHub](https://github.com/shameer2k6-ctrl))
