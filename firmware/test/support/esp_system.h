// EnvNode: see repository LICENSE.
#pragma once

// Native stand-in for the reset reasons used in platform tests.
enum esp_reset_reason_t {
    ESP_RST_UNKNOWN,
    ESP_RST_POWERON,
    ESP_RST_SW,
    ESP_RST_WDT,
    ESP_RST_BROWNOUT
};

esp_reset_reason_t esp_reset_reason();
