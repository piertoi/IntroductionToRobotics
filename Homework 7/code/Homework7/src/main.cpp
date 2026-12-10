#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "BOSS_GAME";

// ===================== PINOUT =====================
// LCD 16x2 (partea de sus a ESP32)
constexpr gpio_num_t LCD_RS = GPIO_NUM_32;
constexpr gpio_num_t LCD_E = GPIO_NUM_33;
constexpr gpio_num_t LCD_DATA[4] = {
    GPIO_NUM_25, // D4
    GPIO_NUM_26, // D5
    GPIO_NUM_27, // D6
    GPIO_NUM_14  // D7
};

// MPU6050 (I2C)
constexpr gpio_num_t I2C_SDA = GPIO_NUM_21;
constexpr gpio_num_t I2C_SCL = GPIO_NUM_22;
constexpr uint8_t MPU6050_ADDR = 0x68;

// Joystick (ADC2) & Fotorezistor (ADC1)
constexpr adc_channel_t JOY_X_CH = ADC_CHANNEL_3; // GPIO 15 -> stanga / dreapta
constexpr adc_channel_t JOY_Y_CH = ADC_CHANNEL_0; // GPIO 4  -> sus / jos (etaje)
constexpr adc_channel_t LDR_CH   = ADC_CHANNEL_6; // GPIO 34 -> fotorezistor

// Buton & Buzzer
constexpr gpio_num_t BTN_PIN = GPIO_NUM_18;
constexpr gpio_num_t BUZZER_PIN = GPIO_NUM_19;

// ===================== CALIBRARE =====================
constexpr bool INVERT_JOY_X = false;
constexpr bool INVERT_JOY_Y = true;
constexpr int JOY_LOW_TH = 1200;
constexpr int JOY_HIGH_TH = 2900;

constexpr char MPU_TILT_AXIS = 'Y';
constexpr bool INVERT_MPU_TILT = true;
constexpr float TILT_DASH_TH = 0.45f;
constexpr float TILT_NEUTRAL_TH = 0.22f;

constexpr bool LDR_TRIGGER_ON_DARK = true;
constexpr float LDR_DARK_RATIO = 0.55f;
constexpr int LDR_MIN_DELTA = 250;

// ===================== SPRITE-URI 5x8 (CGRAM) =====================
// Slot 0 & 1: Player (miscare sub-pixel)
static const uint8_t SPRITE_PLAYER[8] = {
    0b01110, 0b01110, 0b00100, 0b01111,
    0b00100, 0b01010, 0b01010, 0b00000
};
static const uint8_t SPRITE_PLAYER_DASH[8] = {
    0b00110, 0b10110, 0b00111, 0b11111,
    0b00111, 0b10100, 0b00010, 0b00000
};

// Boss 1: INFERNO (Sloturi 2..5)
static const uint8_t BOSS1_P1[4][8] = {
    {0b00111, 0b01111, 0b11001, 0b11011, 0b11111, 0b11111, 0b01111, 0b00111},
    {0b11100, 0b11110, 0b10011, 0b11011, 0b11111, 0b11111, 0b11110, 0b11100},
    {0b01111, 0b11100, 0b11000, 0b11111, 0b01111, 0b00110, 0b01100, 0b11000},
    {0b11110, 0b00111, 0b00011, 0b11111, 0b11110, 0b01100, 0b00110, 0b00011}
};
static const uint8_t BOSS1_P2[4][8] = {
    {0b10111, 0b11111, 0b11101, 0b11011, 0b11111, 0b10101, 0b01111, 0b00111},
    {0b11101, 0b11111, 0b10111, 0b11011, 0b11111, 0b10101, 0b11110, 0b11100},
    {0b01111, 0b10101, 0b11010, 0b11111, 0b01111, 0b10110, 0b01100, 0b11000},
    {0b11110, 0b10101, 0b01011, 0b11111, 0b11110, 0b01101, 0b00110, 0b00011}
};

// Boss 2: LASER BOT (Mecha cu vizor)
static const uint8_t BOSS2_P1[4][8] = {
    {0b01111, 0b11111, 0b10000, 0b10111, 0b10000, 0b11111, 0b11011, 0b11111},
    {0b11110, 0b11111, 0b00001, 0b11101, 0b00001, 0b11111, 0b11011, 0b11111},
    {0b11111, 0b10101, 0b11111, 0b01111, 0b01001, 0b01001, 0b11001, 0b11000},
    {0b11111, 0b10101, 0b11111, 0b11110, 0b10010, 0b10010, 0b10011, 0b00011}
};
static const uint8_t BOSS2_P2[4][8] = {
    {0b11111, 0b10111, 0b11000, 0b11111, 0b11000, 0b11111, 0b10101, 0b11111},
    {0b11111, 0b11101, 0b00011, 0b11111, 0b00011, 0b11111, 0b10101, 0b11111},
    {0b11111, 0b10001, 0b10101, 0b01111, 0b11001, 0b01001, 0b11001, 0b11000},
    {0b11111, 0b10001, 0b10101, 0b11110, 0b10011, 0b10010, 0b10011, 0b00011}
};

