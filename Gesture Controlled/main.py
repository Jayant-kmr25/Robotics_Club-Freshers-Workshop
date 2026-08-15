import cv2
import mediapipe as mp
import serial
import time

# --- Bluetooth (SPP) settings ---
BT_PORT = "COM16"
BAUD_RATE = 115200

try:
    bt = serial.Serial(BT_PORT, BAUD_RATE, timeout=1)
    print(f"[Connected] to ESP32 on {BT_PORT}")
except Exception as e:
    print(f"Failed to connect to ESP32: {e}")
    exit()

time.sleep(2)

# MediaPipe hands setup
mp_hands = mp.solutions.hands
mp_drawing = mp.solutions.drawing_utils
hands = mp_hands.Hands(max_num_hands=1, min_detection_confidence=0.7)

# --- CAMERA SETUP WITH FIXED RESOLUTION ---
cap = cv2.VideoCapture(0)

# Set lower standard resolution so it is not zoomed/magnified
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

# Create window and allow resizing
WINDOW_NAME = "MediaPipe Hands BT Control"
cv2.namedWindow(WINDOW_NAME, cv2.WINDOW_NORMAL)
cv2.resizeWindow(WINDOW_NAME, 640, 480)


def count_fingers(hand_landmarks):
    tips = [8, 12, 16, 20]
    fingers = 0
    for tip_id in tips:
        if hand_landmarks.landmark[tip_id].y < hand_landmarks.landmark[tip_id - 2].y:
            fingers += 1
    if hand_landmarks.landmark[4].x < hand_landmarks.landmark[3].x:
        fingers += 1
    return fingers


command_map = {
    0: "S",  # Stop (fist/safety)
    1: "F",  # Forward
    2: "B",  # Backward
    3: "L",  # Left
    4: "R",  # Right
    5: "S",  # Stop
}

last_command = None

try:
    while True:
        ret, frame = cap.read()
        if not ret:
            break

        frame = cv2.flip(frame, 1)
        rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        results = hands.process(rgb)

        finger_count = 0
        if results.multi_hand_landmarks:
            for hand_landmarks in results.multi_hand_landmarks:
                mp_drawing.draw_landmarks(frame, hand_landmarks, mp_hands.HAND_CONNECTIONS)
                finger_count = count_fingers(hand_landmarks)

        cv2.putText(frame, f"Fingers: {finger_count}", (30, 50),
                    cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)

        # Send command to ESP32 over Bluetooth
        if finger_count in command_map:
            command = command_map[finger_count]
            if command != last_command:
                try:
                    bt.write(command.encode())
                    last_command = command
                    print(f"Sent: {command}")
                except Exception as e:
                    print(f"Bluetooth error: {e}")
                    break

        cv2.imshow(WINDOW_NAME, frame)

        # EXIT CONDITIONS:
        # 1. Press ESC key
        # 2. OR Click the window 'X' close button
        key = cv2.waitKey(1) & 0xFF
        if key == 27 or cv2.getWindowProperty(WINDOW_NAME, cv2.WND_PROP_VISIBLE) < 1:
            print("Exiting application...")
            break

finally:
    # CLEANUP GUARANTEE
    print("Cleaning up resources...")
    if 'bt' in locals() and bt.is_open:
        bt.write(b'S')  # Send stop command before closing
        bt.close()
    cap.release()
    cv2.destroyAllWindows()
    cv2.waitKey(1)  # Extra tick to force OS to destroy window