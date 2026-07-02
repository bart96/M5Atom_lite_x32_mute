/*
 * the following code uses the Behringer X32 OSC protocol to mute / unmute a specified channel on master or a bus
 * the device subscribes to the channel to display mute / unmute status changes
 * if no button is pressed for some time (idle), the esp32 goes into deep sleep mode and is woken up again by pressing the button
 * (the deep sleep mode can also be achieved by pressing the button for more than 2 seconds)
 *
 * the code is aligned to run on an esp32 "M5Stack Atom Light" which has a single button, a rgb led and wifi https://shop.m5stack.com/products/atom-lite-esp32-development-kit
 *
 * see also "UNOFFICIAL X32/M32 OSC REMOTE PROTOCOL" by Patrick-Gilles Maillot https://sites.google.com/site/patrickmaillot/ for detailed information of Behringers X32 / Midas M32 OSC protocol
*/
#include <M5Atom.h> // https://github.com/m5stack/m5-docs/blob/master/docs/en/core/atom_lite.md
#include <WiFi.h>
#include <WiFiUdp.h>
#include <OSCMessage.h> // https://github.com/CNMAT/OSC

#include "config.h"

const IPAddress x32IP(X32_IP);
const uint16_t x32Port = X32_PORT;

const unsigned long idleTimeout = IDLE_SECONDS * 1000UL;
const unsigned long buttonSleepTime = BUTTON_GO_TO_SLEEP_SECONDS * 1000UL;
const unsigned long wifiTimeout = WIFI_TIMEOUT_SECONDS * 1000UL;
const unsigned long subscribeRenewInterval = 9000; // X32 subscriptions expire after 10 seconds

WiFiUDP udp;

OSCMessage msgSubscribe("/subscribe");
OSCMessage msgSend(OSC_CHANNEL);

bool mute = true;

unsigned long lastSubscribeCommand = 0;
unsigned long lastActivity = 0;
unsigned long buttonPressedTime = 0;

void setup() {
  M5.begin(true, false, true);

  delay(50);

  esp_sleep_enable_ext0_wakeup(GPIO_NUM_39, 0); // wake up when the button (GPIO 39) is pressed

  WiFi.begin(WLAN_SSID, WLAN_PASSWORD);
  unsigned long wifiConnectStart = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - wifiConnectStart > wifiTimeout) {
      goToSleep(); // don't drain the battery if the network is unreachable
    }
    connectingWiFi(250);
  }

  msgSubscribe.add(OSC_CHANNEL);
  msgSubscribe.add(OSC_SUBSCRIBE_UPDATES);

  udp.begin(x32Port);
  sendSubscribe();

  lastActivity = millis();

  delay(200);
}

void loop() {
  renewSubscription();
  receiveOSC();

  M5.update();

  if (buttonPressedTime == 0) {
    if (M5.Btn.isPressed()) {
      buttonPressedTime = millis();
    }
  }
  else if (!M5.Btn.isPressed()) {
    unsigned long pressedDuration = millis() - buttonPressedTime;

    if (pressedDuration > buttonSleepTime) {
      goToSleep();
    }
    else {
      send(mute ? OSC_UNMUTE : OSC_MUTE);
    }

    lastActivity = millis();
    buttonPressedTime = 0;
  }

  if (millis() - lastActivity > idleTimeout) {
    goToSleep();
  }

  delay(100);
}

void renewSubscription() {
  if (millis() - lastSubscribeCommand > subscribeRenewInterval) {
    sendSubscribe();
  }
}

void sendSubscribe() {
  lastSubscribeCommand = millis();

  udp.beginPacket(x32IP, x32Port);
  msgSubscribe.send(udp);
  udp.endPacket();
}

void receiveOSC() {
  int packetSize = udp.parsePacket();
  if (packetSize <= 0) {
    return;
  }

  OSCMessage msgReceive;
  uint8_t buffer[64];

  while (packetSize > 0) {
    int bytesRead = udp.read(buffer, min(packetSize, (int) sizeof(buffer)));
    if (bytesRead <= 0) {
      break;
    }

    msgReceive.fill(buffer, bytesRead);
    packetSize -= bytesRead;
  }

  if (!msgReceive.hasError()) {
    msgReceive.dispatch(OSC_CHANNEL, receive);
  }
}

void send(int value) {
  msgSend.add(value);

  udp.beginPacket(x32IP, x32Port);
  msgSend.send(udp);
  udp.endPacket();

  msgSend.empty();
}

void receive(OSCMessage &received) {
  if (received.isInt(0)) {
    switch (received.getInt(0)) {
      case OSC_MUTE:
        mute = true;
        led(CMUTE);
        break;
      case OSC_UNMUTE:
        mute = false;
        led(CUNMUTE);
        break;
      default:
        led(CPINK);
    }
    Serial.println(received.getInt(0));
  }
}

void led(uint32_t color) {
  M5.dis.drawpix(0, color);
}

void connectingWiFi(int delayTime) {
  led(CPINK);
  delay(delayTime);
  led(CBLACK);
  delay(delayTime);
}

void goToSleep() {
  for (int i = 0; i < 4; i++) {
    led(CWHITE);
    delay(200);
    led(CBLACK);
    delay(150);
  }

  esp_deep_sleep_start();
}
