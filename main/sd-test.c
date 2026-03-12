#include <stdio.h>
#include "driver/sdspi_host.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

// task name
static const char *TAG = "sd-test";

// gpio
#define SD_CS 14
#define SCK 11
#define MOSI 10
#define MISO 12

#define EXAMPLE_MAX_CHAR_SIZE    64

#define MOUNT_POINT "/sdcard"

// write file : file path, file data
static esp_err_t write_file(const char *path, char *data)
{
    ESP_LOGI(TAG, "Opening file %s", path);     

    FILE *f = fopen(path, "w");     // open the file
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open file for writing");
        return ESP_FAIL;
    }

    fprintf(f, data);               // write formatted data to output stream
    
    fclose(f);                      // save and close the file stream 

    ESP_LOGI(TAG, "File written");

    return ESP_OK;
}

// read file : file path
static esp_err_t read_file(const char *path)
{
    ESP_LOGI(TAG, "Reading file %s", path);

    FILE *f = fopen(path, "r");     // open the file
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open file for reading");
        return ESP_FAIL;
    }

    char line[EXAMPLE_MAX_CHAR_SIZE];
    fgets(line, sizeof(line), f);
    fclose(f);                      // save and close the file stream 

    // strip newline
    char *pos = strchr(line, '\n');
    if (pos) {
        *pos = '\0';
    }
    ESP_LOGI(TAG, "Read from file: '%s'", line);

    return ESP_OK;
}

void app_main(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "starting app_main");
    // the SPI controller peripheral inside ESP32-S3 acts as an SPI Master.
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;
    ESP_LOGI(TAG, "host initialized");

    // init the master SPI
    const spi_bus_config_t bus_cfg = {
        .sclk_io_num = GPIO_NUM_11,
        .mosi_io_num = GPIO_NUM_10,
        .miso_io_num = GPIO_NUM_12,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(host.slot, &bus_cfg, SDSPI_DEFAULT_DMA));
    ESP_LOGI(TAG, "spi bus initialized");

    // init the SD SPI
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    // fix GPIO
    slot_config.gpio_cs = GPIO_NUM_14;
    slot_config.host_id = host.slot;
    ESP_LOGI(TAG, "SD Card device configured");

    sdspi_dev_handle_t dev_handle;
    ESP_ERROR_CHECK(sdspi_host_init_device(&slot_config, &dev_handle));
    ESP_LOGI(TAG, "SDSPI host initialized");

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
#ifdef CONFIG_EXAMPLE_FORMAT_IF_MOUNT_FAILED
        .format_if_mount_failed = true,
#else
        .format_if_mount_failed = false,
#endif // EXAMPLE_FORMAT_IF_MOUNT_FAILED
        .max_files = 5,
        .allocation_unit_size = 16 * 1024};

    // get data from SD card.
    ESP_LOGI(TAG, "Mounting filesystem");
    const char mount_point[] = MOUNT_POINT;
    sdmmc_card_t *card;

    ret = esp_vfs_fat_sdspi_mount(mount_point, &host, &slot_config, &mount_config, &card);

    if (ret != ESP_OK)
    {
        if (ret == ESP_FAIL)
        {
            ESP_LOGE(TAG, "Failed to mount filesystem. "
                          "If you want the card to be formatted, set the CONFIG_EXAMPLE_FORMAT_IF_MOUNT_FAILED menuconfig option.");
        }
        else
        {
            ESP_LOGE(TAG, "Failed to initialize the card (%s). "
                          "Make sure SD card lines have pull-up resistors in place.",
                     esp_err_to_name(ret));
#ifdef CONFIG_EXAMPLE_DEBUG_PIN_CONNECTIONS
            check_sd_card_pins(&config, pin_count);
#endif
        }
        return;
    }
    ESP_LOGI(TAG, "Filesystem mounted");

    // Card has been initialized, print its properties
    sdmmc_card_print_info(stdout, card);

    /*
    ----------------------
    WRITING TO A FILE TEST
    ----------------------
    */
   
    // First create a file.
    const char *file_hello = MOUNT_POINT"/hello.txt";
    char data[EXAMPLE_MAX_CHAR_SIZE];

    // print the specified string till a specified length in the specified format
    snprintf(data, EXAMPLE_MAX_CHAR_SIZE, "%s %s!\n", "Hello", card->cid.name);
    
    // write the file
    ret = write_file(file_hello, data);
    if (ret != ESP_OK) {
        return;
    }
}
