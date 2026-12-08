#include "timeManager.h"

TimeManager::TimeManager()
    : isRTCInitialized(false),
      growthStartTime(DateTime(2026, 4, 1, 12, 0, 0).unixtime())
{
}

bool TimeManager::begin()
{
    if (!rtc.begin())
    {
        return false;
    }
    if (!rtc.isrunning())
    {
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    // growthStartTime = DateTime(2026, 4, 1, 12, 0, 0).unixtime();
    // rtc.adjust(DateTime(2026, 6, 26, 23, 53, 0));
    isRTCInitialized = true;
    return true;
}

void TimeManager::updateTime()
{
    now = rtc.now();
}

void TimeManager::forceTimeSync()
{
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}

uint8_t TimeManager::getGrowthWeek(uint32_t currentTime)
{
    if (growthStartTime == 0 || currentTime < growthStartTime)
    {
        return 1;
    }

    uint32_t diffInSeconds = currentTime - growthStartTime;

    return isRTCInitialized ? (diffInSeconds / SECONDS_IN_A_WEEK) + 1 : 0;
}

void TimeManager::resetGrowthWeek(uint32_t currentTime)
{
    growthStartTime = currentTime;
}