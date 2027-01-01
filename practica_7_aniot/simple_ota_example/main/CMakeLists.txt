idf_build_get_property(project_dir PROJECT_DIR)

idf_component_register(
    SRCS "simple_ota_example.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_http_client app_update esp_https_ota
                  esp_netif mbedtls nvs_flash esp_wifi esp_psram
                  esp_driver_gpio esp_driver_tsens
    EMBED_TXTFILES "${project_dir}/main/certs/ca_cert.pem"
)