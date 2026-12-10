# AMB82-Mini + Google AI Edge Gallery RoboCar & Plush Pet

## Project proposal

The recommended architecture is to make the **AMB82-Mini the robot's embodied hardware controller**, while **Google AI Edge Gallery (Gemma 4 E2B) on an Android device provides the higher-level agent/reasoning layer**. The AMB82 exposes a small semantic JSON/HTTP API for perception and physical actions, and the same platform builds two products: a **two-wheel RoboCar** and an **AI Plush Pet**.

```text
              ROBOCAR  /  PLUSH PET
 ┌────────────────────────────────────────────┐
 │                AMB82-Mini                  │
 │                                            │
 │ Camera ──> local detection ──> perception  │
 │ Mic ─────> audio capture                   │
 │ IR distance · IMU                          │
 │                                            │
 │          Safety supervisor                 │
 │                  │                         │
 │            Robot Agent API                 │
 │        HTTP/JSON interface                 │
 │                  │                         │
 │       ┌──────────┼───────────┐             │
 │       ▼          ▼           ▼             │
 │    Speaker   Wheels (Car)   LEDs           │
 │   / mp3      Servos (Plush) expression     │
 └────────────────────┬───────────────────────┘
                      │ Wi-Fi
                      │
              Android phone/tablet
 ┌────────────────────▼───────────────────────┐
 │          Google AI Edge Gallery            │
 │                                            │
 │          Gemma 4 E2B agent                 │
 │                 │                          │
 │     RoboCar Skill / Plush Pet Skill        │
 │                 │                          │
 │       ┌─────────┼─────────┐                │
 │       ▼         ▼         ▼                │
 │     look()    move()     nod()             │
 │     status()  play()     emotion()         │
 └────────────────────────────────────────────┘
```

## Why use a small hardware API?

The AMB82 should remain responsible for deterministic embedded functions: camera detection, motor/servo control, audio playback, LEDs, sensor reading and motion safety. A compact HTTP/JSON API is easy to debug, uses little RAM/flash, and prevents the language model from directly commanding low-level PWM or GPIO values.

The agent therefore requests semantic actions such as:

```text
robot.look()
robot.forward(speed, ms)
robot.left(deg)
robot.nod()
robot.set_emotion("happy")
robot.play_sound("hello")
robot.status()
```

Do **not** expose arbitrary motor speeds, servo angles, raw PWM duty cycles or unrestricted GPIO writes to the agent.

## Two-level AI design

```text
       Fast / reactive                    Cognitive
       AMB82-Mini                         Android device

       local object detection             reasoning
       camera capture                     conversation
       IR / IMU reading                   agent skills
       motors / servos / LEDs / audio     planning
       safety interlocks                  tool selection
```

The AMB82 turns continuous sensor streams into compact results. For example:

```json
{
  "ok": true,
  "objects": [
    {"label": "backpack", "confidence": 0.91},
    {"label": "chair", "confidence": 0.84}
  ]
}
```

This avoids continuously sending camera frames to the phone.

## Interaction comparison

There are two ways for the user to communicate with the robot.

- **Edge AI App:** the user talks or types to the Gemma agent on the phone; the phone is visibly the AI interface.
- **Direct:** the user speaks to the robot's own microphone; the robot sends audio to the phone agent and answers through its own speaker. The phone becomes an invisible compute module.

| Aspect | RoboCar: App | RoboCar: Direct | Plush: App | Plush: Direct |
|---|---|---|---|---|
| Natural feel | Medium | High | Low | **High** |
| Debugging / tool-call visibility | Excellent | Harder | Excellent | Limited |
| Motor noise vs. speech | No issue | Pause motors while listening | n/a | n/a |
| Phone visible | Yes | No (must stay nearby) | Yes | No (must stay nearby) |
| Implementation effort | Lower | Higher | Lower | Higher |
| Role in the product | **Primary while developing** | Added for the finished car | Backstage settings | **Primary experience** |

Conclusion: the RoboCar starts with the app and adds direct speech later; the Plush Pet is direct-first and uses the app as its backstage panel. The direct-speech path (AMB82 microphone to the agent) is not built into the Skill mechanism and must be prototyped separately (Phase 2).

## Recommended first six tools

**RoboCar**

| Tool | AMB82 role | Agent purpose |
|---|---|---|
| `look()` | Camera + local detector | See what is ahead |
| `distance()` | IR sensor | Check the gap before moving |
| `forward()` / `backward()` | Wheel motors (capped speed and time) | Move a small step |
| `left()` / `right()` | Wheel motors (capped angle) | Turn |
| `stop()` | Motor driver | Stop immediately |
| `play()` | microSD audio | Short sounds |

**Plush Pet**

