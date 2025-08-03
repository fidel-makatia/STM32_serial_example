# Oppie Serial Test

A serial communication test project for the STM32F767ZI microcontroller, designed to validate UART functionality and communication protocols.

## Project Overview

This project implements basic serial communication functionality on the STM32F767ZI microcontroller (STM32 Nucleo-144 board). It serves as a foundation for testing and debugging serial communication protocols in embedded applications.

## Hardware Requirements

- **Microcontroller**: STM32F767ZI (ARM Cortex-M7)
- **Development Board**: STM32 Nucleo-144 (NUCLEO-F767ZI)
- **Debugger**: ST-LINK/V2-1 (integrated on Nucleo board)
- **USB Cable**: USB Type-A to Mini-B for programming and serial communication

## Software Requirements

- **IDE**: STM32CubeIDE or compatible ARM development environment
- **HAL Library**: STM32F7xx HAL Driver
- **Toolchain**: ARM GCC compiler
- **Serial Terminal**: PuTTY, Tera Term, or similar for testing communication

## Project Structure

```
oppie_serial_test/
├── Core/
│   ├── Inc/                    # Header files
│   │   ├── main.h             # Main application header
│   │   ├── stm32f7xx_hal_conf.h  # HAL configuration
│   │   └── stm32f7xx_it.h     # Interrupt handlers header
│   ├── Src/                    # Source files
│   │   ├── main.c             # Main application code
│   │   ├── stm32f7xx_hal_msp.c   # MSP initialization
│   │   ├── stm32f7xx_it.c     # Interrupt handlers
│   │   └── system_stm32f7xx.c # System initialization
│   └── Startup/               # Startup assembly code
├── Drivers/                   # STM32 HAL and CMSIS drivers
├── Debug/                     # Build output (ignored by git)
├── oppie_serial_test.ioc     # STM32CubeMX configuration file
└── README.md                 # This file
```

## Features

- UART serial communication setup
- Basic transmit/receive functionality
- Interrupt-driven communication (if implemented)
- Error handling and status reporting
- Configurable baud rates and communication parameters

## Getting Started

### 1. Clone the Repository

```bash
git clone <repository-url>
cd oppie_serial_test
```

### 2. Open in STM32CubeIDE

1. Launch STM32CubeIDE
2. Import the project: `File > Import > Existing Projects into Workspace`
3. Select the project directory
4. Build the project: `Project > Build Project`

### 3. Hardware Setup

1. Connect the STM32 Nucleo-144 board to your computer via USB
2. Ensure the ST-LINK driver is installed
3. Connect serial cables if using external UART pins (optional)

### 4. Programming and Testing

1. Flash the program: `Run > Debug` or `Run > Run`
2. Open a serial terminal application
3. Configure the terminal:
   - **Baud Rate**: 115200 (or as configured in code)
   - **Data Bits**: 8
   - **Parity**: None
   - **Stop Bits**: 1
   - **Flow Control**: None
4. Connect to the appropriate COM port
5. Test communication by sending/receiving data

## Configuration

The project can be reconfigured using STM32CubeMX:

1. Open `oppie_serial_test.ioc` in STM32CubeMX
2. Modify UART settings, pin configurations, or clock settings
3. Regenerate code while preserving user code sections

## Common UART Settings

| Parameter             | Typical Value | Notes                                 |
| --------------------- | ------------- | ------------------------------------- |
| Baud Rate             | 115200        | Can be adjusted based on requirements |
| Word Length           | 8 bits        | Standard data frame size              |
| Parity                | None          | No parity checking                    |
| Stop Bits             | 1             | Single stop bit                       |
| Hardware Flow Control | None          | RTS/CTS disabled                      |

## Troubleshooting

### Common Issues

1. **No serial output**: Check baud rate, wiring, and COM port selection
2. **Build errors**: Ensure all dependencies are installed and paths are correct
3. **Programming failed**: Verify ST-LINK connection and driver installation
4. **Garbled output**: Check baud rate mismatch between MCU and terminal

### Debug Tips

- Use the integrated debugger to step through code
- Check UART status registers for error flags
- Verify clock configuration matches expected frequencies
- Use oscilloscope to verify signal integrity on UART pins

## Development Notes

- This project uses the STM32F7xx HAL library for hardware abstraction
- Code is generated and maintained using STM32CubeMX
- User code sections are preserved during code regeneration
- The project follows ST's coding standards and practices

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly on hardware
5. Submit a pull request

## License

[Specify your license here - e.g., MIT, GPL, etc.]

## Contact

[Your contact information or project maintainer details]

---

**Note**: This project is designed for educational and testing purposes. Ensure proper testing and validation before using in production applications.
