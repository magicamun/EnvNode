// EnvNode: see repository LICENSE.
#pragma once
#include <driver/adc.h>
#include <stdint.h>

namespace EnvNode {
#if defined(CONFIG_IDF_TARGET_ESP32)
// One controller owns the Classic ADC1 DMA resources (I2S0).
class AdcDmaControl {
public:
    AdcDmaControl() = default;
    AdcDmaControl(const AdcDmaControl&) = delete;
    AdcDmaControl& operator=(const AdcDmaControl&) = delete;

    esp_err_t start(uint8_t channel, uint32_t rate, uint32_t poolBytes,
                    adc_digi_output_format_t format) {
        auto err = release();
        if (err != ESP_OK) return err;

        adc_digi_init_config_t init{};
        init.max_store_buf_size = poolBytes;
        init.conv_num_each_intr = 256;
        init.adc1_chan_mask = 1U << channel;
        err = adc_digi_initialize(&init);
        if (err != ESP_OK) return err;
        initialized_ = true;

        adc_digi_pattern_config_t pattern{};
        pattern.atten = ADC_ATTEN_DB_12;
        pattern.channel = channel;
        pattern.unit = 0;
        pattern.bit_width = 12;
        adc_digi_configuration_t cfg{};
        cfg.conv_limit_en = true;
        cfg.conv_limit_num = 250;
        cfg.sample_freq_hz = rate;
        cfg.conv_mode = ADC_CONV_SINGLE_UNIT_1;
        cfg.format = format;
        cfg.pattern_num = 1;
        cfg.adc_pattern = &pattern;
        err = adc_digi_controller_configure(&cfg);
        if (err == ESP_OK) err = adc_digi_start();
        running_ = err == ESP_OK;
        return err;
    }

    // Preserve unfinished steps so a subsequent release or start can retry.
    esp_err_t release() {
        if (running_) {
            const auto err = adc_digi_stop();
            if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return err;
            running_ = false;
        }
        if (initialized_) {
            const auto err = adc_digi_deinitialize();
            if (err != ESP_OK) return err;
            initialized_ = false;
        }
        return ESP_OK;
    }

private:
    bool initialized_ = false;
    bool running_ = false;
};
#else
#error "No ADC DMA controller selected for this processor"
#endif
}
