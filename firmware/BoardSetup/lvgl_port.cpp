#include "lvgl_port.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>

#include "board_config.h"
#include "board_display.h"
#include "board_touch.h"

namespace lvglPort {
  static constexpr int bufferLines = 48;

  static bool (*accept)() = nullptr;
  static bool down = false;
  static bool ignored = false;
  // Whether a finger was seen since LVGL last asked, so that a tap during a redraw is not lost.
  static bool waiting = false;
  static touchPanel::Point lastPoint;

  static uint32_t tick() {
    return millis();
  }

  static void sampleTouch() {
    touchPanel::Point point;
    if (touchPanel::read(point)) {
      lastPoint = point;
      waiting = true;
    }
  }

  static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels) {
    boardDisplay::draw(area->x1, area->y1, lv_area_get_width(area), lv_area_get_height(area), reinterpret_cast<uint16_t *>(pixels));
    // A redraw of the whole screen takes about 90ms, so the finger is also looked for between its blocks.
    sampleTouch();
    lv_display_flush_ready(display);
  }

  // The panel controllers need windows that start on an even pixel and have an even size.
  static void roundArea(lv_event_t *event) {
    lv_area_t *area = static_cast<lv_area_t *>(lv_event_get_param(event));
    area->x1 &= ~1;
    area->y1 &= ~1;
    area->x2 |= 1;
    area->y2 |= 1;
  }

  static void readTouch(lv_indev_t *device, lv_indev_data_t *data) {
    sampleTouch();
    bool pressed = waiting;
    waiting = false;
    if (pressed) {
      if (!down && accept != nullptr && !accept()) {
        ignored = true;
      }
    } else {
      ignored = false;
    }
    down = pressed;
    data->point.x = lastPoint.x;
    data->point.y = lastPoint.y;
    data->state = pressed && !ignored ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
  }

  bool begin(bool (*acceptTouch)()) {
    accept = acceptTouch;
    lv_init();
    lv_tick_set_cb(tick);
    size_t size = screenSize * bufferLines * sizeof(uint16_t);
    void *buffer = heap_caps_malloc(size, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (buffer == nullptr) {
      buffer = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    }
    if (buffer == nullptr) {
      return false;
    }
    lv_display_t *display = lv_display_create(screenSize, screenSize);
    lv_display_set_flush_cb(display, flush);
    lv_display_set_buffers(display, buffer, nullptr, size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_add_event_cb(display, roundArea, LV_EVENT_INVALIDATE_AREA, nullptr);
    lv_indev_t *input = lv_indev_create();
    lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(input, readTouch);
    return true;
  }

  void update() {
    lv_timer_handler();
  }
}
