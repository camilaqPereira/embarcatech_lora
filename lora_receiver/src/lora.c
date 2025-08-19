/**
 * @file
 * @brief Este arquivo contém a implementação da interface do módulo RFM95.
 *
 * Descrição: Este arquivo foi desenvolvido para gerenciar e executar as operações essenciais
 * relacionadas ao módulo RFM95, incluindo inicialização, transmissão de dados e finalização.
 */


#include "lora.h"


/* Pinos SPI */ 
#define RFM95_SPI_PORT spi0     // Porta SPI do RFM95
#define RFM95_CS_PIN 17         // Pino CS do RFM95
#define RFM95_SCK_PIN 18       // Pino SCK do RFM95
#define RFM95_MOSI_PIN 19      // Pino MOSI do RFM95
#define RFM95_MISO_PIN 16      // Pino MISO do RFM95
#define RFM95_RESET_PIN 20     // Pino RESET do RFM95
#define RFM95_DIO0 21          // Pino DIO0 do RFM95


/* ---------- Funcoes de acesso a registradores  --------------------- */


/**
 * @brief Escreve um valor em um registrador específico do dispositivo RFM95.
 *
 * Esta função envia um valor de 8 bits para o endereço de registrador especificado,
 * permitindo configurar ou modificar o comportamento do hardware RFM95.
 *
 * @param addr Endereço do registrador a ser escrito.
 * @param value Valor de 8 bits a ser escrito no registrador.
 */
static void _write_register(uint8_t addr, uint8_t value) {
    uint8_t buffer[2] = {addr | CONFIG_READ, value}; // Configura o comando de escrita
    
    gpio_put(RFM95_CS_PIN, 0); // Ativa o chip select
    spi_write_blocking(RFM95_SPI_PORT, buffer, sizeof(buffer)); // Envia o endereço no modo escrita e o valor a ser escrito
    gpio_put(RFM95_CS_PIN, 1); // Desativa o chip select
}


/**
 * @brief Lê um valor de um registrador específico do dispositivo RFM95.
 *
 * Esta função envia um comando para ler um valor de 8 bits do endereço de registrador especificado.
 *
 * @param addr Endereço do registrador a ser lido.
 * @param value Ponteiro para armazenar o valor lido do registrador.
 */
static void _read_register(uint8_t addr, uint8_t *value) {
    uint8_t buffer[2] = {addr & ~CONFIG_READ, 0x00}; // Configura o comando de leitura
    uint8_t received[2] = {0};

    gpio_put(RFM95_CS_PIN, 0); // Ativa o chip select
    spi_write_read_blocking(RFM95_SPI_PORT, buffer, received, sizeof(buffer)); // Envia o endereço no modo leitura e lê o valor
    gpio_put(RFM95_CS_PIN, 1); // Desativa o chip select

    *value = received[1]; // Retorna o valor lido
}


/* --------------------- Funções de configuração do RFM95 ------------ */


/**
 * @brief Configura a frequência de operação do RFM95.
 *
 * Esta função define a frequência de operação do módulo RFM95.
 *
 * @note: Deve ser chamada quando o módulo estiver no modo de espera (sleep).
 * @param frequency Frequência em Hz a ser configurada.
 */
void set_frequency(uint32_t frequency) {
    uint64_t frf = ((uint64_t) frequency << 19) / OSC_FREQUENCY; // Calcula o valor do FRF: frf = (frequency * 2^19) / F_XOSC

    _write_register(REG_FR_MSB, (frf >> 16) & 0xFF); // RegFrfMsb
    _write_register(REG_FR_MID, (frf >> 8) & 0xFF); // RegFrfMid
    _write_register(REG_FR_LSB, (frf & 0xFF)); // RegFrfLsb
}

 /**
 * @brief Configura o fator de espalhamento do RFM95.
 *
 * Esta função define o fator de espalhamento (SF) do módulo RFM95.
 *
 * @note: Deve ser chamada quando o módulo estiver no modo de espera (sleep).
 * @param sf Fator de espalhamento a ser configurado (6 a 12).
 */

void set_spreading_factor(uint8_t sf) {
    // Verificando limites do SF
    if (sf < 6) sf = 6;
    if (sf > 12) sf = 12;

    uint8_t modem_config2;
    _read_register(REG_MODEM_CONFIG2, &modem_config2); // RegModemConfig2

    modem_config2 = (modem_config2 & 0x0F) | ((sf << 4) & 0xF0); // Atualiza o valor do SF

    _write_register(REG_MODEM_CONFIG2, modem_config2);
}


