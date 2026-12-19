
#include <DHT.h>

// ==================================================
// 1. PIN DEFINITIONS
// ==================================================

const int DHT_PIN = 2;           // DHT11 DATA -> D2
const int MOISTURE_PIN = A0;     // Soil Sensor AOUT -> A0
const int RELAY_PIN = 7;         // Relay IN -> D7

#define DHTTYPE DHT11

DHT dht(DHT_PIN, DHTTYPE);


// ==================================================
// 2. RELAY CONFIGURATION
// ==================================================

// Active LOW relay: LOW = ON, HIGH = OFF
// Change to false for an Active HIGH relay.

const bool RELAY_ACTIVE_LOW = true;


// ==================================================
// 3. SOIL MOISTURE CALIBRATION
// ==================================================

int dryRaw = 820;
int wetRaw = 360;

// Pump starts below 30% moisture.
// Pump stops at or above 50% moisture.

const int MOISTURE_ON_THRESHOLD = 30;
const int MOISTURE_OFF_THRESHOLD = 50;


// ==================================================
// 4. TEMPERATURE CONTROL
// ==================================================

// -1.0 disables temperature restriction.
// Example: 38.0 blocks watering at 38°C or above.

const float MAX_AMBIENT_TEMP_C = -1.0;


// ==================================================
// 5. SAFETY TIMERS
// ==================================================

const unsigned long SENSOR_INTERVAL_MS = 2000UL;

const unsigned long MAX_PUMP_RUNTIME_MS = 15000UL;

const unsigned long PUMP_COOLDOWN_MS = 30000UL;


// ==================================================
// 6. GLOBAL VARIABLES
// ==================================================

bool pumpOn = false;

unsigned long lastSensorReadMs = 0;
unsigned long pumpStartMs = 0;
unsigned long pumpStopMs = 0;


// ==================================================
// 7. PUMP CONTROL FUNCTION
// ==================================================

void setPumpState(bool turnOn) {

  pumpOn = turnOn;

  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, turnOn ? LOW : HIGH);
  }
  else {
    digitalWrite(RELAY_PIN, turnOn ? HIGH : LOW);
  }

  if (turnOn) {
    pumpStartMs = millis();
    Serial.println(F("Pump turned ON"));
  }
  else {
    pumpStopMs = millis();
    Serial.println(F("Pump turned OFF"));
  }
}


// ==================================================
// 8. SOIL MOISTURE READING FUNCTION
// ==================================================

int readMoisturePercent(int rawValue) {

  int moisturePercent = map(
    rawValue,
    dryRaw,
    wetRaw,
    0,
    100
  );

  return constrain(moisturePercent, 0, 100);
}


// ==================================================
// 9. SETUP FUNCTION
// ==================================================

void setup() {

  Serial.begin(9600);

  // Initialize relay in OFF state before enabling output.

  digitalWrite(
    RELAY_PIN,
    RELAY_ACTIVE_LOW ? HIGH : LOW
  );

  pinMode(RELAY_PIN, OUTPUT);

  pumpOn = false;

  // Initialize DHT11 sensor.

  dht.begin();

  Serial.println(F("--------------------------------"));
  Serial.println(F("SMART FARM IRRIGATION SYSTEM"));
  Serial.println(F("System Initialized Successfully"));
  Serial.println(F("Pump Status: OFF"));
  Serial.println(F("--------------------------------"));

}


// ==================================================
// 10. MAIN LOOP
// ==================================================

void loop() {

  unsigned long now = millis();


  // ------------------------------------------------
  // A. MAXIMUM PUMP RUNTIME SAFETY
  // ------------------------------------------------

  if (pumpOn &&
      (now - pumpStartMs >= MAX_PUMP_RUNTIME_MS)) {

    Serial.println(
      F("Safety Cutoff: Maximum pump runtime reached!")
    );

    setPumpState(false);

  }


  // ------------------------------------------------
  // B. SENSOR READING INTERVAL
  // ------------------------------------------------

  if (now - lastSensorReadMs >= SENSOR_INTERVAL_MS) {

    lastSensorReadMs = now;


    // Read temperature and humidity.

    float humidity = dht.readHumidity();

    float tempC = dht.readTemperature();


    // Read soil moisture.

    int rawMoisture = analogRead(MOISTURE_PIN);

    int moisturePct = readMoisturePercent(rawMoisture);


    // ------------------------------------------------
    // C. SENSOR VALIDATION
    // ------------------------------------------------

    bool dhtValid = !isnan(humidity) && !isnan(tempC);

    // Require valid DHT11 readings before watering.

    bool tempAllowsWatering = dhtValid;


    // Apply optional temperature restriction.

    if (MAX_AMBIENT_TEMP_C > 0.0 &&
        dhtValid &&
        tempC >= MAX_AMBIENT_TEMP_C) {

      tempAllowsWatering = false;

    }


    // ------------------------------------------------
    // D. PUMP COOLDOWN CHECK
    // ------------------------------------------------

    bool cooldownComplete =
      (pumpStopMs == 0) ||
      (now - pumpStopMs >= PUMP_COOLDOWN_MS);


    // ------------------------------------------------
    // E. AUTOMATIC IRRIGATION CONTROL
    // ------------------------------------------------

    if (!pumpOn) {

      // Start pump when soil is dry,
      // cooldown is complete,
      // and DHT11 readings are valid.

      if (moisturePct < MOISTURE_ON_THRESHOLD &&
          cooldownComplete &&
          tempAllowsWatering) {

        setPumpState(true);

      }

    }

    else {

      // Stop pump when soil is sufficiently wet
      // or watering conditions are not valid.

      if (moisturePct >= MOISTURE_OFF_THRESHOLD ||
          !tempAllowsWatering) {

        setPumpState(false);

      }

    }


    // ------------------------------------------------
    // F. SERIAL MONITOR OUTPUT
    // ------------------------------------------------

    Serial.println(F("\n------ SENSOR STATUS ------"));

    Serial.print(F("Raw Moisture: "));
    Serial.println(rawMoisture);

    Serial.print(F("Soil Moisture: "));
    Serial.print(moisturePct);
    Serial.println(F("%"));


    if (dhtValid) {

      Serial.print(F("Temperature: "));
      Serial.print(tempC, 1);
      Serial.println(F(" C"));

      Serial.print(F("Humidity: "));
      Serial.print(humidity, 0);
      Serial.println(F("%"));

    }

    else {

      Serial.println(F("DHT11: SENSOR READ ERROR"));

    }


    Serial.print(F("Pump Status: "));
    Serial.println(pumpOn ? F("ON") : F("OFF"));

    Serial.println(F("---------------------------"));

  }

}
