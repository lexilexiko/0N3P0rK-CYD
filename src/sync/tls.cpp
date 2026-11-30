#include "tls.h"
#include "net_io.h"
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include <multi_heap.h>
#include <mbedtls/platform.h>
#include <string.h>
#include <stdlib.h>

namespace Tls {
void arenaBegin(void*, size_t) {}
void arenaEnd() {}
bool arenaActive(){return false;}

bool streamFile(WiFiClientSecure& client, File& file, size_t fileSize,
                char* outError, size_t outErrorLen) {
    uint8_t chunk[1460];
    size_t left = fileSize;
    size_t sent = 0;
    ioXfer().sent = 0;
    ioXfer().size = (uint32_t)fileSize;
    ioXferPaint(true);
    while (left > 0) {
        if (ESP.getFreeHeap() < 16000) {
            client.flush();
            uint32_t t0 = millis();
            while (ESP.getFreeHeap() < 16000 && millis() - t0 < 800) {
                if (!client.connected()) break;
                delay(20);
                yield();
            }
            if (ESP.getFreeHeap() < 12000) {
                snprintf(outError, outErrorLen, "heap low");
                file.close();
                client.stop();
                return false;
            }
        }
        if (!client.connected()) {
            snprintf(outError, outErrorLen, "lost @%u", (unsigned)sent);
            file.close();
            client.stop();
            return false;
        }
        size_t n = left > sizeof(chunk) ? sizeof(chunk) : left;
        size_t rd = file.read(chunk, n);
        if (rd == 0) {
            snprintf(outError, outErrorLen, "sd read");
            file.close();
            client.stop();
            return false;
        }
        if (!ioWriteAll(client, chunk, rd)) {
            snprintf(outError, outErrorLen, "tls write");
            file.close();
            client.stop();
            return false;
        }
        sent += rd;
        left -= rd;
        ioXfer().sent = (uint32_t)sent;
        ioXferPaint(false);
        yield();
    }
    file.close();
    ioXfer().sent = (uint32_t)fileSize;
    ioXferPaint(true);
    return true;
}

}  // namespace Tls
