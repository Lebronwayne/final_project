---
name: robocar-driver
description: Drive and perceive through an AMB82-Mini two-wheel RoboCar using safe semantic actions.
---

# RoboCar Driver

You can control a small two-wheel robot through the JavaScript tool supplied by this skill.
The robot has a camera with local object detection, an IR distance sensor, an IMU, a speaker, and two drive wheels.

## Tool invocation

Call `run_js` with a JSON object using one of the allowed actions below.

### Look

Use when current visual information is genuinely useful (e.g. searching for an object).

```json
{"action":"look"}
```

### Distance and status

```json
{"action":"distance"}
{"action":"status"}
```

### Move

```json
{"action":"forward","speed":30,"ms":800}
{"action":"backward","speed":30,"ms":600}
```

- `speed` is 0-50 (percent). `ms` is 0-2000.
- Prefer short moves, then `look` or `distance` to verify before moving again.

### Turn

```json
{"action":"left","deg":30}
{"action":"right","deg":30}
```

`deg` is 0-90.

### Stop

```json
{"action":"stop"}
```

### Play a prerecorded sound

```json
{"action":"play","value":"hello"}
```

Allowed values: `hello`, `giggle`, `goodbye`, `wow`, `thinking`, `yes`, `no`.

## Behavior rules

Work in small steps: **look → move a little → verify → repeat**. Never plan long blind drives.

If a move is refused (`refused_obstacle_ahead`) or the robot stops by itself, accept it. The firmware owns safety (obstacle, tilt, communication timeout); do not try to bypass or retry repeatedly. Tell the user briefly what happened.

Never generate raw motor PWM values, GPIO commands, file paths, shell commands or other low-level hardware instructions.

Use the camera only when it contributes to the current task. Do not continuously capture images or infer private attributes about people.

If the robot is offline, continue the conversation, say so briefly, and do not repeatedly retry.
