
#include <M5Unified.h>
#include <esp_arduino_version.h>
#include <math.h>

// ==========================================
// BOOPBOT V7
// M5Stack Basic / Core ESP32
// Face + Touch + Sound + Dual Servos
// ==========================================

#define SCREEN_W 320
#define SCREEN_H 240
#define TOUCH_PIN 26
#define TILT_SERVO_PIN 5
#define PAN_SERVO_PIN 17

LGFX_Sprite canvas(&M5.Display);

const uint16_t BG_COLOR = TFT_BLACK;
const uint16_t EYE_COLOR = 0x673F;

const int LEFT_X = 65;
const int RIGHT_X = 183;
const int EYE_W = 72;

// ==========================================
// PERSONALITY SETTINGS
// ==========================================

const int PETS_TO_ANNOY = 5;

const unsigned long PET_WINDOW = 10000;
const unsigned long ANNOY_DURATION = 3000;
const unsigned long HAPPY_HOLD = 1500;
const unsigned long SLEEP_AFTER = 60000;
const unsigned long WAKE_DURATION = 1200;
const unsigned long DEBOUNCE_MS = 35;

const unsigned long RANDOM_MIN = 15000;
const unsigned long RANDOM_MAX = 30000;

const unsigned long CURIOUS_TIME = 2200;
const unsigned long SURPRISE_TIME = 1100;
const unsigned long PLAYFUL_TIME = 1800;

// Sound volume
const int SPEAKER_VOLUME = 150;
const int SURPRISE_VOLUME = 55;

// ==========================================
// SERVO SETTINGS
// ==========================================

const int PWM_FREQ = 50;
const int PWM_BITS = 14;
const int PAN_CHANNEL = 0;
const int TILT_CHANNEL = 1;
const int SERVO_MIN_US = 1000;
const int SERVO_MAX_US = 2000;

// Calibrate these separately if the head does not face forward.
const float PAN_REST = 90.0f;
const float TILT_REST = 90.0f;
// Wider idle scan. Reduce these if the bracket or wiring restricts motion.
const float PAN_TRAVEL = 30.0f;
const float TILT_TRAVEL = 20.0f;
// Keep emotional gestures within the previously tested range.
const float PAN_GESTURE = 10.0f;
const float TILT_GESTURE = 10.0f;
const float PAN_GAZE_SIGN = 1.0f; // Reverse if eyes glance opposite the pan direction.
const float TILT_UP_SIGN = 1.0f; // Set to -1 if upward motion is reversed.
const float NOD_PERIOD_MS = 850.0f;
const float SERVO_SMOOTH_MS = 140.0f;
const unsigned long SERVO_UPDATE_MS = 20;
const unsigned long IDLE_WAIT_MIN = 12000;
const unsigned long IDLE_WAIT_MAX = 25000;

bool idleNodding = false;
unsigned long idleNodStart = 0;
unsigned long idleWaitStart = 0;
unsigned long idleWaitDuration = 6000;
unsigned long idleTravelTime = 800;
unsigned long idleHoldTime = 500;
float idlePanOffset = 0;
float idleTiltOffset = 0;
int lastIdlePattern = -1;
int idleStopsRemaining = 0;
float idleFromPan = 0, idleFromTilt = 0;
float idleFromGaze = 0, idleLookGaze = 0;
bool idleReturning = false;
const unsigned long EYE_LEAD_MS = 220;
float panAngle = PAN_REST;
float tiltAngle = TILT_REST;
unsigned long lastServoUpdate = 0;
unsigned long lastServoMotion = 0;
unsigned long nodStart = 0;
bool panReady = false;
bool tiltReady = false;
bool servoReady = false;

// ==========================================
// ROBOT STATES
// ==========================================

enum Mood {
  IDLE,
  HAPPY,
  ANNOYED,
  SLEEPING,
  WAKING,
  CURIOUS,
  SURPRISED,
  PLAYFUL
};

Mood mood = IDLE;

// Expression weights
float happyMix = 0;
float angryMix = 0;
float sleepMix = 0;
float curiousMix = 0;
float surpriseMix = 0;
float playfulMix = 0; 

// Eye movement
float gazeX = 0;
float targetGazeX = 0;
float eyeOpen = 1;
float targetOpen = 1;

