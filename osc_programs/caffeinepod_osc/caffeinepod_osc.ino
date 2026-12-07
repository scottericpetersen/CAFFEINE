/*
 *  Adding all sensors here.
 *  This is work-in-progress proof-of-concept code for a many-to-many via broker network topology. Here we assume:
 *  1. Each pod will use this code (Arduino). You must edit the String podname line to indicate a different pod name fomatted as "/pod1", "/pod2", etc
 *  2. The broker.py code (Python3) is running on a computer whose IP is entered below in the udpAddress line and that must contain the /pod(s) entered here.
 *  3. The client.scd code is running (SuperCollider) correctly (see the setup in the client.scd document) 
 *  
 *  Version 1.4

 *  Wish list:
 *  - Low-pass filter all sensors to remove jitter? Or better in client/broker?
 *  - Optimize sound sensor code
 *  - 
 */
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ArduinoOSCWiFi.h>
#include <Adafruit_Sensor_Calibration.h>
#include <Adafruit_AHRS.h>
#include <Adafruit_VL53L1X.h>

// ---- Rounding helper (2 decimals, preserves -1 sentinel) ----
static inline float round2f_keep(float v) {
  if (v == -1.0f) return v;
  float scaled = v * 100.0f;
  scaled += (scaled >= 0.0f) ? 0.5f : -0.5f;  // true rounding
  long i = (long)scaled;
  return (float)i / 100.0f;
}
// ---- end rounding helper ----

// -- VARIABLES --
WiFiUDP udp;
float s_range;
const int light_pin = 15;
const int sound_pin = 18;
Adafruit_Sensor *accelerometer, *gyroscope, *magnetometer;
Adafruit_Madgwick filter;
Adafruit_VL53L1X vl53 = Adafruit_VL53L1X(-1,-1);

#include "LSM6DS_LIS3MDL.h"

#if defined(ADAFRUIT_SENSOR_CALIBRATION_USE_EEPROM)
  Adafruit_Sensor_Calibration_EEPROM cal;
#else
  Adafruit_Sensor_Calibration_SDFat cal;
#endif

#define FILTER_UPDATE_RATE_HZ 100
#define PRINT_EVERY_N_UPDATES 10

// -- PIN DECLARATIONS --

// -- MILLIS VARIABLES --
unsigned long prevTime = 0;
unsigned long curTime;
const long del = 10;  // every 10 milliseconds, send values

// -- SETUP -- MUST BE EDITED FOR NETWORK IP AND POD NUMBER

// -- [EDIT 1] Edit the podname variable and be sure that name appears in the broker.py document in the list of pods. If necessary, add it there.
const char* pod_name = "/pod1";

// WiFi network name and password. For a network that does not require a password, leave an empty string.
const char* networkName = "ATTkDcaBDX";  // ESP32 Devkits cannot connect to 5G wireless... must use 2 GHz
const char* networkPswd = "tti+c7mitcdt";


// -- [EDIT 2] IP address to send UDP data to: either use the ip address of the server or a network broadcast address
const char* udpAddress = "192.168.1.67";  // double check the IP address of the machine running the Python broker
const int udpPort = 5001;               // double check the port too :)

// -- END SETUP --

// Boolean to store connection status
boolean connected = false;

