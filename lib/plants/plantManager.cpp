#include "plantManager.h"

static const WateringLookupEntry wateringLookup[] PROGMEM = {
    {5, 500},
    {10, 600},
    {15, 700},
    {20, 800},
    {25, 900},
    {30, 1000},
    {40, 1100},
    {50, 1200},
    {60, 1300},
    {70, 1400},
    {80, 1500},
    {90, 1600},
    {100, 1700},
    {110, 1800},
    {120, 1900},
    {130, 2000},
    {140, 2100},
    {150, 2200},
    {160, 2300},
    {170, 2400},
    {180, 2500},
    {190, 2600},
    {200, 2700},
};

// id, sunny hours, water limit, water ml, ideal humi (*10), ideal temp (*10), ideal soil temp (*10)
static const PlantConfig library[] PROGMEM = {
    {0, 12, 50, 10, 500, 200, 300}, // tomato ID: 0
    {1, 14, 30, 15, 400, 180, 260}, // chili  ID: 1
    {2, 6, 20, 8, 300, 190, 240},   // mint   ID: 2
    {3, 8, 25, 10, 200, 180, 250},  // basil  ID: 3
};

PlantManager::PlantManager()
{
}

bool PlantManager::getPlantConfig(uint8_t index, PlantConfig &out) const
{
    const uint8_t count = sizeof(library) / sizeof(library[0]);
    if (index >= count)
    {
        return false;
    }

    memcpy_P(&out, &library[index], sizeof(PlantConfig));
    return true;
}

uint32_t PlantManager::getWateringMs(uint16_t waterMl) const
{
    WateringLookupEntry entry;
    const uint32_t count = sizeof(wateringLookup) / sizeof(entry);

    for (uint8_t i = 0; i < count; ++i)
    {
        memcpy_P(&entry, &wateringLookup[i], sizeof(entry));

        if (waterMl <= entry.waterMl)
        {
            return entry.milliseconds;
        }
    }

    memcpy_P(&entry, &wateringLookup[count - 1], sizeof(entry));
    return entry.milliseconds;
}