// Timers
unsigned long lastFrame = 0;
unsigned long lastInteraction = 0;
unsigned long lastTouch = 0;

unsigned long annoyedUntil = 0;
unsigned long wakeStartedAt = 0;
unsigned long moodStartedAt = 0;
unsigned long nextRandomEvent = 0;

unsigned long nextBlink = 0;
unsigned long blinkUntil = 0;
unsigned long nextLook = 0;

// Touch detection
bool rawTouch = false;
bool stableTouch = false;
unsigned long rawChangedAt = 0;

// Pet counter
unsigned long petTimes[8];
int petCount = 0;

// ==========================================
// MATH HELPERS
// ==========================================

float clamp01(float v) {
  return constrain(v, 0.0f, 1.0f);
}

float ease(float v) {
  v = clamp01(v);
  return v * v * (3.0f - 2.0f * v);
}

// Quintic easing: zero velocity and acceleration at both endpoints.
float smoothScan(float v) {
  v = clamp01(v);
  return v * v * v * (10.0f + v * (-15.0f + 6.0f * v));
}

float approach(
  float current,
  float target,
  float dt,
  float duration
) {
  float a = 1.0f - expf(-dt / duration);

  return current + (target - current) * a;
}

// ==========================================
// SERVO PWM CONTROL
// ==========================================

void servoWrite(int pin, int channel, float angle) {
  angle = constrain(angle, 0.0f, 180.0f);
  float pulse = SERVO_MIN_US + (angle / 180.0f) *
                (SERVO_MAX_US - SERVO_MIN_US);
  uint32_t duty = (uint32_t)(pulse * ((1UL << PWM_BITS) - 1) / 20000.0f);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(channel, duty);
#endif
}

void setupServo() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  panReady = ledcAttach(PAN_SERVO_PIN, PWM_FREQ, PWM_BITS);
  tiltReady = ledcAttach(TILT_SERVO_PIN, PWM_FREQ, PWM_BITS);
#else
  panReady = ledcSetup(PAN_CHANNEL, PWM_FREQ, PWM_BITS) > 0;
  tiltReady = ledcSetup(TILT_CHANNEL, PWM_FREQ, PWM_BITS) > 0;
  if (panReady) ledcAttachPin(PAN_SERVO_PIN, PAN_CHANNEL);
  if (tiltReady) ledcAttachPin(TILT_SERVO_PIN, TILT_CHANNEL);
#endif
  servoReady = panReady && tiltReady;
  if (panReady) servoWrite(PAN_SERVO_PIN, PAN_CHANNEL, PAN_REST);
  if (tiltReady) servoWrite(TILT_SERVO_PIN, TILT_CHANNEL, TILT_REST);
  if (!panReady) Serial.println("PAN PWM failed (GPIO17)");
  if (!tiltReady) Serial.println("TILT PWM failed (GPIO5)");
  lastServoUpdate = lastServoMotion = millis();
}

// ==========================================
// SERVO ANIMATION
// ==========================================

// Choose a new point to observe, starting from the current pose.
void chooseIdleLook(unsigned long now, bool returning) {
  idleFromPan = panAngle - PAN_REST;
  idleFromTilt = tiltAngle - TILT_REST;
  idleFromGaze = gazeX;
  idleReturning = returning;
  idlePanOffset = 0;
  idleTiltOffset = 0;
  idleLookGaze = 0;
  if (!returning) {
    int pattern;
    do { pattern = random(0, 6); } while (pattern == lastIdlePattern);
    lastIdlePattern = pattern;
    float p = PAN_TRAVEL * random(65, 101) / 100.0f;
    float t = TILT_TRAVEL * random(55, 101) / 100.0f;
    switch (pattern) {
      case 0: idlePanOffset = -p; break;
      case 1: idlePanOffset = p; break;
      case 2: idleTiltOffset = t; break;
      case 3: idleTiltOffset = -t; break;
      case 4: idlePanOffset = -p; idleTiltOffset = random(0, 2) ? t : -t; break;
      case 5: idlePanOffset = p; idleTiltOffset = random(0, 2) ? t : -t; break;
    }
    idleLookGaze = PAN_GAZE_SIGN * idlePanOffset / max(1.0f, PAN_TRAVEL);
  }
  idleTiltOffset *= TILT_UP_SIGN;
  // Allow extra time for longer moves, especially side-to-side scans.
  float distance = max(fabsf(idlePanOffset - idleFromPan),
                       fabsf(idleTiltOffset - idleFromTilt));
  idleTravelTime = (unsigned long)(900.0f + distance * 28.0f) + random(100, 401);
  idleHoldTime = returning ? 450 : random(1000, 2201);
  idleNodStart = now;
}