void setup() {
  // Initialize the Wire object and set the input pins - adjust if changing pinout on the ESP32
  Wire.setPins(5, 4);
  Wire.begin();

  // Initialize the IMU
  if (!cal.begin()) {
    Serial.println("Failed to initialize calibration helper");
  } else if (! cal.loadCalibration()) {
    Serial.println("No calibration loaded/found");
  }

  if (!init_sensors()) {
    Serial.println("Failed to find sensors");
    while (1) delay(10);
  }
  
  accelerometer->printSensorDetails();
  gyroscope->printSensorDetails();
  magnetometer->printSensorDetails();

  setup_sensors();
  filter.begin(FILTER_UPDATE_RATE_HZ);

  // Initialize the distance sensor
  if (! vl53.begin(0x29, &Wire, true)) {
    Serial.print(F("Error on init of VL sensor: "));
    Serial.println(vl53.vl_status);
    while (1)       delay(10);
  }
  Serial.println(F("VL53L1X sensor OK!"));

  Serial.print(F("Sensor ID: 0x"));
  Serial.println(vl53.sensorID(), HEX);

  if (! vl53.startRanging()) {
    Serial.print(F("Couldn't start ranging: "));
    Serial.println(vl53.vl_status);
    while (1)       delay(10);
  }
  Serial.println(F("Ranging started"));

  // Valid timing budgets: 15, 20, 33, 50, 100, 200 and 500ms!
  vl53.setTimingBudget(50);
  Serial.print(F("Timing budget (ms): "));
  Serial.println(vl53.getTimingBudget());

  // Initilize hardware serial:
  Serial.begin(115200);

  //Connect to the WiFi network
  connectToWiFi(networkName, networkPswd);
}

void loop() {

  curTime = millis();

  if (curTime - prevTime >= del) {
    prevTime = curTime;
    writeUDP(curTime);
  }
}

void connectToWiFi(const char* ssid, const char* pwd) {
  delay(1000);
  Serial.println("Connecting to WiFi network: " + String(ssid));
  // delete old config
  WiFi.disconnect(true);
  //register event handler
  WiFi.onEvent(WiFiEvent);
  //Initiate connection
  WiFi.begin(ssid, pwd);

  Serial.println("Waiting for WIFI connection...");
}

//wifi event handler
void WiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:  // updated to reflect current IDE V2 WiFiEvent events
      //When connected set
      Serial.print("WiFi connected! IP address: ");
      Serial.println(WiFi.localIP());
      //initializes the UDP state
      //This initializes the transfer buffer
      udp.begin(WiFi.localIP(), udpPort);
      connected = true;
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:  // updated to reflect current IDE V2 WiFiEvent events
      Serial.println("no WiFi connection");
      connected = false;
      break;
  }
}

void writeUDP(int time) {

  // -- Photoresistor Sensor Input: PIN 15
  long s_light = 0;
  for (int i = 0; i < 32; i++) {
    s_light += analogRead(light_pin);
  }
  s_light >>= 5;   // divide by 32

  // int s_light = analogRead(light_pin);

  // IMU Read
  float roll, pitch, heading;
  float gx, gy, gz;

  sensors_event_t accel, gyro, mag;
  accelerometer->getEvent(&accel);
  gyroscope->getEvent(&gyro);
  magnetometer->getEvent(&mag);

  cal.calibrate(mag);
  cal.calibrate(accel);
  cal.calibrate(gyro);
  // Gyroscope needs to be converted from Rad/s to Degree/s
  // the rest are not unit-important
  gx = gyro.gyro.x * SENSORS_RADS_TO_DPS;
  gy = gyro.gyro.y * SENSORS_RADS_TO_DPS;
  gz = gyro.gyro.z * SENSORS_RADS_TO_DPS;

  // Update the SensorFusion filter
  filter.update(gx, gy, gz, 
                accel.acceleration.x, accel.acceleration.y, accel.acceleration.z, 
                mag.magnetic.x, mag.magnetic.y, mag.magnetic.z);

  roll = filter.getRoll();
  pitch = filter.getPitch();
  heading = filter.getYaw();             

  if (vl53.dataReady()) {
    s_range = vl53.distance();
    vl53.clearInterrupt();
  }

  // -- Seeed Grove -- Sound Sensor code
  long s_sound = 0;
  for (int i = 0; i < 32; i++) {
    s_sound += analogRead(sound_pin);
  }
  s_sound >>= 5;

  // -- Send data via OSC message
  // ---- Round values just before send ----
float s_x2 = round2f_keep(roll);
float s_y2 = round2f_keep(pitch);
float s_z2 = round2f_keep(heading);
float s_r2 = round2f_keep(s_range);
// ---- end rounding ----

OscWiFi.send(udpAddress, udpPort, pod_name, s_x2, s_y2, s_z2, s_sound, s_r2, s_light);

}