/**
 * @brief Configura a largura de banda do RFM95.
 *
 * Esta função define a largura de banda (BW) do módulo RFM95.
 *
 * @note: Deve ser chamada quando o módulo estiver no modo de espera (sleep).
 * @param bw Largura de banda a ser configurada (lora_bandwidth_t).
 */
void set_bandwidth(lora_bandwidth_t bw) {
    uint8_t modem_config1;
    _read_register(REG_MODEM_CONFIG1, &modem_config1); // RegModemConfig1

    modem_config1 = (modem_config1 & 0x0F) | ((bw << 4) & 0xF0); // Atualiza o valor da largura de banda

    _write_register(REG_MODEM_CONFIG1, modem_config1);
}


/**
 * @brief Configura a proteção contra sobrecorrente (OCP) do RFM95.
 *
 * Esta função define o limite de corrente para a proteção contra sobrecorrente (OCP) do módulo RFM95.
 *
 * @note: Deve ser chamada quando o módulo estiver no modo de espera (sleep).
 * @param mA Limite de corrente em mA (45 a 240 mA).
 */

static void _set_ocp(uint8_t mA) {
    uint8_t ocp_trim;

    if(mA <= 120) {
        ocp_trim = (mA - 45) / 5;
    } else if(mA <= 240) {
        ocp_trim = (mA + 30) / 10;
    } else {
        ocp_trim = 27; // Limite máximo
    }

    _write_register(REG_OCP, 0x20 | (ocp_trim & 0x1F)); // RegOcp
}


/**
 * @brief Configura o cabeçalho implícito do RFM95.
 *
 * Esta função define se o cabeçalho do pacote será implícito ou explícito.
 *
 * @note: Deve ser chamada quando o módulo estiver no modo de espera (sleep).
 * @param implicit Indica se deve usar cabeçalho implícito (true) ou explícito (false).
 */
static void _set_implicit_header(bool implicit) {
    // Configurando o cabeçalho (implícito ou explícito)
    uint8_t modem_config1;
    _read_register(REG_MODEM_CONFIG1, &modem_config1); // RegModemConfig1

    modem_config1 = implicit ? (modem_config1 | 0x01) : (modem_config1 & ~0x01);
    _write_register(REG_MODEM_CONFIG1, modem_config1); // RegModemConfig1
}

/**
 * @brief Configura a potência de transmissão do RFM95.
 *
 * Esta função define a potência de transmissão do módulo RFM95, podendo usar PA_BOOST ou RFO.
 *
 * @note: Deve ser chamada quando o módulo estiver no modo de espera (sleep).
 * @param pa_boost Indica se deve usar PA_BOOST (true) ou RFO (false).
 * @param power Potência de transmissão em dBm.
 */
void set_tx_power(bool pa_boost, uint8_t power) {
    // WARNING: MaxPower set to 7 (Pmax = 15 dBm)
    uint8_t max_power = 0x70;
    uint8_t pa_dac, ocp_current;

    if(pa_boost) {
        // Verificando limites de potência
        if(power < 2) power = 2;
        if(power > 20) power = 20;

        if (power > 17) {
            pa_dac = 0x87;
            ocp_current = 140;
            power -= 5;
        } else {
            pa_dac = 0x84;
            ocp_current = 100;
            power -= 2;
        }

        // Configurando o DAC para alta potência
        _write_register(REG_PA_DAC, pa_dac); // RegPaDac
        _set_ocp(ocp_current); // Configura OCP

        _write_register(REG_PA_CONFIG, 0x80 | power); // RegPaConfig
    
    } else {
        if(power > 15) power = 15;
        _write_register(REG_PA_CONFIG, (max_power | power)); // RegPaConfig
    }
}


/**
 * @brief Inicializa o módulo RFM95 com os parâmetros fornecidos.
 *
 * Esta função configura o módulo RFM95 com os parâmetros especificados na estrutura lora_params_t.
 * Realiza a inicialização dos pinos GPIO, SPI e configura os registradores do RFM95.
 *
 * @param params Ponteiro para a estrutura lora_params_t contendo os parâmetros de configuração.
 * @return 0 em caso de sucesso, -1 se o módulo não for encontrado.
 */
