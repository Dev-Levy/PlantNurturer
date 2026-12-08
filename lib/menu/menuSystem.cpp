#include <avr/pgmspace.h>
#include <EEPROM.h>
#include "MenuSystem.h"

MenuSystem *globalMenuPtr = nullptr;

MenuSystem::MenuSystem(TimeManager &time, DisplayManager &display, SensorManager &sensor, ActuatorManager &actuator, PlantManager &plant)
    : time(time), display(display),
      sensor(sensor), actuator(actuator),
      plant(plant)
{
}

void MenuSystem::begin()
{
    // saveSettings();
    loadSettings();

    globalMenuPtr = this;
    currentPage = &homePage;
    time.updateTime();

    draw();
}

void MenuSystem::processKey(KeyPress key)
{
    uint8_t count = pgm_read_byte(&(currentPage->itemCount));

    bool isPlantPage = (currentPage == &tomatoPage || currentPage == &chiliPage || currentPage == &mintPage || currentPage == &basilPage);

    if (isEditing)
    {
        if (key == KeyPress::SELECT) // Save
        {
            isEditing = false;
            saveSettings();
            draw();
        }
        else // Edit
        {
            handleEditing(key);
        }
        return;
    }

    switch (key)
    {
    case KeyPress::UP:
    {
        currentCursor = (currentCursor == 0) ? count - 1 : currentCursor - 1;
        break;
    }
    case KeyPress::DOWN:
    {
        currentCursor = (currentCursor == count - 1) ? 0 : currentCursor + 1;
        break;
    }
    case KeyPress::SELECT:
    {
        const MenuItem *items = (const MenuItem *)pgm_read_ptr(&(currentPage->items));

        const MenuPage *targetPage = (const MenuPage *)pgm_read_ptr(&(items[currentCursor].targetPage));
        void (*callback)(void *) = (void (*)(void *))pgm_read_ptr(&(items[currentCursor].callback));
        void *ctx = (void *)pgm_read_ptr(&(items[currentCursor].callbackContext));

        if (isPlantPage && currentCursor <= PLANT_PAGE_VALUE_ITEMS - 1)
        {
            isEditing = true;
        }
        else if (currentPage == &plantsPage && currentCursor < PLANTS_PAGE_ITEMS - 1)
        {
            activePlantIndex = currentCursor;

            if (selectedPlantPages[activePlantIndex] == nullptr)
            {
                currentPage = &selectPlantPage;
                currentCursor = 0;
            }
            else
            {
                currentPage = selectedPlantPages[activePlantIndex];
                currentCursor = 0;
            }
        }
        else if (targetPage)
        {
            currentPage = targetPage;
            currentCursor = 0;
        }
        else if (callback)
        {
            callback(ctx);
        }
        break;
    }
    default:
        break;
    }
}

void MenuSystem::refresh()
{
    // refresh every minute (with some buffer)
    if (currentPage == &homePage && millis() - lastHomeRefresh > 60500)
    {
        time.updateTime();
        drawTimeRow();
        lastHomeRefresh = millis();
    }

    // refresh every SENSOR_READ_WAIT_TIME seconds
    if (currentPage == &sensorPage && millis() - lastSensorRefresh > SENSOR_READ_WAIT_TIME * 1000UL)
    {
        currentReading = sensor.readAll();
        drawSensorPageMenuItems();
        lastSensorRefresh = millis();
    }
}

void MenuSystem::draw()
{
    const __FlashStringHelper *title = (const __FlashStringHelper *)pgm_read_ptr(&(currentPage->title));

    display.clearScreen();
    display.printTitle(title);

    if (currentPage == &homePage)
    {
        drawTimeRow();
        drawGrowingRow();
        drawHomePageMenuItems();
    }
    else if (currentPage == &plantsPage)
    {
        drawPlantsPageMenuItems();
    }
    else if (currentPage == &tomatoPage || currentPage == &chiliPage || currentPage == &mintPage || currentPage == &basilPage)
    {
        drawPlantPageMenuItems();
    }
    else if (currentPage == &sensorPage)
    {
        drawSensorPageMenuItems();
    }
    else
    {
        drawMenuItems();
    }
}

