#include <ESP8266WiFi.h>
#include <WebSocketsServer.h>

// AP ayarları
const char* ssid = "ESP_AP";
const char* password = "12345678";

// Pinler (kullanıcının isteğine göre):
const int ledPin = 2;    // GPIO2 (yerleşik LED çoğu kartta ters lojik olabilir)
const int buttonPin = 10; // GPIO10 - bazı modüllerde erişim olmayabilir

// LED durum makineleri
enum LedState { HIDDEN_FAST_BLINK, VISIBLE_SOLID, CONNECTED_SLOW_BLINK };
LedState ledState = HIDDEN_FAST_BLINK;

int connectedClient = -1; // only one allowed
unsigned long lastLedToggle = 0;
bool ledOn = false; // logical on (LOW)

// virtual telemetry send interval when connected (ms)
const unsigned long telemetryInterval = 50; // ~20Hz

WebSocketsServer webSocket = WebSocketsServer(81);

bool lastButtonState = HIGH;
unsigned long lastVirtualSend = 0;

void handleWebSocketMessage(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_TEXT) {
    // payload may not be null-terminated and some core versions lack
    // String(char*, size_t) constructor. Create a temporary buffer.
    size_t maxLen = length;
    if (maxLen > 1024) maxLen = 1024; // safety cap
    char *buf = (char*)malloc(maxLen + 1);
    if (buf) {
      memcpy(buf, payload, maxLen);
      buf[maxLen] = '\0';
      String msg = String(buf);
      free(buf);
      Serial.print("Gelen mesaj (len="); Serial.print(length); Serial.print("): "); Serial.println(msg);

      // process message
      if (msg == "LED_ON") {
        digitalWrite(ledPin, LOW); // birçok kartta yerleşik LED ters lojiktir
        {
          String ack = "ACK:LED_ON";
          Serial.println("Gönderilen ACK: LED_ON");
          webSocket.sendTXT(num, ack);
        }
      } else if (msg == "LED_OFF") {
        digitalWrite(ledPin, HIGH);
        {
          String ack = "ACK:LED_OFF";
          Serial.println("Gönderilen ACK: LED_OFF");
          webSocket.sendTXT(num, ack);
        }
      } else if (msg == "TOGGLE") {
        digitalWrite(ledPin, !digitalRead(ledPin));
        {
          String ack = "ACK:TOGGLE";
          Serial.println("Gönderilen ACK: TOGGLE");
          webSocket.sendTXT(num, ack);
        }
      }
      // flight commands (from app)
      else if (msg == "TAKEOFF") {
        Serial.println("Komut: TAKEOFF alindi");
        String ack = "ACK:TAKEOFF";
        webSocket.sendTXT(num, ack);
      } else if (msg == "HOLD_ALT") {
        Serial.println("Komut: HOLD_ALT alindi");
        String ack = "ACK:HOLD_ALT";
        webSocket.sendTXT(num, ack);
      } else if (msg == "LAND") {
        Serial.println("Komut: LAND alindi");
        String ack = "ACK:LAND";
        webSocket.sendTXT(num, ack);
      } else {
        String unk = String("UNK_CMD:") + msg;
        webSocket.sendTXT(num, unk);
      }
      return;
    } else {
      Serial.println("Hata: payload tamponu için malloc başarısız");
      return;
    }
  }
}

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.printf("Client %u disconnected\n", num);
      if (num == connectedClient) {
        // client left - free slot and revert to hidden fast blink
        connectedClient = -1;
        ledState = HIDDEN_FAST_BLINK;
        // ensure AP hidden again
        WiFi.softAP(ssid, password, 1, true);
        Serial.println("Client disconnected, returning to hidden mode");
      }
      break;
    case WStype_CONNECTED: {
      IPAddress ip = webSocket.remoteIP(num);
      Serial.printf("Client %u connected from %s\n", num, ip.toString().c_str());
      if (connectedClient == -1) {
        // accept this client
        connectedClient = num;
        ledState = CONNECTED_SLOW_BLINK;
        // hide AP once connected
        WiFi.softAP(ssid, password, 1, true);
        Serial.println("Client accepted, hiding AP and entering connected slow blink");
        String welcome = "WELCOME";
        webSocket.sendTXT(num, welcome);
      } else {
        // already have a client, reject this one
        Serial.printf("Rejecting client %u - already occupied by %d\n", num, connectedClient);
        String busy = "BUSY";
        webSocket.sendTXT(num, busy);
        // try to disconnect the extra client if supported
        #ifdef ESP8266
        // some WebSocketsServer implementations provide disconnect()
        // attempt to close connection gracefully
        webSocket.disconnect(num);
        #endif
      }
      break;
    }
    case WStype_TEXT:
      handleWebSocketMessage(num, type, payload, length);
      break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  // Yerleşik LED için HIGH = kapalı, LOW = açık olabilir
  digitalWrite(ledPin, HIGH);

  pinMode(buttonPin, INPUT_PULLUP);

  // Start AP hidden initially (not visible in Wi-Fi scans)
  WiFi.softAP(ssid, password, 1, true);
  IPAddress ip = WiFi.softAPIP();
  Serial.print("AP IP adresi: ");
  Serial.println(ip);

  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);

  Serial.println("WebSocket server başlatıldı, port 81");
}

void loop() {
  webSocket.loop();
  // Buton durumunu kontrol et ve değişirse işleme al
  bool buttonState = digitalRead(buttonPin);
  if (buttonState != lastButtonState) {
    lastButtonState = buttonState;
    if (buttonState == LOW) {
      // single press: make AP visible and LED solid
      Serial.println("Butona basildi: AP görünür olacak, LED solid ON");
      ledState = VISIBLE_SOLID;
      // make AP visible so clients can see it
      WiFi.softAP(ssid, password, 1, false);
      // notify (broadcast) that pairing is open
      String msg = String("{\"type\":\"pairing\",\"open\":1}");
      webSocket.broadcastTXT(msg);
    }
  }

  unsigned long now = millis();

  // LED state machine: toggle or set LED according to ledState
  if (ledState == HIDDEN_FAST_BLINK) {
    if (now - lastLedToggle > 120) { // fast
      lastLedToggle = now;
      ledOn = !ledOn;
      digitalWrite(ledPin, ledOn ? LOW : HIGH);
    }
  } else if (ledState == CONNECTED_SLOW_BLINK) {
    if (now - lastLedToggle > 700) { // slow
      lastLedToggle = now;
      ledOn = !ledOn;
      digitalWrite(ledPin, ledOn ? LOW : HIGH);
    }
  } else if (ledState == VISIBLE_SOLID) {
    // solid ON
    digitalWrite(ledPin, LOW);
  }

  // If a client is connected, send fast telemetry to that client only
  if (connectedClient != -1) {
    if (now - lastVirtualSend > telemetryInterval) {
      lastVirtualSend = now;
      int v = random(0, 100);
      String tmsg = String("{\"type\":\"telemetry\",\"value\":") + v + "}";
      webSocket.sendTXT(connectedClient, tmsg);
      // small debug log
      Serial.print("Gönderilen telemetri: "); Serial.println(tmsg);
    }
  }
}
