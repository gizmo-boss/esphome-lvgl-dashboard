#include "axs15231_frame.h"

#ifdef USE_ESP32

#include <algorithm>
#include <cstring>

#include <esp_heap_caps.h>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#ifdef USE_AXS15231_FRAME_SCREENSHOT
#include "esphome/components/web_server_base/web_server_base.h"
#endif

namespace esphome::axs15231_frame {

static const char *const TAG = "axs15231_frame";

// Stays below the 4092-byte limit of a single ESPHome SPI transaction.
static constexpr int BOUNCE_ROWS = 6;
static constexpr uint32_t STATS_INTERVAL_MS = 10000;

static constexpr uint8_t SLEEP_IN = 0x10;
static constexpr uint8_t SLEEP_OUT = 0x11;
static constexpr uint8_t INVERT_OFF = 0x20;
static constexpr uint8_t DISPLAY_OFF = 0x28;
static constexpr uint8_t DISPLAY_ON = 0x29;
static constexpr uint8_t CASET = 0x2A;
static constexpr uint8_t RASET = 0x2B;
static constexpr uint8_t RAMWR = 0x2C;
static constexpr uint8_t MADCTL = 0x36;
static constexpr uint8_t BRIGHTNESS = 0x51;

#ifdef USE_AXS15231_FRAME_SCREENSHOT
class ScreenshotHandler : public AsyncWebHandler {
 public:
  explicit ScreenshotHandler(const uint8_t *frame) : frame_(frame) {}
  bool canHandle(AsyncWebServerRequest *request) const override {
    char buffer[AsyncWebServerRequest::URL_BUF_SIZE];
    return request->method() == HTTP_GET && request->url_to(buffer) == "/screenshot";
  }
  void handleRequest(AsyncWebServerRequest *request) override {
    request->send(request->beginResponse(200, "application/octet-stream", this->frame_, FRAME_BYTES));
  }

