# Agentic Robot Proposal: Google AI Edge Gallery + Gemma 4 E2B + AMB82-Mini

One hardware/software platform, two products:

1. **RoboCar**: a two-wheel agentic robot
2. **AI Plush Pet**: a conversational plush companion

## Original prompt

> I would like to design an agentic robot with Google Edge AI Gemma4-E2B model using AMB82-mini as robot controller. AMB82-mini offers robot features such as image capture, audio/sound recording, play mp3 files (preloaded in SD card, or receive voice file from TTS), IR distance sensor, IMU, wheel motor driver. There are different ways for the user to communicate with the robot: one is using the Edge AI App with the Gemma4-E2B model to interface with the robot, the other is talking to the robot directly. Compare these two interactive ways for 1) RoboCar (two-wheel robot) 2) AI Plush Pet.

---

## 1. Design concept

A split-agent architecture:

| Layer | Runs on | Responsibilities |
|---|---|---|
| Cognitive | Android phone/tablet: **Google AI Edge Gallery** + Gemma 4 E2B | conversation, multimodal reasoning, planning, tool selection |
| Embodied | **AMB82-Mini** | camera, mic, speaker, IR distance, IMU, motors/servos, LEDs, local safety |
| Link | Wi-Fi | small semantic **HTTP/JSON** API (WebSocket events in v2) |

The Gallery app calls the robot through an **Agent Skill**: `SKILL.md` tells the model the allowed actions, and `scripts/index.html` is a JavaScript bridge that validates each action and forwards it to the AMB82 HTTP API. Model output is never turned into raw hardware access.

The key UX question is not where Gemma runs, but **where the user feels the intelligence lives**.

### Interaction A: Edge AI App

```text
User --voice/text/image--> Android phone (AI Edge Gallery + Gemma) --Wi-Fi--> AMB82-Mini
```

The phone is visibly the AI interface.

### Interaction B: talk directly to the robot

```text
User --speech--> AMB82 mic --Wi-Fi--> Phone/tablet (Gemma) --Wi-Fi--> AMB82 speaker/motors/LEDs
```

Gemma still runs on the phone, but the phone is an invisible compute module. To the user, the robot itself listens, sees, thinks, speaks and acts.

> **Open item:** Interaction B needs a speech path from the AMB82 mic into the agent (audio streaming or speech-to-text on the phone side). It is not a built-in feature of the Skill mechanism and has to be prototyped and measured. Interaction A (voice or text typed into the phone) works with the Skill as is.

---

## 2. RoboCar: comparison

| Aspect | Edge AI App | Talk directly to RoboCar |
|---|---|---|
| Primary UI | Phone/tablet | The robot |
| Speech input | Phone microphone | AMB82 microphone |
| Conversation visible | Yes | Usually no |
| Natural robot feeling | Medium | High |
| Debugging / tool-call visibility | Excellent | Harder |
| Driving commands | Good | Good |
| Motor noise vs. speech recognition | No issue | Problem: pause motors while listening |
| Implementation difficulty | Lower | Higher |

**Recommendation:** develop with the Edge AI App as the primary interface (telemetry, logs, manual control). Add direct robot speech for the finished robot.

### RoboCar tools (semantic only)

```text
forward(speed, ms)   backward(speed, ms)   left(deg)   right(deg)   stop()
look()               distance()            status()
play(sound_id)
```

Speed, duration and turn angle are clamped in the bridge **and again** in firmware.

### Safety supervisor (firmware, runs every loop)

```text
Gemma command -> bridge validation -> AMB82 safety supervisor
                                        |- obstacle too close  -> STOP / refuse forward
                                        |- excessive tilt      -> STOP
                                        |- communication lost  -> STOP
                                        |- move time elapsed   -> STOP
                                        '- safe                -> execute
```

Gemma never has final authority over motion. Moves are short; the agent verifies with `look` / `distance` before the next one.

### Example agent task

```text
User: "Go forward and find my backpack."
look -> not found -> distance -> forward(30, 600) -> look -> found -> stop -> "I found your backpack."
```

### Practical limits to design around

