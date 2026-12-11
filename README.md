# adapter-esp-idf

ESP-IDF adapter for portable C99 sensor libraries: I2C and SPI transfer, delay and clock.

The sensor libraries of this family have a core in plain C99, with no platform headers. Everything a library needs from
the platform comes through a small set of interfaces: a bus transfer function and a delay. This component is the
**ESP-IDF** side of that contract. It is for ESP-IDF only; on another platform, write another adapter that implements
the same interfaces.

## Platform

- **ESP-IDF v6.1.** This is the only version used so far. Other versions are not tested.
- **I2C** uses the `i2c_master` driver. **SPI** uses the `spi_master` driver.
- **SPI is not validated on hardware.** I2C was built but not yet validated on hardware either.

## What it provides

| Function or macro | What it does |
|---|---|
| `adapter_i2c_init()`, `adapter_i2c_deinit()` | Create and remove one I2C device on a bus that the application created. |
| `adapter_i2c_transfer()` | One I2C transaction: write, read, or write then read with a repeated start. |
| `ADAPTER_I2C_INTERFACES(handle)` | Fills the I2C transfer function and the context of a library, in one line. |
| `adapter_spi_init()`, `adapter_spi_deinit()` | Create and remove one SPI device on a bus that the application initialized. |
| `adapter_spi_transfer()` | One SPI transaction: send the tx bytes, then read the rx bytes, with the chip select active. |
| `ADAPTER_SPI_INTERFACES(handle)` | Fills the SPI transfer function and the context of a library, in one line. |
| `adapter_delay_ms()` | Waits at least the time asked and yields the CPU. |
| `adapter_now_us()` | Monotonic time since the start, in microseconds, 64 bits. |

The application creates the bus, with its pins and pull-up resistors, and the adapter creates one device on it. The
header `include/adapter.h` has the complete contract.

## Use

Add the component to the `idf_component.yml` of your project:

```yaml
dependencies:
  adapter-esp-idf:
    git: https://github.com/fabianodacunti/adapter-esp-idf.git
```

Then create the device and give it to a library (here, a library of this family for a chip called `bmp390`):

```c
adapter_i2c_t bus = {0};

if (adapter_i2c_init(&bus, i2c_bus, 0x76U, 400000U, ADAPTER_I2C_TIMEOUT_DEFAULT_MS) == ESP_OK) {
    bmp390_interfaces_t interfaces = {ADAPTER_I2C_INTERFACES(&bus), .delay_ms = adapter_delay_ms};
}
```

`examples/basic` is an ESP-IDF project that creates an I2C bus and reads one register through the adapter. It is a
standalone project: the dependency in its `idf_component.yml` points to the component by path, and ESP-IDF requires
the folder of the component to be named `adapter-esp-idf`, which is the name of a normal clone.

## Error codes

The transfer functions return `ADAPTER_BUS_OK` (0) only if every byte was transferred, and otherwise one of:

| Code | Value | When |
|---|---|---|
| `ADAPTER_BUS_ERR_ARG` | 1 | Null pointer, empty transaction, or an SPI transaction above `ADAPTER_SPI_MAX_BYTES`. |
| `ADAPTER_BUS_ERR_NACK` | 2 | The I2C device did not acknowledge. |
| `ADAPTER_BUS_ERR_TIMEOUT` | 3 | The bus is busy, or the transaction did not end in time. |
| `ADAPTER_BUS_ERR_OTHER` | 4 | Any other bus failure. |

## Limits

- The transfer functions are for tasks, never for interrupts. Different devices on the same I2C bus can be used from
  different tasks (the ESP-IDF driver serializes the transactions of a bus); one device is used by one task at a time.
- **SPI has no timeout.** The ESP-IDF driver has no timeout for a blocking transaction.
- An SPI transaction (tx plus rx bytes) is limited to `ADAPTER_SPI_MAX_BYTES` (32 by default; define it before
  building to change). The buffers are on the stack: the adapter never allocates memory itself. The SPI device must
  not be configured as half duplex.
- The adapter never deletes the bus. Remove the devices before deleting it.

## License and version

MIT (see `LICENSE`). The version is `ADAPTER_VERSION_STRING`, in `include/adapter.h`, and is the same as the tag of
the repository and as the one in `idf_component.yml`.
