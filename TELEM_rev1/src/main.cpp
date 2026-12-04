#include "can.h"

void setup() {
    Serial.begin(115200);

    // Serial2 is connected to the XBee module.
    Serial2.begin(115200);

    delay(2000);

    g_can.initialize(CAN_BAUD);
}

void loop() {
    g_can.service();

    CanRxFrame frame;

    while (g_can.pop(frame)) {
        g_can.print(frame.msg); // for debugging
        g_can.parse(frame.msg);
    }
}
