#pragma once

#ifdef USE_ESP32

#include <atomic>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "esphome/components/display/display.h"
#include "esphome/components/spi/spi.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

namespace esphome::axs15231_frame {

static constexpr int WIDTH = 320;
static constexpr int HEIGHT = 480;
static constexpr size_t ROW_BYTES = WIDTH * 2;
static constexpr size_t FRAME_BYTES = ROW_BYTES * HEIGHT;

// The panel does not reliably honour partial address windows, so it must be
// sent whole frames. That does not mean LVGL has to *render* whole frames:
// draw_pixels_at() only copies the dirty pieces into frame_, and update()
// hands the finished frame to a task on the other core.
//
// Requires `update_when_display_idle: true` on the lvgl component. It calls
// update() after each refresh and holds back the next one until is_idle(),
// i.e. until loop() has seen the transfer finish and disabled itself. That is
// also what keeps LVGL from writing to frame_ while it is being sent.
class Axs15231Frame final : public display::Display,
                            public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW,
                                                  spi::CLOCK_PHASE_LEADING, spi::DATA_RATE_40MHZ> {
 public:
  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;

  void set_log_stats(bool log_stats) { this->log_stats_ = log_stats; }
  // Call from lvgl on_draw_start so that log_stats can report render time.
  void mark_render_start() { this->render_start_us_ = micros(); }

  display::DisplayType get_display_type() override { return display::DisplayType::DISPLAY_TYPE_COLOR; }
  void draw_pixel_at(int x, int y, Color color) override;
  void draw_pixels_at(int x_start, int y_start, int w, int h, const uint8_t *ptr, display::ColorOrder order,
                      display::ColorBitness bitness, bool big_endian, int x_offset, int y_offset, int x_pad) override;

 protected:
  int get_width_internal() override { return WIDTH; }
  int get_height_internal() override { return HEIGHT; }

  void write_command_(uint8_t cmd, const uint8_t *data = nullptr, size_t len = 0);
  void init_panel_();
  void send_frame_();
  void start_send_();
  void report_stats_();
  static void send_task(void *arg);

  uint8_t *frame_{nullptr};   // full frame, PSRAM
  uint8_t *bounce_{nullptr};  // a few rows, internal DMA-capable RAM
  TaskHandle_t task_{nullptr};
  std::atomic<bool> sending_{false};
  bool dirty_{false};  // frame_ changed since the last send
  bool resend_{false};
  HighFrequencyLoopRequester high_freq_;

  bool log_stats_{false};
  uint32_t render_start_us_{0};
  uint32_t render_total_us_{0};
  uint32_t render_max_us_{0};
  uint32_t send_total_us_{0};
  uint32_t send_us_{0};  // written by the task before it clears sending_
  uint32_t frames_{0};
};

}  // namespace esphome::axs15231_frame

#endif  // USE_ESP32