- Each "look -> decide -> move" round trip includes Wi-Fi transfer plus phone inference, so the car must move slowly in short steps.
- Only a front IR sensor is listed; add a cliff/edge sensor if the car is used on a table.
- Prefer on-board detection (AMB82 NN) for "is the object visible?" and use Gemma for high-level decisions.

---

## 3. AI Plush Pet: comparison

| Aspect | Edge AI App | Direct plush interaction |
|---|---|---|
| Natural interaction | Medium | High |
| Character presence | Low | High |
| Phone must be visible | Yes | No (but must be nearby and awake) |
| Configuration / diagnostics | Excellent | Limited |
| Guardian controls | Excellent | Secondary |
| Main user experience | Secondary | **Primary** |

**Recommendation:** direct conversation is the primary interface; the Edge AI App is the backstage panel (Wi-Fi setup, personality, logs, camera preview, sound library, developer mode).

> **Open item:** "no visible phone" still requires a phone/tablet (or similar always-on device) nearby running the model. Evaluate a dedicated tablet or small Android device as a fixed "brain".

### Low-latency personality

Do not wait for generated TTS to react. Keep short emotional sounds on the microSD card (`/audio/hello.mp3`, `giggle`, `wow`, `thinking`, `yes`, `no`, ...). On each turn the plush can:

1. play a short local sound immediately,
2. animate head / ears / LEDs,
3. play the full spoken answer when TTS audio arrives.

### Privacy and child safety

- Visible indicator whenever camera, microphone or network is active.
- Physical power switch and, preferably, hardware mic/camera disable.
- No continuous audio/video upload; local detection sends compact events.
- Do not store images or audio by default.
- Keep batteries, linkages and rigid parts inaccessible inside the plush; treat it as a prototype until it has had toy-safety testing.

---

## 4. Comparison summary

| | RoboCar | AI Plush Pet |
|---|---|---|
| Main loop | Perceive -> Plan -> Act -> Verify | Listen -> See -> Personality -> Respond -> Express |
| Primary interface | Edge AI App (dev) + direct speech (finished) | Direct conversation |
| Role of the app | Main console | Backstage / settings |
| Critical risk | Physical motion safety | Privacy, child safety, latency |
| Skill | `skills/robocar` | `skills/plushpet` |

---

## 5. One reusable platform

```text
              Google AI Edge Gallery + Gemma 4 E2B
                          |
         +----------------+----------------+
         |                                 |
   RoboCar Skill                     Plush Pet Skill
         |                                 |
         +----------------+----------------+
                          |
              AMB82 HTTP/JSON Robot API
                          |
   Camera / Mic / Speaker / IR / IMU / Motors / Servos / LEDs
```

A single firmware (`firmware/RobotAgent`) builds for either product via one `#define`.

## 6. Assumptions to verify before building

| # | Assumption | How to check |
|---|---|---|
| 1 | The Gallery Skill can reach the AMB82 over the LAN with `fetch` (HTTP, CORS) | Test with `/status` first |
| 2 | Gemma 4 E2B in Gallery handles the tool-calling load and latency acceptably | Time a full request on your phone |
| 3 | AMB82-Mini has the RAM/NPU budget for the camera pipeline + HTTP server + audio at once | Bring up features incrementally |
| 4 | Motor driver, IR, IMU and servo pins/power do not conflict | Check the pin map and power budget |
| 5 | A speech path from the AMB82 mic to the agent works (Interaction B) | Prototype separately |

## 7. Implementation order

1. Wi-Fi + `/status`.
2. Bounded LED expressions (Plush) / IR + IMU readout (RoboCar).
3. One servo with hard limits (`/nod`) / wheel driver with speed and time caps (RoboCar).
4. Camera capture + local detection (`/look`).
5. microSD audio playback (`/play`).
6. Install the Gallery Skill and test the JS bridge.
7. Safety supervisor tests (obstacle, tilt, comms timeout) before any free driving.
8. Direct-speech path, event channel (`ws://.../events`), richer STT/TTS.

## 8. Repository layout

```text
AI-RoboCar-PlushPet/
├── README.md
├── PROPOSAL.md
├── Architecture.md
├── firmware/RobotAgent/RobotAgent.ino
└── skills/
    ├── robocar/   (SKILL.md, scripts/index.html)
    └── plushpet/  (SKILL.md, scripts/index.html)
```
