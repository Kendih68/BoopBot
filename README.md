# BoopBot — Interactive Desk Robot Pet

BoopBot is a small expressive desk companion built around an **M5Stack Basic (ESP32)**, an LCD face, a capacitive touch sensor, a speaker, and a two-axis **pan–tilt** head. It reacts to petting and performs spontaneous animations and head movements to feel more lifelike.

This repository contains the original **BoopBot V7** Arduino firmware and supporting project documentation.

## Features

- **Eight behavior states:** Idle, Happy, Annoyed, Sleeping, Waking, Curious, Surprised, and Playful.
- **Animated LCD eyes:** blinking, looking around, happy arches, annoyed eyebrows, wide surprised eyes, sleeping expressions, and playful winks.
- **Touch interaction:** one touch triggers a happy response; five touches within ten seconds trigger annoyance.
- **Sleep / wake:** sleeps after 60 seconds without interaction; the first touch wakes BoopBot without immediately triggering Happy.
- **Expressive audio:** mood-dependent giggles, complaints, and chirps; the surprise chirp uses a reduced volume setting.
- **Two-axis motion:** separate pan and tilt servos enable head scans, nods, and reactions. Servo movement is smoothed and runs alongside face animation.
- **Autonomous personality:** occasional random curious, surprised, and playful events, plus idle head movements.

## Hardware

| Component | Function |
| --- | --- |
| M5Stack Basic (ESP32) | Controller, LCD face, built-in speaker |
| Keyes capacitive touch module | Petting input |
| 2 × MG90S micro servos | Head pan and tilt |
| Pan–tilt mounting bracket | Two-axis head motion |
| 3D-printed PLA base | Holds the lower servo and supports the robot |
| USB-C connection and wiring | Power and signals |

### Wiring

| Device | M5Stack connection |
| --- | --- |
| Touch sensor OUT | **GPIO26** |
| Pan servo signal | **GPIO17** |
| Tilt servo signal | **GPIO5** |
| Touch sensor power | 3.3 V and GND |
| Servo power | Regulated 5 V and common GND |

**Power caution:** The team report describes powering both servos from the M5Stack 5 V header. Two MG90S motors can produce current spikes; ensure the power source and wiring are adequately rated. A separate regulated 5 V servo supply with common ground is safer if resets, overheating, or stalls occur. Never power servo motors from an ESP32 GPIO pin.

## Firmware

Source: [`Boopbot_code/Boopbot_code.ino`](Boopbot_code/Boopbot_code.ino)

Written in **Arduino C++** for the M5Stack Basic / Core ESP32 platform.

Key software details:
- M5Unified for device initialization, display, and sound
- M5GFX sprite-based drawing for animated eyes
- A finite-state machine for touch responses and idle behavior
- 35 ms touch debounce and non-blocking animation/servo updates
- 50 Hz PWM control for the two servos
- Neutral pan and tilt angles of 90°; software-constrained motion ranges
- Display rotation set to 0

### Getting started

1. Install **Arduino IDE** and the **M5Stack ESP32** board package.
2. Install the **M5Unified** library and its required dependencies.
3. Open [`Boopbot_code/Boopbot_code.ino`](Boopbot_code/Boopbot_code.ino).
4. Select the appropriate **M5Core / M5Stack Basic** board and serial port.
5. Check the GPIO wiring and mechanical clearance, then verify and upload.
6. Place the robot on a stable desk, clear of the servo movement path, and test a gentle touch.

Hardware calibration may be necessary for a different servo/bracket assembly. The source code is preserved as supplied by the project developer; this repository publication does not imply a fresh hardware verification.

## How BoopBot reacts

| Event | Reaction |
| --- | --- |
| One touch | Happy eyes, giggle, head movement |
| Five touches within ten seconds | Annoyed expression and sound |
| 60 seconds without touch | Sleeping state |
| First touch when sleeping | Wakes, then returns to Idle |
| No interaction for a while | Random expressions and idle head scanning |

For mechanical design, assembly details, motion ranges, and safety notes, see [Hardware Notes](docs/hardware.md).

## My contribution

**Mathas Tiranaprakij — Embedded Software & Robot Behavior Development**

- Developed the animated LCD face and eight emotional states.
- Implemented the touch-driven finite-state machine, sleep/wake logic, and autonomous behaviors.
- Programmed and integrated dual-servo expressive movement with facial animation.
- Integrated mood-dependent audio and timing to coordinate the robot's reactions.

BoopBot is a **team engineering design project** at **Chulalongkorn University**. The mechanical mounting, 3D-printed base, assembly, and overall design were developed collaboratively by the project team.

## Project status

**Prototype / educational project.** Mechanical and electronic implementation may evolve with testing and further revisions.

## License

No open-source license has been selected yet. Public visibility alone does not grant reuse or redistribution rights.
