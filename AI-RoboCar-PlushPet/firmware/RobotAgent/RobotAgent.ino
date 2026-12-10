/*
 * RobotAgent.ino
 * Reference AMB82-Mini firmware for ONE shared platform, two products:
 *   - ROBOCAR  : two-wheel robot (semantic drive tools + local safety supervisor)
 *   - PLUSHPET : AI plush toy   (head/ear gestures, emotions, sounds)
 *
 * Choose the product with ONE of the defines below.
 *
 * IMPORTANT:
 * - This is a hardware-adapter reference, not a drop-in claim for every AMB82
 *   Arduino core / peripheral combination. Replace the TODO adapter functions
 *   with the camera/NN, motor, servo, LED, IMU, IR and audio APIs of your build.
 * - Physical limits live HERE in firmware. The model/phone can only request
 *   semantic actions; arbitrary PWM/GPIO/angles are never accepted.
 */

#define ROBOT_MODE_ROBOCAR
// #define ROBOT_MODE_PLUSHPET

#include <WiFi.h>

// ---------- Network configuration ----------
// For a real project, move credentials to a non-committed secrets header.
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

WiFiServer server(8080);

// ---------- Safety limits (enforced here, not in prompts) ----------
const int      MAX_SPEED_PCT        = 50;     // wheel speed cap
const uint32_t MAX_MOVE_MS          = 2000;   // single move cap
const int      MAX_TURN_DEG         = 90;     // single turn cap
const int      STOP_DISTANCE_CM     = 15;     // front obstacle -> stop
const float    MAX_TILT_DEG         = 35.0f;  // excessive tilt -> stop
const uint32_t COMM_TIMEOUT_MS      = 3000;   // no request this long while moving -> stop

// ---------- State ----------
enum Emotion { EMOTION_HAPPY, EMOTION_CURIOUS, EMOTION_THINKING, EMOTION_SLEEPY };
Emotion currentEmotion = EMOTION_HAPPY;

bool     moving        = false;
uint32_t moveDeadline  = 0;
uint32_t lastRequestMs = 0;

// ---------- Forward declarations ----------
void   sendJson(WiFiClient &client, int statusCode, const String &json);
void   sendCorsPreflight(WiFiClient &client);
String getRequestPath(const String &requestLine);
String getQueryValue(const String &path, const String &key);
String stripQuery(const String &path);

// Hardware adapters (TODO: implement for your board)
String runVision();
int    readDistanceCm();
bool   readImu(float &tiltDeg);
void   driveWheels(int leftPct, int rightPct);   // -100..100, already clamped
void   nodHead();
void   shakeHead();
void   waveHead();
void   setEmotion(Emotion e);
bool   playSound(const String &soundId);

// ---------- Safety supervisor ----------
void stopAllMotion() {
  driveWheels(0, 0);
  moving = false;
}

// Called every loop(): runs even when no HTTP request arrives.
void safetySupervisor() {
  if (!moving) return;

  int d = readDistanceCm();
  float tilt = 0;
  bool imuOk = readImu(tilt);

  if (d > 0 && d < STOP_DISTANCE_CM)               { stopAllMotion(); return; }  // obstacle
  if (imuOk && (tilt > MAX_TILT_DEG || tilt < -MAX_TILT_DEG)) { stopAllMotion(); return; } // tilt
  if (millis() - lastRequestMs > COMM_TIMEOUT_MS)  { stopAllMotion(); return; }  // comms lost
  if ((int32_t)(millis() - moveDeadline) >= 0)     { stopAllMotion(); return; }  // move finished
}

// Returns false if the request is refused locally.
bool startMove(int leftSign, int rightSign, int speedPct, uint32_t ms) {
  speedPct = constrain(speedPct, 0, MAX_SPEED_PCT);
  ms       = min(ms, MAX_MOVE_MS);

  int d = readDistanceCm();
  if (leftSign > 0 && rightSign > 0 && d > 0 && d < STOP_DISTANCE_CM) return false; // refuse forward into obstacle

  driveWheels(leftSign * speedPct, rightSign * speedPct);
  moving       = true;
  moveDeadline = millis() + ms;
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  // TODO: initialize camera + AmebaNN pipeline.
  // TODO: initialize motor driver / servos (start in stopped, centered state).
  // TODO: initialize IR distance sensor and IMU.
  // TODO: initialize LEDs, audio output and microSD.

  WiFi.begin(ssid, pass);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print("Robot IP: ");
  Serial.println(WiFi.localIP());

  server.begin();
  Serial.println("Robot Agent API listening on port 8080");
  lastRequestMs = millis();
}