void startIdleMotion(unsigned long now) {
  idleNodding = true;
  idleStopsRemaining = random(2, 4); // Observe two or three points.
  chooseIdleLook(now, false);
}

void updateServo(unsigned long now) {
  if (!panReady && !tiltReady) return;
  if (now - lastServoUpdate < SERVO_UPDATE_MS) return;
  lastServoUpdate = now;
  float dt = constrain((float)(now - lastServoMotion), 0.0f, 50.0f);
  lastServoMotion = now;
  float panTarget = PAN_REST;
  float tiltTarget = TILT_REST;
  float elapsedMood = (int32_t)(now - moodStartedAt) < 0 ? 0.0f : (float)(now - moodStartedAt);

  if (mood == IDLE && !stableTouch) {
    if (!idleNodding && now - idleWaitStart >= idleWaitDuration) {
      startIdleMotion(now);
    }
    if (idleNodding) {
      unsigned long elapsed = now - idleNodStart;
      unsigned long headElapsed = elapsed > EYE_LEAD_MS ? elapsed - EYE_LEAD_MS : 0;
      float mix = smoothScan((float)headElapsed / idleTravelTime);
      panTarget += idleFromPan + (idlePanOffset - idleFromPan) * mix;
      tiltTarget += idleFromTilt + (idleTiltOffset - idleFromTilt) * mix;
      // Eyes lead, then settle closer to center as the head catches up.
      float eyeMix = ease((float)elapsed / EYE_LEAD_MS);
      targetGazeX = (idleFromGaze + (idleLookGaze - idleFromGaze) * eyeMix) * (1.0f - 0.65f * mix);
      if (headElapsed >= idleTravelTime + idleHoldTime) {
        if (idleReturning) {
          idleNodding = false;
          idleWaitStart = now;
          idleWaitDuration = random(IDLE_WAIT_MIN, IDLE_WAIT_MAX + 1);
          targetGazeX = 0;
          nextLook = now + 1500;
        } else {
          --idleStopsRemaining;
          chooseIdleLook(now, idleStopsRemaining == 0);
        }
      }
    }
  } else {
    idleNodding = false;
    idleWaitStart = now;
    switch (mood) {
      case HAPPY:
        tiltTarget += TILT_UP_SIGN * TILT_GESTURE * sinf(elapsedMood * 2.0f * PI / NOD_PERIOD_MS);
        break;
      case ANNOYED:
        // Brief head shake, then rest even if annoyance continues.
        if (elapsedMood < 1200) {
          panTarget += PAN_GESTURE * sinf(elapsedMood * 2.0f * PI / 600.0f);
        }
        break;
      case CURIOUS:
        panTarget += PAN_GESTURE * 0.8f * targetGazeX;
        tiltTarget += TILT_UP_SIGN * TILT_GESTURE * 0.5f;
        break;
      case SURPRISED:
        tiltTarget += TILT_UP_SIGN * TILT_GESTURE * sinf(PI * clamp01(elapsedMood / SURPRISE_TIME));
        break;
      case PLAYFUL:
        panTarget += PAN_GESTURE * 0.6f * sinf(elapsedMood * 2.0f * PI / 900.0f);
        tiltTarget += TILT_UP_SIGN * TILT_GESTURE * 0.5f * sinf(elapsedMood * 2.0f * PI / 900.0f);
        break;
      default: break; // Sleeping and waking: rest.
    }
  }
  panTarget = constrain(panTarget, max(0.0f, PAN_REST - PAN_TRAVEL), min(180.0f, PAN_REST + PAN_TRAVEL));
  tiltTarget = constrain(tiltTarget, max(0.0f, TILT_REST - TILT_TRAVEL), min(180.0f, TILT_REST + TILT_TRAVEL));
  panAngle = approach(panAngle, panTarget, dt, SERVO_SMOOTH_MS);
  tiltAngle = approach(tiltAngle, tiltTarget, dt, SERVO_SMOOTH_MS);
  if (fabsf(panAngle - panTarget) < 0.1f) panAngle = panTarget;
  if (fabsf(tiltAngle - tiltTarget) < 0.1f) tiltAngle = tiltTarget;
  if (panReady) servoWrite(PAN_SERVO_PIN, PAN_CHANNEL, panAngle);
  if (tiltReady) servoWrite(TILT_SERVO_PIN, TILT_CHANNEL, tiltAngle);
}

