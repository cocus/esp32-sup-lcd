/**
#define GPIO_DB15 GPIO_NUM_13 GPIO_NUM_4
#define GPIO_DB14 GPIO_NUM_12 GPIO_NUM_5
#define GPIO_DB13 GPIO_NUM_14 GPIO_NUM_6
#define GPIO_DB12 GPIO_NUM_27 GPIO_NUM_7
#define GPIO_DB11 GPIO_NUM_26 GPIO_NUM_15
#define GPIO_DB10 GPIO_NUM_25 GPIO_NUM_16
#define GPIO_DB9 GPIO_NUM_33 GPIO_NUM_17
#define GPIO_DB8 GPIO_NUM_32 GPIO_NUM_18
#define GPIO_DB7 GPIO_NUM_16 GPIO_NUM_8
#define GPIO_DB6 GPIO_NUM_17 GPIO_NUM_9
#define GPIO_DB5 GPIO_NUM_5 GPIO_NUM_10
#define GPIO_DB4 GPIO_NUM_18 GPIO_NUM_11
#define GPIO_DB3 GPIO_NUM_19 GPIO_NUM_12
#define GPIO_DB2 GPIO_NUM_22 GPIO_NUM_13
#define GPIO_DB1 GPIO_NUM_23 GPIO_NUM_14
#define GPIO_DB0 GPIO_NUM_21 same

#define GPIO_RD GPIO_NUM_15 GPIO_NUM_3
#define GPIO_WR GPIO_NUM_2 GPIO_NUM_46
#define GPIO_RS GPIO_NUM_4 GPIO_NUM_45
#define GPIO_CS GPIO_NUM_0 same


I2S:
LRC => GPIO_NUM_47
BCLK => GPIO_NUM_48
DIN => GPIO_NUM_3
 */

#include <esp_log.h>
#include <driver/gpio.h>
#include <driver/i2c.h>
#include <driver/i2c_master.h>
#include <register/soc/io_mux_reg.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <esp_lcd_io_i80.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_interface.h>
#include <esp_lcd_panel_ops.h>
// #include <esp_lcd_panel_gc9306.h>
#include <string.h>

#include <i80_lcd.h>

#include <esp_task_wdt.h>

const char TAG[] = "main.c";

#define GPIO_DB15 GPIO_NUM_4
#define GPIO_DB14 GPIO_NUM_5
#define GPIO_DB13 GPIO_NUM_6
#define GPIO_DB12 GPIO_NUM_7
#define GPIO_DB11 GPIO_NUM_15
#define GPIO_DB10 GPIO_NUM_16
#define GPIO_DB9 GPIO_NUM_17
#define GPIO_DB8 GPIO_NUM_18
#define GPIO_DB7 GPIO_NUM_8
#define GPIO_DB6 GPIO_NUM_9
#define GPIO_DB5 GPIO_NUM_10
#define GPIO_DB4 GPIO_NUM_11
#define GPIO_DB3 GPIO_NUM_12
#define GPIO_DB2 GPIO_NUM_13
#define GPIO_DB1 GPIO_NUM_14
#define GPIO_DB0 GPIO_NUM_21

// #define GPIO_RD GPIO_NUM_3
#define GPIO_WR GPIO_NUM_46
#define GPIO_RS GPIO_NUM_45
#define GPIO_CS GPIO_NUM_0

#if 0
gpio_num_t bus[] = { GPIO_DB0, GPIO_DB1, GPIO_DB2, GPIO_DB3, GPIO_DB4, GPIO_DB5, GPIO_DB6, GPIO_DB7, GPIO_DB8, GPIO_DB9, GPIO_DB10, GPIO_DB11, GPIO_DB12, GPIO_DB13, GPIO_DB14, GPIO_DB15 };

void bus_dir(gpio_mode_t mode)
{
    for (size_t i = 0; i < 16; i++)
    {
        gpio_set_direction(bus[i], mode);
    }
}

void bus_write(uint16_t data)
{
    uint8_t val = 0;
    for (size_t i = 0; i < 16; i++)
    {
        val = (data & (1UL << i)) ? 1 : 0;
        //ESP_LOGI(TAG, "Bit %d, GPIO %d, value = %d", i, bus[i], val);
        gpio_set_level(bus[i], val);
    }
}

