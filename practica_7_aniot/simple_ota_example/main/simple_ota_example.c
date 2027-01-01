/*
 * ESP32-C3 - HTTPS OTA
 * Sensor de temperatura, boton, self-test y rollback.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_app_desc.h"
#include "esp_netif.h"
#include "esp_partition.h"
#include "esp_wifi.h"
#include "esp_err.h"

#include "driver/gpio.h"
#include "driver/temperature_sensor.h"

#include "protocol_examples_common.h"

#include "nvs.h"
#include "nvs_flash.h"

/* CONFIGURACION */

#define BUTTON_GPIO GPIO_NUM_9
#define TEMP_READ_INTERVAL_MS 5000
#define BUTTON_POLL_INTERVAL_MS 50

#define SELF_TEST_MIN_TEMP -10.0
#define SELF_TEST_MAX_TEMP 80.0

static const char *TAG = "simple_ota_example";

extern const uint8_t server_cert_pem_start[]
    asm("_binary_ca_cert_pem_start");

static temperature_sensor_handle_t temp_sensor = NULL;

static volatile bool ota_in_progress = false;


/* SENSOR DE TEMPERATURA */

static esp_err_t init_temperature_sensor(void)
{
    temperature_sensor_config_t temp_config =
        TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);

    esp_err_t ret = temperature_sensor_install(
        &temp_config,
        &temp_sensor
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error instalando sensor: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ret = temperature_sensor_enable(temp_sensor);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error activando sensor: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Sensor de temperatura inicializado");

    return ESP_OK;
}


static esp_err_t read_temperature(float *temperature)
{
    if (temp_sensor == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    return temperature_sensor_get_celsius(
        temp_sensor,
        temperature
    );
}


/* SELF-TEST */

static bool self_test(void)
{
    ESP_LOGI(TAG, "Iniciando SELF-TEST");

    float temperature;

    for (int i = 0; i < 3; i++) {

        esp_err_t ret = read_temperature(&temperature);

        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Error leyendo sensor");
            return false;
        }

        ESP_LOGI(TAG, "SELF-TEST lectura %d: %.2f C",
                 i + 1, temperature);

        if (temperature < SELF_TEST_MIN_TEMP ||
            temperature > SELF_TEST_MAX_TEMP) {

            ESP_LOGE(TAG, "Temperatura fuera de rango");
            return false;
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }

    ESP_LOGI(TAG, "SELF-TEST CORRECTO");

    return true;
}


/* COMPROBACION DE ROLLBACK */

static void check_rollback_status(void)
{
    const esp_partition_t *running_partition =
        esp_ota_get_running_partition();

    esp_ota_img_states_t ota_state;

    esp_err_t ret = esp_ota_get_state_partition(
        running_partition,
        &ota_state
    );

    if (ret != ESP_OK) {
        ESP_LOGI(TAG, "No hay estado OTA pendiente");
        return;
    }

    if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {

        ESP_LOGW(TAG, "Firmware pendiente de verificacion");

        if (self_test()) {

            ESP_LOGI(TAG, "Self-test correcto. Validando firmware");

            ret = esp_ota_mark_app_valid_cancel_rollback();

            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "Firmware VALIDADO correctamente");
            } else {
                ESP_LOGE(TAG, "Error validando firmware: %s",
                         esp_err_to_name(ret));
            }

        } else {

            ESP_LOGE(TAG, "Self-test fallido. Ejecutando rollback");

            esp_ota_mark_app_invalid_rollback_and_reboot();
        }

    } else {

        ESP_LOGI(TAG, "Firmware actual ya verificado");
    }
}


/* CONFIGURACION DEL BOTON */

static void init_button(void)
{
    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&button_config));

    ESP_LOGI(TAG, "Boton configurado en GPIO %d", BUTTON_GPIO);
}


/* HTTP EVENT HANDLER */

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {

    case HTTP_EVENT_ERROR:
        ESP_LOGD(TAG, "HTTP_EVENT_ERROR");
        break;

    case HTTP_EVENT_ON_CONNECTED:
        ESP_LOGD(TAG, "HTTP conectado");
        break;

    case HTTP_EVENT_ON_HEADER:
        ESP_LOGD(TAG, "HTTP header: %s = %s",
                 evt->header_key, evt->header_value);
        break;

    case HTTP_EVENT_ON_DATA:
        ESP_LOGD(TAG, "HTTP datos recibidos: %d",
                 evt->data_len);
        break;

    case HTTP_EVENT_ON_FINISH:
        ESP_LOGD(TAG, "HTTP finalizado");
        break;

    case HTTP_EVENT_DISCONNECTED:
        ESP_LOGD(TAG, "HTTP desconectado");
        break;

    default:
        break;
    }

    return ESP_OK;
}


/* TAREA OTA */

