# AI-RoboCar-PlushPet

Agentic robot platform: **Google AI Edge Gallery + Gemma 4 E2B** on an Android device, **AMB82-Mini** as the robot body.
One firmware and one API, two products:

- **RoboCar**: two-wheel robot that looks, drives in short safe steps, and verifies
- **AI Plush Pet**: conversational plush with head/ear gestures, emotions and sounds

> Forked from [rkuo2000/AI-plush-giraffe](https://github.com/rkuo2000/AI-plush-giraffe) and extended with a RoboCar variant, a safety supervisor and a comparison of the two interaction modes (Edge AI App vs. talking to the robot directly).

---

## Documents

| File | Content |
|---|---|
| [PROPOSAL.md](PROPOSAL.md) | Design, RoboCar vs. Plush Pet comparison, assumptions to verify |
| [Architecture.md](Architecture.md) | Diagram, request path, API reference |
| [firmware/RobotAgent/RobotAgent.ino](firmware/RobotAgent/RobotAgent.ino) | AMB82-Mini firmware (choose mode with one `#define`) |
| [skills/robocar](skills/robocar) | Gallery Skill + JS bridge for RoboCar |
| [skills/plushpet](skills/plushpet) | Gallery Skill + JS bridge for Plush Pet |

## System

### LLM + Agent
`gemma4:e2b` in [Google AI Edge Gallery](https://github.com/google-ai-edge/gallery) (Agent Skills)

### Hardware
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