void loop() {
  safetySupervisor();

  WiFiClient client = server.available();
  if (!client) return;

  client.setTimeout(1000);
  String requestLine = client.readStringUntil('\r');
  client.readStringUntil('\n');
  Serial.println(requestLine);
  lastRequestMs = millis();

  // Drain headers. This small server supports GET/OPTIONS only.
  while (client.connected()) {
    String line = client.readStringUntil('\n');
    if (line == "\r" || line.length() == 0) break;
  }

  if (requestLine.startsWith("OPTIONS ")) {
    sendCorsPreflight(client);
    client.stop();
    return;
  }
  if (!requestLine.startsWith("GET ")) {
    sendJson(client, 405, "{\"ok\":false,\"error\":\"method_not_allowed\"}");
    client.stop();
    return;
  }

  String full = getRequestPath(requestLine);
  String path = stripQuery(full);

  // ----- common endpoints -----
  if (path == "/status") {
    int d = readDistanceCm();
    float tilt = 0; bool imuOk = readImu(tilt);
    String body = "{\"ok\":true,\"mode\":\"";
#if defined(ROBOT_MODE_ROBOCAR)
    body += "robocar";
#else
    body += "plushpet";
#endif
    body += "\",\"moving\":" + String(moving ? "true" : "false");
    body += ",\"distance_cm\":" + String(d);
    body += ",\"tilt_deg\":" + String(imuOk ? tilt : 0.0f);
    body += "}";
    sendJson(client, 200, body);
  }
  else if (path == "/look") {
    sendJson(client, 200, runVision());
  }
  else if (path == "/stop") {
    stopAllMotion();
    sendJson(client, 200, "{\"ok\":true,\"action\":\"stop\"}");
  }
  else if (path.startsWith("/play/")) {
    String soundId = path.substring(6);
    if (playSound(soundId)) {
      sendJson(client, 200, "{\"ok\":true,\"action\":\"play\",\"sound\":\"" + soundId + "\"}");
    } else {
      sendJson(client, 400, "{\"ok\":false,\"error\":\"unknown_sound\"}");
    }
  }

#if defined(ROBOT_MODE_ROBOCAR)
  // ----- RoboCar endpoints -----
  else if (path == "/distance") {
    sendJson(client, 200, "{\"ok\":true,\"distance_cm\":" + String(readDistanceCm()) + "}");
  }
  else if (path == "/move/forward" || path == "/move/backward") {
    int speed = getQueryValue(full, "speed").toInt();
    int ms    = getQueryValue(full, "ms").toInt();
    bool fwd  = (path == "/move/forward");
    int sign  = fwd ? 1 : -1;
    if (startMove(sign, sign, speed, (uint32_t)max(ms, 0))) {
      sendJson(client, 200, "{\"ok\":true,\"action\":\"move\"}");
    } else {
      sendJson(client, 200, "{\"ok\":false,\"error\":\"refused_obstacle_ahead\"}");
    }
  }
  else if (path == "/turn/left" || path == "/turn/right") {
    int deg = constrain(getQueryValue(full, "deg").toInt(), 0, MAX_TURN_DEG);
    // TODO: calibrate ms-per-degree for your chassis (or close the loop with the IMU gyro).
    uint32_t ms = (uint32_t)deg * 8;
    bool left = (path == "/turn/left");
    startMove(left ? -1 : 1, left ? 1 : -1, 30, ms);
    sendJson(client, 200, "{\"ok\":true,\"action\":\"turn\"}");
  }
#else
  // ----- Plush Pet endpoints -----
  else if (path == "/nod")   { nodHead();   sendJson(client, 200, "{\"ok\":true,\"action\":\"nod\"}"); }
  else if (path == "/shake") { shakeHead(); sendJson(client, 200, "{\"ok\":true,\"action\":\"shake\"}"); }
  else if (path == "/wave")  { waveHead();  sendJson(client, 200, "{\"ok\":true,\"action\":\"wave\"}"); }
  else if (path == "/emotion/happy")    { setEmotion(EMOTION_HAPPY);    sendJson(client, 200, "{\"ok\":true,\"emotion\":\"happy\"}"); }
  else if (path == "/emotion/curious")  { setEmotion(EMOTION_CURIOUS);  sendJson(client, 200, "{\"ok\":true,\"emotion\":\"curious\"}"); }
  else if (path == "/emotion/thinking") { setEmotion(EMOTION_THINKING); sendJson(client, 200, "{\"ok\":true,\"emotion\":\"thinking\"}"); }
  else if (path == "/emotion/sleepy")   { setEmotion(EMOTION_SLEEPY);   sendJson(client, 200, "{\"ok\":true,\"emotion\":\"sleepy\"}"); }
#endif

  else {
    sendJson(client, 404, "{\"ok\":false,\"error\":\"unknown_command\"}");
  }

  delay(1);
  client.stop();
}

