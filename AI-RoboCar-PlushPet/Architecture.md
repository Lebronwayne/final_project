# Architecture

## System overview

```text
              AMB82-Mini  (RoboCar or Plush Pet)
 ┌────────────────────────────────────────────────┐
 │ Camera --> local detection --> compact events  │
 │ Mic ----> audio capture                        │
 │ IR distance, IMU                               │
 │                                                │
 │ Safety supervisor (runs every loop)            │
 │        |                                       │
 │ Robot Agent API (HTTP/JSON, WebSocket in v2)   │
 │        |                                       │
 │  Speaker   Wheels or Servos   LEDs             │
 └──────────────────────┬─────────────────────────┘
                        │ Wi-Fi
 ┌──────────────────────▼─────────────────────────┐
 │ Android phone/tablet                           │
 │ Google AI Edge Gallery + Gemma 4 E2B           │
 │        |                                       │
 │ Agent Skill: SKILL.md + scripts/index.html     │
 │ (validates and forwards semantic actions)      │
 └────────────────────────────────────────────────┘
```

## Request path (one tool call)

```text
Gemma -> run_js {"action":"forward","speed":30,"ms":600}
      -> bridge: validate + clamp
      -> GET /move/forward?speed=30&ms=600
      -> firmware: clamp again, check obstacle, start move
      -> safety supervisor stops the move on obstacle / tilt / timeout / deadline
      -> JSON result back to Gemma
```

## Two independent safety layers

1. **Bridge** (`scripts/index.html`): whitelists actions, clamps numbers.
2. **Firmware** (`RobotAgent.ino`): clamps again and owns the final decision.

The model can only request; it can never command raw PWM, GPIO, angles or file paths.

## API reference

Common:

```text
GET /status          mode, moving, distance_cm, tilt_deg
GET /look            compact object-detection result
GET /stop            immediate stop
GET /play/<id>       whitelisted microSD sound (hello, giggle, goodbye, wow, thinking, yes, no)
```

RoboCar (`#define ROBOT_MODE_ROBOCAR`):

```text
GET /distance
GET /move/forward?speed=<0-50>&ms=<0-2000>
GET /move/backward?speed=<0-50>&ms=<0-2000>
GET /turn/left?deg=<0-90>
GET /turn/right?deg=<0-90>
```

Plush Pet (`#define ROBOT_MODE_PLUSHPET`):

```text
GET /nod   /shake   /wave
GET /emotion/<happy|curious|thinking|sleepy>
```

## Agent loops

RoboCar: `PERCEIVE (camera, IR, IMU) -> UNDERSTAND (Gemma) -> PLAN -> ACT (short move) -> VERIFY -> repeat`

Plush Pet: `LISTEN -> SEE -> UNDERSTAND -> PERSONALITY -> RESPOND (sound + speech) -> EXPRESS (head / ears / LEDs)`

## Version 2: events

```text
ws://<robot-ip>:81/events   (address to be decided)
{"event":"person_detected"}   {"event":"picked_up"}   {"event":"obstacle"}
```

Lets the robot start interactions without polling.
