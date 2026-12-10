# AI-RoboCar-PlushPet

Agentic robot platform: **Google AI Edge Gallery + Gemma 4 E2B** on an Android device, **AMB82-Mini** as the robot body.
One firmware and one API, two products:

| RoboCar | AI Plush Pet |
|---|---|
| ![RoboCar concept](assets/robocar.png) | ![Plush Pet concept](assets/plushpet.png) |
| Two-wheel robot that looks, drives in short safe steps, and verifies | Conversational plush with head/ear gestures, emotions and sounds |

> The pictures above are **concept illustrations** made with AI assistance (SVG drawings), not photos of a built prototype. Replace them with real photos once the hardware is assembled.
>
> Forked from [rkuo2000/AI-plush-giraffe](https://github.com/rkuo2000/AI-plush-giraffe) and extended with a RoboCar variant, a safety supervisor and a comparison of the two interaction modes (Edge AI App vs. talking to the robot directly).

---

## Features

**Shared**
- Semantic tools only (look, status, stop, play): the model never sends raw PWM, GPIO, angles or file paths
- Two independent safety layers: bridge validation + firmware limits
- Short local sounds on microSD for instant reactions while the answer is being generated
- Local detection on the AMB82; no continuous image upload

**RoboCar**
- `forward` / `backward` / `left` / `right` with capped speed, duration and angle
- Safety supervisor stops on close obstacle, excessive tilt, communication timeout
- Agent loop: look, move a little, verify, repeat
- Creative addition: **Look-Around Report** (four quarter-turns, one-sentence summary)

**AI Plush Pet**
- `nod` / `shake` / `wave`, four emotions (LED expression), sound playback
- Primary interface is conversation; the app is the backstage panel
- Creative addition: **Show-and-Tell** (names the object, reacts, phone shows a related video)

What was deliberately cut is listed in [PROPOSAL.md](PROPOSAL.md#version-2-direct-speech-and-events).

## Architecture

![Architecture](assets/architecture.png)

Request path for one tool call:

```text
Gemma -> run_js {"action":"forward","speed":30,"ms":600}
      -> bridge: validate + clamp
      -> GET /move/forward?speed=30&ms=600
      -> firmware: clamp again, check obstacle, start move
      -> safety supervisor stops it on obstacle / tilt / timeout / deadline
```

Details and the full API are in [Architecture.md](Architecture.md).

## Two ways to talk to the robot

| | Edge AI App | Talk directly to the robot |
|---|---|---|
| RoboCar | Main interface while developing (visible tool calls, logs, manual control) | Added for the finished robot; motors must pause while listening |
| Plush Pet | Backstage settings and diagnostics | **Primary** experience; needs an always-on phone/tablet nearby |

The direct-speech path (AMB82 microphone to the agent) is Phase 2 and still has to be prototyped.

## Documents

| File | Content |
|---|---|
| [PROPOSAL.md](PROPOSAL.md) | Design, RoboCar vs. Plush Pet comparison, tools, creative additions, safety |
| [Architecture.md](Architecture.md) | Diagram, request path, API reference |
| [firmware/RobotAgent/RobotAgent.ino](firmware/RobotAgent/RobotAgent.ino) | AMB82-Mini firmware (choose mode with one `#define`) |
| [skills/robocar](skills/robocar) | Gallery Skill + JS bridge for RoboCar |
| [skills/plushpet](skills/plushpet) | Gallery Skill + JS bridge for Plush Pet |
| [assets](assets) | Images; editable SVG sources are in `assets/src` |

## Hardware

1. Controller: AMB82-Mini (built-in camera and mic)
2. Sound: PAM8403 + speaker, microSD for mp3 files
3. RoboCar: motor driver + two wheels, IR distance sensor, IMU
4. Plush Pet: servos (head/ears), RGB LEDs

## Quick start

1. Open `firmware/RobotAgent/RobotAgent.ino`, set your Wi-Fi, pick `ROBOT_MODE_ROBOCAR` or `ROBOT_MODE_PLUSHPET`, and implement the TODO hardware adapters.
2. Flash the AMB82-Mini and note its IP address (use a fixed IP).
3. Edit the IP in `skills/<product>/scripts/index.html`.
4. Add the matching `skills/<product>` folder as a Skill in AI Edge Gallery.
5. Test `/status` first, then the tools one by one.

## Status

The firmware is a **reference skeleton**: the Wi-Fi server, parameter clamping and safety supervisor are written, but camera/NN, motor, servo, LED, IR, IMU and audio adapters are marked `TODO` and must be implemented for your board. Nothing here has been run on real hardware yet.

## Prompts used

`GPT6.1`
```
I would like to design an agentic robot with Google Edge AI Gemma4-E2B model using AMB82-mini as robot controller. AMB82-Mini offer robot features such as image capture, audio/sound recording, play mp3 files (preloaded in SDcard, or receive voice file from TTS), IR distance sensor, IMU, Wheel motor driver. There are different ways for user to communicate with the robot, one is using Edge AI App with Gemma4-E2B model to interface with the robot, the other is talking to the robot directly. Compare these two interactive ways for 1) RoboCar (two-wheel robot) 2) AI Plush Pet
```
