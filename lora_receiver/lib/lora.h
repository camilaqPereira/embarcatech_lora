#ifndef LORA_H
#define LORA_H

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/timer.h"
#include "pico/binary_info.h"

/* Registradores do modo LoRa*/

#define REG_VERSION 0x42

// Common settings
#define REG_FIFO 0x00
#define REG_OP_MODE 0x01
#define REG_FR_MSB 0x06
#define REG_FR_MID 0x07
#define REG_FR_LSB 0x08

// RF blocks
#define REG_PA_CONFIG 0x09
#define REG_PA_RAMP 0x0A
#define REG_OCP 0x0B
#define REG_LNA 0x0C

// LoRa page
#define REG_FIFO_ADDR_PTR 0x0D
#define REG_FIFO_TX_BASE_ADDR 0x0E
#define REG_FIFO_RX_BASE_ADDR 0x0F
#define REG_FIFO_RX_CURRENT_ADDR 0x10
#define REG_IRQ_FLAGS_MASK 0x11
#define REG_IRQ_FLAGS 0x12
#define REG_RX_NB_BYTES 0x13
#define REG_RX_HEADER_CNT_VALUE_MSB 0x14
#define REG_RX_HEADER_CNT_VALUE_LSB 0x15
#define REG_RX_PACKET_CNT_VALUE_MSB 0x16
#define REG_RX_PACKET_CNT_VALUE_LSB 0x17
#define REG_MODEM_STAT 0x18
#define REG_PKT_SNR_VALUE 0x19
#define REG_PKT_RSSI_VALUE 0x1A
#define REG_RSSI_VALUE 0x1B
#define REG_HOP_CHANNEL 0x1C
#define REG_MODEM_CONFIG1 0x1D
#define REG_MODEM_CONFIG2 0x1E
#define REG_SYMB_TIMEOUT_LSB 0x1F
#define REG_PREAMBLE_MSB 0x20
#define REG_PREAMBLE_LSB 0x21
#define REG_PAYLOAD_LENGTH 0x22
#define REG_MAX_PAYLOAD_LENGTH 0x23
#define REG_HOP_PERIOD 0x24
#define REG_FIFO_RX_BYTE_ADDR 0x25
#define REG_MODEM_CONFIG3 0x26
#define REG_DIO_MAPPING_1 0x40

#define REG_PA_DAC 0x4D
/* Modos de operacao LoRa*/
#define LORA_MODE_SLEEP 0x00
#define LORA_MODE_STDBY 0x01
#define LORA_MODE_TX 0x03
#define LORA_MODE_RXCONTINUOUS 0x05
#define LORA_MODE_RXSINGLE 0x06
#define LORA_MODE_CAD 0x07

#define OSC_FREQUENCY 32000000 // Frequência do oscilador em Hz
#define MAX_PKT_LENGTH 255   // Comprimento máximo do payload
#define LORA_MODE 0x80
#define CONFIG_READ 0x80
#define IRQ_MASK_TX_DONE 0x08
#define IRQ_MASK_RX_DONE 0x40
#define IRQ_MASK_PAYLOAD_CRC_ERROR 0x20



/* Struct */

/**
 * Enumeração das larguras de banda (BW) suportadas pelo RFM95.
 *
 * As larguras de banda são definidas em kHz e devem ser compatíveis com o fator de espalhamento (SF).
 */

typedef enum {
    LORA_BW_7_8 = 0,    //7.8 kHz
    LORA_BW_10_4,       //10.4 kHz
    LORA_BW_15_6,       //15.6 kHz
    LORA_BW_20_8,       //20.8 kHz
    LORA_BW_31_25,      //31.25 kHz
    LORA_BW_41_7,       //41.7 kHz
    LORA_BW_62_5,       //62.5 kHz
    LORA_BW_125,        //125 kHz
    LORA_BW_250,       //250 kHz
    LORA_BW_500       //500 kHz
} lora_bandwidth_t;


/**
 * Enumeração dos fatores de espalhamento (SF) suportados pelo RFM95.
 */

typedef enum {
    LORA_CR_4_5 = 1, // 4/5
    LORA_CR_4_6,     // 4/6
    LORA_CR_4_7,     // 4/7
    LORA_CR_4_8      // 4/8
} lora_coding_rate_t;


/**
 * Estrutura de parâmetros de configuração do LoRa.
 *
 * Esta estrutura contém os parâmetros necessários para configurar o módulo LoRa RFM95.
 */
typedef struct {
    uint8_t spreading_factor;          // Fator de espalhamento (SF)
    lora_bandwidth_t bandwidth;        // Largura de banda (BW) em kHz
    lora_coding_rate_t coding_rate;    // Taxa de codificação (CR)
    uint16_t preamble_length;          // Comprimento do preâmbulo (simbolos)
    uint32_t frequency;                // Frequência de operação (Hz)
    uint8_t tx_power;                  // Potência de transmissão (dBm)
    bool pa_boost;                     // Usar PA_BOOST ou RFO
    bool implicit_header;              // Usar cabeçalho implícito (true) ou explícito (false)
} lora_params_t;



/* Prototipo de funcoes */

// Funções privadas (static)
static void _write_register(uint8_t addr, uint8_t value);
static void _read_register(uint8_t addr, uint8_t *data);
static void _set_ocp(uint8_t mA);
static void _set_implicit_header(bool implicit);

// Funcoes de configuracao do modulo LoRa
void set_frequency(uint32_t frequency);
void set_spreading_factor(uint8_t sf);
void set_bandwidth(lora_bandwidth_t bw);
void set_tx_power(bool pa_boost, uint8_t power);
int rfm95_init(lora_params_t *params);

// Funcoes de transmissao e recepcao de dados
int rfm95_transmit(lora_params_t *params, uint8_t *data, uint8_t length);
int rfm95_receive(lora_params_t *params, uint8_t size, uint8_t *buffer, uint16_t timeout_ms);


#endif // LORA_H