static void simple_ota_example_task(void *pvParameter)
{
    ESP_LOGI(TAG, "Iniciando actualizacion OTA");

    esp_http_client_config_t config = {
        .url = CONFIG_EXAMPLE_FIRMWARE_UPGRADE_URL,
        .cert_pem = (char *)server_cert_pem_start,
        .event_handler = http_event_handler,
        .keep_alive_enable = true,
    };

    esp_https_ota_config_t ota_config = {
        .http_config = &config,
    };

    esp_https_ota_handle_t ota_handle = NULL;

    ESP_LOGI(TAG, "Comprobando firmware en: %s", config.url);

    esp_err_t ret = esp_https_ota_begin(
        &ota_config,
        &ota_handle
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error iniciando OTA: %s",
                 esp_err_to_name(ret));

        ota_in_progress = false;
        vTaskDelete(NULL);
        return;
    }

    /* Leer descripcion del firmware */

    esp_app_desc_t new_app_info;

    ret = esp_https_ota_get_img_desc(
        ota_handle,
        &new_app_info
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "No se pudo leer firmware");

        esp_https_ota_abort(ota_handle);

        ota_in_progress = false;
        vTaskDelete(NULL);
        return;
    }

    const esp_app_desc_t *running_app_info =
        esp_app_get_description();

    ESP_LOGI(TAG, "Firmware actual: %s",
             running_app_info->version);

    ESP_LOGI(TAG, "Firmware servidor: %s",
             new_app_info.version);

    /* Comparar versiones numericas */

    int current_version = atoi(running_app_info->version);
    int new_version = atoi(new_app_info.version);

    if (new_version <= current_version) {

        ESP_LOGW(TAG, "No hay una version superior");

        esp_https_ota_abort(ota_handle);

        ota_in_progress = false;
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Nueva version detectada. Descargando...");

    /* Descargar firmware */

    while (1) {

        ret = esp_https_ota_perform(ota_handle);

        if (ret != ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
            break;
        }
    }

    if (ret == ESP_OK &&
        esp_https_ota_is_complete_data_received(ota_handle)) {

        ret = esp_https_ota_finish(ota_handle);

        if (ret == ESP_OK) {

            ESP_LOGI(TAG, "OTA completada correctamente");

            ESP_LOGI(TAG, "Reiniciando ESP32-C3");

            esp_restart();

        } else {

            ESP_LOGE(TAG, "Error finalizando OTA: %s",
                     esp_err_to_name(ret));
        }

    } else {

        ESP_LOGE(TAG, "Descarga OTA fallida o incompleta");

        esp_https_ota_abort(ota_handle);
    }

    ota_in_progress = false;

    vTaskDelete(NULL);
}


/* APLICACION PRINCIPAL */

void app_main(void)
{
    ESP_LOGI(TAG, "Iniciando aplicacion OTA");

    /* Inicializar NVS */

    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {

        ESP_ERROR_CHECK(nvs_flash_erase());

        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    /* Inicializar sensor */

    ESP_ERROR_CHECK(init_temperature_sensor());

    /* Comprobar si hay firmware pendiente */

    check_rollback_status();

    /* Inicializar boton */

    init_button();

    /* Inicializar red */

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    /* Conectar Wi-Fi */

    ESP_LOGI(TAG, "Conectando a Wi-Fi");

    ESP_ERROR_CHECK(example_connect());

    esp_wifi_set_ps(WIFI_PS_NONE);

    ESP_LOGI(TAG, "Wi-Fi conectado correctamente");

    /* Variables de control */

    int previous_button_state = 1;

    TickType_t last_temperature_read = xTaskGetTickCount();

    /* Bucle principal */

    while (1) {

        /* Lectura periodica de temperatura */

        if ((xTaskGetTickCount() - last_temperature_read) >=
            pdMS_TO_TICKS(TEMP_READ_INTERVAL_MS)) {

            float temperature;

            ret = read_temperature(&temperature);

            if (ret == ESP_OK) {

                ESP_LOGI(TAG,
                         "Temperatura del chip: %.2f C",
                         temperature);

            } else {

                ESP_LOGE(TAG, "Error leyendo temperatura");
            }

            last_temperature_read = xTaskGetTickCount();
        }

        /* Comprobar pulsador */

        int button_state = gpio_get_level(BUTTON_GPIO);

        if (button_state == 0 &&
            previous_button_state != 0) {

            vTaskDelay(pdMS_TO_TICKS(50));

            button_state = gpio_get_level(BUTTON_GPIO);

            if (button_state == 0 && !ota_in_progress) {

                ESP_LOGI(TAG,
                         "Boton pulsado. Iniciando OTA");

                ota_in_progress = true;

                BaseType_t task_result = xTaskCreate(
                    simple_ota_example_task,
                    "ota_task",
                    8192,
                    NULL,
                    5,
                    NULL
                );

                if (task_result != pdPASS) {

                    ESP_LOGE(TAG,
                             "No se pudo crear tarea OTA");

                    ota_in_progress = false;
                }
            }
        }

        previous_button_state = button_state;

        vTaskDelay(pdMS_TO_TICKS(BUTTON_POLL_INTERVAL_MS));
    }
}
