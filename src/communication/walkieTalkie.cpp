#include "walkieTalkie.h"
#include "HardwareSerial.h"
#include "logger.h"
#include "communication/commands.h"
#include "communication/communication.h"
#include <cstdint>
#include <stdint.h>
#include <Arduino.h>

namespace WalkieTalkie {
  static inline void WaitingSTXRoutine(byte *b) {
    LOG_TRACE(F("First byte is: %d\n"), *b);
    if (*b == STX) {
      state = RecvCMD;
      resetBuffer();
    }  
  }

  static inline void ResetStateMachine() {
    state = WaitingSTX;
    resetBuffer();
  }

  static inline bool validCmd(uint8_t* cmd) {
    return !(*cmd == 0 || *cmd > CMDHealthCheck);
  }

  static inline void RecvCMDRoutine(byte *b) {
    LOG_TRACE(F("Reading the command byte\n"));

    uint8_t cmdVal = Command(*b);
    if (!validCmd(&cmdVal)) {
      LOG_TRACE(F("Invalid CMD byte: 0x%02x. Resetting parser.\n"), cmdVal);
      ResetStateMachine();
      return;
    }

    LOG_TRACE(F("  Command: %d\n"), *b);
    tempCommand = (Command)cmdVal;
    state = RecvLen;

    resetBuffer();
  }

  static inline void RecvLenRoutine(byte *b) {
    LOG_TRACE(F("Reading the len\n"));
    buffer[bufferIndex++] = *b;
    // we are currently using a int16_t for the len so: 2 bytes
    if (bufferIndex > 1) {
      len = buffer[0] | (buffer[1] << 8);

      if (len > 2056 || len == 0) {
        LOG_WARN(F("Corrupt length received: %d. Resetting parser.\n"), len);
        ResetStateMachine();
        return;
      }

      LOG_TRACE(F("Len: %d\n"), len);
      state = RecvPayload;
      resetBuffer();
    }
  }

  static inline void RecvPayloadRoutine(uint8_t *payload, byte *b) {
    LOG_TRACE(F("Reading payload: %-.3d %s 0x%02x\n"), bufferIndex, " - ", *b);

    buffer[bufferIndex++] = *b;
    if (bufferIndex == len) {
      // put the buffer data somewhere
      memcpy(payload, buffer, len);
      state = RecvCRC;
      resetBuffer();
    }
  }

  static inline int RecvCRCRoutine(byte *b) {
    crc = *b;
    LOG_TRACE(F("Reacing CRC: %d\n"), crc);

    state = RecvETX;
    resetBuffer();

    return 0;
  }

  static inline int RecvETXRoutine(Command *command, uint8_t *payload, byte *b) {
    LOG_TRACE(F("READING ETX\n"));
    state = WaitingSTX;

    uint8_t computedCRC = CRC8(payload, len);
    if (*b != ETX) {
      LOG_TRACE(F("Failure, last byte was: %d\n"), *b);
      return -1;
    } else if (crc != computedCRC) {
      LOG_TRACE(F("CRC don't match. Expected: %d, got: %d\n"), crc, computedCRC);
      return -2;
    } else {
      *command = tempCommand;
      return len;
    }
  }

  int16_t RecvStream(Command *command, uint8_t *payload, uint16_t payloadMax) {
    if (state != WaitingSTX && (millis() - lastByteTime > SERIAL_TIMEOUT_MS)) {
      state = WaitingSTX;
      resetBuffer();
    }

    while (Serial.available() > 0) {
      lastByteTime = millis();
      uint8_t byte = Serial.read();

      switch(state) {
        case WaitingSTX: {
          WaitingSTXRoutine(&byte);
          break;
        }

        case RecvCMD: {
          RecvCMDRoutine(&byte);
          break;
        }

        case RecvLen: {
          RecvLenRoutine(&byte);
          break;
        }

        case RecvPayload: {
          RecvPayloadRoutine(payload, &byte);
          break;
        }

        case RecvCRC: {
          RecvCRCRoutine(&byte);
          break;
        }

        case RecvETX: {
          return RecvETXRoutine(command, payload, &byte);
        }
      }
    }

    return 0;
  }
};
