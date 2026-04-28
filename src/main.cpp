#include <Arduino.h>

/*
    This sketch shows the Ethernet event usage

*/
#include <ESPmDNS.h>
#include <ETH.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#define SerialMon Serial
#include <AppleMIDI_Debug.h>
#define APPLEMIDI_INITIATOR
#include <AppleMIDI.h>

//

#include <Control_Surface.h>
#include <MIDI_Interfaces/Wrappers/FortySevenEffects.hpp>

#define MA_SESSION "PedalBoard-rtp"
#define MA_BOX "BoxBoard"


static bool eth_connected = false;

// Enter a MAC address for your controller below.
// Newer Ethernet shields have a MAC address printed on a sticker on the shield
byte mac[] = {
  0xE0, 0x5A, 0x1B, 0x66, 0x6E, 0x47
};

unsigned long t0 = millis();
int8_t isConnected = 0;

// Creation de l'interface AppleMIDI

APPLEMIDI_CREATE_INSTANCE(WiFiUDP, MIDI, MA_SESSION, 5004)

// Then wrap it in a Control Surface-compatible MIDI interface
FortySevenEffectsMIDI_Interface<decltype(MIDI) &> AppleMIDI_interface = MIDI;


// Creation de l'interface SerialMIDI
HardwareSerialMIDI_Interface MIDI_ser {Serial2, MIDI_BAUD};

// definition des pipes pour relier les deux interfaces

MIDI_PipeFactory<2> pipes;

// Definir un etat de LEd
#define PinR  2
#define PinG 14
#define PinB 15
const int Red = 1;
const int Green = 2;
const int Purple = 3;
const int Black = 4;


// definition des couleurs de led


void Affichage_led(int COLOR) {
  switch (COLOR) {
    case Red:
      analogWrite(PinR, 255);
      analogWrite(PinG, 10);
      analogWrite(PinB, 0);
      break;
    case Purple:
      analogWrite(PinR, 130);
      analogWrite(PinG, 0);
      analogWrite(PinB, 255);
      break;
    case Green:
      analogWrite(PinR, 0);
      analogWrite(PinG, 145);
      analogWrite(PinB, 40);
      break;
    case Black:
      analogWrite(PinR, 0);
      analogWrite(PinG, 0);
      analogWrite(PinB, 0);
      break;
    default:
      break;

  }
}


void WiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case ARDUINO_EVENT_ETH_START:
      Serial.println("ETH Started");
      Affichage_led(Red);
      // set eth hostname here
      ETH.setHostname(MA_BOX);
      break;
    case ARDUINO_EVENT_ETH_CONNECTED:
      Serial.println("ETH Connected");
      Affichage_led(Green);
      break;
    case ARDUINO_EVENT_ETH_GOT_IP:
      Serial.print("ETH MAC: ");
      Serial.print(ETH.macAddress());
      Serial.print(", IPv4: ");
      Serial.print(ETH.localIP());
      if (ETH.fullDuplex()) {
        Serial.print(", FULL_DUPLEX");
      }
      Serial.print(", ");
      Serial.print(ETH.linkSpeed());
      Serial.println("Mbps");
      eth_connected = true;
      break;
    case ARDUINO_EVENT_ETH_DISCONNECTED:
      Serial.println("ETH Disconnected");
      Affichage_led(Red);
      eth_connected = false;
      break;
    case ARDUINO_EVENT_ETH_STOP:
      Serial.println("ETH Stopped");
      eth_connected = false;
      break;
    default:
      break;
  }
}

void setup() {
  pinMode(PinR, OUTPUT);
  pinMode(PinG, OUTPUT);
  pinMode(PinB, OUTPUT);

  Serial.begin(115200);
  Serial.println("Booting");

  WiFi.onEvent(WiFiEvent);
  ETH.begin();
  ETH.config(IPAddress(192, 168, 1, 51), IPAddress(192, 168, 1, 1), IPAddress(255, 255, 255, 0), IPAddress(192, 168, 1, 1));
  delay(250);
  AppleMIDI_interface >> pipes >> MIDI_ser;
  AppleMIDI_interface << pipes << MIDI_ser;
  AppleMIDI_interface.begin();
  Serial2.begin(31250, SERIAL_8N1, 33, 32);

  MIDI_ser.begin();


  AppleMIDI.setHandleConnected([](const APPLEMIDI_NAMESPACE::ssrc_t &ssrc, const char *name) {
    isConnected++;
    Serial.print("Connected to session: ");
    Serial.print(static_cast<unsigned long>(ssrc));
    Serial.print(" ");
    Serial.println(name != nullptr ? name : "");
    Affichage_led(Purple);
  });
  AppleMIDI.setHandleDisconnected([](const APPLEMIDI_NAMESPACE::ssrc_t &ssrc) {
    isConnected--;
    Serial.print("Disconnected: ");
    Serial.println(static_cast<unsigned long>(ssrc));
    Affichage_led(Green);
  });



  // Initiate the session
  // IPAddress remote(192, 168, 1, 102);
  //  AppleMIDI.sendInvite(remote, DEFAULT_CONTROL_PORT); // port is 5004 by default

  // DBG(F("Connecting to "), remote, "Port", DEFAULT_CONTROL_PORT, "(Name", AppleMIDI.getName(), ")");
  // DBG(F("Watch as this session is added to the Participants list"));




  // Set up mDNS responder:
  MDNS.begin(AppleMIDI.getName());
  //   FATAL_ERROR(F("Error setting up MDNS responder!"), 0x0032);
  // Serial << F("mDNS responder started (") << AppleMIDI_rtp.getName() << ".local)"
  //        << endl;
  MDNS.addService("apple-midi", "udp", AppleMIDI.getPort());
}


void loop() {
  AppleMIDI_interface.update();
  MIDI_ser.update();
}