# UART Simulator

A UART simulator written in C. It builds serial frames, models the line as a stream of oversampled signal levels, and recovers the data with a receiver that finds the start bit and samples each bit at its midpoint, the way real UART hardware does.

## Features

- Configurable frame format: 5 to 8 data bits, even / odd / no parity, 1 or 2 stop bits
- Transmitter: byte to frame (start bit, data bits LSB first, optional parity, stop bits)
- Bit-level decoder with error detection: start error, framing error, parity error
- 16x oversampling: each bit is expanded to 16 samples on the simulated line
- Sample-level receiver: detects the falling edge of the start bit, confirms it at mid-bit, then samples every 16 samples
- ASCII waveform printer with per-bit labels
- Self-checking test suite, including a full round trip over all byte values

## Frame format

For `'A'` (0x41) in 8E1 (8 data bits, even parity, 1 stop bit):

```
S  D0 D1 D2 D3 D4 D5 D6 D7  P  Stop
0  1  0  0  0  0  0  1  0   0  1
```

Data bits go out least significant bit first. The parity bit makes the total number of 1s in data + parity even (or odd, in odd-parity mode).

## Example waveform

```
---        --------                                        --------                --------
   ________        ________________________________________        ________________        
   S       D0      D1      D2      D3      D4      D5      D6      D7      P       1       
```

The top row is the line while high, the bottom row while low. Each bit slot is 8 columns wide (every 2nd sample is printed).

## Project structure

| File | Purpose |
|---|---|
| `uart.h` | Config struct, parity enum, status codes, function declarations |
| `uart.c` | Transmitter, decoder, parity logic, modulator, sample receiver, waveform printer |
| `main.c` | Self-checking tests and waveform demo |

## Build and run

```
gcc -Wall -Wextra -o uart_sim main.c uart.c
./uart_sim
```

The program exits with status 0 if all checks pass, and 1 otherwise.

## API overview

```c
typedef struct {
    uint8_t  data_bits;   /* 5..8 */
    parity_t parity;      /* PARITY_NONE, PARITY_EVEN, PARITY_ODD */
    uint8_t  stop_bits;   /* 1 or 2 */
} uart_config_t;

/* Transmit side */
int uart_build_frame(const uart_config_t *cfg, uint8_t data, uint8_t *bits);
int uart_modulate(const uint8_t *bits, int nbits, uint8_t *samples);

/* Receive side */
uart_status_t uart_decode_frame(const uart_config_t *cfg, const uint8_t *bits, uint8_t *data);
uart_status_t uart_receive_samples(const uart_config_t *cfg, const uint8_t *samples,
                                   int nsamples, uint8_t *data);

/* Helpers */
uint8_t uart_parity_bit(const uart_config_t *cfg, uint8_t data);
void    uart_print_waveform(const uart_config_t *cfg, const uint8_t *samples, int nsamples);
```

Status codes: `UART_OK` (0), `UART_ERR_START` (1), `UART_ERR_FRAMING` (2), `UART_ERR_PARITY` (3).

## Tests

The suite checks that:

- clean frames decode to the original byte
- a flipped data bit or flipped parity bit gives `UART_ERR_PARITY`
- a bad start bit gives `UART_ERR_START`, a bad stop bit gives `UART_ERR_FRAMING`
- a glitch near the edge of a bit is ignored by the receiver, while a flip at the sampling point is detected
- every byte value round-trips through build, decode, modulate and receive, for 8N1, 8E1, 8O1 (0 to 255) and 7O2 (0 to 127)

Sample output:

```
PASS: clean frame decodes
PASS: flipped data bit -> parity error
PASS: samples: center flip -> parity error
PASS: samples: edge flip is ignored
PASS: round trip 8E1, 0..255
...
0 failure(s)
```

## Design notes

- **Mid-bit sampling.** Signal edges are where noise and slow transitions occur. Sampling 8 of 16 samples into each bit slot gives the most margin on both sides.
- **No shared clock.** The receiver only sees the sample stream and finds the start bit itself, as in a real asynchronous link.
- **Single source of truth for parity.** The transmitter and both receivers use the same parity rule, so they cannot disagree.

## Roadmap

- [ ] Clock drift experiment: sample step of 15 or 17 instead of 16, measure the tolerable baud mismatch
- [ ] Back-to-back frames (multi-character streams)
- [ ] Non-blocking state-machine receiver (one sample per call) for use on a microcontroller
- [ ] Noise injection and error-rate statistics
- [ ] Makefile

## License

Add a license of your choice (for example MIT) before sharing widely.
