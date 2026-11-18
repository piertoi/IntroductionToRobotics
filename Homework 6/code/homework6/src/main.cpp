#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "rom/ets_sys.h"

static const char *TAG = "ELEVATOR";

// ================= CONFIGURARE DISPLAY =================
// Seteaza pe 1 daca display-ul tau cu 7 segmente este Common Anode (se aprinde pe 0 logic),
// sau lasa pe 0 daca este Common Cathode (se aprinde pe 1 logic).
#define SEVEN_SEG_COMMON_ANODE 0

// ================= PINI 74HC595 =================
#define SR_DS_PIN       GPIO_NUM_23   // Pin 14 (DS / SER) - Fir portocaliu
#define SR_STCP_PIN     GPIO_NUM_22   // Pin 12 (ST_CP / RCLK / Latch) - Fir turcoaz
#define SR_SHCP_PIN     GPIO_NUM_18   // Pin 11 (SH_CP / SRCLK / Clock) - Fir maro

// ================= PINI COMPONENTE =================
#define NUM_FLOORS      3

static const gpio_num_t BUTTON_PINS[NUM_FLOORS] = {
    GPIO_NUM_12, // Etaj 1
    GPIO_NUM_14, // Etaj 2
    GPIO_NUM_27  // Etaj 3
};

static const gpio_num_t REQ_LED_PINS[NUM_FLOORS] = {
    GPIO_NUM_19, // Etaj 1
    GPIO_NUM_5,  // Etaj 2
    GPIO_NUM_17  // Etaj 3
};

#define MOVE_LED_PIN    GPIO_NUM_26
#define BUZZER_PIN      GPIO_NUM_4

// ================= TIMPI SI CONSTANTE (ms) =================
#define DEBOUNCE_TIME_MS        50
#define DOOR_CLOSING_TIME_MS    1500
#define FLOOR_TRAVEL_TIME_MS    2000
#define DOOR_OPENING_TIME_MS    1500
#define MOVE_LED_BLINK_MS       250

// ================= CONFIGURARE LEDC (BUZZER) =================
#define BUZZER_TIMER            LEDC_TIMER_0
#define BUZZER_MODE             LEDC_LOW_SPEED_MODE
#define BUZZER_CHANNEL          LEDC_CHANNEL_0
#define BUZZER_DUTY_RES         LEDC_TIMER_10_BIT
#define BUZZER_DUTY_ON          512 // 50% duty cycle
#define BUZZER_DUTY_OFF         0

// ================= STARI LIFT =================
typedef enum {
    STATE_DOORS_OPEN = 0,
    STATE_DOORS_CLOSING,
    STATE_MOVING,
    STATE_ARRIVING
} elevator_state_t;

// ================= STRUCTURA DEBOUNCE BUTOANE =================
typedef struct {
    bool raw_reading;
    bool stable_state;
    int64_t last_debounce_time;
} button_debounce_t;

// ================= VARIABILE GLOBALE DE STARE =================
static elevator_state_t current_state = STATE_DOORS_OPEN;
static int current_floor = 1;
static int target_floor = 1;
static int64_t state_timestamp_ms = 0;

// Coada FIFO si evidenta cererilor active
static int request_queue[NUM_FLOORS];
static int queue_count = 0;
static bool floor_requested[NUM_FLOORS + 1] = {false, false, false, false};

// Stare LED miscare
static bool move_led_level = false;
static int64_t last_blink_ms = 0;

// Stare Buzzer non-blocking (pattern de tonuri)
typedef enum {
    BUZZ_IDLE = 0,
    BUZZ_DOOR_CLOSING,
    BUZZ_ARRIVAL_TONE_1,
    BUZZ_ARRIVAL_PAUSE,
    BUZZ_ARRIVAL_TONE_2
} buzzer_state_t;

static buzzer_state_t buzzer_state = BUZZ_IDLE;
static int64_t buzzer_timestamp_ms = 0;

static button_debounce_t buttons[NUM_FLOORS];

// ================= FUNCTII UTILITARE TIMP =================
static int64_t millis(void) {
    return esp_timer_get_time() / 1000ULL;
}

