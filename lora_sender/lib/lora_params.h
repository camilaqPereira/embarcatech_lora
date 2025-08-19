#ifndef UTILS_H
#define UTILS_H

#define SENDER_ADDRESS 0x01
#define RECEIVER_ADDRESS 0x02


/**
 * Estrutura de dados do payload a ser enviado via LoRa.
 *
 * Esta estrutura define o formato do payload que será transmitido,
 * incluindo os campos de temperatura, umidade e pressão.
 */
typedef struct {
    uint8_t from;               // ID do dispositivo transmissor
    uint8_t to;                 // ID do receptor
    float temperature_bmp280;  // Temperatura do BMP280
    float humidity_aht20;      // Umidade do AHT20
    float temperature_aht20;   // Temperatura do AHT20
    float pressure_bmp280;     // Pressão do BMP280
} payload_t;


#endif // UTILS_H