uint16_t bus_read(void)
{
    uint16_t data = 0;
    for (size_t i = 0; i < 8; i++)
    {
        if (gpio_get_level(bus[i])) {
            data |= 1UL << i;
        }
    }
    return data;
}

void lcdWriteData(uint16_t data)
{
    bus_dir(GPIO_MODE_OUTPUT);
    //gpio_set_level(GPIO_CS, 0);
    gpio_set_level(GPIO_RS, 1);
    //gpio_set_level(GPIO_RD, 1);
    gpio_set_level(GPIO_WR, 1);

    bus_write(data);

    gpio_set_level(GPIO_WR, 0);
    esp_rom_delay_us(10);
    gpio_set_level(GPIO_WR, 1);

    //gpio_set_level(GPIO_CS, 1);
}

void lcdWriteCommand(uint16_t command)
{
    bus_dir(GPIO_MODE_OUTPUT);
    //gpio_set_level(GPIO_CS, 0);
    gpio_set_level(GPIO_RS, 0);
    //gpio_set_level(GPIO_RD, 1);
    gpio_set_level(GPIO_WR, 1);
    bus_write(command);
    gpio_set_level(GPIO_WR, 0);
    esp_rom_delay_us(10);
    gpio_set_level(GPIO_WR, 1);
    //gpio_set_level(GPIO_CS, 1);
}
/*
uint16_t lcdReadData16()
{
    uint16_t result;
    bus_dir(GPIO_MODE_INPUT);
    //gpio_set_level(GPIO_CS, 0);
    gpio_set_level(GPIO_RS, 1);
    gpio_set_level(GPIO_RD, 1);
    gpio_set_level(GPIO_WR, 1);

    gpio_set_level(GPIO_RD, 0);
    esp_rom_delay_us(10);
    result = bus_read();
    gpio_set_level(GPIO_RD, 1);
    esp_rom_delay_us(10);

    return result;
}

uint8_t lcdReadData8()
{
    return lcdReadData16();
}*/

void lcdWriteRegister(uint16_t addr, uint16_t data)
{
    lcdWriteCommand(addr);
    lcdWriteData(data);
}

#if 0
void readReg(uint16_t reg, uint8_t n, const char *msg)
{
    uint16_t val16;
    //lcdReset();
    bus_dir(GPIO_MODE_OUTPUT);
    lcdWriteCommand(0xB0);     //Command Access Protect
    lcdWriteData(0x00);        //looks wrong
/*
    lcdWriteCommand(0xF6);
    lcdWriteData(0x01);
    lcdWriteData(0x01);
    lcdWriteData(0x03);
*/
    lcdWriteCommand(reg);
    //Serial.print("reg(0x");
    //printhex(reg >> 8);
    //printhex(reg);
    //Serial.print(")");
    ESP_LOGI(TAG, "reg(0x%04x) = %s", reg, msg);
    bus_dir(GPIO_MODE_INPUT);
    n >>= 1;
    while (n--) {
        val16 = lcdReadData16();
        //Serial.print(" ");
        //printhex(val8);
        ESP_LOGI(TAG, "%04x", val16);
    }
    bus_dir(GPIO_MODE_OUTPUT);
    //Serial.print("\t");
    //Serial.println(msg);
}
#endif

#define TFT_SLPIN 0x10
#define TFT_SLPOUT 0x11

#define TFT_INVOFF 0x20
#define TFT_INVON 0x21

#define TFT_DISPOFF 0x28
#define TFT_DISPON 0x29

#define TFT_CASET 0x2A
#define TFT_PASET 0x2B
#define TFT_RAMWR 0x2C

#define TFT_RAMRD 0x2E

#define TFT_MADCTL 0x36

#define TFT_MAD_MY 0x80
#define TFT_MAD_MX 0x40
#define TFT_MAD_MV 0x20
#define TFT_MAD_ML 0x10
#define TFT_MAD_RGB 0x00
#define TFT_MAD_BGR 0x08
#define TFT_MAD_MH 0x04
#define TFT_MAD_SS 0x02
#define TFT_MAD_GS 0x01

