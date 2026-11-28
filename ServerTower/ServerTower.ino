#include <NimBLEDevice.h>

#define NUM_ROWS 5
#define ANALOG_MAX 4095
#define VOLTAGE_MAX 3300
#define SIGNAL_BUFFER 80
#define VICTORY_LED 2

static constexpr char kDeviceName[] = "Server-Tower";
static constexpr char kServiceUuid[] = "b7b39154-060d-4c7a-bcd8-4a2d0b782155";
static constexpr char kSolvedCharacteristicUuid[] = "3e8110d0-5209-4c3a-ae59-74552217d92c";

//is the puzzle solved
bool lastSolvedState = false;
bool solved = false;
bool solvedSignalSent = false;
unsigned long solvedTimestamp = 0;
unsigned long unsolvedTimestamp = 0;
NimBLECharacteristic* solvedCharacteristic = nullptr;

class ServerCallbacks final : public NimBLEServerCallbacks {
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    NimBLEDevice::startAdvertising();
  }
};

//A     1 (3/5)
float voltage1 = (2.0 / 5) * VOLTAGE_MAX;
//B     2 (2/5)
float voltage2 = (3.0 / 5) * VOLTAGE_MAX;
//C     3 (2.5/5)
float voltage3 = (2.5 / 5) * VOLTAGE_MAX;
//D     4 (3.75/5)
float voltage4 = (1.25 / 5) * VOLTAGE_MAX;
//E     5 (.9/5)
float voltage5 = (4.1 / 5) * VOLTAGE_MAX;

//each pin reading the resistance data
const int pins[NUM_ROWS] = { 36, 39, 34, 35, 32 };  //{ 36, 39, 34, 35, 32 };

//which signal they are receiving from their probe
int signalRead[NUM_ROWS] = { 0, 0, 0, 0, 0 };

//and which row that corresponds to
int connections[NUM_ROWS] = { 0, 0, 0, 0, 0 };

//from this resistance table
const int resistance[NUM_ROWS] = { (int)voltage1, (int)voltage2, (int)voltage3, (int)voltage4, int(voltage5) };

//triggers victory LED
const int key[NUM_ROWS] = { 2, 1, 4, 3, 0 };

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < NUM_ROWS; i++) {
    pinMode(pins[i], INPUT);
  }
  pinMode(VICTORY_LED, OUTPUT);

  digitalWrite(VICTORY_LED, LOW);

  NimBLEDevice::init(kDeviceName);
  NimBLEServer* server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());
  NimBLEService* service = server->createService(kServiceUuid);
  solvedCharacteristic = service->createCharacteristic(
    kSolvedCharacteristicUuid,
    NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY
  );
  solvedCharacteristic->setValue("unsolved");
  service->start();

  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  advertising->addServiceUUID(kServiceUuid);
  advertising->start();
  Serial.println("Server-Tower BLE puzzle ready.");
}

void loop() {
  lastSolvedState = solved;

  for (int i = 0; i < NUM_ROWS; i++) {
    signalRead[i] = analogReadMilliVolts(pins[i]);

    int bestMatch = 9;
    int bestDifference = SIGNAL_BUFFER;

    for (int k = 0; k < NUM_ROWS; k++) {
      int difference = abs(signalRead[i] - resistance[k]);

      if (difference < bestDifference) {
        bestDifference = difference;
        bestMatch = k;
      }
    }

    connections[i] = bestMatch;
  }


  solved = true;

  for (int i = 0; i < NUM_ROWS; i++) {
    if (connections[i] != key[i]) {
      solved = false;
      break;
    }
  }

  //new solve
  if (lastSolvedState == false && solved == true) {
    solvedTimestamp = millis();
  } else if (lastSolvedState == true && solved == false) {
    unsolvedTimestamp = millis();
  }

  if (solved && millis() - solvedTimestamp > 200) {
    digitalWrite(VICTORY_LED, HIGH);
    if (!solvedSignalSent) {
      solvedCharacteristic->setValue("solved");
      solvedCharacteristic->notify();
      solvedSignalSent = true;
      Serial.println("Server Tower solved; sent BLE notification.");
    }
  } else if (!solved && millis() - unsolvedTimestamp > 200) {
    digitalWrite(VICTORY_LED, LOW);
    if (solvedSignalSent) {
      solvedCharacteristic->setValue("unsolved");
      solvedCharacteristic->notify();
      solvedSignalSent = false;
    }
  }

  for (int i = 0; i < NUM_ROWS; i++) {
    Serial.print(connections[i]);
    Serial.print(", ");
  }
  Serial.println("");

  delay(20);
}
