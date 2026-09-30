# BeagleBone Black — ELSA Hardware Notes

## Target

BeagleBone Black Rev C

SoC:

- TI AM335x
- ARMv7 Cortex-A8

## Experimental storage

ELSA development is performed from the SD card.

The onboard eMMC is treated as the existing/vendor system and is not
used as the primary experimental storage target.

## GPIO experiment

The initial ELSA GPIO driver uses:

| Item | Mapping |
|---|---|
| Header pin | P8_13 |
| AM335x pad | GPMC_AD9 |
| Mux mode | MODE7 |
| GPIO controller | gpio0 |
| GPIO line | 23 |
| Linux GPIO descriptor | `gpin-gpios` |

Device Tree:

```dts
gpin-gpios = <&gpio0 23 GPIO_ACTIVE_HIGH>;