void MenuSystem::saveSettings()
{
    DEBUG_PRINTLN(F("Saving"));

    SettingsSave data;
    data.magic = 0xABCD;

    data.mainPlantIndex = mainPlantIndex;
    data.selectedPlantConfig = selectedPlantConfig;
    time.getGrowthStartTime(data.growthStartTime);

    for (uint8_t i = 0; i < PLANT_COUNT; i++)
    {
        data.configs[i] = storedConfigs[i];

        if (selectedPlantPages[i] == &tomatoPage)
            data.plantIds[i] = TOMATO_CONFIG_ID;
        else if (selectedPlantPages[i] == &chiliPage)
            data.plantIds[i] = CHILI_CONFIG_ID;
        else if (selectedPlantPages[i] == &mintPage)
            data.plantIds[i] = MINT_CONFIG_ID;
        else if (selectedPlantPages[i] == &basilPage)
            data.plantIds[i] = BASIL_CONFIG_ID;
        else
            data.plantIds[i] = -1;
    }

    EEPROM.put(EEPROM_ADDR, data);
}

void MenuSystem::loadSettings()
{
    DEBUG_PRINTLN(F("Loading"));

    SettingsSave data;
    EEPROM.get(EEPROM_ADDR, data);

    if (data.magic != 0xABCD)
        return;

    mainPlantIndex = data.mainPlantIndex;
    selectedPlantConfig = data.selectedPlantConfig;
    time.setGrowthStartTime(data.growthStartTime);

    for (uint8_t i = 0; i < PLANT_COUNT; i++)
    {
        storedConfigs[i] = data.configs[i];

        switch (data.plantIds[i])
        {
        case TOMATO_CONFIG_ID:
            selectedPlantPages[i] = &tomatoPage;
            break;
        case CHILI_CONFIG_ID:
            selectedPlantPages[i] = &chiliPage;
            break;
        case MINT_CONFIG_ID:
            selectedPlantPages[i] = &mintPage;
            break;
        case BASIL_CONFIG_ID:
            selectedPlantPages[i] = &basilPage;
            break;
        default:
            selectedPlantPages[i] = nullptr;
            break;
        }
    }
}

void MenuSystem::handleEditing(KeyPress key)
{
    PlantConfig &cfg = storedConfigs[activePlantIndex];
    int8_t dir = (key == KeyPress::UP) ? 1 : -1;

    switch (currentCursor)
    {
    case 0:
        cfg.sunnyHours = constrain(cfg.sunnyHours + dir, 0, 24);
        break;
    case 1:
        cfg.waterLimit = constrain(cfg.waterLimit + (dir * 5), 5, 95);
        break;
    case 2:
        cfg.waterMl = constrain(cfg.waterMl + (dir * 5), 5, 200);
        break;
    case 3:
        cfg.idealTemp = constrain(cfg.idealTemp + (dir * 5), 0, 500);
        break;
    case 4:
        cfg.idealSoilTemp = constrain(cfg.idealSoilTemp + (dir * 5), 0, 500);
        break;
    }
}

void MenuSystem::drawTimeRow()
{
    int yPos = 2 * LINE_HEIGHT;

    display.fillRectangle(0, yPos - PADDING, display.getWidth(), LINE_HEIGHT, ST77XX_BLACK);
    display.setTextColor(ST77XX_WHITE);
    display.setCursor(4, yPos);
    display.setTextSize(1);

    display.print(getMonthName(time.getMonth()));
    display.print(F(" "));
    print2Digits(time.getDay());
    display.print(F(". | "));
    print2Digits(time.getHour());
    display.print(F(":"));
    print2Digits(time.getMinute());
    display.print(F(" | Week "));
    display.print(time.getGrowthWeek(time.getUnixNow()));
}

void MenuSystem::drawGrowingRow()
{
    int yPos = 3 * LINE_HEIGHT;

    display.fillRectangle(0, yPos - PADDING, display.getWidth(), LINE_HEIGHT, ST77XX_BLACK);
    display.setTextColor(ST77XX_WHITE);
    display.setCursor(4, yPos);
    display.setTextSize(1);

    if (mainPlantIndex >= 0 && selectedPlantPages[mainPlantIndex] != nullptr)
    {
        auto plantName = (const __FlashStringHelper *)pgm_read_ptr(&(selectedPlantPages[mainPlantIndex]->title));
        display.print(F("Growing: "));
        display.print(plantName);
    }
    else
    {
        display.print(F("Growing: ---"));
    }
}