| Tool | AMB82 role | Agent purpose |
|---|---|---|
| `look()` | Camera + local detector | Understand surroundings |
| `nod()` / `shake()` | Servo animation | Physical yes / no |
| `emotion()` | LED + bounded motion | Express state |
| `play()` | microSD audio | Instant sounds while the answer is generated |
| `status()` | Device telemetry | Check device state |
| `stop()` | Servo driver | Stop movement |

## Example interaction

```text
User: "Go forward and find my backpack."

Agent -> look()
AMB82 -> {"objects":[{"label":"chair","confidence":0.84}]}
Agent -> forward(30, 600)
AMB82 -> {"ok":true}            (firmware may refuse if an obstacle is close)
Agent -> look()
AMB82 -> {"objects":[{"label":"backpack","confidence":0.91}]}
Agent -> stop()
Phone/TTS or robot audio -> "I found your backpack."
```

```text
User (to the plush): "What am I holding?"

Agent -> look()
AMB82 -> {"objects":[{"label":"toy car","confidence":0.88}]}
Agent -> emotion("happy")
Agent -> nod()
Plush audio -> "It looks like a toy car!"
```

## Creative additions

Proposed on top of the course template; pick one per product.

- **RoboCar, "Look-Around Report":** the car does four short quarter-turns, calls `look()` after each, then summarizes in one sentence what is in each direction. Uses existing tools only.
- **Plush Pet, "Show-and-Tell":** a child shows an object; the plush names it, reacts, plays a matching sound, and the phone can show a short related video. Video playback is phone-side only.
- **Shared, "Safe-by-design" demo:** ask the car to drive into a wall and show that the firmware refuses or stops it anyway.

## Firmware/API design

The reference firmware in `firmware/RobotAgent/RobotAgent.ino` builds for either product with one `#define`, and exposes endpoints such as:

```text
GET /status
GET /look
GET /stop
GET /play/hello

# RoboCar
GET /distance
GET /move/forward?speed=30&ms=600
GET /move/backward?speed=30&ms=600
GET /turn/left?deg=30
GET /turn/right?deg=30

# Plush Pet
GET /nod
GET /shake
GET /wave
GET /emotion/happy
GET /emotion/curious
GET /emotion/thinking
GET /emotion/sleepy
```

The supplied implementation intentionally contains adapter functions for camera detection, motors, servos, LEDs, IR, IMU and audio. Replace those adapters with the APIs appropriate to the exact AMB82-Mini board package and peripherals used in the build.

## AI Edge Gallery Skill

Each product has its own `SKILL.md` that gives the model a deliberately small action vocabulary, and a `scripts/index.html` that acts as the bridge between the Skill and the AMB82 HTTP API.

The bridge whitelists actions and clamps speed, duration and angle before anything is sent to the robot, and the firmware clamps again. Model output is never translated into unrestricted hardware access.

## Version 2: direct speech and events

Phase 2, after command/control is reliable:

- **Direct speech:** stream or transcribe audio from the AMB82 microphone to the agent, with a wake word or push-to-talk, and echo cancellation for the plush.
- **Events:** a channel such as `ws://<robot-ip>/events` so the robot can start interactions (`person_detected`, `picked_up`, `obstacle`) without polling.

Deliberately cut from this project: autonomous multi-room navigation/mapping and continuous camera upload.

## Safety and privacy

- Enforce speed, duration, turn-angle and servo travel limits in firmware, not in prompts.
- Run a safety supervisor on the AMB82 that stops the car on a close obstacle, excessive tilt or lost communication, even if the agent asked to move.
- Never expose arbitrary GPIO/PWM control to the language model.
- Add a cliff/edge sensor if the car is used on a table.
- Keep moving linkages, batteries and rigid parts inaccessible inside the plush.
- Use visible indicators for camera/microphone/network activity, and a physical power switch.
- Avoid continuous audio/video upload; do not store images/audio by default.
- Validate power supply current and peripheral voltage compatibility before assembly.
- Treat the plush as an engineering prototype unless it has undergone toy/product safety testing.

## Suggested implementation order

1. Bring up Wi-Fi and `/status`.
2. Implement bounded LED expressions (Plush) and IR/IMU readout (RoboCar).
3. Implement one servo `/nod` with hard limits (Plush) and the wheel driver with speed/time caps (RoboCar).
4. Add camera capture/local detection and `/look`.
5. Add microSD/audio playback and `/play`.
6. Install the AI Edge Gallery Skill and test the JavaScript bridge.
7. Test the safety supervisor (obstacle, tilt, comms timeout) before any free driving.
8. Add direct speech and events (Phase 2).

## Repository layout

```text
AI-RoboCar-PlushPet/
├── README.md
├── PROPOSAL.md
├── Architecture.md
├── assets/
├── firmware/RobotAgent/RobotAgent.ino
└── skills/
    ├── robocar/   (SKILL.md, scripts/index.html)
    └── plushpet/  (SKILL.md, scripts/index.html)
```
