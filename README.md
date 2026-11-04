# Smart Vehicle Safety & Driver Monitoring System

A vehicle safety prototype with two independent parts:

| Part | Folder | Runs on | What it does |
|---|---|---|---|
| Safety controller | `embedded-firmware/safety_controller/` | Arduino UNO | Reads an MQ-3 alcohol sensor. If alcohol is detected, it locks the ignition through a relay and sends an SMS with the live GPS location. |
| Driver monitor | `vision-tracking/` | PC / laptop / Raspberry Pi | Watches the driver with a camera and alerts on drowsiness (eyes closed) or distraction (face not visible). |

## Hardware

- Arduino UNO
- MQ-3 alcohol sensor module
- 5 V single-channel relay module
- SIM800L GSM module + active SIM card + 3.7–4.2 V / 2 A supply (e.g. a Li-ion cell)
- NEO-6M GPS module
- Webcam (for the driver monitor)

### Wiring (Arduino UNO)

| UNO pin | Connects to |
|---|---|
| A0 | MQ-3 AOUT |
| D8 | Relay IN |
| D10 (RX) | SIM800L TXD |
| D11 (TX) | SIM800L RXD (through a 1 kΩ / 2 kΩ divider: SIM800L is 2.8 V logic) |
| D4 (RX) | NEO-6M TX |
| D3 (TX) | NEO-6M RX |
| 5V | MQ-3 VCC, relay VCC, NEO-6M VCC |
| GND | All module grounds **and** the SIM800L supply ground (common ground) |

**The SIM800L must not be powered from the UNO's 5 V pin.** It draws up to 2 A during transmission bursts and will reset.

Wire the ignition through the relay's **normally-closed (NC)** contact, so energising the relay cuts the ignition. Most relay modules are active-LOW. If yours switches on a HIGH signal, change `RELAY_ACTIVE` to `HIGH` in the sketch.

## 1. Safety controller firmware

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. **Library Manager → install "TinyGPSPlus" by Mikal Hart.**
3. Open `embedded-firmware/safety_controller/safety_controller.ino`.
4. Edit the configuration block at the top:
   - `EMERGENCY_CONTACT`: the phone number to alert, with country code
   - `ALCOHOL_THRESHOLD`: calibrate it (see below)
5. Select **Tools → Board → Arduino Uno** and your COM port, then **Upload**.
6. Open the **Serial Monitor** at **9600 baud**.

How it works:

1. On power-up the MQ-3 heater warms up for 20 s while the GPS starts acquiring a fix.
2. The MQ-3 is read every 2 s. The lock only triggers after **3 readings in a row** above the threshold, so a single spike doesn't lock the car.
3. On trigger, the relay cuts the ignition. The controller waits up to 10 s for a GPS fix, then sends an SMS like this:
   `EMERGENCY ALERT: Impaired driving detected. Ignition locked. Location: https://maps.google.com/?q=13.929900,75.568100`
4. The system stays locked until the controller is reset.

**Calibrating the MQ-3.** Let it warm up for a few minutes (the first use of a new sensor needs a 24–48 h burn-in), note the readings in clean air, then set `ALCOHOL_THRESHOLD` comfortably above that. Test it with a cotton swab dipped in sanitizer held near the sensor.

**GPS.** The NEO-6M needs a clear view of the sky for its first fix, which can take a few minutes. If there's no fix, the SMS says "Location unavailable".

## 2. Driver monitor (computer vision)

```bash
cd vision-tracking
python -m venv .venv
# Windows:      .venv\Scripts\activate
# macOS/Linux:  source .venv/bin/activate
pip install -r requirements.txt
python driver_monitor.py            # default webcam
python driver_monitor.py --camera 1 # another camera
```

Press **q** to quit.

- **DROWSINESS ALERT**: the face is visible but no open eyes are detected for 1.5 s.
- **DRIVER NOT LOOKING AHEAD**: no face is detected for 2 s.

You can change these timings with `EYES_CLOSED_ALERT_S` and `NO_FACE_ALERT_S` at the top of `driver_monitor.py`.

It uses OpenCV Haar cascades, so it needs reasonable lighting and a mostly frontal view. Glasses with glare can hide the eyes. A more robust next step would be facial landmarks with the eye-aspect-ratio (EAR) method, e.g. MediaPipe Face Mesh.

## Roadmap

- [ ] Send a serial signal from the driver monitor to the Arduino so drowsiness also triggers an alert
- [ ] Buzzer for local alerts
- [ ] Eye-aspect-ratio drowsiness detection with facial landmarks

## Tech stack

Arduino C++ · MQ-3 · SIM800L (AT commands) · NEO-6M (TinyGPSPlus) · Python · OpenCV
