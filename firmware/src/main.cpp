#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- CONFIGURATION ---
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com"; 
const int mqtt_port = 1883;
const char* topic = "ecosync/grid/status";

// --- PINS & SETTINGS ---
#define STATUS_LED 2 
const int NODE_COUNT = 20; // Simulating a cluster of 20 smart meters

// --- OBJECTS ---
WiFiClient espClient;
PubSubClient client(espClient);

// --- GLOBAL BUFFERS ---
char msgBuffer[4096]; // Large buffer for the heavy JSON payload
struct SmartNode {
    int id;
    float power;
    float voltage;
};
SmartNode grid[NODE_COUNT];

void setup_wifi() {
  Serial.print("\nConnecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "EcoSync-Node-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      delay(2000);
    }
  }
}

void setup() {
  pinMode(STATUS_LED, OUTPUT);
  Serial.begin(115200);
  delay(1000); 

  Serial.println("\n=== ECOSYNC SIMULATION STARTED ===");

  setup_wifi();
  
  client.setServer(mqtt_server, mqtt_port);
  client.setBufferSize(4096); // CRITICAL: Allow large packets
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // --- 1. SIMULATE GRID DATA ---
  JsonDocument doc;
  JsonArray nodesArr = doc["nodes"].to<JsonArray>();

  float totalLoad = 0;

  for(int i=0; i<NODE_COUNT; i++) {
     // Generate realistic data
     grid[i].id = i + 1;
     grid[i].voltage = 230.0 + ((random(0, 200) - 100) / 10.0); // 220V-240V
     grid[i].power = random(50, 2500); // 50W to 2.5kW load

     totalLoad += grid[i].power;

     // Add to JSON
     JsonObject node = nodesArr.add<JsonObject>();
     node["id"] = grid[i].id;
     node["v"] = grid[i].voltage;
     node["p"] = grid[i].power;
  }

  // Add Metadata
  doc["timestamp"] = millis();
  doc["total_load_kw"] = totalLoad / 1000.0;

  // --- 2. SEND TO CLOUD ---
  size_t n = serializeJson(doc, msgBuffer);
  
  Serial.print("Sending Grid Snapshot (");
  Serial.print(n);
  Serial.print(" bytes)... ");

  if (client.publish(topic, msgBuffer)) {
    Serial.println("SUCCESS");
    // Blink LED to show activity
    digitalWrite(STATUS_LED, HIGH);
    delay(100);
    digitalWrite(STATUS_LED, LOW);
  } else {
    Serial.println("FAILED (Packet too large?)");
  }

  delay(5000); // Send data every 5 seconds
}