void MenuSystem::drawHomePageMenuItems()
{
    const uint8_t count = pgm_read_byte(&(currentPage->itemCount));
    const MenuItem *items = (const MenuItem *)pgm_read_ptr(&(currentPage->items));

    for (uint8_t i = 0; i < count; i++)
    {
        bool isSelected = (i == currentCursor);
        int yPos = 4 * LINE_HEIGHT + (i * (LINE_HEIGHT + PADDING));

        auto *label = (const __FlashStringHelper *)pgm_read_ptr(&(items[i].label));

        setItemDrawingProps(isSelected, yPos);
        display.print(label);
    }
}

void MenuSystem::drawPlantsPageMenuItems()
{
    const uint8_t count = pgm_read_byte(&(currentPage->itemCount));
    const MenuItem *items = (const MenuItem *)pgm_read_ptr(&(currentPage->items));

    for (uint8_t i = 0; i < count; i++)
    {
        bool isSelected = (i == currentCursor);
        int yPos = 2 * LINE_HEIGHT + (i * (LINE_HEIGHT + PADDING));
        setItemDrawingProps(isSelected, yPos);

        if (i < PLANTS_PAGE_ITEMS - 1)
        {
            if (selectedPlantPages[i] != nullptr)
            {
                auto *title = (const __FlashStringHelper *)pgm_read_ptr(&(selectedPlantPages[i]->title));
                display.print(title);

                if (i == mainPlantIndex)
                {
                    display.setTextColor(isSelected ? ST77XX_BLACK : ST77XX_YELLOW);
                    display.print(F(" *"));
                }
            }
            else
            {
                auto *label = (const __FlashStringHelper *)pgm_read_ptr(&(items[i].label));
                display.print(label);
            }
        }
        else
        {
            auto *label = (const __FlashStringHelper *)pgm_read_ptr(&(items[i].label));
            display.print(label);
        }
    }
}

void MenuSystem::drawPlantPageMenuItems()
{
    const uint8_t count = pgm_read_byte(&(currentPage->itemCount));
    const MenuItem *items = (const MenuItem *)pgm_read_ptr(&(currentPage->items));

    const PlantConfig &cfg = storedConfigs[activePlantIndex];

    uint8_t startY = 2 * LINE_HEIGHT;
    uint8_t topIndex = (currentCursor / MAX_VISIBLE) * MAX_VISIBLE;

    for (uint8_t i = 0; i < MAX_VISIBLE; i++)
    {
        uint8_t itemIndex = topIndex + i;
        uint8_t yPos = startY + (i * LINE_HEIGHT);
        bool isSelected = (currentCursor == itemIndex);

        if (itemIndex < count)
        {
            auto *label = (const __FlashStringHelper *)pgm_read_ptr(&(items[itemIndex].label));

            setItemDrawingProps(isSelected, yPos);
            display.print(label);

            switch (itemIndex)
            {
            case 0: // Sunny Hours
                display.print(cfg.sunnyHours);
                display.print(F(" h"));
                break;
            case 1: // Water limit
                display.print(cfg.waterLimit);
                display.print(F(" %"));
                break;
            case 2: // Water Ml
                display.print(cfg.waterMl);
                display.print(F(" ml"));
                break;
            case 3: // Ideal Temp
                display.print(cfg.idealTemp / 10);
                display.print(F("."));
                display.print(cfg.idealTemp % 10 < 0 ? -cfg.idealTemp % 10 : cfg.idealTemp % 10);
                display.print(F(" C"));
                break;
            case 4: // Ideal Soil Temp
                display.print(cfg.idealSoilTemp / 10);
                display.print(F("."));
                display.print(cfg.idealSoilTemp % 10 < 0 ? -cfg.idealSoilTemp % 10 : cfg.idealSoilTemp % 10);
                display.print(F(" C"));
                break;
            default:
                // A Start, Remove, Back
                break;
            }
        }
        else
        {
            display.fillRectangle(0, yPos - PADDING, display.getWidth(), LINE_HEIGHT, ST77XX_BLACK);
        }
    }
}