int rfm95_init(lora_params_t *params) {

    /* Inicializa o GPIO do reset e reseta o módulo */
    gpio_init(RFM95_RESET_PIN);
    gpio_set_dir(RFM95_RESET_PIN, GPIO_OUT);
    gpio_put(RFM95_RESET_PIN, 0); // Reseta o módulo
    sleep_ms(10); // Aguarda 10ms
    gpio_put(RFM95_RESET_PIN, 1); // Mantem o módulo fora do reset
    sleep_ms(10); // Aguarda 10ms para o módulo estabilizar

    // Configura os pinos SPI
    spi_init(RFM95_SPI_PORT, 5 * 1000); // 5 kHz (#TODO: verificar)

    gpio_set_function(RFM95_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(RFM95_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_set_function(RFM95_MISO_PIN, GPIO_FUNC_SPI);

    bi_decl(bi_3pins_with_func(RFM95_MISO_PIN, RFM95_MOSI_PIN, RFM95_SCK_PIN, GPIO_FUNC_SPI));

    // Inicializa o GPIO do chip select
    gpio_init(RFM95_CS_PIN);
    gpio_set_dir(RFM95_CS_PIN, GPIO_OUT);
    gpio_put(RFM95_CS_PIN, 1); // Desativa o chip select

    bi_decl(bi_1pin_with_name(RFM95_CS_PIN, "RFM95 CS"));

    /* Verifica versao do modulo */
    uint8_t version;
    _read_register(REG_VERSION, &version); // RegVersion

    if (version != 0x12) {
        printf("RFM95 not found! Version: 0x%02X\n", version);
        return -1;
    }


    // Configura o modo sleep
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_SLEEP); // RegOpMode
    sleep_ms(10);

    // Configura frequencia
    set_frequency(params->frequency);

    // Configura potencia de transmissao
    set_tx_power(true, params->tx_power);

    // Configura modem LoRa
    uint8_t modem_config1 = (params->bandwidth << 4) | (params->coding_rate << 1) | (params->implicit_header ? 0x01 : 0x00); // BW, CR e implicit header
    _write_register(REG_MODEM_CONFIG1, modem_config1); // RegModemConfig1
    
    //TODO: adicionar suporte para configuracao de CRC, modo e rx timeout
    set_spreading_factor(params->spreading_factor); // SF, CRC off, modo normal, rx timeout = 0

    // Configura os registradores base tx e rx do FIFO
    _write_register(REG_FIFO_TX_BASE_ADDR, 0x00); // RegFifoTxBaseAddr
    _write_register(REG_FIFO_RX_BASE_ADDR, 0x00); // RegFifoRxBaseAddr

    // set LNA boost
    uint8_t lna;
    _read_register(REG_LNA, &lna);
    _write_register(REG_LNA, lna | 0x03);

    // set auto AGC
    _write_register(REG_MODEM_CONFIG3, 0x04);

    // Configura o modo de operacao para standby
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_STDBY); // RegOpMode
    sleep_ms(10);

    return 0;
}



/* ------------- FUNCOES DE TRANSMISSAO DE DADOS --------------------- */
/**
 * @brief Transmite dados usando o módulo RFM95.
 *
 * Esta função configura o módulo RFM95 para transmissão de dados (sem interrupção) com os parâmetros especificados.
 * Realiza a configuração do modo de operação, preâmbulo, comprimento do payload e inicia a transmissão.
 *
 * @param params Ponteiro para a estrutura lora_params_t contendo os parâmetros de configuração.
 * @param data Ponteiro para os dados a serem transmitidos.
 * @param length Comprimento dos dados a serem transmitidos.
 * @return 0 em caso de sucesso, -1 se ocorrer algum erro.
 */
int rfm95_transmit(lora_params_t *params, uint8_t *data, uint8_t length) {
    // Verificando o comprimento do payload
    if (length > MAX_PKT_LENGTH || length == 0) return -1;


    // Verificando se alguma transmissao esta em andamento
    uint8_t current_mode;
    _read_register(REG_OP_MODE, &current_mode); // RegOpMode
    
    if((current_mode & 0x07) == LORA_MODE_TX) return -1;

    // Configurando o modo de operacao para standby
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_STDBY); // RegOpMode
    sleep_ms(10);

    _set_implicit_header(params->implicit_header); // Configura o cabeçalho implícito
    
    // Configurando CRC
    uint8_t modem_config2;
    _read_register(REG_MODEM_CONFIG2, &modem_config2); // RegModemConfig2
    modem_config2 = (modem_config2 & 0xFB) | (params->implicit_header ? 0x04 : 0x00); // Configura CRC off (0x04) ou on (0x00)
    _write_register(REG_MODEM_CONFIG2, modem_config2); // RegModemConfig2

    // Configurando o comprimento do payload
    _write_register(REG_PAYLOAD_LENGTH, length); // RegPayloadLength

    // Configurando o preâmbulo
    _write_register(REG_PREAMBLE_MSB, ((uint8_t)(params->preamble_length >> 8) & 0xFF)); // RegPreambleMsb
    _write_register(REG_PREAMBLE_LSB, ((uint8_t)params->preamble_length & 0xFF)); // RegPreambleLsb



    _write_register(REG_FIFO_TX_BASE_ADDR, 0X00); // RegFifoTxBaseAddr
    // Configura o endereço base do FIFO para transmissao
    _write_register(REG_FIFO_ADDR_PTR, 0x00); // RegFifoAddrPtr


    // Escreve os dados no FIFO
    uint8_t i;
    for(i = 0; i < length; i++) {
        _write_register(REG_FIFO, data[i]); // RegFifo
    }

    // Inicia a transmissao
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_TX); // RegOpMode

    // Aguarda o fim da transmissao
    uint8_t irq_flags;
    
    do {
        _read_register(REG_IRQ_FLAGS, &irq_flags); // RegIrqFlags
    } while((irq_flags & IRQ_MASK_TX_DONE) == 0); // Aguarda o fim da transmissão (bit TX_DONE)

    // Limpa a flag de transmissao
    _write_register(REG_IRQ_FLAGS, IRQ_MASK_TX_DONE); // RegIrqFlags

    // Configura o modo de operacao para standby
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_STDBY); // RegOpMode
}