// ---------------------------------------------------------------------------
// HTTP helpers
// ---------------------------------------------------------------------------
String getRequestPath(const String &requestLine) {
  int firstSpace  = requestLine.indexOf(' ');
  int secondSpace = requestLine.indexOf(' ', firstSpace + 1);
  if (firstSpace < 0 || secondSpace < 0) return "/";
  return requestLine.substring(firstSpace + 1, secondSpace);
}

String stripQuery(const String &path) {
  int q = path.indexOf('?');
  return q < 0 ? path : path.substring(0, q);
}

String getQueryValue(const String &path, const String &key) {
  int q = path.indexOf('?');
  if (q < 0) return "";
  String qs = path.substring(q + 1);
  String needle = key + "=";
  int start = 0;
  while (start < (int)qs.length()) {
    int amp = qs.indexOf('&', start);
    if (amp < 0) amp = qs.length();
    String pair = qs.substring(start, amp);
    if (pair.startsWith(needle)) return pair.substring(needle.length());
    start = amp + 1;
  }
  return "";
}

void sendJson(WiFiClient &client, int statusCode, const String &json) {
  const char *statusText = "OK";
  if (statusCode == 400) statusText = "Bad Request";
  else if (statusCode == 404) statusText = "Not Found";
  else if (statusCode == 405) statusText = "Method Not Allowed";

  client.print("HTTP/1.1 ");
  client.print(statusCode);
  client.print(' ');
  client.println(statusText);
  client.println("Content-Type: application/json; charset=utf-8");
  client.println("Access-Control-Allow-Origin: *");
  client.println("Cache-Control: no-store");
  client.println("Connection: close");
  client.print("Content-Length: ");
  client.println(json.length());
  client.println();
  client.print(json);
}

void sendCorsPreflight(WiFiClient &client) {
  client.println("HTTP/1.1 204 No Content");
  client.println("Access-Control-Allow-Origin: *");
  client.println("Access-Control-Allow-Methods: GET, OPTIONS");
  client.println("Access-Control-Allow-Headers: Content-Type");
  client.println("Access-Control-Max-Age: 600");
  client.println("Connection: close");
  client.println();
}

// ---------------------------------------------------------------------------
// Hardware adapters  (TODO: replace with real implementations)
// ---------------------------------------------------------------------------
String runVision() {
  // TODO: AMB82 camera + AmebaNN inference. Keep the result compact;
  // do not stream continuous images to the agent.
  return "{\"ok\":true,\"objects\":[{\"label\":\"person\",\"confidence\":0.94}]}";
}

int readDistanceCm() {
  // TODO: read the IR distance sensor. Return -1 if unavailable.
  return -1;
}

bool readImu(float &tiltDeg) {
  // TODO: read IMU, compute tilt from accelerometer. Return false if unavailable.
  tiltDeg = 0;
  return false;
}

void driveWheels(int leftPct, int rightPct) {
  // TODO: write PWM to the motor driver. Inputs are already clamped by the caller.
}

void nodHead()   { /* TODO: short bounded servo trajectory: center -> small down -> center */ }
void shakeHead() { /* TODO: center -> small left -> small right -> center */ }
void waveHead()  { /* TODO: gentle bounded ear/head gesture */ }

void setEmotion(Emotion e) {
  currentEmotion = e;
  // TODO: map emotion to LED pattern + OPTIONAL bounded gesture.
}

bool playSound(const String &soundId) {
  // Strict whitelist prevents path traversal or arbitrary file selection.
  // Files live on the microSD card, e.g. /audio/hello.mp3
  if (soundId == "hello" || soundId == "giggle" || soundId == "goodbye" ||
      soundId == "wow"   || soundId == "thinking" || soundId == "yes" || soundId == "no") {
    // TODO: play /audio/<soundId>.mp3 from microSD.
    return true;
  }
  return false;
}
