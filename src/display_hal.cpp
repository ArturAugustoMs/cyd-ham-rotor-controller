#include "display_hal.h"

#include <LovyanGFX.hpp>
#include "app_config.h"
#include "board_pins.h"

namespace {

class CydDisplay : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _panel;
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
  lgfx::Touch_XPT2046 _touch;

 public:
  CydDisplay() {
    {
      auto cfg = _bus.config();
      cfg.spi_host = HSPI_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 20000000;  // lower for stability/glitch reduction
      cfg.freq_read = 16000000;
      cfg.spi_3wire = false;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = PIN_TFT_SCLK;
      cfg.pin_mosi = PIN_TFT_MOSI;
      cfg.pin_miso = PIN_TFT_MISO;
      cfg.pin_dc = PIN_TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }

    {
      auto cfg = _panel.config();
      cfg.pin_cs = PIN_TFT_CS;
      cfg.pin_rst = PIN_TFT_RST;
      cfg.pin_busy = -1;
      cfg.panel_width = 240;
      cfg.panel_height = 320;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = 2;   // common for CYD ILI9341 single USB
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = false;
      cfg.invert = false;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel.config(cfg);
    }

    {
      auto cfg = _light.config();
      cfg.pin_bl = PIN_TFT_BL;
      cfg.invert = false;
      cfg.freq = 12000;
      cfg.pwm_channel = 7;
      _light.config(cfg);
      _panel.setLight(&_light);
    }

    {
      auto cfg = _touch.config();
      cfg.x_min = 200;
      cfg.x_max = 3900;
      cfg.y_min = 200;
      cfg.y_max = 3900;
      cfg.pin_int = PIN_TOUCH_IRQ;
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      cfg.spi_host = VSPI_HOST;
      cfg.freq = 1000000;
      cfg.pin_sclk = PIN_TOUCH_CLK;
      cfg.pin_mosi = PIN_TOUCH_MOSI;
      cfg.pin_miso = PIN_TOUCH_MISO;
      cfg.pin_cs = PIN_TOUCH_CS;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }

    setPanel(&_panel);
  }
};

CydDisplay gDisplay;
DisplayStatus gStatus;

}  // namespace

bool displayInit() {
  gStatus.lastError = "";
  if (!gDisplay.init()) {
    gStatus.initialized = false;
    gStatus.lastError = "LovyanGFX init failed";
    return false;
  }

  gDisplay.setRotation(1);
  gDisplay.setBrightness(255);
  gDisplay.setColorDepth(16);
  gDisplay.fillScreen(TFT_BLACK);
  gDisplay.setTextWrap(false);
  gDisplay.setTextSize(1);

  gStatus.initialized = true;
  gStatus.width = gDisplay.width();
  gStatus.height = gDisplay.height();
  gStatus.rotation = 1;
  gStatus.driver = "ILI9341-manual";
  return true;
}

void displaySetBacklight(uint8_t brightness) {
  if (!gStatus.initialized) return;
  gDisplay.setBrightness(brightness);
}

void displayDrawBootScreen(const char* msg) {
  if (!gStatus.initialized) return;
  gDisplay.fillScreen(TFT_BLACK);
  gDisplay.setTextColor(TFT_CYAN, TFT_BLACK);
  gDisplay.setTextDatum(textdatum_t::middle_center);
  gDisplay.drawString(APP_NAME, gDisplay.width() / 2, 40);
  gDisplay.setTextColor(TFT_WHITE, TFT_BLACK);
  gDisplay.drawString(msg ? msg : "", gDisplay.width() / 2, 80);
  gDisplay.drawString("Safety: rotor power disabled", gDisplay.width() / 2, 120);
  gDisplay.setTextDatum(textdatum_t::top_left);
}

DisplayStatus displayGetStatus() { return gStatus; }

LGFX_Device& displayGetDevice() { return gDisplay; }