// ================= SHIFT REGISTER & 7-SEGMENT =================
// Mapare biti: Q0=A (bit 0), Q1=B (bit 1), Q2=C (bit 2), Q3=D (bit 3),
//              Q4=E (bit 4), Q5=F (bit 5), Q6=G (bit 6), Q7=DP (bit 7)
static const uint8_t DIGIT_MAP[4] = {
    0b00111111, // 0: A, B, C, D, E, F
    0b00000110, // 1: B, C
    0b01011011, // 2: A, B, D, E, G
    0b01001111  // 3: A, B, C, D, G
};

static void shift_register_write(uint8_t data) {
#if SEVEN_SEG_COMMON_ANODE
    data = ~data;
#endif
    gpio_set_level(SR_STCP_PIN, 0);
    // Trimitem MSB first (Q7 -> Q0) astfel incat bitul 0 sa ajunga pe Q0 (ledA)
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(SR_SHCP_PIN, 0);
        gpio_set_level(SR_DS_PIN, (data >> i) & 0x01);
        ets_delay_us(2);
        gpio_set_level(SR_SHCP_PIN, 1);
        ets_delay_us(2);
    }
    gpio_set_level(SR_SHCP_PIN, 0);
    gpio_set_level(SR_STCP_PIN, 1);
    ets_delay_us(2);
    gpio_set_level(SR_STCP_PIN, 0);
}

static void display_floor(int floor) {
    if (floor >= 1 && floor <= 3) {
        shift_register_write(DIGIT_MAP[floor]);
    }
}

// ================= CONTROL BUZZER (LEDC Non-Blocking) =================
static void buzzer_tone_on(uint32_t freq_hz) {
    ledc_set_freq(BUZZER_MODE, BUZZER_TIMER, freq_hz);
    ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, BUZZER_DUTY_ON);
    ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);
}

static void buzzer_tone_off(void) {
    ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, BUZZER_DUTY_OFF);
    ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);
}

static void trigger_buzzer_closing(void) {
    buzzer_state = BUZZ_DOOR_CLOSING;
    buzzer_timestamp_ms = millis();
    buzzer_tone_on(850); // Beep scurt la inchiderea usilor (850 Hz)
}

static void trigger_buzzer_arrival(void) {
    buzzer_state = BUZZ_ARRIVAL_TONE_1;
    buzzer_timestamp_ms = millis();
    buzzer_tone_on(1200); // Ding-Dong: primul ton (1200 Hz)
}

static void update_buzzer(int64_t now) {
    switch (buzzer_state) {
        case BUZZ_IDLE:
            break;

        case BUZZ_DOOR_CLOSING:
            if (now - buzzer_timestamp_ms >= 250) {
                buzzer_tone_off();
                buzzer_state = BUZZ_IDLE;
            }
            break;

        case BUZZ_ARRIVAL_TONE_1:
            if (now - buzzer_timestamp_ms >= 180) {
                buzzer_tone_off();
                buzzer_state = BUZZ_ARRIVAL_PAUSE;
                buzzer_timestamp_ms = now;
            }
            break;

        case BUZZ_ARRIVAL_PAUSE:
            if (now - buzzer_timestamp_ms >= 70) {
                buzzer_tone_on(1600); // Al doilea ton mai inalt (1600 Hz)
                buzzer_state = BUZZ_ARRIVAL_TONE_2;
                buzzer_timestamp_ms = now;
            }
            break;

        case BUZZ_ARRIVAL_TONE_2:
            if (now - buzzer_timestamp_ms >= 250) {
                buzzer_tone_off();
                buzzer_state = BUZZ_IDLE;
            }
            break;
    }
}

// ================= MANAGEMENT COADA CERERI (FIFO) =================
static void log_request_queue(void) {
    if (queue_count == 0) {
        ESP_LOGI(TAG, "Requests: []");
        return;
    }
    char buf[32] = {0};
    int pos = 0;
    pos += snprintf(buf + pos, sizeof(buf) - pos, "[");
    for (int i = 0; i < queue_count; i++) {
        pos += snprintf(buf + pos, sizeof(buf) - pos, "%d%s",
                        request_queue[i], (i < queue_count - 1) ? ", " : "");
    }
    snprintf(buf + pos, sizeof(buf) - pos, "]");
    ESP_LOGI(TAG, "Requests: %s", buf);
}

