"""
Smart Vehicle Safety - Driver Monitoring Node
Uses OpenCV Haar cascades to track the driver's face and eyes, and raises:
  - DROWSY      when a face is visible but no open eyes are detected for EYES_CLOSED_ALERT_S
  - NOT LOOKING when no face is detected for NO_FACE_ALERT_S (looking away / distracted)

Usage:
    python driver_monitor.py              # default webcam
    python driver_monitor.py --camera 1   # another camera
Press 'q' to quit.
"""

import argparse
import sys
import time

import cv2

EYES_CLOSED_ALERT_S = 1.5
NO_FACE_ALERT_S = 2.0


class DriverState:
    """Turns per-frame detections into time-based alerts."""

    def __init__(self, eyes_closed_alert_s=EYES_CLOSED_ALERT_S, no_face_alert_s=NO_FACE_ALERT_S):
        self.eyes_closed_alert_s = eyes_closed_alert_s
        self.no_face_alert_s = no_face_alert_s
        self.eyes_closed_since = None
        self.no_face_since = None

    def update(self, face_found, eyes_found, now=None):
        """Return 'ALERT_DROWSY', 'ALERT_NO_FACE' or 'OK' for this frame."""
        now = time.monotonic() if now is None else now

        if not face_found:
            self.eyes_closed_since = None
            if self.no_face_since is None:
                self.no_face_since = now
            if now - self.no_face_since >= self.no_face_alert_s:
                return "ALERT_NO_FACE"
            return "OK"

        self.no_face_since = None
        if eyes_found:
            self.eyes_closed_since = None
            return "OK"

        if self.eyes_closed_since is None:
            self.eyes_closed_since = now
        if now - self.eyes_closed_since >= self.eyes_closed_alert_s:
            return "ALERT_DROWSY"
        return "OK"


def initialize_monitoring(camera_index=0):
    face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + "haarcascade_frontalface_default.xml")
    eye_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + "haarcascade_eye.xml")

    cap = cv2.VideoCapture(camera_index)
    if not cap.isOpened():
        sys.exit(f"Error: could not open camera {camera_index}")

    state = DriverState()
    print("Driver Vision Tracking Active... press 'q' to quit.")

    while True:
        ret, frame = cap.read()
        if not ret:
            break

        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        faces = face_cascade.detectMultiScale(gray, 1.3, 5)

        eyes_found = False
        # Use the largest face (the driver)
        if len(faces) > 0:
            x, y, w, h = max(faces, key=lambda f: f[2] * f[3])
            cv2.rectangle(frame, (x, y), (x + w, y + h), (255, 0, 0), 2)
            cv2.putText(frame, "Driver Detected", (x, y - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 0, 0), 2)

            # Eyes are in the upper half of the face; open eyes are detected, closed usually aren't
            roi_gray = gray[y:y + h // 2, x:x + w]
            roi_color = frame[y:y + h // 2, x:x + w]
            eyes = eye_cascade.detectMultiScale(roi_gray, 1.1, 8)
            eyes_found = len(eyes) > 0
            for (ex, ey, ew, eh) in eyes:
                cv2.rectangle(roi_color, (ex, ey), (ex + ew, ey + eh), (0, 255, 0), 2)

        status = state.update(face_found=len(faces) > 0, eyes_found=eyes_found)
        if status == "ALERT_DROWSY":
            cv2.putText(frame, "DROWSINESS ALERT!", (10, 40), cv2.FONT_HERSHEY_SIMPLEX, 1.0, (0, 0, 255), 3)
        elif status == "ALERT_NO_FACE":
            cv2.putText(frame, "DRIVER NOT LOOKING AHEAD!", (10, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 0, 255), 3)

        cv2.imshow("Cabin Monitor", frame)
        if cv2.waitKey(1) & 0xFF == ord("q"):
            break

    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Driver drowsiness / attention monitor")
    parser.add_argument("--camera", type=int, default=0, help="camera index (default: 0)")
    initialize_monitoring(parser.parse_args().camera)