// ==========================================
// SOUND ENGINE
// ==========================================

bool soundActive = false;

int soundType = 0;
int soundIndex = 0;

unsigned long soundStart = 0;

// Happy giggle
const int giggleFreq[] = {
  950, 1250, 1080, 1400, 1650
};

const int giggleAt[] = {
  0, 115, 230, 315, 415
};

const int giggleLen[] = {
  75, 75, 60, 65, 115
};

// Angry complaint
const int angryFreq[] = {
  1100, 850, 1200, 900, 700, 1000
};

const int angryAt[] = {
  0, 85, 160, 245, 335, 420
};

const int angryLen[] = {
  70, 65, 70, 75, 70, 125
};

// Curious chirp
const int curiousFreq[] = {
  780, 980, 1180
};

const int curiousAt[] = {
  0, 110, 230
};

const int curiousLen[] = {
  80, 85, 150
};

// Surprise chirp
const int surpriseFreq[] = {
  1200, 1700, 2100
};

const int surpriseAt[] = {
  0, 90, 180
};

const int surpriseLen[] = {
  75, 75, 170
};

void startSound(int type) {

  soundType = type;
  soundIndex = 0;
  soundStart = millis();
  soundActive = true;

  // Quiet surprise sound
  if (type == 3) {
    M5.Speaker.setVolume(SURPRISE_VOLUME);
  }

  else {
    M5.Speaker.setVolume(SPEAKER_VOLUME);
  }
}

void updateSound(unsigned long now) {

  if (!soundActive) return;

  const int *freq;
  const int *at;
  const int *len;

  int count;

  switch (soundType) {

    case 0:
      freq = giggleFreq;
      at = giggleAt;
      len = giggleLen;
      count = 5;
      break;

    case 1:
      freq = angryFreq;
      at = angryAt;
      len = angryLen;
      count = 6;
      break;

    case 2:
      freq = curiousFreq;
      at = curiousAt;
      len = curiousLen;
      count = 3;
      break;

    default:
      freq = surpriseFreq;
      at = surpriseAt;
      len = surpriseLen;
      count = 3;
      break;
  }

  // Avoid unsigned timer underflow
  if ((int32_t)(now - soundStart) < 0) {
    return;
  }

  unsigned long elapsed = now - soundStart;

  while (soundIndex < count &&
         elapsed >=
         (unsigned long)at[soundIndex]) {

    M5.Speaker.tone(
      freq[soundIndex],
      len[soundIndex]
    );

    soundIndex++;
  }

  if (soundIndex >= count &&
      elapsed >
      (unsigned long)(
        at[count - 1] +
        len[count - 1] + 50
      )) {

    soundActive = false;
  }
}

// ==========================================
// RANDOM PERSONALITY SCHEDULER
// ==========================================

void scheduleRandom(unsigned long now) {

  nextRandomEvent =
    now + random(RANDOM_MIN, RANDOM_MAX);
}

// ==========================================
// MOOD MANAGEMENT
// ==========================================

void setMood(Mood newMood) {

  if (mood == newMood) return;

  mood = newMood;
  moodStartedAt = millis();

  if (mood == HAPPY) {

    nodStart = millis();
    startSound(0);
  }

  else if (mood == ANNOYED) {
    startSound(1);
  }

  else if (mood == CURIOUS) {

    targetGazeX =
      random(0, 2) == 0 ? -1.0f : 1.0f;

    startSound(2);
  }

  else if (mood == SURPRISED) {
    startSound(3);
  }

  else if (mood == PLAYFUL) {
    startSound(2);
  }

  if (mood == IDLE) {

    scheduleRandom(millis());

    idleWaitStart = millis();

    idleWaitDuration =
      random(IDLE_WAIT_MIN, IDLE_WAIT_MAX + 1);
  }
}