static void enqueue_request(int floor) {
    // Daca liftul este deja la acel etaj cu usile deschise (sau in curs de deschidere)
    if (floor == current_floor &&
        (current_state == STATE_DOORS_OPEN || current_state == STATE_ARRIVING)) {
        ESP_LOGW(TAG, "Floor %d requested - already at Floor %d with doors open (ignored)", floor, floor);
        return;
    }

    // Evitam cererile duplicate deja aflate in asteptare sau in curs de procesare
    if (floor_requested[floor]) {
        ESP_LOGW(TAG, "Duplicate request for Floor %d ignored", floor);
        return;
    }

    if (queue_count < NUM_FLOORS) {
        request_queue[queue_count++] = floor;
        floor_requested[floor] = true;
        gpio_set_level(REQ_LED_PINS[floor - 1], 1); // Aprinde LED-ul etajului

        ESP_LOGI(TAG, "Floor %d requested", floor);
        log_request_queue();
    }
}

static void complete_current_request(void) {
    if (queue_count == 0) return;

    int serviced_floor = request_queue[0];
    for (int i = 0; i < queue_count - 1; i++) {
        request_queue[i] = request_queue[i + 1];
    }
    queue_count--;

    floor_requested[serviced_floor] = false;
    gpio_set_level(REQ_LED_PINS[serviced_floor - 1], 0); // Stinge LED-ul etajului

    ESP_LOGI(TAG, "Completed request for Floor %d", serviced_floor);
    log_request_queue();
}

// ================= CITIRE BUTOANE + DEBOUNCING =================
static void poll_buttons(int64_t now) {
    for (int i = 0; i < NUM_FLOORS; i++) {
        // Pull-up intern activ: 0 logic = apasat (true), 1 logic = eliberat (false)
        bool current_reading = (gpio_get_level(BUTTON_PINS[i]) == 0);

        if (current_reading != buttons[i].raw_reading) {
            buttons[i].last_debounce_time = now;
            buttons[i].raw_reading = current_reading;
        }

        if ((now - buttons[i].last_debounce_time) >= DEBOUNCE_TIME_MS) {
            if (current_reading != buttons[i].stable_state) {
                buttons[i].stable_state = current_reading;
                // Edge detection: inregistram cererea doar pe frontul de apasare
                if (buttons[i].stable_state == true) {
                    enqueue_request(i + 1);
                }
            }
        }
    }
}

// ================= LED INDICATOR MISCARE =================
static void update_movement_led(int64_t now) {
    if (current_state == STATE_MOVING) {
        if (now - last_blink_ms >= MOVE_LED_BLINK_MS) {
            last_blink_ms = now;
            move_led_level = !move_led_level;
            gpio_set_level(MOVE_LED_PIN, move_led_level ? 1 : 0);
        }
    } else {
        if (move_led_level) {
            move_led_level = false;
            gpio_set_level(MOVE_LED_PIN, 0);
        }
    }
}

// ================= AUTOMATUL DE STARI (STATE MACHINE) =================
static void update_elevator_fsm(int64_t now) {
    switch (current_state) {
        case STATE_DOORS_OPEN:
            // Respectam timpul minim de stationare cu usile deschise (minim 1s dupa sosire)
            if (queue_count > 0 && (now - state_timestamp_ms >= DOOR_OPENING_TIME_MS)) {
                target_floor = request_queue[0];

                // Caz particular: cererea din capul cozii este chiar etajul curent
                if (target_floor == current_floor) {
                    complete_current_request();
                    state_timestamp_ms = now;
                    break;
                }

                current_state = STATE_DOORS_CLOSING;
                state_timestamp_ms = now;
                ESP_LOGI(TAG, "State: DOORS_CLOSING");
                trigger_buzzer_closing();
            }
            break;

        case STATE_DOORS_CLOSING:
            if (now - state_timestamp_ms >= DOOR_CLOSING_TIME_MS) {
                current_state = STATE_MOVING;
                state_timestamp_ms = now;
                last_blink_ms = now;
                move_led_level = true;
                gpio_set_level(MOVE_LED_PIN, 1);

                ESP_LOGI(TAG, "Destination: Floor %d", target_floor);
                ESP_LOGI(TAG, "State: MOVING");
            }
            break;

        case STATE_MOVING:
            if (now - state_timestamp_ms >= FLOOR_TRAVEL_TIME_MS) {
                state_timestamp_ms = now;

                // Deplasare treptata, cate un singur etaj o data
                if (current_floor < target_floor) {
                    current_floor++;
                } else if (current_floor > target_floor) {
                    current_floor--;
                }

                display_floor(current_floor);

                if (current_floor == target_floor) {
                    // Oprim LED-ul de miscare la sosire
                    move_led_level = false;
                    gpio_set_level(MOVE_LED_PIN, 0);

                    ESP_LOGI(TAG, "Arrived at Floor %d", current_floor);
                    current_state = STATE_ARRIVING;
                    ESP_LOGI(TAG, "State: ARRIVING / DOORS_OPENING");
                    trigger_buzzer_arrival();
                } else {
                    ESP_LOGI(TAG, "Reached Floor %d", current_floor);
                }
            }
            break;

        case STATE_ARRIVING:
            // Deschidem usile, stingem LED-ul cererii deservite si intram in DOORS_OPEN
            complete_current_request();
            current_state = STATE_DOORS_OPEN;
            state_timestamp_ms = now;
            ESP_LOGI(TAG, "State: DOORS_OPEN");
            break;
    }
}

