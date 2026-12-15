#include <stdio.h>
#include <stdint.h>
#include "uart.h"

static int failures = 0;

/* Print PASS/FAIL and count failures */
static void check(const char *name, int condition)
{
    printf("%s: %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition)
        failures++;
}

/* Build a sample stream: 5 idle samples, then the modulated frame.
   Returns the total number of samples. */
static int make_samples(const uart_config_t *cfg, uint8_t ch, uint8_t *samples)
{
    uint8_t bits[12];
    int n = uart_build_frame(cfg, ch, bits);
    for (int i = 0; i < 5; i++)
        samples[i] = 1;                       /* leading idle */
    uart_modulate(bits, n, samples + 5);
    return 5 + n * OVERSAMPLE;
}

/* Round trip every value 0..max for one config, at bit level and sample level */
static int round_trip(const uart_config_t *c, int max)
{
    for (int v = 0; v <= max; v++)
    {
        uint8_t b[12], out = 0;
        uart_build_frame(c, (uint8_t)v, b);
        if (uart_decode_frame(c, b, &out) != UART_OK || out != v)
            return 0;

        uint8_t s[5 + 12 * OVERSAMPLE];
        int t = make_samples(c, (uint8_t)v, s);
        out = 0;
        if (uart_receive_samples(c, s, t, &out) != UART_OK || out != v)
            return 0;
    }
    return 1;
}

int main(void)
{
    uart_config_t cfg = { 8, PARITY_EVEN, 1 };
    uint8_t bits[12];
    uint8_t samples[5 + 12 * OVERSAMPLE];
    uint8_t out;
    uart_status_t st;
    int n, total;

    /* ---- Bit-level tests (8E1) ---- */
    n = uart_build_frame(&cfg, 'A', bits);
    printf("frame for 'A' is: ");
    for (int i = 0; i < n; i++)
        printf("%d ", bits[i]);
    printf("\n\n");

    out = 0;
    st = uart_decode_frame(&cfg, bits, &out);
    check("clean frame decodes", st == UART_OK && out == 'A');

    bits[3] ^= 1;                              /* flip a data bit */
    st = uart_decode_frame(&cfg, bits, &out);
    check("flipped data bit -> parity error", st == UART_ERR_PARITY);

    uart_build_frame(&cfg, 'A', bits);
    bits[9] ^= 1;                              /* flip the parity bit */
    st = uart_decode_frame(&cfg, bits, &out);
    check("flipped parity bit -> parity error", st == UART_ERR_PARITY);

    uart_build_frame(&cfg, 'A', bits);
    bits[0] = 1;                               /* break the start bit */
    st = uart_decode_frame(&cfg, bits, &out);
    check("bad start bit -> start error", st == UART_ERR_START);

    uart_build_frame(&cfg, 'A', bits);
    bits[10] = 0;                              /* break the stop bit */
    st = uart_decode_frame(&cfg, bits, &out);
    check("bad stop bit -> framing error", st == UART_ERR_FRAMING);

    uart_build_frame(&cfg, 0x07, bits);
    out = 0;
    st = uart_decode_frame(&cfg, bits, &out);
    check("0x07 decodes", st == UART_OK && out == 0x07);

    /* ---- Sample-level tests (8E1) ---- */
    total = make_samples(&cfg, 'A', samples);
    out = 0;
    st = uart_receive_samples(&cfg, samples, total, &out);
    check("samples: clean frame", st == UART_OK && out == 'A');

    total = make_samples(&cfg, 'A', samples);
    samples[29] ^= 1;                          /* center of D0 */
    out = 0;
    st = uart_receive_samples(&cfg, samples, total, &out);
    check("samples: center flip -> parity error", st == UART_ERR_PARITY);

    total = make_samples(&cfg, 'A', samples);
    samples[22] ^= 1;                          /* near the edge of D0 */
    out = 0;
    st = uart_receive_samples(&cfg, samples, total, &out);
    check("samples: edge flip is ignored", st == UART_OK && out == 'A');

    /* ---- Round trips ---- */
    uart_config_t none = { 8, PARITY_NONE, 1 };
    uart_config_t even = { 8, PARITY_EVEN, 1 };
    uart_config_t odd  = { 8, PARITY_ODD,  1 };
    uart_config_t c7   = { 7, PARITY_ODD,  2 };

    check("round trip 8N1, 0..255", round_trip(&none, 255));
    check("round trip 8E1, 0..255", round_trip(&even, 255));
    check("round trip 8O1, 0..255", round_trip(&odd, 255));
    check("round trip 7O2, 0..127", round_trip(&c7, 127));

    /* ---- Waveforms ---- */
    total = make_samples(&cfg, 'A', samples);
    printf("\nWaveform for 'A' (8E1):\n");
    uart_print_waveform(&cfg, samples, total);

    total = make_samples(&cfg, 'A', samples);
    samples[22] ^= 1;
    printf("\nWaveform with a glitch at index 22:\n");
    uart_print_waveform(&cfg, samples, total);

    printf("\n%d failure(s)\n", failures);
    return failures ? 1 : 0;
}