#define TFT_COLMOD 0x3a
#define TFT_RGBCTL 0xb0
#define TFT_TEARON 0x35
#define TFT_TEAROFF 0x34
#define TFT_TEAR_SCAN 0x44
#define TFT_PWCTL2 0xA6
#define TFT_PWCTL3 0xA7
#define TFT_PWCTL4 0xA8
#define TFT_PWCTL5 0xA9
#define TFT_PWCTL7 0xA4
#define TFT_INTER1 0xFE
#define TFT_INTER2 0xEF
#define TFT_GAMMA1 0xf0
#define TFT_GAMMA2 0xf1
#define TFT_GAMMA3 0xf2
#define TFT_GAMMA4 0xf3
#define TFT_GAMMA5 0xf4
#define TFT_GAMMA6 0xf5
#define TFT_FRAMERATE 0xe8





static void lcd_command_multi_data(uint16_t cmd, size_t data_cnt, uint16_t *data)
{
    gpio_set_level(GPIO_CS, 0);

    gpio_set_level(GPIO_RS, 0);
    //gpio_set_level(GPIO_RD, 1);
    gpio_set_level(GPIO_WR, 1);
    bus_dir(GPIO_MODE_OUTPUT);
    bus_write(cmd);
    gpio_set_level(GPIO_WR, 0);
    esp_rom_delay_us(10);
    gpio_set_level(GPIO_WR, 1);

    gpio_set_level(GPIO_RS, 1);

    while(data_cnt--)
    {
        bus_write(*data);
        data++;

        gpio_set_level(GPIO_WR, 0);
        esp_rom_delay_us(10);
        gpio_set_level(GPIO_WR, 1);
    }

    gpio_set_level(GPIO_CS, 1);
}

static void lcd_command_no_data(uint16_t cmd)
{
    lcd_command_multi_data(cmd, 0, NULL);
}

static void lcd_command_1_data(uint16_t cmd, uint16_t data0)
{
    lcd_command_multi_data(cmd, 1, &data0);
}

static void lcd_command_2_data(uint16_t cmd, uint16_t data0, uint16_t data1)
{
    uint16_t buff[] = { data0, data1 };
    lcd_command_multi_data(cmd, 2, buff);
}

static void lcd_command_3_data(uint16_t cmd, uint16_t data0, uint16_t data1, uint16_t data2)
{
    uint16_t buff[] = { data0, data1, data2 };
    lcd_command_multi_data(cmd, 3, buff);
}

static void lcd_command_4_data(uint16_t cmd, uint16_t data0, uint16_t data1, uint16_t data2, uint16_t data3)
{
    uint16_t buff[] = { data0, data1, data2, data3 };
    lcd_command_multi_data(cmd, 4, buff);
}

static void lcd_command_5_data(uint16_t cmd, uint16_t data0, uint16_t data1, uint16_t data2, uint16_t data3, uint16_t data4)
{
    uint16_t buff[] = { data0, data1, data2, data3, data4 };
    lcd_command_multi_data(cmd, 5, buff);
}

static void lcd_command_6_data(uint16_t cmd, uint16_t data0, uint16_t data1, uint16_t data2, uint16_t data3, uint16_t data4, uint16_t data5)
{
    uint16_t buff[] = { data0, data1, data2, data3, data4, data5 };
    lcd_command_multi_data(cmd, 6, buff);
}



static void panel_set_address(unsigned int x1,unsigned int y1,unsigned int x2,unsigned int y2)
{
    lcd_command_4_data(TFT_CASET, x1>>8, x1, x2>>8, x2);
    lcd_command_4_data(TFT_PASET, y1>>8, y1, y2>>8, y2);
}

extern unsigned const char logo_rgb[];

#if 0
esp_lcd_panel_handle_t panel_handle = NULL;

extern int16_t lcdpal[256];
uint16_t buff[320];

void i80_lcd_send(uint8_t* data)
{
    uint8_t *myData = data;

    for (size_t row = 0; row < 240; row++)
    {
        for (size_t i = 0; i < 320; i++)
        {
            buff[i] = lcdpal[myData[i]];
        }
        myData += 320;

        esp_lcd_panel_draw_bitmap(panel_handle, 0, row, 320, row + 1, ((uint16_t*)buff));
    }
}
#endif
#endif

#if 0
#include "driver/i2s_std.h"
static i2s_chan_handle_t tx_channel;
#define SND_CHUNKSZ 560