/**
 * @brief Recebe dados usando o módulo RFM95.
 *
 * Esta função configura o módulo RFM95 para receber dados com os parâmetros especificados.
 * Realiza a configuração do modo de operação, preâmbulo, comprimento do payload e aguarda a recepção de dados (polling).
 *
 * @param params Ponteiro para a estrutura lora_params_t contendo os parâmetros de configuração.
 * @param size Comprimento máximo dos dados a serem recebidos.
 * @param buffer Buffer onde os dados recebidos serão armazenados.
 * @return Comprimento dos dados recebidos em caso de sucesso, -1 se ocorrer algum erro ou -2 se houver erro de CRC.
 */

int rfm95_receive(lora_params_t *params, uint8_t size, uint8_t *buffer, uint16_t timeout_ms) {
    // Verificando o comprimento do payload
    if (size > MAX_PKT_LENGTH || size == 0) return -1;

    // Configura o modo de operacao para standby
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_STDBY); // RegOpMode
    sleep_ms(10);
    
    // Configura o endereço base de recepção
    _write_register(REG_FIFO_RX_BASE_ADDR, 0x00);

    // Limpa a flag de recepção
    _write_register(REG_IRQ_FLAGS, 0xFF); // Limpa todas as flags de interrupção
    
    _set_implicit_header(params->implicit_header); // Configura o cabeçalho implícito
    

    // Configura o comprimento do payload
    _write_register(REG_PAYLOAD_LENGTH, size); // RegPayloadLength

    // Configura o modo de recepção contínua
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_RXCONTINUOUS); // RegOpMode

    // Aguarda a recepção de dados
    uint8_t irq_flags;
    uint32_t start_time = us_to_ms(get_absolute_time());

    do {
        _read_register(REG_IRQ_FLAGS, &irq_flags); // RegIrqFlags
    } while(((irq_flags & IRQ_MASK_RX_DONE) == 0) && us_to_ms(get_absolute_time()) - start_time < timeout_ms); // Aguarda a recepção (bit RX_DONE) ou timeout

    // Verifica se houve timeout ou erro de CRC
    if (((irq_flags & IRQ_MASK_RX_DONE) == 0) || (irq_flags & IRQ_MASK_PAYLOAD_CRC_ERROR)) {
        _write_register(REG_IRQ_FLAGS, IRQ_MASK_RX_DONE | IRQ_MASK_PAYLOAD_CRC_ERROR); // Limpa a flag de recepção
        _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_STDBY); // RegOpMode
        sleep_ms(10);
        return -1; // Retorna -1 se ocorrer timeout ou erro de CRC
    }

    uint8_t pkg_length;
    _read_register((params->implicit_header ? REG_PAYLOAD_LENGTH : REG_RX_NB_BYTES), &pkg_length); // RegPayloadLength ou RegRxNbBytes

    // Obtém o endereço de início do pacote recebido e o configura
    uint8_t current_rx_addr;
    _read_register(REG_FIFO_RX_CURRENT_ADDR, &current_rx_addr);
    _write_register(REG_FIFO_ADDR_PTR, current_rx_addr);

    // Lê os dados do FIFO
    for (uint8_t i = 0; i < pkg_length; i++) {
        _read_register(REG_FIFO, &buffer[i]); // RegFifo
    }

    // Limpa a flag de transmissão
    _write_register(REG_IRQ_FLAGS, IRQ_MASK_RX_DONE); // RegIrqFlags

    // Configura o modo de operacao para standby
    _write_register(REG_OP_MODE, LORA_MODE | LORA_MODE_STDBY); // RegOpMode
    sleep_ms(10);

    return pkg_length; // Retorna o comprimento do pacote recebido
}