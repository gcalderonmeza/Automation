// Loading the required libraries
#if defined(ESP8266)
  #include <ESP8266WiFi.h>
#elif defined(ARDUINO_XIAO_ESP32S3)
  #include <WiFi.h>
#else
  #error "Unsupported board, add the Wifi library for your board"
#endif

//#define LIGHT_SENSOR
//#define SWITCH_GROUP

#include "MotionSensor.h"
#include "TemperatureSensor.h"

#if defined(LIGHT_SENSOR)
  #include "LightSensor.h"
#endif

#if defined(SWITCH_GROUP)
#include "SwitchGroup.h"
#endif

//#include "SimpleTimer.h"

#include "SmokeSensor.h"
// SETUP REQUIRED: Copy networkId.h.example to networkId.h and fill in your
// WiFi SSID, password, and MQTT broker address before compiling.
#include "NetworkId.h"
#include "AlesRoom.h"

#if defined(ESP8266)
  #define TEMPERATURE_SENSOR_PIN D1  // GPIO5
  #define MOTION_SENSOR_PIN      D2  // GPIO4
  #define MOTION_LED_PIN         D6  // GPIO12
  #define SMOKE_SENSOR_PIN       A0
  #define SMOKE_LED_PIN          D7  // GPIO13
  #define SMOKE_BUZZER_PIN       D5  // GPIO14
  #define SWITCH_GROUP_PIN       D0  // GPIO16
  #define LIGHT_SENSOR_PIN       A0
#elif defined(ARDUINO_XIAO_ESP32S3)
  #define TEMPERATURE_SENSOR_PIN D5  // GPIO6 aka A5
  #define MOTION_SENSOR_PIN      D4  // GPIO5 aka A4
  #define MOTION_LED_PIN         D9  // GPIO8
  #define SMOKE_SENSOR_PIN       A1  // GPIO2 aka D1
  #define SMOKE_LED_PIN          D10 // GPIO9
  #define SMOKE_BUZZER_PIN       D8  // GPIO7
  #define SWITCH_GROUP_PIN       D0  // GPIO1 aka A0
  #define LIGHT_SENSOR_PIN       A2  // 
#else
  #error "Unsupported architecture — add pin definitions for your board"
#endif

// Initializes the espClient
WiFiClient espClient;
PubSubClient client(espClient);

// Temperature and humedity sensor: sensor read pin, sensor type, sensor read_time
Temperature dht(TEMPERATURE_SENSOR_PIN, DHTTYPE, DHTTime, topicPrefix);

// Motion sensor: sensor read pin, LED pin
Motion motion(MOTION_SENSOR_PIN, MOTION_LED_PIN, topicPrefix);

// Smoke sensor: sensor pin, LED pin, buzzer pin
Smoke smoke(SMOKE_SENSOR_PIN, SMOKE_LED_PIN, SMOKE_BUZZER_PIN, topicPrefix);

#if defined(LIGHT_SENSOR)
  // Light Sensor: sensor pin, threshold
  LightSensor lightSensor(LIGHT_SENSOR_PIN, 20, topicPrefix);
#endif

#if defined(SWITCH_GROUP)
static char* switchMessages[] = { (char*)"010001010001010000000011", (char*)"010001010001010000001100", (char*)"010001010001010000110000", (char*)"010001010001010011000000", (char*)"010001010001011100000000" };
//static bool toggles[] = {true, false, true, true, false};
// Initializae the switch group
SwitchGroup switches(SWITCH_GROUP_PIN, 160, 7, topicPrefix);
#endif

// Don't change the function below. This functions connects your ESP8266 to your router
void setup_wifi() {
  delay(10);

  // wifi_station_set_hostname("AlesRoom");

  // We start by connecting to a WiFi network
  Serial.println();
  Serial.print(F("Connecting to "));
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  WiFi.hostname(F("ESP-Smoke"));
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(F("."));
  }
  
  Serial.println(F(""));
  Serial.print(F("WiFi connected - ESP IP address: "));
  Serial.print(WiFi.localIP());
  Serial.print(F(" - Host name: "));
  #if defined(ESP8266)
    Serial.println(WiFi.hostname());
  #elif defined(ARDUINO_XIAO_ESP32S3)
    Serial.println(WiFi.getHostname());
  #endif
}

// This functions is executed when some device publishes a message to a topic that your ESP8266 is subscribed to
// Change the function below to add logic to your program, so when a device publishes a message to a topic that
// your ESP8266 is subscribed you can actually do something
void callback(String topic, byte* message, unsigned int length) {
  Serial.print(F("Message arrived on topic: "));
  Serial.print(topic);
  Serial.print(F(". Message: "));
  String messageTemp;
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)message[i]);
    messageTemp += (char)message[i];
  }
  
  Serial.println();

  motion.processMessage(client, topic, messageTemp);
  smoke.processMessage(client, topic, messageTemp);

  #if defined(LIGHT_SENSOR)
  lightSensor.processMessage(client, topic, messageTemp);
  #endif

  Serial.println();
}

boolean reconnectedFlag = false;

// This functions reconnects your ESP8266 to your MQTT broker
// Change the function below if you want to subscribe to more topics with your ESP8266
void check_connection() {
    // Loop until we're reconnected
  if (!client.connected()) {
    Serial.print(F("Attempting MQTT connection..."));
    // Attempt to connect
    if (client.connect("AlesroomESP8266Client")) {
      Serial.println(F("connected"));
      reconnectedFlag = true;

      // Publish "after reconnection states"
      motion.reportStatus(client);
      motion.subscribe(client);
      
      smoke.reportStatus(client);
      smoke.subscribe(client);

      #if defined(LIGHT_SENSOR)
      lightSensor.reportThreshold(client);
      lightSensor.subscribe(client);
      #endif
      delay(100);
    } else {
      Serial.print(F("Error: failed, rc="));
      Serial.println(client.state());
      // Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      // delay(5000);
    }
  }
  else
  {
    reconnectedFlag = false;
  }
}

// The setup function sets your ESP GPIOs to Outputs, starts the serial communication at a baud rate of 115200
// Sets your mqtt broker and sets the callback function
// The callback function is what receives messages and actually controls the LEDs
void setup() {
  motion.setup();
  dht.setup();
  smoke.setup();

  #if defined(LiGHT_SENSOR)
    lightSensor.setup();
  #endif

  #if defined(SWITCH_GROUP)
    switches.setup(switchMessages, switchMessages, 5);
  #endif
  
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
  //mySwitch.enableTransmit(16);
}

// Basically the loop ensures that you ESP is connected to your broker and performs all the functions of the broker
void loop() {
  // Connect/reconnect to the broker
  check_connection();
  
  client.loop();

  // Process temperature and humedity
  dht.loop(client);

  // Process motion detection
  motion.loop(client);

  // Process smoke detection
  smoke.loop(client);

  #if defined(LiGHT_SENSOR)
    lightSensor.loop(client);
  #endif

  delay(100);
}

