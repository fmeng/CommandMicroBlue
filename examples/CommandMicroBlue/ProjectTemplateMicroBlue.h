#pragma once

#define COMMAND_ID_LIST \
X(COMMAND_TURN_ON)     /*turn on*/  \
X(COMMAND_TURN_OFF)         /*turn off*/  \
X(COMMAND_GAMEPAD) /*gamepad*/

#include <Arduino.h>
#include "CommandIdEnum.h"
#include "CommandMicroBlue.h"

void consumeCommandBool(CommandIdEnum commandId, bool value);

void consumeCommandGamepad(CommandIdEnum commandId, int x, int y);

inline void internal_consumeCommandBool(const CommandIdEnum commandId, const uint8_t *p_commandValue, size_t valueSize) {
    String valueStr = TypeArrayUtils<String>::bytes2ObjCopy(p_commandValue, valueSize);
    valueStr.trim();
    consumeCommandBool(commandId, valueStr == "1");
}

inline void internal_consumeCommandGamepad(const CommandIdEnum commandId, const uint8_t *p_commandValue, size_t valueSize) {
    String valueStr = TypeArrayUtils<String>::bytes2ObjCopy(p_commandValue, valueSize);
    valueStr.trim();
    const int commaIndex = valueStr.indexOf(',');
    const int x = valueStr.substring(0, commaIndex).toInt();
    const int y = valueStr.substring(commaIndex + 1).toInt();
    consumeCommandGamepad(commandId, x, y);
}

REGISTER_COMMAND_HANDLER(CommandIdEnum::COMMAND_TURN_ON, internal_consumeCommandBool);

REGISTER_COMMAND_HANDLER(CommandIdEnum::COMMAND_TURN_OFF, internal_consumeCommandBool);

REGISTER_COMMAND_HANDLER(CommandIdEnum::COMMAND_GAMEPAD, internal_consumeCommandGamepad);
