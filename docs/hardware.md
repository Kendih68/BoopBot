# Hardware and Mechanical Notes

This document summarizes the team's Desk Pet mechanical artifact report (7 December 2026). It records the team's design and reported tests rather than independently verified specifications.

## System layout

- The **M5Stack Basic** is itself the robot's head and face; no extra head shell is used.
- The M5Stack is attached to the tilt bracket using double-sided tape.
- A **Keyes touch sensor** is attached to the head.
- Two **MG90S micro servos** provide the two rotational degrees of freedom: a lower pan servo and an upper tilt servo.
- The lower pan servo is glued into the base, while the tilt servo is held by the purchased pan–tilt bracket.
- The **3D-printed PLA base** is circular, approximately 12 cm across and 1.3 cm thick in the report.
- The report describes an overall artifact boundary of approximately 12 × 12 × 11.3 cm.

## Signals

| Element | Connection |
| --- | --- |
| Pan servo PWM | GPIO17 |
| Tilt servo PWM | GPIO5 |
| Capacitive touch output | GPIO26 |
| Touch VCC | 3.3 V |
| Touch GND | GND |
| Servo power | 5 V and GND, with a common ground to the controller |

## Motion

The firmware's neutral position is **90° pan / 90° tilt**, nominally corresponding to the head facing forward and level after mechanical alignment.

Reported software motion limits:

- Pan: approximately **60°–120°**.
- Tilt: approximately **70°–110°**.
- Happy nod: approximately **80°–100° tilt**.
- Servo control: **50 Hz PWM**, about **1000–2000 µs** pulse-width mapping, with smooth interpolation.

Center servos before fastening the horns, and verify clearance over the full commanded sweep.

## Assembly sequence

1. Secure the pan servo into the PLA base.
2. Route the wiring through the base and its cable outlet.
3. Attach the pan–tilt bracket to the pan servo horn; mount the tilt servo.
4. Center both servos at the nominal 90° rest angle before final alignment.
5. Fix the M5Stack to the tilt bracket.
6. Mount the touch sensor and connect its signal and power wires.
7. Check that cables do not snag and the head does not collide at travel limits.
8. Connect servo signal wires and an adequately rated 5 V power source.
9. Upload the sketch and test the complete movement envelope.

## Electrical and mechanical safety

- **Servo power:** Both motors can draw more current during startup or stalls than during idle movement. The team's report used M5Stack 5 V header power, but a dedicated, regulated 5 V servo supply with common GND is recommended if the available source current is uncertain or the M5Stack resets. Do not connect servo power to 3.3 V or a GPIO output.
- Avoid pinching fingers in the moving pan–tilt mechanism.
- Secure the robot away from the desk edge; keep cables clear of moving joints.
- Adhesive mounts should be checked before every demonstration.
- Do not forcibly hold the head against servo motion.
- The report notes that the pan servo required secure attachment to the base after an initial tip-over during structural testing.

## Reported testing

The team's December 2026 report records successful touch sensing, idle pan and tilt scanning, happy nodding, sleep/wake transitions, and eight emotional expressions. It also reports a 20-minute continuous functional run. These are **team-reported outcomes**, not a substitute for re-testing after mechanical or firmware changes.