void MenuSystem::drawSensorPageMenuItems()
{
    const uint8_t count = pgm_read_byte(&(currentPage->itemCount));
    const MenuItem *items = (const MenuItem *)pgm_read_ptr(&(currentPage->items));

    uint8_t startY = 2 * LINE_HEIGHT;
    uint8_t topIndex = (currentCursor / MAX_VISIBLE) * MAX_VISIBLE;

    for (uint8_t i = 0; i < MAX_VISIBLE; i++)
    {
        uint8_t itemIndex = topIndex + i;
        uint8_t yPos = startY + (i * LINE_HEIGHT);
        bool isSelected = (currentCursor == itemIndex);

        if (itemIndex < count)
        {
            auto *label = (const __FlashStringHelper *)pgm_read_ptr(&(items[itemIndex].label));
            setItemDrawingProps(isSelected, yPos);
            display.print(label);

            switch (itemIndex)
            {
            case 0:
                display.print(currentReading.light ? F("LIGHT") : F("DARK"));
                break;
            case 1:
                display.print(currentReading.lightLux);
                display.print(F(" lux"));
                break;
            case 2:
                printFixedPoint(currentReading.airTemp);
                display.print(F(" C"));
                break;
            case 3:
                printFixedPoint(currentReading.airHumidity);
                display.print(F(" %"));
                break;
            case 4:
                display.print(currentReading.soilMoisture);
                display.print(F(" %"));
                break;
            case 5:
                display.print(currentReading.soilMoistureAnalog);
                break;
            case 6:
                printFixedPoint(currentReading.soilTemp);
                display.print(F(" C"));
                break;
            default:
                break;
            }
        }
        else
        {
            display.fillRectangle(0, yPos - PADDING, display.getWidth(), LINE_HEIGHT, ST77XX_BLACK);
        }
    }
}

void MenuSystem::drawMenuItems()
{
    const uint8_t count = pgm_read_byte(&(currentPage->itemCount));
    const MenuItem *items = (const MenuItem *)pgm_read_ptr(&(currentPage->items));

    uint8_t startY = 2 * LINE_HEIGHT;
    uint8_t topIndex = (currentCursor / MAX_VISIBLE) * MAX_VISIBLE;

    for (uint8_t i = 0; i < MAX_VISIBLE; i++)
    {
        uint8_t itemIndex = topIndex + i;
        uint8_t yPos = startY + (i * LINE_HEIGHT);

        if (itemIndex < count)
        {
            bool isSelected = (currentCursor == itemIndex);
            auto *label = (const __FlashStringHelper *)pgm_read_ptr(&(items[itemIndex].label));

            setItemDrawingProps(isSelected, yPos);
            display.print(label);
        }
        else
        {
            display.fillRectangle(0, yPos - PADDING, display.getWidth(), LINE_HEIGHT, ST77XX_BLACK);
        }
    }
}

void MenuSystem::setItemDrawingProps(bool isSelected, uint8_t y)
{
    if (isSelected)
    {
        if (isEditing)
        {
            display.fillRectangle(0, y - 2, display.getWidth(), LINE_HEIGHT, ST77XX_YELLOW);
        }
        else
        {
            display.fillRectangle(0, y - 2, display.getWidth(), LINE_HEIGHT, ST77XX_WHITE);
        }
        display.setTextColor(ST77XX_BLACK);
        display.setCursor(2, y);
        display.setTextSize(1);
        display.print(F("> "));
    }
    else
    {
        display.fillRectangle(0, y - 2, display.getWidth(), LINE_HEIGHT, ST77XX_BLACK);
        display.setTextColor(ST77XX_WHITE);
    }
    display.setCursor(10, y);
    display.setTextSize(1);
}

void MenuSystem::print2Digits(uint8_t value)
{
    if (value < 10)
    {
        display.print(F("0"));
    }
    display.print(value);
}

const char *MenuSystem::getMonthName(uint8_t month)
{
    static const char *months[] = {
        "Inv",
        "Jan", "Feb", "Mar",
        "Apr", "May", "Jun",
        "Jul", "Aug", "Sep",
        "Oct", "Nov", "Dec"};

    if (month > 12)
    {
        return months[0];
    }

    return months[month];
}

void MenuSystem::printFixedPoint(int16_t value)
{
    display.print(value / 10);
    display.print(F("."));
    display.print(abs(value % 10));
}