// Boss 3: BOOMERANG (Fantoma / Masca cu aripi)
static const uint8_t BOSS3_P1[4][8] = {
    {0b10001, 0b11011, 0b11111, 0b01011, 0b01111, 0b11111, 0b10111, 0b00111},
    {0b10001, 0b11011, 0b11111, 0b11010, 0b11110, 0b11111, 0b11101, 0b11100},
    {0b01111, 0b11011, 0b11111, 0b01111, 0b00111, 0b01010, 0b10001, 0b00000},
    {0b11110, 0b11011, 0b11111, 0b11110, 0b11100, 0b01010, 0b10001, 0b00000}
};
static const uint8_t BOSS3_P2[4][8] = {
    {0b10101, 0b11111, 0b11011, 0b11101, 0b01111, 0b11011, 0b10111, 0b01111},
    {0b10101, 0b11111, 0b11011, 0b10111, 0b11110, 0b11011, 0b11101, 0b11110},
    {0b11111, 0b10101, 0b11111, 0b01011, 0b00111, 0b01110, 0b10001, 0b10000},
    {0b11111, 0b10101, 0b11111, 0b11010, 0b11100, 0b01110, 0b10001, 0b00001}
};

// Boss lovit (comun)
static const uint8_t BOSS_HURT[4][8] = {
    {0b00111, 0b01010, 0b10101, 0b10010, 0b11111, 0b10101, 0b01010, 0b00111},
    {0b11100, 0b01010, 0b10101, 0b01001, 0b11111, 0b10101, 0b01010, 0b11100},
    {0b01010, 0b10100, 0b10010, 0b11111, 0b01010, 0b00110, 0b01000, 0b10000},
    {0b01010, 0b00101, 0b01001, 0b11111, 0b01010, 0b01100, 0b00010, 0b00001}
};

// Slot 6: Proiectile specifice fiecarui boss
static const uint8_t SPRITE_FIREBALL[8] = {
    0b00000, 0b00110, 0b01111, 0b11011,
    0b11111, 0b01111, 0b00110, 0b00000
};
static const uint8_t SPRITE_PLASMA[8] = {
    0b00000, 0b00100, 0b01110, 0b11011,
    0b01110, 0b00100, 0b00000, 0b00000
};
static const uint8_t SPRITE_BOOMERANG[8] = {
    0b00111, 0b01110, 0b11100, 0b11000,
    0b11100, 0b01110, 0b00111, 0b00000
};

// Slot 7: Inima (HP)
static const uint8_t SPRITE_HEART[8] = {
    0b00000, 0b01010, 0b11111, 0b11111,
    0b11111, 0b01110, 0b00100, 0b00000
};

// ===================== CONFIGURARE NIVELURI =====================
enum class BossType { FIRE_DEMON, LASER_BOT, BOOMERANG_KING };

struct LevelConfig {
    const char *label; // max 11 caractere (incape intre '<' si '>')
    BossType type;
    int boss_hp;
    int fire_interval_p1;
    int fire_interval_p2;
    int bullet_speed_p1;
    int bullet_speed_p2;
    const uint8_t (*sprite_p1)[8];
    const uint8_t (*sprite_p2)[8];
    const uint8_t *proj_sprite;
};

static const LevelConfig LEVELS[] = {
    {"1:INFERNO  ", BossType::FIRE_DEMON,     75, 1100, 750, 175, 125, BOSS1_P1, BOSS1_P2, SPRITE_FIREBALL},
    {"2:LASER BOT", BossType::LASER_BOT,      85, 1300, 950, 170, 130, BOSS2_P1, BOSS2_P2, SPRITE_PLASMA},
    {"3:BOOMERANG", BossType::BOOMERANG_KING, 90, 1550, 1150, 155, 115, BOSS3_P1, BOSS3_P2, SPRITE_BOOMERANG}
};
constexpr int NUM_LEVELS = static_cast<int>(sizeof(LEVELS) / sizeof(LEVELS[0]));

// ===================== DRIVER LCD 16x2 =====================
static uint8_t lcd_buf[2][16];
static uint8_t lcd_prev[2][16];

static void lcdWriteNibble(uint8_t value) {
    for (int i = 0; i < 4; i++) {
        gpio_set_level(LCD_DATA[i], (value >> i) & 1);
    }
    esp_rom_delay_us(1);
    gpio_set_level(LCD_E, 1);
    esp_rom_delay_us(2);
    gpio_set_level(LCD_E, 0);
    esp_rom_delay_us(1);
}

static void lcdWriteByte(uint8_t value, bool data) {
    gpio_set_level(LCD_RS, data ? 1 : 0);
    lcdWriteNibble(value >> 4);
    lcdWriteNibble(value & 0x0F);
    esp_rom_delay_us(50);
}

static void lcdCommand(uint8_t command) {
    lcdWriteByte(command, false);
    if (command == 0x01 || command == 0x02) {
        esp_rom_delay_us(2000);
    }
}

static void lcdData(uint8_t value) {
    lcdWriteByte(value, true);
}

static void lcdSetCursor(uint8_t column, uint8_t row) {
    if (column >= 16 || row >= 2) return;
    lcdCommand((row == 0 ? 0x80 : 0xC0) + column);
}

static void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]) {
    slot &= 0x07;
    lcdCommand(0x40 | (slot << 3));
    for (int i = 0; i < 8; i++) {
        lcdData(pattern[i]);
    }
    lcdSetCursor(0, 0);
}

