# MobiTongue

**MobiTongue** is a hands-free, tongue-controlled wireless mobility prototype designed for people with severe upper-limb paralysis who cannot use a standard wheelchair joystick.

Instead of bulky chin mounts or sip-and-puff tubes, MobiTongue uses a small custom 3D-printed retainer fitted to the roof of the mouth. Simple tongue touches on the retainer are translated into wireless driving commands and tested on a 4-wheel RC car testbed along with a live web dashboard.

## Demo Videos

- **Working Prototype Walkthrough:** [Watch on Google Drive](https://drive.google.com/file/d/1AaifMY3z8Qd5_fFS-EYAoMnOOGvSwVvx/view)
- **Live Test Bench Demo:** [Watch on Google Drive](https://drive.google.com/file/d/1CkOZTIfyb--Q7dWX7np9-gofLsajR0ER/view)

## How It Works

1. **Tongue Sensing:** Two thin, flexible 4×8 pressure sensor arrays (64 cells total) mounted on a custom palatal retainer detect where and how firmly the tongue presses.
2. **Wireless Transmission:** A compact Seeed XIAO nRF52840 reads both sensors over a shared UART line and streams commands directly over Bluetooth Low Energy (BLE).
3. **Vehicle Control:** An ESP32 on the RC car testbed receives the Bluetooth commands, checks safety rules, and drives the four motors smoothly.
4. **Live Web Dashboard:** A browser-based dashboard connects to the car to show a real-time 8×8 tongue pressure heatmap, link status, speed controls, and an emergency stop button.

## Key Features & Safety

- **4-Direction Steering & Speed Control:** Forward, Reverse, Left, and Right movement mapped to palatal zones, with pressure-based speed levels and smooth acceleration/braking.
- **Intentional Start Lock:** Controls stay locked at power-on and unlock only after a deliberate 3-second centre press followed by lifting the tongue.
- **Instant Stop on Release:** Lifting the tongue cuts motor output to zero immediately.
- **Swallow & Flat-Tongue Brake:** Pressing 70% or more of the sensor pad at once stops the motors right away, while dead-centre and corner zones ignore resting contact.
- **Signal-Loss Protection:** Losing the Bluetooth link for 0.8 seconds automatically stops the motors, and longer drops lock controls until re-armed.
- **Manual & Dashboard E-STOP:** Adjustable speed cap (10–100%), reverse speed limit, and instant E-STOP from the web dashboard.

## Hardware Used

**Mouthpiece Unit**
- Custom 3D-printed palatal retainer
- 2× DFRobot 4×8 flexible thin-film pressure sensor arrays
- Seeed Studio XIAO nRF52840
- TPS61023 5 V boost converter & TXS0102 3.3 V–5 V level shifter
- Protected 3.7 V LiPo battery

**RC Car Testbed**
- ESP32 microcontroller
- L298N motor drivers & 4× BO DC motors
- 11.1 V LiPo battery

## Repository Structure

- `MobiTongue_XIAO/` — Mouthpiece firmware (dual-array sensor polling, calibration, and BLE transmission)
- `MobiTongue_Car_ESP32/` — RC car firmware (BLE receiver, gesture decoding, motor control, and safety fail-safes)
- `MobiTongue_Dashboard.html` — Live web dashboard for the 8×8 pressure heatmap, settings, and E-STOP

## Future Work

- Combine the mouthpiece electronics onto a single compact custom PCB with moisture-sealed dental-grade resin packaging.
- Build a plug-in analog joystick adapter (with a fail-safe manual override relay) to connect directly to standard powered wheelchairs without modifying the drivetrain.
- Develop a dedicated Android companion app for live telemetry, battery status, and quick controls.