void i2s_thing(void)
{
    i2s_chan_config_t tx_chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    tx_chan_cfg.auto_clear = true;
    ESP_ERROR_CHECK(i2s_new_channel(&tx_chan_cfg, &tx_channel, NULL));

    i2s_std_config_t tx_std_cfg = {
            .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(16000),
            .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                        I2S_SLOT_MODE_MONO),

            .gpio_cfg = {
                    .mclk = I2S_GPIO_UNUSED,    // some codecs may require mclk signal, this example doesn't need it
                    //LRC => GPIO_NUM_47
                    //BCLK => GPIO_NUM_48
                    //DIN => GPIO_NUM_3
                    .bclk = GPIO_NUM_48,
                    .ws   = GPIO_NUM_47,
                    .dout = GPIO_NUM_3,
                    .din  = GPIO_NUM_NC,
                    .invert_flags = {
                            .mclk_inv = false,
                            .bclk_inv = false,
                            .ws_inv   = false,
                    },
            },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_channel, &tx_std_cfg));

    /* Step 3: Enable the tx channel before writing data */
    ESP_ERROR_CHECK(i2s_channel_enable(tx_channel));

    size_t source_pos = 0;
    size_t source_rem = pcm_end-pcm_start;
    int16_t snd_in[SND_CHUNKSZ]={0};

    while (source_rem > 0)
    {
        size_t to_write = source_rem > sizeof(snd_in) ? sizeof(snd_in) : source_rem;
        memcpy(snd_in, &pcm_start[source_pos], to_write);
        size_t bytes_written;
        size_t offset = 0;
        do {
            ESP_ERROR_CHECK(i2s_channel_write(tx_channel, &snd_in[offset], to_write, &bytes_written, portMAX_DELAY));
            to_write -= bytes_written;
            source_rem -= bytes_written;
            source_pos += bytes_written;
            offset += bytes_written;
        } while (to_write > 0);
    }
}
#endif

#ifdef USE_DOOM
#undef false
#undef true
#include <i_system.h>
#include <g_game.h>
#include <d_main.h>
#define DOOM_KEY(key_name) (&key_name)
#define DOOM_KEY_OPT int *doom_key;

void doom_task(void *pvParameters)
{
    char const *argv[] = {
        "doom", "-cout", "ICWEFDA"};
    ESP_LOGI("main", "Now calling doom_main()");

    doom_main(sizeof(argv) / sizeof(argv[0]), argv);
    while (1)
    {
        vTaskDelete(NULL);
    }
}
#else
#define DOOM_KEY(key_name)
#define DOOM_KEY_OPT
#endif

static const int i2c_master_port = I2C_NUM_0;
static i2c_master_bus_handle_t bus_handle;
static i2c_master_dev_handle_t dev_1;
static i2c_master_dev_handle_t dev_2;

/**
 * @brief i2c master initialization
 */
static void i2c_master_init()
{
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = i2c_master_port,
        .scl_io_num = GPIO_NUM_2,
        .sda_io_num = GPIO_NUM_1,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &bus_handle));

    {
        i2c_device_config_t dev_cfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = 0x70 >> 1,
            .scl_speed_hz = 100000,
        };
        ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_cfg, &dev_1));
    }

    {
        i2c_device_config_t dev_cfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = 0x40 >> 1,
            .scl_speed_hz = 100000,
        };
        ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_cfg, &dev_2));
    }
}

typedef enum
{
    BTN_LEFT = 0,
    BTN_RIGHT = 1,
    BTN_UP = 2,
    BTN_DOWN = 3,
    BTN_A = 4,
    BTN_B = 5,
    BTN_X = 6,
    BTN_Y = 7,
    BTN_SELECT = 8,
    BTN_START = 9,

    BTN_COUNT,
} buttons_t;

struct
{
    uint8_t dev_id;
    uint8_t mask;
    uint8_t current;
    DOOM_KEY_OPT
} buttons[] = {
    [BTN_LEFT] = {0, (1 << 1), 1, DOOM_KEY(key_left)},
    [BTN_RIGHT] = {0, (1 << 2), 1, DOOM_KEY(key_right)},
    [BTN_UP] = {0, (1 << 0), 1, DOOM_KEY(key_up)},
    [BTN_DOWN] = {0, (1 << 3), 1, DOOM_KEY(key_down)},
    [BTN_A] = {0, (1 << 5), 1, DOOM_KEY(key_fire)},
    [BTN_B] = {0, (1 << 7), 1, DOOM_KEY(key_menu_enter)},
    [BTN_X] = {0, (1 << 4), 1, DOOM_KEY(key_weapontoggle)},
    [BTN_Y] = {0, (1 << 6), 1, DOOM_KEY(key_strafe)},
    [BTN_SELECT] = {1, (1 << 1), 1, DOOM_KEY(key_use)},
    [BTN_START] = {1, (1 << 2), 1, DOOM_KEY(key_escape)},
};