static void configureLcd() {
    gpio_config_t config = {};
    config.pin_bit_mask = (1ULL << LCD_RS) | (1ULL << LCD_E);
    for (gpio_num_t pin : LCD_DATA) {
        config.pin_bit_mask |= (1ULL << pin);
    }
    config.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&config));

    gpio_set_level(LCD_RS, 0);
    gpio_set_level(LCD_E, 0);
    vTaskDelay(pdMS_TO_TICKS(50));

    lcdWriteNibble(0x03); esp_rom_delay_us(5000);
    lcdWriteNibble(0x03); esp_rom_delay_us(5000);
    lcdWriteNibble(0x03); esp_rom_delay_us(200);
    lcdWriteNibble(0x02);

    lcdCommand(0x28);
    lcdCommand(0x08);
    lcdCommand(0x01);
    lcdCommand(0x06);
    lcdCommand(0x0C);

    memset(lcd_prev, 0xFF, sizeof(lcd_prev));
}

static void lcdClearBuffer() {
    memset(lcd_buf, ' ', sizeof(lcd_buf));
}

static void lcdPutText(uint8_t col, uint8_t row, const char *text) {
    if (row >= 2) return;
    while (*text && col < 16) {
        lcd_buf[row][col++] = static_cast<uint8_t>(*text++);
    }
}

static void lcdFlush() {
    for (uint8_t r = 0; r < 2; r++) {
        for (uint8_t c = 0; c < 16; c++) {
            if (lcd_buf[r][c] != lcd_prev[r][c]) {
                lcdSetCursor(c, r);
                lcdData(lcd_buf[r][c]);
                lcd_prev[r][c] = lcd_buf[r][c];
            }
        }
    }
}

// ===================== BUZZER NON-BLOCKING =====================
struct Note {
    uint32_t freq_hz;
    uint32_t duration_ms;
};

static const Note SFX_MENU[]       = {{660, 40}};
static const Note SFX_SHOOT[]      = {{900, 35}, {650, 35}};
static const Note SFX_DASH[]       = {{350, 45}, {700, 55}, {1100, 60}};
static const Note SFX_ULT[]        = {{250, 70}, {500, 70}, {800, 70}, {1200, 120}, {1600, 160}};
static const Note SFX_WARN[]       = {{1400, 60}, {0, 60}, {1400, 60}};
static const Note SFX_BOSS_LASER[] = {{180, 120}, {130, 220}};
static const Note SFX_BOOMERANG[]  = {{520, 45}, {780, 45}, {520, 45}};
static const Note SFX_HIT[]        = {{220, 90}, {140, 140}};
static const Note SFX_WIN[]        = {{523, 100}, {659, 100}, {784, 100}, {1046, 260}};
static const Note SFX_LOSE[]       = {{400, 140}, {320, 140}, {240, 160}, {160, 320}};

static const Note *sfx_seq = nullptr;
static int sfx_len = 0;
static int sfx_idx = 0;
static int64_t sfx_next_ms = 0;

static void configureBuzzer() {
    ledc_timer_config_t tmr = {};
    tmr.speed_mode = LEDC_LOW_SPEED_MODE;
    tmr.duty_resolution = LEDC_TIMER_10_BIT;
    tmr.timer_num = LEDC_TIMER_0;
    tmr.freq_hz = 1000;
    tmr.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&tmr));

    ledc_channel_config_t ch = {};
    ch.gpio_num = BUZZER_PIN;
    ch.speed_mode = LEDC_LOW_SPEED_MODE;
    ch.channel = LEDC_CHANNEL_0;
    ch.timer_sel = LEDC_TIMER_0;
    ch.duty = 0;
    ch.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&ch));
}

static void buzzerSetTone(uint32_t freq_hz) {
    if (freq_hz == 0) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    } else {
        ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
}

template <size_t N>
static void playSfx(const Note (&seq)[N], int64_t now_ms) {
    sfx_seq = seq;
    sfx_len = static_cast<int>(N);
    sfx_idx = 0;
    buzzerSetTone(sfx_seq[0].freq_hz);
    sfx_next_ms = now_ms + sfx_seq[0].duration_ms;
}

static void updateBuzzer(int64_t now_ms) {
    if (!sfx_seq) return;
    if (now_ms >= sfx_next_ms) {
        sfx_idx++;
        if (sfx_idx >= sfx_len) {
            buzzerSetTone(0);
            sfx_seq = nullptr;
        } else {
            buzzerSetTone(sfx_seq[sfx_idx].freq_hz);
            sfx_next_ms = now_ms + sfx_seq[sfx_idx].duration_ms;
        }
    }
}

// ===================== SENZORI (ADC + I2C MPU6050 + BUTON) =====================
static adc_oneshot_unit_handle_t adc1_handle = nullptr;
static adc_oneshot_unit_handle_t adc2_handle = nullptr;
static i2c_master_dev_handle_t mpu_dev = nullptr;
static bool mpu_ok = false;

