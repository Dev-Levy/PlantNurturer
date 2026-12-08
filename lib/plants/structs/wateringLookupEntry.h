#pragma once
#include <Arduino.h>

struct WateringLookupEntry
{
    uint16_t waterMl;
    uint32_t milliseconds;
};
