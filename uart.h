#ifndef UART_H
#define UART_H

#define OVERSAMPLE 16
#include<stdint.h>

typedef enum 
{
    UART_OK,
    UART_ERR_START,    // first bit wasn't 0
    UART_ERR_FRAMING,   // a stop bit wasn't 1
    UART_ERR_PARITY
} uart_status_t;


typedef enum 
{
    PARITY_NONE,
    PARITY_EVEN,
    PARITY_ODD
} parity_t;


typedef struct 
{
    uint8_t  data_bits;
    parity_t parity;
    uint8_t  stop_bits;
} uart_config_t;

int uart_build_frame(const uart_config_t *cfg, uint8_t data, uint8_t *bits);
uart_status_t uart_decode_frame(const uart_config_t *cfg, const uint8_t *bits, uint8_t *data);
uint8_t uart_parity_bit(const uart_config_t *cfg, uint8_t data);
uart_status_t uart_check_parity(const uart_config_t *cfg, uint8_t value,int parity_bit);
int uart_modulate(const uint8_t *bits, int nbits, uint8_t *samples);
uart_status_t uart_receive_samples(const uart_config_t *cfg, const uint8_t *samples, int nsamples, uint8_t *data);
void uart_print_waveform(const uart_config_t *cfg, const uint8_t *samples, int nsamples);

#endif
