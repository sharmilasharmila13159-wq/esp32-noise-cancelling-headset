#include <driver/i2s.h>

#define I2S_PORT    I2S_NUM_0
#define SAMPLE_RATE 16000
#define BUF_LEN     256

// Pins (shared BCLK/WS for mic and amp)
#define PIN_BCLK 32
#define PIN_WS   25
#define PIN_DIN  33   // mic data in
#define PIN_DOUT 26   // amp data out

int32_t rxBuf[BUF_LEN];
int32_t txBuf[BUF_LEN];
float   tmp[BUF_LEN];

float hpX = 0, hpY = 0;
const float HP_A = 0.97f;   // high-pass: removes low-frequency rumble
float noiseFloor = 200.0f;
float gain = 1.0f;

void setupI2S() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = BUF_LEN,
    .use_apll = false
  };
  i2s_pin_config_t pins = {
    .bck_io_num = PIN_BCLK, .ws_io_num = PIN_WS,
    .data_out_num = PIN_DOUT, .data_in_num = PIN_DIN
  };
  i2s_driver_install(I2S_PORT, &cfg, 0, NULL);
  i2s_set_pin(I2S_PORT, &pins);
}

void setup() {
  Serial.begin(115200);
  setupI2S();
}

void loop() {
  size_t bytesRead = 0, bytesWritten = 0;
  i2s_read(I2S_PORT, rxBuf, sizeof(rxBuf), &bytesRead, portMAX_DELAY);
  int n = bytesRead / 4;

  // 1) High-pass filter + frame energy
  float energy = 0;
  for (int i = 0; i < n; i++) {
    float x = (float)(rxBuf[i] >> 14);          // 24-bit mic sample -> ~16-bit range
    float y = HP_A * (hpY + x - hpX);
    hpX = x; hpY = y;
    tmp[i] = y;
    energy += y * y;
  }
  float rms = sqrtf(energy / n);

  // 2) Adaptive noise-floor tracking (falls fast, rises slowly)
  if (rms < noiseFloor) noiseFloor = 0.9f * noiseFloor + 0.1f * rms;
  else                  noiseFloor = 0.9995f * noiseFloor + 0.0005f * rms;

  // 3) Smoothed noise gate: pass speech, attenuate steady background noise
  float target = (rms > noiseFloor * 2.5f) ? 1.0f : 0.1f;
  gain += 0.2f * (target - gain);

  // 4) Output to amplifier
  for (int i = 0; i < n; i++) {
    float v = constrain(tmp[i] * gain * 2.0f, -32768.0f, 32767.0f);
    txBuf[i] = ((int32_t)v) << 16;
  }
  i2s_write(I2S_PORT, txBuf, n * 4, &bytesWritten, portMAX_DELAY);
}