// ==========================================
// PETTING DETECTION
// ==========================================

void registerPet(unsigned long now) {

  lastTouch = now;
  lastInteraction = now;

  // First touch during sleep:
  // wake up only
  if (mood == SLEEPING) {

    petCount = 0;
    wakeStartedAt = now;

    setMood(WAKING);

    return;
  }

  if (mood == WAKING) {
    return;
  }

  // More touches extend annoyance
  if (mood == ANNOYED) {

    annoyedUntil = now + ANNOY_DURATION;
    return;
  }

  // Remove old pet timestamps
  int kept = 0;

  for (int i = 0; i < petCount; i++) {

    if (now - petTimes[i] <= PET_WINDOW) {
      petTimes[kept++] = petTimes[i];
    }
  }

  petCount = kept;

  if (petCount < 8) {
    petTimes[petCount++] = now;
  }

  // Five quick touches = annoyed
  if (petCount >= PETS_TO_ANNOY) {

    petCount = 0;
    annoyedUntil = now + ANNOY_DURATION;

    setMood(ANNOYED);
  }

  else {
    setMood(HAPPY);
  }
}

// ==========================================
// TOUCH SENSOR
// ==========================================

void updateTouch(unsigned long now) {

  bool reading =
    digitalRead(TOUCH_PIN) == HIGH;

  if (reading != rawTouch) {

    rawTouch = reading;
    rawChangedAt = now;
  }

  if (now - rawChangedAt >= DEBOUNCE_MS &&
      stableTouch != rawTouch) {

    stableTouch = rawTouch;

    if (stableTouch) {
      registerPet(now);
    }
  }

  if (stableTouch) {

    lastInteraction = now;

    if (mood == HAPPY) {
      lastTouch = now;
    }

    if (mood == ANNOYED) {
      annoyedUntil = now + ANNOY_DURATION;
    }
  }
}

// ==========================================
// RANDOM BEHAVIOR
// ==========================================

void updateRandomBehavior(unsigned long now) {

  if (mood != IDLE || stableTouch) return;

  // Let idle head movement finish
  if (idleNodding) return;

  if (now - lastInteraction < 6000) return;

  if ((int32_t)(now - nextRandomEvent) < 0) {
    return;
  }

  int event = random(0, 3);

  if (event == 0) {
    setMood(CURIOUS);
  }

  else if (event == 1) {
    setMood(SURPRISED);
  }

  else {
    setMood(PLAYFUL);
  }
}

// ==========================================
// STATE MACHINE
// ==========================================

void updateMood(unsigned long now) {

  if (mood == WAKING) {

    if (now - wakeStartedAt >= WAKE_DURATION) {
      setMood(IDLE);
    }

    return;
  }

  if (mood == ANNOYED) {

    if ((int32_t)(now - annoyedUntil) >= 0) {
      setMood(IDLE);
    }

    return;
  }

  if (stableTouch) return;

  // Sleep after 60 seconds
  if (now - lastInteraction >= SLEEP_AFTER) {

    setMood(SLEEPING);
    return;
  }

  if (mood == HAPPY &&
      now - lastTouch >= HAPPY_HOLD) {

    setMood(IDLE);
  }

  else if (mood == CURIOUS &&
           now - moodStartedAt >= CURIOUS_TIME) {

    setMood(IDLE);
  }

  else if (mood == SURPRISED &&
           now - moodStartedAt >= SURPRISE_TIME) {

    setMood(IDLE);
  }

  else if (mood == PLAYFUL &&
           now - moodStartedAt >= PLAYFUL_TIME) {

    setMood(IDLE);
  }
}

// ==========================================
// FACE ANIMATION UPDATE
// ==========================================