static void configureInputs() {
    gpio_config_t btn = {};
    btn.pin_bit_mask = (1ULL << BTN_PIN);
    btn.mode = GPIO_MODE_INPUT;
    btn.pull_up_en = GPIO_PULLUP_ENABLE;
    btn.pull_down_en = GPIO_PULLDOWN_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&btn));

    adc_oneshot_unit_init_cfg_t u1 = {};
    u1.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&u1, &adc1_handle));

    adc_oneshot_chan_cfg_t ch_cfg = {};
    ch_cfg.atten = ADC_ATTEN_DB_12;
    ch_cfg.bitwidth = ADC_BITWIDTH_DEFAULT;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, LDR_CH, &ch_cfg));

    adc_oneshot_unit_init_cfg_t u2 = {};
    u2.unit_id = ADC_UNIT_2;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&u2, &adc2_handle));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc2_handle, JOY_X_CH, &ch_cfg));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc2_handle, JOY_Y_CH, &ch_cfg));

    i2c_master_bus_config_t bus_cfg = {};
    bus_cfg.i2c_port = I2C_NUM_0;
    bus_cfg.sda_io_num = I2C_SDA;
    bus_cfg.scl_io_num = I2C_SCL;
    bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_cfg.glitch_ignore_cnt = 7;
    bus_cfg.flags.enable_internal_pullup = true;

    i2c_master_bus_handle_t i2c_bus = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &i2c_bus));

    i2c_device_config_t dev_cfg = {};
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = MPU6050_ADDR;
    dev_cfg.scl_speed_hz = 100000;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus, &dev_cfg, &mpu_dev));

    uint8_t wake[2] = {0x6B, 0x00};
    if (i2c_master_transmit(mpu_dev, wake, sizeof(wake), 100) == ESP_OK) {
        mpu_ok = true;
        ESP_LOGI(TAG, "MPU6050 initializat cu succes.");
    } else {
        ESP_LOGW(TAG, "MPU6050 nu raspunde! Verifica firele SDA=21 / SCL=22.");
    }
}

static int readAdc(adc_oneshot_unit_handle_t handle, adc_channel_t ch) {
    int val = 2048;
    adc_oneshot_read(handle, ch, &val);
    return val;
}

static bool readMpuAccel(float &gx, float &gy, float &gz) {
    if (!mpu_ok) return false;
    uint8_t reg_addr = 0x3B;
    uint8_t raw[6] = {};
    if (i2c_master_transmit_receive(mpu_dev, &reg_addr, 1, raw, sizeof(raw), 15) != ESP_OK) {
        return false;
    }
    int16_t ax = static_cast<int16_t>((raw[0] << 8) | raw[1]);
    int16_t ay = static_cast<int16_t>((raw[2] << 8) | raw[3]);
    int16_t az = static_cast<int16_t>((raw[4] << 8) | raw[5]);

    gx = ax / 16384.0f;
    gy = ay / 16384.0f;
    gz = az / 16384.0f;
    return true;
}

// ===================== LOGICA DE JOC =====================
enum class GameState { START, LEVEL_SELECT, PLAYING, VICTORY, GAME_OVER };
enum class BossVisual { NONE, PHASE1, PHASE2, HURT };
enum class BossLaserState { IDLE, WARNING, FIRING };

struct Bullet {
    bool active = false;
    int col = 0;
    int row = 0;
    int dir = -1; // -1 stanga, +1 dreapta
    bool is_boomerang = false;
    bool returned = false;
};

constexpr int CELL_W = 5;
constexpr int ARENA_MIN_COL = 2;
constexpr int BOSS_COL_LEFT = 14;
constexpr int ARENA_MIN_PX = ARENA_MIN_COL * CELL_W;
constexpr int ARENA_MAX_PLAYER_PX = 12 * CELL_W;

constexpr int MAX_PLAYER_HP = 3;
constexpr int ULT_MAX = 5;
constexpr int HITS_PER_ULT = 3; // 1 punct de ulta la fiecare 3 hit-uri
constexpr int ULT_DAMAGE = 8;
constexpr int MAX_BULLETS = 8;

static GameState game_state = GameState::START;
static int selected_level = 0;
static int loaded_boss_level = -1;
static BossVisual last_boss_vis = BossVisual::NONE;
static int last_player_offset = -1;
static bool last_player_dash_vis = false;

static int player_px = 15;
static int player_y = 1;
static int player_hp = MAX_PLAYER_HP;
static int boss_hp = 75;
static int ult_meter = 0;
static int ult_hit_counter = 0;
static int ambient_ldr = 2500;

static Bullet player_bullets[MAX_BULLETS];
static Bullet boss_bullets[MAX_BULLETS];

// Stare laser boss (Nivel 2)
static BossLaserState boss_laser_state = BossLaserState::IDLE;
static int boss_laser_row = 0;
static int64_t boss_laser_next_ms = 0;
static int64_t boss_laser_phase_end_ms = 0;

static int64_t game_start_ms = 0;
static int64_t state_change_ms = 0;
static int64_t last_menu_nav_ms = 0;
static int64_t last_move_x_ms = 0;
static int64_t last_move_y_ms = 0;
static int64_t last_shoot_ms = 0;
static int64_t last_pbullet_ms = 0;
static int64_t last_bbullet_ms = 0;
static int64_t last_boss_fire_ms = 0;

static int dash_dir = 0;
static int dash_pixels_left = 0;
static int64_t dash_until_ms = 0;
static int64_t dash_cd_until_ms = 0;
static bool mpu_tilt_armed = true;

static bool ldr_armed_for_ult = false;
static int64_t ldr_cover_start_ms = 0;

static int64_t invuln_until_ms = 0;
static int64_t ult_beam_until_ms = 0;
static int ult_beam_row = 0;
static int64_t boss_hurt_until_ms = 0;
static bool btn_prev = false;

static void loadStaticSprites() {
    lcdCreateChar(7, SPRITE_HEART);
}