 protected:
  const uint8_t *frame_;
};
#endif

void Axs15231Frame::setup() {
  this->frame_ = static_cast<uint8_t *>(heap_caps_calloc(1, FRAME_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  this->bounce_ =
      static_cast<uint8_t *>(heap_caps_malloc(ROW_BYTES * BOUNCE_ROWS, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
  if (this->frame_ == nullptr || this->bounce_ == nullptr) {
    this->mark_failed(LOG_STR("Buffer allocation failed"));
    return;
  }

  this->spi_setup();
  this->init_panel_();

  // Core 0: the ESPHome loop (and so LVGL) runs on core 1. Lowest useful
  // priority, so Wi-Fi always preempts the busy-waiting SPI writes.
  if (xTaskCreatePinnedToCore(send_task, "display_send", 4096, this, 1, &this->task_, 0) != pdPASS) {
    this->mark_failed(LOG_STR("Task creation failed"));
    return;
  }
#ifdef USE_AXS15231_FRAME_SCREENSHOT
  web_server_base::global_web_server_base->add_handler(new ScreenshotHandler(this->frame_));  // NOLINT
#endif
  if (this->log_stats_)
    this->set_interval(STATS_INTERVAL_MS, [this]() { this->report_stats_(); });
}

// Same commands and delays as qspi_dbi's JC4832W535 model, which is what this
// panel has been running on.
void Axs15231Frame::init_panel_() {
  static const uint8_t UNLOCK[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5A, 0xA5};
  static const uint8_t LOCK[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  static const uint8_t WINDOWED = 0x33;
  static const uint8_t RGB_ORDER = 0x00;
  static const uint8_t FULL_BRIGHTNESS = 0xD0;

  delay(120);
  this->write_command_(SLEEP_OUT);
  delay(120);
  this->write_command_(DISPLAY_OFF);
  delay(20);
  this->write_command_(SLEEP_IN);
  delay(80);
  this->write_command_(SLEEP_OUT);
  this->write_command_(INVERT_OFF);
  this->write_command_(0xBB, UNLOCK, sizeof(UNLOCK));
  this->write_command_(0xC1, &WINDOWED, 1);
  this->write_command_(0xBB, LOCK, sizeof(LOCK));
  this->write_command_(INVERT_OFF);
  this->write_command_(MADCTL, &RGB_ORDER, 1);
  this->write_command_(BRIGHTNESS, &FULL_BRIGHTNESS, 1);
  this->write_command_(DISPLAY_ON);
}

void Axs15231Frame::write_command_(uint8_t cmd, const uint8_t *data, size_t len) {
  this->enable();
  this->write_cmd_addr_data(8, 0x02, 24, cmd << 8, data, len);
  this->disable();
}

void Axs15231Frame::draw_pixels_at(int x_start, int y_start, int w, int h, const uint8_t *ptr,
                                   display::ColorOrder order, display::ColorBitness bitness, bool big_endian,
                                   int x_offset, int y_offset, int x_pad) {
  if (this->is_failed() || w <= 0 || h <= 0)
    return;
  if (bitness != display::COLOR_BITNESS_565 || order != display::COLOR_ORDER_RGB || !big_endian) {
    display::Display::draw_pixels_at(x_start, y_start, w, h, ptr, order, bitness, big_endian, x_offset, y_offset,
                                     x_pad);
    return;
  }
  if (x_start < 0 || y_start < 0 || x_start + w > WIDTH || y_start + h > HEIGHT)
    return;
  this->dirty_ = true;
  const size_t stride = (x_offset + w + x_pad) * 2;
  const uint8_t *src = ptr + y_offset * stride + x_offset * 2;
  uint8_t *dst = this->frame_ + y_start * ROW_BYTES + x_start * 2;
  for (int row = 0; row != h; row++) {
    memcpy(dst, src, w * 2);
    src += stride;
    dst += ROW_BYTES;
  }
}

void Axs15231Frame::draw_pixel_at(int x, int y, Color color) {
  if (this->frame_ == nullptr || x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT)
    return;
  const uint16_t value = display::ColorUtil::color_to_565(color, display::COLOR_ORDER_RGB);
  uint8_t *dst = this->frame_ + y * ROW_BYTES + x * 2;
  dst[0] = value >> 8;
  dst[1] = value & 0xFF;
  this->dirty_ = true;
}

void Axs15231Frame::update() {
  if (this->is_failed() || this->task_ == nullptr)
    return;
  // LVGL reports a finished refresh even when there was nothing to redraw.
  if (!this->dirty_)
    return;
  if (this->render_start_us_ != 0) {
    const uint32_t render_us = micros() - this->render_start_us_;
    this->render_total_us_ += render_us;
    this->render_max_us_ = std::max(this->render_max_us_, render_us);
    this->render_start_us_ = 0;
  }
  if (this->sending_.load(std::memory_order_acquire)) {
    this->resend_ = true;
    return;
  }
  this->start_send_();
}

void Axs15231Frame::start_send_() {
  this->dirty_ = false;
  this->sending_.store(true, std::memory_order_release);
  // is_idle() is false from here until loop() disables itself again.
  this->enable_loop();
  this->high_freq_.start();
  xTaskNotifyGive(this->task_);
}

void Axs15231Frame::loop() {
  if (this->sending_.load(std::memory_order_acquire))
    return;
  if (this->send_us_ != 0) {
    this->send_total_us_ += this->send_us_;
    this->send_us_ = 0;
    this->frames_++;
  }
  if (this->resend_) {
    this->resend_ = false;
    this->start_send_();
    return;
  }
  this->high_freq_.stop();
  this->disable_loop();
}

void Axs15231Frame::send_task(void *arg) {
  auto *self = static_cast<Axs15231Frame *>(arg);
  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const uint32_t start = micros();
    self->send_frame_();
    self->send_us_ = micros() - start;
    self->sending_.store(false, std::memory_order_release);
  }
}

void Axs15231Frame::send_frame_() {
  static const uint8_t ROWS[] = {0, 0, (HEIGHT - 1) >> 8, (HEIGHT - 1) & 0xFF};
  static const uint8_t COLS[] = {0, 0, (WIDTH - 1) >> 8, (WIDTH - 1) & 0xFF};
  this->write_command_(RASET, ROWS, sizeof(ROWS));
  this->write_command_(CASET, COLS, sizeof(COLS));

  this->enable();
  this->write_cmd_addr_data(8, 0x32, 24, RAMWR << 8, nullptr, 0, 4);
  // Go through internal RAM: handed a PSRAM pointer, ESP-IDF would allocate
  // and free a temporary DMA buffer for every single transaction.
  for (int y = 0; y < HEIGHT; y += BOUNCE_ROWS) {
    const size_t len = std::min(BOUNCE_ROWS, HEIGHT - y) * ROW_BYTES;
    memcpy(this->bounce_, this->frame_ + y * ROW_BYTES, len);
    this->write_cmd_addr_data(0, 0, 0, 0, this->bounce_, len, 4);
  }
  this->disable();
}

void Axs15231Frame::report_stats_() {
  if (this->frames_ == 0)
    return;
  ESP_LOGI(TAG, "%u frames in %us: render avg %.1f ms, max %.1f ms; send avg %.1f ms", (unsigned) this->frames_,
           (unsigned) (STATS_INTERVAL_MS / 1000), this->render_total_us_ / 1000.0f / this->frames_,
           this->render_max_us_ / 1000.0f, this->send_total_us_ / 1000.0f / this->frames_);
  this->frames_ = 0;
  this->render_total_us_ = 0;
  this->render_max_us_ = 0;
  this->send_total_us_ = 0;
}

void Axs15231Frame::dump_config() {
  LOG_DISPLAY("", "AXS15231 whole-frame display", this);
  ESP_LOGCONFIG(TAG, "  SPI data rate: %uMHz", (unsigned) (this->data_rate_ / 1000000));
  LOG_PIN("  CS Pin: ", this->cs_);
}

}  // namespace esphome::axs15231_frame

#endif  // USE_ESP32
