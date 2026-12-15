#include "uart.h"
#include<stdio.h>
#define WAVE_STEP 2

 int uart_build_frame(const uart_config_t *cfg, uint8_t data, uint8_t *bits)
 {
    int n=0;//to track bits in n
    bits[n]=0;//start bit=0
    n++;

    uint8_t parity = uart_parity_bit(cfg, data);

    for(int i=0;i<cfg->data_bits;i++)
    {
        bits[n++]=data & 1;
        data=data>>1;
    }

    if (cfg->parity != PARITY_NONE) 
        bits[n++] = parity;

    for(int i=0;i<cfg->stop_bits;i++)
    {
        bits[n++]=1;
    }
    return n;
 }

 uart_status_t uart_decode_frame(const uart_config_t *cfg, const uint8_t *bits, uint8_t *data)
 {
    uart_status_t status=UART_OK;
    int parity_size;
    if(bits[0] != 0)
        return UART_ERR_START;
    
    uint8_t value = 0;

    for(int i=0; i<cfg->data_bits;++i)
    {
        value |= bits[i + 1] << i;
    }

    if(cfg->parity ==PARITY_NONE)
        parity_size=0;
    else
        parity_size=1;

    //check if parity is correct
    if(cfg->parity != PARITY_NONE)
        status= uart_check_parity(cfg, value,bits[1+cfg->data_bits]);
    
    if(status ==UART_ERR_PARITY)
        return UART_ERR_PARITY;
    
    //check stop bits
    for(int k=0;k<cfg->stop_bits;k++)
    {
        if(bits[cfg->data_bits+1+k+parity_size] != 1)
            return UART_ERR_FRAMING;
    }

    *data = value;
    return UART_OK;
 }


 uint8_t uart_parity_bit(const uart_config_t *cfg, uint8_t data)
 {

    uint8_t count_1=0;
    for(uint8_t i =0 ; i<cfg->data_bits; i++)
    {
        if(data & 1)
            count_1++;

        data=data >> 1;
    }   

    if (cfg->parity == PARITY_EVEN)
        return count_1 % 2;

    if (cfg->parity == PARITY_ODD)
        return (count_1 % 2) ^ 1;     // flip 0 <-> 1

    return 0;                       // PARITY_NONE

 }


uart_status_t uart_check_parity(const uart_config_t *cfg, uint8_t value, int parity_bit)
{
    uint8_t count_1 = 0;
    for (int i = 0; i < cfg->data_bits; ++i)
    {
        count_1 += (value >> i) & 1;
    }
    count_1 += parity_bit;            // include the received parity bit

    if (cfg->parity == PARITY_EVEN && count_1 % 2 != 0)
        return UART_ERR_PARITY;
    if (cfg->parity == PARITY_ODD && count_1 % 2 == 0)
        return UART_ERR_PARITY;

    return UART_OK;
}

int uart_modulate(const uint8_t *bits, int nbits, uint8_t *samples)
{
    int n=0;
    for(int i=0;i<nbits;i++)
    {
        //write that bit value OVERSAMPLE times into samples
        for(int j=0;j<OVERSAMPLE;j++)
        {
            samples[n]=bits[i];
            n++;
        }
    }
    return (nbits * OVERSAMPLE);
}

uart_status_t uart_receive_samples(const uart_config_t *cfg, const uint8_t *samples, int nsamples, uint8_t *data)
{
    uart_status_t status=UART_OK;
    //Scan samples from index 0 until you find a 0 (the start bit begins)
    int edge = 0;
    while (edge < nsamples && samples[edge] != 0)
        edge++;
    if (edge == nsamples)
        return UART_ERR_START;
        
    int pos = edge + OVERSAMPLE / 2;
    if (pos >= nsamples || samples[pos] != 0)
        return UART_ERR_START;
    
    uint8_t value = 0;
    for (int i = 0; i < cfg->data_bits; i++)
    {
        pos += OVERSAMPLE;
        if (pos >= nsamples)
            return UART_ERR_FRAMING;// frame was cut short
        value |= samples[pos] << i;
    }

    if (cfg->parity != PARITY_NONE)
    {
        pos += OVERSAMPLE;
        if (pos >= nsamples)
            return UART_ERR_FRAMING;
        if (uart_check_parity(cfg, value, samples[pos]) == UART_ERR_PARITY)
            return UART_ERR_PARITY;
    }
    
    for (int k = 0; k < cfg->stop_bits; k++)
    {
        pos += OVERSAMPLE;
        if (pos >= nsamples)
            return UART_ERR_FRAMING;
        if (samples[pos] != 1)
            return UART_ERR_FRAMING;
    }

    *data = value;
    return status;

}

void uart_print_waveform(const uart_config_t *cfg, const uint8_t *samples, int nsamples)
{
    /* top row: '-' where the line is high */
    for (int i = 0; i < nsamples; i += WAVE_STEP)
        putchar(samples[i] ? '-' : ' ');
    putchar('\n');

    /* bottom row: '_' where the line is low */
    for (int i = 0; i < nsamples; i += WAVE_STEP)
        putchar(samples[i] ? ' ' : '_');
    putchar('\n');

    /* find the start of the frame, same way the receiver does */
    int edge = 0;
    while (edge < nsamples && samples[edge] != 0)
        edge++;
    if (edge == nsamples)
        return;                         /* line was idle, nothing to label */

    int idle_cols = (edge + WAVE_STEP - 1) / WAVE_STEP;  /* columns before the frame */
    int slot_cols = OVERSAMPLE / WAVE_STEP;              /* columns per bit */

    /* label row: one label per bit slot */
    printf("%*s", idle_cols, "");
    printf("%-*s", slot_cols, "S");

    for (int i = 0; i < cfg->data_bits; i++)
    {
        char label[8];
        snprintf(label, sizeof label, "D%d", i);
        printf("%-*s", slot_cols, label);
    }

    if (cfg->parity != PARITY_NONE)
        printf("%-*s", slot_cols, "P");

    for (int k = 0; k < cfg->stop_bits; k++)
        printf("%-*s", slot_cols, "1");

    putchar('\n');
}