static void updatePlayerSubpixelCgram(int offset, bool dashing) {
    if (offset == last_player_offset && dashing == last_player_dash_vis) return;

    const uint8_t *src = dashing ? SPRITE_PLAYER_DASH : SPRITE_PLAYER;
    uint8_t left_pat[8];
    uint8_t right_pat[8];

    for (int r = 0; r < 8; r++) {
        left_pat[r] = static_cast<uint8_t>((src[r] >> offset) & 0x1F);
        right_pat[r] = (offset == 0)
                           ? 0
                           : static_cast<uint8_t>((src[r] << (CELL_W - offset)) & 0x1F);
    }

    lcdCreateChar(0, left_pat);
    if (offset > 0) {
        lcdCreateChar(1, right_pat);
    }

    last_player_offset = offset;
    last_player_dash_vis = dashing;
}

static void updateBossSprite(int lvl_idx, BossVisual vis) {
    if (lvl_idx == loaded_boss_level && vis == last_boss_vis) return;

    const LevelConfig &lvl = LEVELS[lvl_idx];
    const uint8_t (*src)[8] = lvl.sprite_p1;
    if (vis == BossVisual::PHASE2) src = lvl.sprite_p2;
    else if (vis == BossVisual::HURT) src = BOSS_HURT;

    for (int i = 0; i < 4; i++) {
        lcdCreateChar(2 + i, src[i]);
    }
    if (lvl_idx != loaded_boss_level) {
        lcdCreateChar(6, lvl.proj_sprite);
    }

    loaded_boss_level = lvl_idx;
    last_boss_vis = vis;
}

static void calibrateLdr() {
    int sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += readAdc(adc1_handle, LDR_CH);
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    ambient_ldr = sum / 16;
    ESP_LOGI(TAG, "LDR calibrat (ambient): %d", ambient_ldr);
}

static bool isLdrTriggered(int ldr_val) {
    if (LDR_TRIGGER_ON_DARK) {
        if (ambient_ldr < 300) return false;
        int th = static_cast<int>(ambient_ldr * LDR_DARK_RATIO);
        return (ldr_val < th) && ((ambient_ldr - ldr_val) >= LDR_MIN_DELTA);
    } else {
        return (ldr_val - ambient_ldr) >= LDR_MIN_DELTA;
    }
}

static void startLevel(int64_t now_ms, int lvl_idx) {
    selected_level = lvl_idx;
    const LevelConfig &lvl = LEVELS[selected_level];

    player_px = 3 * CELL_W;
    player_y = 1;
    player_hp = MAX_PLAYER_HP;
    boss_hp = lvl.boss_hp;
    ult_meter = 0;
    ult_hit_counter = 0;

    for (auto &b : player_bullets) b.active = false;
    for (auto &b : boss_bullets) b.active = false;

    boss_laser_state = BossLaserState::IDLE;
    boss_laser_next_ms = now_ms + 2600;
    boss_laser_phase_end_ms = 0;

    game_start_ms = now_ms;
    last_move_x_ms = now_ms;
    last_move_y_ms = now_ms;
    last_shoot_ms = now_ms;
    last_pbullet_ms = now_ms;
    last_bbullet_ms = now_ms;
    last_boss_fire_ms = now_ms + 900;

    dash_dir = 0;
    dash_pixels_left = 0;
    dash_until_ms = 0;
    dash_cd_until_ms = 0;
    mpu_tilt_armed = true;

    ldr_armed_for_ult = false;
    ldr_cover_start_ms = 0;

    invuln_until_ms = 0;
    ult_beam_until_ms = 0;
    boss_hurt_until_ms = 0;

    calibrateLdr();
    updatePlayerSubpixelCgram(0, false);
    updateBossSprite(selected_level, BossVisual::PHASE1);
    game_state = GameState::PLAYING;
    playSfx(SFX_DASH, now_ms);
}

static void spawnBullet(Bullet list[MAX_BULLETS], int col, int row, int dir, bool boomerang) {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!list[i].active) {
            list[i] = {true, col, row, dir, boomerang, false};
            return;
        }
    }
}

static void hurtPlayer(int64_t now_ms) {
    player_hp--;
    invuln_until_ms = now_ms + 1200;
    playSfx(SFX_HIT, now_ms);
    if (player_hp <= 0) {
        game_state = GameState::GAME_OVER;
        state_change_ms = now_ms;
        playSfx(SFX_LOSE, now_ms);
    }
}

static void damageBoss(int dmg, int64_t now_ms, bool charge_ult) {
    boss_hp -= dmg;
    boss_hurt_until_ms = now_ms + 140;

    // 1 punct de ulta la fiecare 3 hit-uri
    if (charge_ult && ult_meter < ULT_MAX) {
        ult_hit_counter++;
        if (ult_hit_counter >= HITS_PER_ULT) {
            ult_hit_counter = 0;
            ult_meter++;
        }
    }

    if (boss_hp <= 0) {
        boss_hp = 0;
        game_state = GameState::VICTORY;
        state_change_ms = now_ms;
        playSfx(SFX_WIN, now_ms);
    }
}

static void checkPlayerHit(int64_t now_ms) {
    bool is_dashing = (now_ms < dash_until_ms);
    bool is_invuln = (now_ms < invuln_until_ms);
    int player_center_col = (player_px + 2) / CELL_W;

    // 1. Coliziune cu proiectilele / bumerangurile boss-ului
    for (auto &b : boss_bullets) {
        if (b.active && b.col == player_center_col && b.row == player_y) {
            if (is_dashing) {
                continue;
            }
            b.active = false;
            if (!is_invuln) {
                hurtPlayer(now_ms);
                return;
            }
        }
    }

    // 2. Coliziune cu laserul boss-ului (Nivel 2)
    if (boss_laser_state == BossLaserState::FIRING && player_y == boss_laser_row) {
        if (!is_dashing && !is_invuln) {
            hurtPlayer(now_ms);
        }
    }
}