void updateAnimation(
  float dt,
  unsigned long now
) {

  happyMix = approach(
    happyMix,
    mood == HAPPY ? 1.0f : 0.0f,
    dt, 135
  );

  angryMix = approach(
    angryMix,
    mood == ANNOYED ? 1.0f : 0.0f,
    dt, 155
  );

  sleepMix = approach(
    sleepMix,
    mood == SLEEPING ? 1.0f : 0.0f,
    dt, 320
  );

  curiousMix = approach(
    curiousMix,
    mood == CURIOUS ? 1.0f : 0.0f,
    dt, 230
  );

  surpriseMix = approach(
    surpriseMix,
    mood == SURPRISED ? 1.0f : 0.0f,
    dt, 110
  );

  playfulMix = approach(
    playfulMix,
    mood == PLAYFUL ? 1.0f : 0.0f,
    dt, 180
  );

  // Random eye direction
  if ((int32_t)(now - nextLook) >= 0) {

    if (mood != CURIOUS && !(mood == IDLE && idleNodding)) {

      targetGazeX =
        random(-10, 11) / 10.0f;
    }

    nextLook = now + random(1400, 3500);
  }

  gazeX = approach(
    gazeX,
    targetGazeX,
    dt,
    (mood == IDLE && idleNodding) ? 85 : 210
  );

  // Automatic blinking
  if ((int32_t)(now - nextBlink) >= 0) {

    blinkUntil = now + 170;

    nextBlink =
      now + random(2500, 5500);
  }

  targetOpen =
    (int32_t)(now - blinkUntil) < 0
      ? 0.04f : 1.0f;

  if (mood == SURPRISED) {
    targetOpen = 1.0f;
  }

  eyeOpen = approach(
    eyeOpen,
    targetOpen,
    dt,
    45
  );
}

// ==========================================
// DRAW EYES
// ==========================================

void drawEye(
  int startX,
  bool rightEye,
  float time
) {

  float happy = ease(happyMix);
  float angry = ease(angryMix);
  float sleepy = ease(sleepMix);
  float curious = ease(curiousMix);
  float surprise = ease(surpriseMix);
  float playful = ease(playfulMix);

  float total =
    happy + angry + sleepy +
    curious + surprise + playful;

  if (total > 1.0f) {

    happy /= total;
    angry /= total;
    sleepy /= total;
    curious /= total;
    surprise /= total;
    playful /= total;

    total = 1.0f;
  }

  float idle = 1.0f - total;

  int gazeOffset =
    (int)(gazeX * 18 * (idle + curious));

  int bob =
    (int)(2 * sinf(time * 1.4f));

  int wiggle =
    (int)(playful * 7 * sinf(time * 13));

  int x0 = startX + gazeOffset + wiggle;

  int playfulBob =
    (int)(playful * 5 * sinf(time * 11));

  for (int i = 0; i < EYE_W; i++) {

    float t =
      (float)i / (EYE_W - 1);

    // Rounded eye geometry
    float edge = fminf(
      t * EYE_W,
      (1.0f - t) * EYE_W
    );

    float inset = 0;

    if (edge < 24) {

      float d = 24 - edge;

      inset = 24 - sqrtf(
        fmaxf(0.0f, 576 - d * d)
      );
    }

    // IDLE
    float idleHeight = 104 * eyeOpen;

    float idleTop =
      120 - idleHeight / 2 + inset;

    float idleBottom =
      120 + idleHeight / 2 - inset;

    if (idleBottom < idleTop) {

      idleTop = 118;
      idleBottom = 122;
    }

    float idleCenter =
      (idleTop + idleBottom) / 2;

    float idleThickness =
      fmaxf(3, idleBottom - idleTop);

    // HAPPY
    float happyCenter =
      145 - 35 * sinf(t * PI);

    // ANGRY
    float innerT =
      rightEye ? 1.0f - t : t;

    float angryTop =
      101 + 24 * innerT;

    float angryBottom =
      159 - 5 * sinf(t * PI);

    float angryCenter =
      (angryTop + angryBottom) / 2;

    float angryThickness =
      angryBottom - angryTop;

    // SLEEPING
    float sleepCenter =
      146 + 5 * sinf(t * PI);

    // CURIOUS
    float curiousCenter = 120;
    float curiousThickness = 82;

    // SURPRISED
    float surpriseCenter = 120;

    float surpriseThickness =
      fmaxf(3, 128 - inset * 2);

    // PLAYFUL
    float winkWave =
      sinf(time * 5.5f);

    bool winkThisEye =
      rightEye ? winkWave > 0 : winkWave < 0;

    float playfulThickness =
      winkThisEye ? 7 : 96;

    float playfulCenter = 120;

    // Smoothly combine expressions
    float center =
        idle * idleCenter
      + happy * happyCenter
      + angry * angryCenter
      + sleepy * sleepCenter
      + curious * curiousCenter
      + surprise * surpriseCenter
      + playful * playfulCenter;

    float thickness =
        idle * idleThickness
      + happy * 12
      + angry * angryThickness
      + sleepy * 6
      + curious * curiousThickness
      + surprise * surpriseThickness
      + playful * playfulThickness;

    center += bob + playfulBob;

    int top =
      (int)(center - thickness / 2);

    int h = max(2, (int)thickness);

    // Solid cyan eyes, no black pupils
    canvas.fillRect(
      x0 + i,
      top,
      1,
      h,
      EYE_COLOR
    );
  }
}
// ==========================================
// ANGRY EYEBROWS
// ==========================================

