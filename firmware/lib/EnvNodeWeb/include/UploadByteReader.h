// EnvNode: see repository LICENSE.
#pragma once
#include <Arduino.h>

namespace EnvNode {
// Multipart bodies are read synchronously, so a timeout in loop() cannot fire.
// Bound only the wait for the next byte, never the duration of a valid upload.
constexpr uint32_t UploadIdleMs = 15000;

template<class Client>
int readUploadByte(Client& client) {
    int value = client.read();
    if (value >= 0) return value;
    const uint32_t started = millis();
    while (client.connected()) {
        if (uint32_t(millis() - started) >= UploadIdleMs) {
            client.stop();
            return -1;
        }
        delay(2);
        value = client.read();
        if (value >= 0) return value;
    }
    return -1;
}
}