// ================= INITIALIZARE HARDWARE =================
static void hardware_init(void) {
    // 1. Configurare pini iesire (Shift Register, LED-uri etaje, LED miscare)
    uint64_t output_pin_mask = (1ULL << SR_DS_PIN) |
                               (1ULL << SR_STCP_PIN) |
                               (1ULL << SR_SHCP_PIN) |
                               (1ULL << MOVE_LED_PIN);

    for (int i = 0; i < NUM_FLOORS; i++) {
        output_pin_mask |= (1ULL << REQ_LED_PINS[i]);
    }

    gpio_config_t out_conf = {
        .pin_bit_mask = output_pin_mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&out_conf);

    // Stare initiala iesiri: toate LED-urile stinse
    for (int i = 0; i < NUM_FLOORS; i++) {
        gpio_set_level(REQ_LED_PINS[i], 0);
    }
    gpio_set_level(MOVE_LED_PIN, 0);

    // 2. Configurare pini butoane cu Pull-Up Intern
    uint64_t input_pin_mask = 0;
    for (int i = 0; i < NUM_FLOORS; i++) {
        input_pin_mask |= (1ULL << BUTTON_PINS[i]);
        buttons[i].raw_reading = false;
        buttons[i].stable_state = false;
        buttons[i].last_debounce_time = 0;
    }

    gpio_config_t in_conf = {
        .pin_bit_mask = input_pin_mask,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&in_conf);

    // 3. Configurare periferic LEDC pentru Buzzer-ul pasiv
    // 3. Configurare periferic LEDC pentru Buzzer-ul pasiv
    ledc_timer_config_t ledc_timer = {};
    ledc_timer.speed_mode      = BUZZER_MODE;
    ledc_timer.duty_resolution = BUZZER_DUTY_RES;
    ledc_timer.timer_num       = BUZZER_TIMER;
    ledc_timer.freq_hz         = 1000;
    ledc_timer.clk_cfg         = LEDC_AUTO_CLK;
    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel = {};
    ledc_channel.gpio_num   = BUZZER_PIN;
    ledc_channel.speed_mode = BUZZER_MODE;
    ledc_channel.channel    = BUZZER_CHANNEL;
    ledc_channel.intr_type  = LEDC_INTR_DISABLE;
    ledc_channel.timer_sel  = BUZZER_TIMER;
    ledc_channel.duty       = 0;
    ledc_channel.hpoint     = 0;
    ledc_channel_config(&ledc_channel);
}

#ifdef __cplusplus
extern "C"
#endif
void app_main(void) {
    hardware_init();

    // Stare initiala: Etajul 1, stationar, usile deschise
    current_floor = 1;
    current_state = STATE_DOORS_OPEN;
    display_floor(current_floor);

    // Setam timestamp-ul astfel incat prima comanda la pornire sa plece imediat
    state_timestamp_ms = millis() - DOOR_OPENING_TIME_MS;

    ESP_LOGI(TAG, "Initialized at Floor %d", current_floor);
    ESP_LOGI(TAG, "State: DOORS_OPEN");

    while (true) {
        int64_t now = millis();

        poll_buttons(now);
        update_elevator_fsm(now);
        update_movement_led(now);
        update_buzzer(now);

        // Delay scurt FreeRTOS (10ms) pentru a preveni watchdog trigger-ul
        // mentinand intregul sistem complet responsiv (non-blocking)
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}