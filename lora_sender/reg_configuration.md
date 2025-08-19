### Configuração dos registradores

1. RegOpMode
    - valor: 0b10000000
    - descrição: modo LoRa, acesso aos registradores Lora page, modo de alta frequência, modo sleep;

2. RegFr: configurado para 915MHz
    - valor: 14991360 = 0xE4C000

3. RegPaConfig: 17dBm
    - valor: 0b11111111 = 0xFF
    - descrição: PA_BOOST, MAXPOWER=7, Pout=17-(15-0b111)=17dBm

4. RegModemConfig1: 
    - valor: 0b01110011
    - descrição: 125khz, coding rate 4/5, implicit header on

5. RegModemConfig2:
    - value: 0b01110000
    - descrição: SF=7, normal mode/single packet, CRC off on Rx

6. RegPreamble:
    - value: 0x0008

7. RegPayloadLength: 10 bytes
    - value: 0x0A



