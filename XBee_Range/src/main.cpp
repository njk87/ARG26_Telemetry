#include <Arduino.h>
#include <Entropy.h>

namespace {
constexpr uint32_t sampleIntervalMs = 100;
constexpr size_t payloadBytes = 128;
constexpr char crcSuffix[] = ",\"crc\":\"00000000\"}";
constexpr size_t suffixOffset = payloadBytes - (sizeof(crcSuffix) - 1);
constexpr size_t crcOffset = payloadBytes - 10;

uint32_t bootId;
uint32_t sequence;
uint32_t lastSample;

void seal(char* payload)
{
    // CRC-32/ISO-HDLC over the record with its CRC digits still set to zero.
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0; i < payloadBytes; ++i) {
        crc ^= static_cast<uint8_t>(payload[i]);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
        }
    }
    crc = ~crc;
    constexpr char digits[] = "0123456789ABCDEF";
    for (size_t i = 0; i < 8; ++i) {
        payload[crcOffset + i] = digits[(crc >> (28 - 4 * i)) & 0xf];
    }
}
}

void setup()
{
    Serial.begin(115200);
    Serial2.begin(115200); // UART wired to the ARG26 transmitter XBee.
    Entropy.Initialize();
    bootId = Entropy.random();
    delay(2000); // Match the original board's power-up delay.
    lastSample = millis();
}

void loop()
{
    const uint32_t now = millis();
    const uint32_t slots = (now - lastSample) / sampleIntervalMs;
    if (!slots) return;
    lastSample += slots * sampleIntervalMs;
    sequence += slots;

    // Twenty-second cycle of synthetic telemetry.
    const unsigned phase = sequence % 200;
    const unsigned throttle = phase <= 100 ? phase : 200 - phase;
    const unsigned rpm = 1000 + 60 * throttle;
    const unsigned tempC = 80 + throttle / 10;
    char record[payloadBytes + 1];
    const int headerLength = snprintf(record, sizeof(record),
        "{\"v\":2,\"boot\":%lu,\"seq\":%lu,\"uptime_ms\":%lu,"
        "\"rpm\":%u,\"throttle_pct\":%u,\"temp_c\":%u",
        static_cast<unsigned long>(bootId), static_cast<unsigned long>(sequence),
        static_cast<unsigned long>(now), rpm, throttle, tempC);
    if (headerLength < 0 || static_cast<size_t>(headerLength) > suffixOffset) return;
    memset(record + headerLength, ' ', suffixOffset - headerLength);
    memcpy(record + suffixOffset, crcSuffix, sizeof(crcSuffix));
    seal(record);
    record[payloadBytes] = '\n';

    const auto* bytes = reinterpret_cast<const uint8_t*>(record);
    Serial2.write(bytes, sizeof(record));
    if (Serial && Serial.availableForWrite() >= static_cast<int>(sizeof(record))) {
        Serial.write(bytes, sizeof(record));
    }
}