static void updateLevelSelect(int64_t now_ms, bool btn_rising) {
    int jx = readAdc(adc2_handle, JOY_X_CH);
    if (INVERT_JOY_X) jx = 4095 - jx;

    if (now_ms - last_menu_nav_ms >= 260) {
        if (jx < JOY_LOW_TH) {
            selected_level = (selected_level + NUM_LEVELS - 1) % NUM_LEVELS;
            last_menu_nav_ms = now_ms;
            playSfx(SFX_MENU, now_ms);
        } else if (jx > JOY_HIGH_TH) {
            selected_level = (selected_level + 1) % NUM_LEVELS;
            last_menu_nav_ms = now_ms;
            playSfx(SFX_MENU, now_ms);
        }
    }

    if (btn_rising && (now_ms - state_change_ms >= 350)) {
        startLevel(now_ms, selected_level);
    }
}

static void updateGameplay(int64_t now_ms, bool btn_pressed) {
    const LevelConfig &lvl = LEVELS[selected_level];

    int jx = readAdc(adc2_handle, JOY_X_CH);
    int jy = readAdc(adc2_handle, JOY_Y_CH);
    int ldr = readAdc(adc1_handle, LDR_CH);

    if (INVERT_JOY_X) jx = 4095 - jx;
    if (INVERT_JOY_Y) jy = 4095 - jy;

    float gx = 0.0f, gy = 0.0f, gz = 1.0f;
    bool has_mpu = readMpuAccel(gx, gy, gz);

    // 1. MPU6050 Tilt -> DASH 2 patratele (10 px) stanga sau dreapta
    if (has_mpu) {
        float tilt = (MPU_TILT_AXIS == 'X') ? gx : gy;
        if (INVERT_MPU_TILT) tilt = -tilt;

        if (std::fabs(tilt) < TILT_NEUTRAL_TH) {
            mpu_tilt_armed = true;
        }

        if (mpu_tilt_armed && now_ms >= dash_cd_until_ms) {
            if (tilt < -TILT_DASH_TH) {
                dash_dir = -1;
                dash_pixels_left = 2 * CELL_W;
                dash_until_ms = now_ms + 400;
                dash_cd_until_ms = now_ms + 900;
                mpu_tilt_armed = false;
                playSfx(SFX_DASH, now_ms);
            } else if (tilt > TILT_DASH_TH) {
                dash_dir = 1;
                dash_pixels_left = 2 * CELL_W;
                dash_until_ms = now_ms + 400;
                dash_cd_until_ms = now_ms + 900;
                mpu_tilt_armed = false;
                playSfx(SFX_DASH, now_ms);
            }
        }
    }

    // 2. Miscare orizontala (dash rapid sau joystick pixel cu pixel)
    if (dash_pixels_left > 0) {
        int step = (dash_pixels_left >= 2) ? 2 : dash_pixels_left;
        player_px += dash_dir * step;
        if (player_px < ARENA_MIN_PX) player_px = ARENA_MIN_PX;
        if (player_px > ARENA_MAX_PLAYER_PX) player_px = ARENA_MAX_PLAYER_PX;
        dash_pixels_left -= step;
    } else if (now_ms - last_move_x_ms >= 50) {
        if (jx < JOY_LOW_TH && player_px > ARENA_MIN_PX) {
            player_px--;
            last_move_x_ms = now_ms;
        } else if (jx > JOY_HIGH_TH && player_px < ARENA_MAX_PLAYER_PX) {
            player_px++;
            last_move_x_ms = now_ms;
        }
    }

    // 3. Schimbare etaj (sus/jos)
    if (now_ms - last_move_y_ms >= 180) {
        if (jy < JOY_LOW_TH && player_y != 0) {
            player_y = 0;
            last_move_y_ms = now_ms;
        } else if (jy > JOY_HIGH_TH && player_y != 1) {
            player_y = 1;
            last_move_y_ms = now_ms;
        }
    }

    // 4. Fotorezistor acoperit -> ULT LASER
    bool covered = isLdrTriggered(ldr);
    if (!covered) {
        ldr_armed_for_ult = true;
        ldr_cover_start_ms = 0;
    } else if (ult_meter >= ULT_MAX && ldr_armed_for_ult) {
        if (ldr_cover_start_ms == 0) {
            ldr_cover_start_ms = now_ms;
        } else if (now_ms - ldr_cover_start_ms >= 100) {
            ult_meter = 0;
            ult_hit_counter = 0;
            ldr_armed_for_ult = false;
            ldr_cover_start_ms = 0;
            ult_beam_row = player_y;
            ult_beam_until_ms = now_ms + 500;
            for (auto &b : boss_bullets) {
                if (b.active && b.row == ult_beam_row) b.active = false;
            }
            playSfx(SFX_ULT, now_ms);
            damageBoss(ULT_DAMAGE, now_ms, false);
            if (game_state != GameState::PLAYING) return;
        }
    }

    // 5. Buton -> Tras
    if (btn_pressed && now_ms - last_shoot_ms >= 300) {
        int front_col = (player_px + CELL_W - 1) / CELL_W;
        if (front_col + 1 < BOSS_COL_LEFT) {
            spawnBullet(player_bullets, front_col + 1, player_y, 1, false);
        } else {
            damageBoss(1, now_ms, true);
        }
        last_shoot_ms = now_ms;
        playSfx(SFX_SHOOT, now_ms);
        if (game_state != GameState::PLAYING) return;
    }

    // 6. Miscare gloante player
    if (now_ms - last_pbullet_ms >= 75) {
        last_pbullet_ms = now_ms;
        for (auto &b : player_bullets) {
            if (!b.active) continue;
            b.col++;
            if (b.col >= BOSS_COL_LEFT) {
                b.active = false;
                damageBoss(1, now_ms, true);
                if (game_state != GameState::PLAYING) return;
            }
        }
    }

    // 7. AI Boss specific fiecarui nivel
    bool phase2 = (boss_hp <= lvl.boss_hp / 2);
    int fire_interval = phase2 ? lvl.fire_interval_p2 : lvl.fire_interval_p1;
    int bbullet_speed = phase2 ? lvl.bullet_speed_p2 : lvl.bullet_speed_p1;

    if (lvl.type == BossType::FIRE_DEMON) {
        if (now_ms - last_boss_fire_ms >= fire_interval) {
            last_boss_fire_ms = now_ms;
            int row = esp_random() & 1;
            spawnBullet(boss_bullets, BOSS_COL_LEFT - 1, row, -1, false);
            if (phase2 && (esp_random() % 100) < 35) {
                spawnBullet(boss_bullets, BOSS_COL_LEFT - 2, 1 - row, -1, false);
            }
        }
    } else if (lvl.type == BossType::LASER_BOT) {
        // State machine pentru atacul cu laser (IDLE -> WARNING '!' -> FIRING '===')
        if (boss_laser_state == BossLaserState::IDLE) {
            if (now_ms >= boss_laser_next_ms) {
                boss_laser_state = BossLaserState::WARNING;
                // 70% sansa sa tinteasca randul player-ului, 30% aleator
                boss_laser_row = ((esp_random() % 100) < 70) ? player_y : (esp_random() & 1);
                boss_laser_phase_end_ms = now_ms + (phase2 ? 850 : 1100);
                playSfx(SFX_WARN, now_ms);
            } else if (now_ms - last_boss_fire_ms >= fire_interval) {
                last_boss_fire_ms = now_ms;
                spawnBullet(boss_bullets, BOSS_COL_LEFT - 1, esp_random() & 1, -1, false);
            }
        } else if (boss_laser_state == BossLaserState::WARNING) {
            if (now_ms >= boss_laser_phase_end_ms) {
                boss_laser_state = BossLaserState::FIRING;
                boss_laser_phase_end_ms = now_ms + (phase2 ? 700 : 600);
                // Curata proiectilele de pe randul laserului ca sa arate curat
                for (auto &b : boss_bullets) {
                    if (b.active && b.row == boss_laser_row) b.active = false;
                }
                playSfx(SFX_BOSS_LASER, now_ms);
            }
        } else if (boss_laser_state == BossLaserState::FIRING) {
            if (now_ms >= boss_laser_phase_end_ms) {
                boss_laser_state = BossLaserState::IDLE;
                boss_laser_next_ms = now_ms + (phase2 ? 2300 : 3200);
                last_boss_fire_ms = now_ms + 400;
            }
        }
    } else if (lvl.type == BossType::BOOMERANG_KING) {
        if (now_ms - last_boss_fire_ms >= fire_interval) {
            last_boss_fire_ms = now_ms;
            int row = esp_random() & 1;
            spawnBullet(boss_bullets, BOSS_COL_LEFT - 1, row, -1, true);
            playSfx(SFX_BOOMERANG, now_ms);
        }
    }

    // 8. Miscare proiectile boss (inclusiv intoarcerea bumerangului) + coliziuni
    checkPlayerHit(now_ms);
    if (game_state != GameState::PLAYING) return;

    if (now_ms - last_bbullet_ms >= bbullet_speed) {
        last_bbullet_ms = now_ms;
        for (auto &b : boss_bullets) {
            if (!b.active) continue;
            if (now_ms < ult_beam_until_ms && b.row == ult_beam_row) {
                b.active = false;
                continue;
            }

            if (b.is_boomerang) {
                if (!b.returned) {
                    if (b.col > ARENA_MIN_COL) {
                        b.col--;
                    } else {
                        // A ajuns in capatul stang: sare pe celalalt rand si se intoarce!
                        b.returned = true;
                        b.row = 1 - b.row;
                        b.dir = 1;
                    }
                } else {
                    b.col++;
                    if (b.col >= BOSS_COL_LEFT) {
                        b.active = false;
                    }
                }
            } else {
                b.col += b.dir;
                if (b.col < ARENA_MIN_COL || b.col >= BOSS_COL_LEFT) {
                    b.active = false;
                }
            }
        }
        checkPlayerHit(now_ms);
    }

    // 9. Actualizare sprite-uri dinamice in CGRAM
    updatePlayerSubpixelCgram(player_px % CELL_W, now_ms < dash_until_ms);

    if (now_ms < boss_hurt_until_ms) {
        updateBossSprite(selected_level, BossVisual::HURT);
    } else if (phase2) {
        updateBossSprite(selected_level, BossVisual::PHASE2);
    } else {
        updateBossSprite(selected_level, BossVisual::PHASE1);
    }
}

