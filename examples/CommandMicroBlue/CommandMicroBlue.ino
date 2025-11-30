#include "ProjectTemplateMicroBlue.h"

#define PRINT_RECV_DTO_DATA

CommandMicroBlue<String> bleTransport({
                                            {"on", COMMAND_TURN_ON},
                                            {"off", COMMAND_TURN_OFF},
                                            {"d1", COMMAND_GAMEPAD}
                                        }, "NB-DIY");

void consumeCommandBool(CommandIdEnum commandId, bool value) {
#ifdef PRINT_RECV_DTO_DATA
    Serial.print("consumeCommandBool: ");
    Serial.print(", commandId: ");
    Serial.print(commandIdToStr(commandId));
    Serial.print(", value: ");
    Serial.print(value ? "true" : "false");
    Serial.println();
#endif
}

void consumeCommandGamepad(CommandIdEnum commandId, int x, int y) {
#ifdef PRINT_RECV_DTO_DATA
    Serial.print("consumeCommandGamepad: ");
    Serial.print(", commandId: ");
    Serial.print(commandIdToStr(commandId));
    Serial.print(", x: ");
    Serial.print(x);
    Serial.print(", y: ");
    Serial.print(y);
    Serial.println();
#endif
}

void setup() {
#ifdef LOG_DEBUG
    Serial.begin(115200);
#endif
    bleTransport.start(0, 3, -1, true);
}

void loop() {
    RTOSLooperMessageBuffer::instance().loop();
}
