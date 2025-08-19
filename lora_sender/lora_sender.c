
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include  "lora.h"
#include "lora_params.h"
#include "hardware/i2c.h"
#include "bmp280.h"
#include "aht20.h"

#define I2C_PORT i2c0
#define I2C_SDA 0                   
#define I2C_SCL 1 



/* Configurações dos parametros LoRa */
lora_params_t lora_config = {
    .frequency = 915000000,         // 915 MHz
    .spreading_factor = 7,          // SF7
    .bandwidth = LORA_BW_125,       // 125 kHz
    .coding_rate = LORA_CR_4_5,     // CR 4/5
    .preamble_length = 8,           // 8 símbolos
    .tx_power = 17,                 // 17 dBm
    .pa_boost = true,                // Usar PA_BOOST
    .implicit_header = false          // Cabeçalho implícito
};


int main()
{
    stdio_init_all();
    sleep_ms(3000);

    // Inicializacao do RFM95
    if(rfm95_init(&lora_config) < 0) return -1;

    sleep_ms(2000);

    // Inicializacao do I2C
    i2c_init(I2C_PORT, 400 * 1000);

    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);

    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    // Configuracao o sensor AHT20
    aht20_reset(I2C_PORT);
    aht20_init(I2C_PORT);

    // Configuracao o sensor BMP280
    struct bmp280_calib_param params;
    bmp280_init(I2C_PORT);
    bmp280_get_calib_params(I2C_PORT, &params);

    // Variáveis para armazenar os dados dos sensores
    int32_t raw_temp_bmp;   // Temperatura bruta do BMP280
    int32_t raw_pressure;   // Pressão bruta do BMP280
    AHT20_Data aht20_data;  // Dados do AHT20 (temperatura e umidade)

    payload_t sensor_data = {
        .from = SENDER_ADDRESS, // ID do dispositivo transmissor
        .to = RECEIVER_ADDRESS,   // ID do destinatário
        .temperature_bmp280 = 0.0,
        .humidity_aht20 = 0.0,
        .temperature_aht20 = 0.0,
        .pressure_bmp280 = 0.0
    };


    while (true) {

        /* ---------------- Leitura de sensores ----------------*/
        // Leitura do BMP280
        bmp280_read_raw(I2C_PORT, &raw_temp_bmp, &raw_pressure);
        sensor_data.temperature_bmp280 = bmp280_convert_temp(raw_temp_bmp, &params) / 100.0;
        sensor_data.pressure_bmp280 = bmp280_convert_pressure(raw_pressure, raw_temp_bmp, &params) / 1000.0;

        // Leitura do AHT20
        if (!aht20_read(I2C_PORT, &aht20_data)) {
            printf("Erro na leitura do AHT20!\n\n\n");
        }

        sensor_data.temperature_aht20 = aht20_data.temperature;
        sensor_data.humidity_aht20 = aht20_data.humidity;

        size_t data_size = sizeof(payload_t);
        uint8_t buffer[data_size];
        memcpy(buffer, &sensor_data, data_size);

        /* ---------------- Transmissão LoRa ----------------*/
        rfm95_transmit(&lora_config, buffer, data_size);
    
        sleep_ms(1000); // Aguarda 1 segundos antes da próxima leitura
    }
}
