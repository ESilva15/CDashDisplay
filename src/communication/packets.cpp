#include "packets.h"
#include <Arduino.h>
#include <cstdint>
#include <cstring>

void initIdentificationPacket(IdentificationPacket* packet, const char* name,
    uint8_t id) {
  memset(packet, 0, sizeof(*packet));

  packet->StartMarker = 0x02; // Start of text
  packet->EndMarker = 0x03;   // End of text
  packet->DeviceID = id;
  packet->PktType = identificationPacket;

  // snprintf(packet->deviceName, sizeof(packet->deviceName), "%s", name);
  strncpy(packet->deviceName, name, strlen(name));
  packet->deviceName[strlen(name)] = '\0';
}

void initWindowIDReply(WindowIDReply* pkt, int16_t id) {
  memset(pkt, 0, sizeof(*pkt));

  pkt->StarMarker = 0x02;
  pkt->EndMarker = 0x03;
  pkt->wID = id;
}

void initHealthCheckReply(HealthCheckReply* pkt) {
  memset(pkt, 0, sizeof(*pkt));

  pkt->StartMarker = 0x02;
  pkt->reply = 0x06;
  pkt->EndMarker = 0x03;
}