//{0x8000, &key_pause},			//square
//{0x1, &key_map},				//select
//{0x400, &key_strafeleft},		//L1
//{0x100, &key_speed},			//L2
//{0x800, &key_straferight},		//R1

void buttons_task(void *)
{
    uint8_t data[2] = {};
    esp_err_t status;
    i2c_master_init();
#ifdef USE_DOOM
    event_t ev;
#endif
    while (1)
    {
        status = i2c_master_receive(dev_1, &data[0], 1, 1000);
        if (status != ESP_OK)
        {
            ESP_LOGE(TAG, "Error %d reading i2c dev 0", status);
            data[0] = 0xff;
        }
        status = i2c_master_receive(dev_2, &data[1], 1, 1000);
        if (status != ESP_OK)
        {
            ESP_LOGE(TAG, "Error %d reading i2c dev 1", status);
            data[1] = 0xff;
        }
        // ESP_LOGI(TAG, "Read1 0x%02x, Read2 0x%02x, status 0x%02x", data1, data2, status);
        for (size_t idx = 0; idx < BTN_COUNT; idx++)
        {
            uint8_t current = data[buttons[idx].dev_id] & buttons[idx].mask ? 1 : 0;
            if (current != buttons[idx].current)
            {
                // ESP_LOGI(TAG, "Button %d changed from %d to %d", idx, buttons[idx].current, current);
#ifdef USE_DOOM
                ev.type = current == 1 ? ev_keyup : ev_keydown;
                ev.data1 = *buttons[idx].doom_key;
                D_PostEvent(&ev);

                if (idx == BTN_B)
                {
                    ev.type = current == 1 ? ev_keyup : ev_keydown;
                    ev.data1 = key_speed;
                    D_PostEvent(&ev);
                }
#endif
                buttons[idx].current = current;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void I_InitInputs(void)
{
    xTaskCreatePinnedToCore(&buttons_task, "btns", 3072, NULL, 2, NULL, 0);
}
void ButtonsPoll(void)
{
}

void app_main()
{
    ESP_LOGI(TAG, "Hello!");

    // esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, 320, 240, ((uint16_t*)logo_rgb));
#ifdef USE_DOOM
    i80_lcd_init(); // early init to catch errors
    // no need for you, sucker!
    esp_task_wdt_deinit();
    xTaskCreatePinnedToCore(&doom_task, "doom", 22480, NULL, 5, NULL, 0);
#endif

#if 0
    bus_dir(GPIO_MODE_INPUT);




    PIN_FUNC_SELECT(IO_MUX_GPIO12_REG, PIN_FUNC_GPIO);
    PIN_FUNC_SELECT(IO_MUX_GPIO13_REG, PIN_FUNC_GPIO);
    PIN_FUNC_SELECT(IO_MUX_GPIO14_REG, PIN_FUNC_GPIO);
    PIN_FUNC_SELECT(IO_MUX_GPIO15_REG, PIN_FUNC_GPIO);

    gpio_config_t gpioConfig;
    gpioConfig.pin_bit_mask = (1ULL << GPIO_WR) | (1ULL << GPIO_RS) | (1ULL << GPIO_CS);
    gpioConfig.mode = GPIO_MODE_INPUT;
    gpioConfig.pull_up_en = GPIO_PULLUP_ENABLE;
    gpioConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpioConfig.intr_type = GPIO_INTR_DISABLE;

    for (size_t i = 0; i < 16; i++)
    {
        gpioConfig.pin_bit_mask |= 1ULL << bus[i];
    }

    gpio_config(&gpioConfig);

    //gpio_set_direction(GPIO_RD, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_WR, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_RS, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_CS, GPIO_MODE_OUTPUT);
    //gpio_set_level(GPIO_RD, 1);
    gpio_set_level(GPIO_WR, 1);
    gpio_set_level(GPIO_RS, 1);
    gpio_set_level(GPIO_CS, 1);
    //gpio_set_direction(GPIO_RESET, GPIO_MODE_OUTPUT);

/*    bus_dir(GPIO_MODE_OUTPUT);
    uint8_t pos = 0;
    while(1) {
        ESP_LOGI(TAG, "bit pos = %d", pos);
        bus_write(1UL << pos);
        vTaskDelay(pdMS_TO_TICKS(5000));
        if (++pos == 16) { pos = 0 ;}
    }


    readReg(0x00, 2, "ID: ILI9320, ILI9325, ILI9335, ...");
    readReg(0x04, 4, "Manufacturer ID");
    readReg(0x09, 5, "Status Register");
    readReg(0x0A, 2, "Get Power Mode");
    readReg(0x0C, 2, "Get Pixel Format");
    readReg(0x61, 2, "RDID1 HX8347-G");
    readReg(0x62, 2, "RDID2 HX8347-G");
    readReg(0x63, 2, "RDID3 HX8347-G");
    readReg(0x64, 2, "RDID1 HX8347-A");
    readReg(0x65, 2, "RDID2 HX8347-A");
    readReg(0x66, 2, "RDID3 HX8347-A");
    readReg(0x67, 2, "RDID Himax HX8347-A");
    readReg(0x70, 2, "Panel Himax HX8347-A");
    readReg(0xA1, 5, "RD_DDB SSD1963");
    readReg(0xB0, 2, "RGB Interface Signal Control");
    readReg(0xB4, 2, "Inversion Control");
    readReg(0xB6, 5, "Display Control");
    readReg(0xB7, 2, "Entry Mode Set");
    readReg(0xBF, 6, "ILI9481, HX8357-B");
    readReg(0xC0, 9, "Panel Control");
    readReg(0xC8, 13, "GAMMA");
    readReg(0xCC, 2, "Panel Control");
    readReg(0xD0, 3, "Power Control");
    readReg(0xD2, 5, "NVM Read");
    readReg(0xD3, 4, "ILI9341, ILI9488");
    readReg(0xD4, 4, "Novatek ID");
    readReg(0xDA, 2, "RDID1");
    readReg(0xDB, 2, "RDID2");
    readReg(0xDC, 2, "RDID3");
    readReg(0xE0, 16, "GAMMA-P");
    readReg(0xE1, 16, "GAMMA-N");
    readReg(0xEF, 6, "ILI9327");
    readReg(0xF2, 12, "Adjust Control 2");
    readReg(0xF6, 4, "Interface Control");


    //gpio_set_level(GPIO_RESET, 1);
    //vTaskDelay(pdMS_TO_TICKS(1));
    //gpio_set_level(GPIO_RESET, 0);
    //vTaskDelay(pdMS_TO_TICKS(10));
    //gpio_set_level(GPIO_RESET, 1);
    //vTaskDelay(pdMS_TO_TICKS(120));
    gpio_set_level(GPIO_RD, 1);


    gpio_set_level(GPIO_RS, 0);

    gpio_set_level(GPIO_CS, 0);

    gpio_set_level(GPIO_WR, 0);
    bus_dir(GPIO_MODE_OUTPUT);
    bus_write(0x09);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(GPIO_WR, 1);
    bus_dir(GPIO_MODE_INPUT);

    gpio_set_level(GPIO_RS, 1);
    vTaskDelay(pdMS_TO_TICKS(10));

    for (size_t i = 0; i < 5; i++)
    {
        gpio_set_level(GPIO_RD, 0);
        vTaskDelay(pdMS_TO_TICKS(10));
        ESP_LOGI(TAG, "param %d, data 0x%02x", i, bus_read());
        gpio_set_level(GPIO_RD, 1);
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    gpio_set_level(GPIO_CS, 1); */
    gpio_set_level(GPIO_CS, 0);
    lcdWriteCommand(TFT_SLPOUT);       // SleepIn
    gpio_set_level(GPIO_CS, 1);

    vTaskDelay(pdMS_TO_TICKS(120));
    lcd_command_no_data(TFT_DISPOFF);  // display off
    //------------- display control setting -----------------------//
    lcd_command_no_data(TFT_INTER1);
    lcd_command_no_data(TFT_INTER2);
    lcd_command_1_data(TFT_MADCTL, TFT_MAD_MV | TFT_MAD_BGR);
    //  lcdWriteData(0x48);      // 原始方向：    Y=0 X=1 V=0 L=0     0x48
    //lcdWriteData(0x28);

    lcd_command_1_data(TFT_COLMOD, 0x55); // RGB and MCU interface set to 16 bits / pixel
    lcd_command_1_data(TFT_RGBCTL, 0x41);
    
    //lcd_command_1_data(TFT_TEARON, 0x00);
    //lcd_command_2_data(TFT_TEAR_SCAN, 0x00, 0x60);
    lcd_command_no_data(TFT_TEAROFF);

    //------end display control setting----//
    //------Power Control Registers Initial----//
    lcd_command_1_data(TFT_PWCTL7, 0x44); // default
    //lcd_command_2_data(0xa5, 0x42, 0x42);
    //lcd_command_2_data(0xaa, 0x88, 0x88);

    lcd_command_2_data(TFT_FRAMERATE, 0x00, 0x70); // frame rate
    //lcd_command_2_data(0xe3, 0x01, 0x10);
    //lcd_command_1_data(0xff, 0x61);
    //lcd_command_1_data(0xAC, 0x00);

    //lcd_command_1_data(0xAe, 0x2b);//20161020

    //lcd_command_1_data(0xAd, 0x33);
    //lcd_command_1_data(0xAf, 0x55);
    lcd_command_1_data(TFT_PWCTL2, 0x2a);
    lcd_command_1_data(TFT_PWCTL3, 0x25);
    lcd_command_1_data(TFT_PWCTL4, 0x15);
    lcd_command_1_data(TFT_PWCTL5, 0x25);
    //-----display window 240X320---------//
    lcd_command_4_data(TFT_CASET, 0x00, 0x00, 0x01, 0x3f);
    // 0x002B = 239
    lcd_command_4_data(TFT_PASET, 0x00, 0x00, 0x00, 0xef);      // 0x013F = 319
    if (0) {
        lcd_command_no_data(TFT_INVON); // Display Inversion On (for colors)
    } else {
        lcd_command_no_data(TFT_INVOFF); //  Display Inversion Off (for colors)
    }
    //    lcdWriteCommand(0x2c);
    //--------end display window --------------//
    //------------gamma setting------------------//
    lcd_command_6_data(TFT_GAMMA1, 0x02, 0x01, 0x00, 0x00, 0x02, 0x09);
    lcd_command_6_data(TFT_GAMMA2, 0x01, 0x02, 0x00, 0x11, 0x1c, 0x15);
    lcd_command_6_data(TFT_GAMMA3, 0x0a, 0x07, 0x29, 0x04, 0x04, 0x38);//v43n  39
    lcd_command_6_data(TFT_GAMMA4, 0x15, 0x0d, 0x55, 0x04, 0x03, 0x65);//v43p 66
    lcd_command_6_data(TFT_GAMMA5, 0x0f, 0x1d, 0x1e, 0x0a, 0x0d, 0x0f);
    lcd_command_6_data(TFT_GAMMA6, 0x05, 0x12, 0x11, 0x34, 0x34, 0x0f);
    //-------end gamma setting----//
    lcd_command_no_data(TFT_SLPOUT);       // SleepOut
    vTaskDelay(pdMS_TO_TICKS(120));
    lcd_command_no_data(TFT_DISPON);       // Display ON


    panel_set_address(0, 0, 319, 239);

    gpio_set_level(GPIO_CS, 0);
    gpio_set_level(GPIO_RS, 0);
    //gpio_set_level(GPIO_RD, 1);
    gpio_set_level(GPIO_WR, 1);
    bus_dir(GPIO_MODE_OUTPUT);
    bus_write(TFT_RAMWR);
    gpio_set_level(GPIO_WR, 0);
    esp_rom_delay_us(10);
    gpio_set_level(GPIO_WR, 1);


    gpio_set_level(GPIO_RS, 1);

    for (size_t t = 0; t < (320UL*240UL); t++)
    {
        bus_write(((uint16_t*)logo_rgb)[t]);

        gpio_set_level(GPIO_WR, 0);
        esp_rom_delay_us(10);
        gpio_set_level(GPIO_WR, 1);
    }

    gpio_set_level(GPIO_CS, 1);
#endif
}
