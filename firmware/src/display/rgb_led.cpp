#include "rgb_led.h"
#include <Adafruit_NeoPixel.h>
#include "pins.h"
#include "logger.h"

static Adafruit_NeoPixel px(1, PIN_RGB, NEO_GRB + NEO_KHZ800);

static void set(uint8_t r, uint8_t g, uint8_t b) {
    px.setBrightness(20);
    px.setPixelColor(0, px.Color(r, g, b));
    px.show();
}

InitResult initRGB() {
    px.begin();
    px.show();
    LOG_INFO("RGB", "Initialised on GPIO%d", PIN_RGB);
    return InitResult::OK;
}

void ledBooting()  { set(0,   0,   255); }
void ledReading()  { set(0,   60,  180); }
void ledClean()    { set(0,   220, 0  ); }
void ledWarning()  { set(255, 100, 0  ); }
void ledAlert()    { set(255, 0,   0  ); }
void ledSending()  { set(200, 0,   200); }
void ledRain()     { set(0,   180, 255); }
void ledError()    { set(255, 255, 255); }
void ledOff()      { set(0,   0,   0  ); }