void drawAngryBrows() {

  float strength = ease(angryMix);

  if (strength < 0.05f) return;

  int thickness =
    max(1, (int)(8 * strength));

  for (int i = 0; i <= EYE_W; i += 2) {

    float t =
      (float)i / EYE_W;

    canvas.fillCircle(
      LEFT_X + i,
      61 + (int)(29 * t),
      thickness,
      EYE_COLOR
    );

    canvas.fillCircle(
      RIGHT_X + i,
      90 - (int)(29 * t),
      thickness,
      EYE_COLOR
    );
  }
}

// ==========================================
// CURIOUS EYEBROW
// ==========================================

void drawCuriousBrow() {

  float strength = ease(curiousMix);

  if (strength < 0.05f) return;

  int thickness =
    max(1, (int)(4 * strength));

  for (int i = 0; i <= 60; i += 2) {

    float t = i / 60.0f;

    canvas.fillCircle(
      190 + i,
      54 - (int)(7 * sinf(t * PI)),
      thickness,
      EYE_COLOR
    );
  }
}

// ==========================================
// RENDER FACE
// ==========================================

void drawFace(unsigned long now) {

  canvas.fillSprite(BG_COLOR);

  float time = now / 1000.0f;

  drawEye(LEFT_X, false, time);
  drawEye(RIGHT_X, true, time);

  drawAngryBrows();
  drawCuriousBrow();

  // Floating sleeping Zz
  if (sleepMix > 0.8f) {

    canvas.setTextColor(
      EYE_COLOR,
      BG_COLOR
    );

    canvas.setTextSize(2);

    int floatY =
      (int)(4 * sinf(time * 1.6f));

    canvas.drawString(
      "z",
      263,
      57 + floatY
    );

    canvas.drawString(
      "Z",
      281,
      37 + floatY
    );
  }

  canvas.pushSprite(0, 0);
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  auto cfg = M5.config();

  cfg.internal_spk = true;

  M5.begin(cfg);

  Serial.begin(115200);

  // Display
  M5.Display.setRotation(0);
  M5.Display.setBrightness(180);

  // Speaker
  M5.Speaker.setVolume(SPEAKER_VOLUME);

  // Touch sensor
  pinMode(TOUCH_PIN, INPUT);

  // Create display buffer
  canvas.setColorDepth(8);

  if (!canvas.createSprite(
        SCREEN_W,
        SCREEN_H)) {

    M5.Display.println("Sprite error");

    while (true) {
      delay(1000);
    }
  }

  randomSeed(micros());

  rawTouch =
    digitalRead(TOUCH_PIN) == HIGH;

  stableTouch = rawTouch;

  lastFrame = millis();
  lastInteraction = millis();
  lastTouch = millis();

  nextBlink = millis() + 2000;
  nextLook = millis() + 1200;

  scheduleRandom(millis());

  // Initialize servo
  setupServo();

  if (!servoReady) {
    Serial.println("Servo PWM initialization failed");
  }

  // Initialize random idle movement
  idleWaitStart = millis();

  idleWaitDuration =
    random(IDLE_WAIT_MIN, IDLE_WAIT_MAX);

  Serial.println("BoopBot V7 ready!");
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  M5.update();

  unsigned long now = millis();

  float dt =
    (float)(now - lastFrame);

  lastFrame = now;

  dt = constrain(dt, 0.0f, 50.0f);

  updateTouch(now);
  updateMood(now);
  updateRandomBehavior(now);

  now = millis();
  updateServo(now);
  updateAnimation(dt, now);
  updateSound(now);
  drawFace(now);

  delay(10);
}