static void renderFrame(int64_t now_ms) {
    lcdClearBuffer();

    if (game_state == GameState::START) {
        updatePlayerSubpixelCgram(0, false);
        updateBossSprite(0, BossVisual::PHASE1);
        lcd_buf[0][0] = 0;
        lcdPutText(2, 0, "Boss Rush");
        lcd_buf[0][15] = 6;
        lcdPutText(0, 1, "PRESS BTN PLAY");
    } else if (game_state == GameState::LEVEL_SELECT) {
        updateBossSprite(selected_level, BossVisual::PHASE1);
        lcdPutText(0, 0, "SELECT LEVEL");
        lcd_buf[1][0] = '<';
        lcdPutText(1, 1, LEVELS[selected_level].label);
        lcd_buf[1][12] = '>';

        // Preview live 2x2 al boss-ului selectat in dreapta
        lcd_buf[0][14] = 2;
        lcd_buf[0][15] = 3;
        lcd_buf[1][14] = 4;
        lcd_buf[1][15] = 5;
    } else if (game_state == GameState::PLAYING) {
        // HUD Stanga (coloanele 0..1)
        lcd_buf[0][0] = 7; // Inima
        lcd_buf[0][1] = static_cast<uint8_t>('0' + player_hp);

        lcd_buf[1][0] = 'U';
        if (ult_meter >= ULT_MAX) {
            lcd_buf[1][1] = ((now_ms / 200) & 1) ? '!' : '*';
        } else {
            lcd_buf[1][1] = static_cast<uint8_t>('0' + ult_meter);
        }

        // Boss 2x2 (coloanele 14..15)
        lcd_buf[0][14] = 2;
        lcd_buf[0][15] = 3;
        lcd_buf[1][14] = 4;
        lcd_buf[1][15] = 5;

        // Gloante player
        for (const auto &b : player_bullets) {
            if (b.active && b.col >= ARENA_MIN_COL && b.col < BOSS_COL_LEFT) {
                lcd_buf[b.row][b.col] = '-';
            }
        }

        // Laser Ult (Player)
        if (now_ms < ult_beam_until_ms) {
            int start_col = ((player_px + CELL_W - 1) / CELL_W) + 1;
            for (int c = start_col; c < BOSS_COL_LEFT; c++) {
                lcd_buf[ult_beam_row][c] = '=';
            }
        }

        // Proiectile / bumeranguri boss
        for (const auto &b : boss_bullets) {
            if (b.active && b.col >= ARENA_MIN_COL && b.col < BOSS_COL_LEFT) {
                lcd_buf[b.row][b.col] = 6;
            }
        }

        // Avertizare '!' palpaind sau Laser activ al Boss-ului (Nivel 2)
        if (boss_laser_state == BossLaserState::WARNING) {
            if (((now_ms / 120) & 1) == 0) {
                lcd_buf[boss_laser_row][BOSS_COL_LEFT - 1] = '!';
            }
        } else if (boss_laser_state == BossLaserState::FIRING) {
            for (int c = ARENA_MIN_COL; c < BOSS_COL_LEFT; c++) {
                lcd_buf[boss_laser_row][c] = '=';
            }
        }

        // Player sub-pixel
        bool hide_blink = (now_ms < invuln_until_ms) && (((now_ms / 80) & 1) == 0);
        if (!hide_blink) {
            int base_col = player_px / CELL_W;
            int offset = player_px % CELL_W;
            lcd_buf[player_y][base_col] = 0;
            if (offset > 0 && base_col + 1 < BOSS_COL_LEFT) {
                lcd_buf[player_y][base_col + 1] = 1;
            }
        }
    } else if (game_state == GameState::VICTORY) {
        char line2[17];
        int sec = static_cast<int>((state_change_ms - game_start_ms) / 1000);
        snprintf(line2, sizeof(line2), "K.O.! %ds  BTN", sec);
        lcdPutText(1, 0, "YOU WIN! BOSS");
        lcdPutText(1, 1, line2);
    } else if (game_state == GameState::GAME_OVER) {
        char line2[17];
        snprintf(line2, sizeof(line2), "BOSS HP:%2d BTN", boss_hp);
        lcdPutText(3, 0, "GAME OVER");
        lcdPutText(1, 1, line2);
    }

    lcdFlush();
}

extern "C" void app_main(void) {
    configureLcd();
    configureBuzzer();
    configureInputs();
    loadStaticSprites();

    while (true) {
        int64_t now_ms = esp_timer_get_time() / 1000;
        bool btn_pressed = (gpio_get_level(BTN_PIN) == 0);
        bool btn_rising = btn_pressed && !btn_prev;
        btn_prev = btn_pressed;

        if (game_state == GameState::START) {
            if (btn_rising) {
                game_state = GameState::LEVEL_SELECT;
                state_change_ms = now_ms;
                playSfx(SFX_MENU, now_ms);
            }
        } else if (game_state == GameState::LEVEL_SELECT) {
            updateLevelSelect(now_ms, btn_rising);
        } else if (game_state == GameState::PLAYING) {
            updateGameplay(now_ms, btn_pressed);
        } else if (btn_rising && (now_ms - state_change_ms >= 600)) {
            // Dupa Victory / Game Over te intoarce in meniul de niveluri
            game_state = GameState::LEVEL_SELECT;
            state_change_ms = now_ms;
            playSfx(SFX_MENU, now_ms);
        }

        updateBuzzer(now_ms);
        renderFrame(now_ms);

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}