# ebias

# Formula Student – Electronic Brake Bias Controller

A bare-metal embedded firmware project for an electronic brake bias adjustment system developed for a Formula Student car.

The system uses a **WCH CH32V203C6T6 RISC-V microcontroller** to control a DC motor through a **DRV8871 motor driver**. The motor is intended to adjust the position of the brake balance bar, allowing the brake bias to be adjusted mechanically.

## 1. Project Overview

The electronic brake bias system consists of three primary components:

- **Microcontroller:** CH32V203C6T6
- **Motor Driver:** DRV8871
- **Position Sensor:** Potentiometer (temporary testing replacement for Hall effect sensor)

The microcontroller reads the position sensor through its ADC and reads the driver's input through a three-position switch.

Based on the switch position and measured sensor value, the microcontroller commands the motor to rotate in the required direction.

The current firmware implements manual actuator control with software-defined travel limits.

## 2. Hardware Configuration

### Microcontroller – CH32V203C6T6

The CH32V203C6T6 is used as the main controller. The firmware is written in bare-metal C using direct memory-mapped register access rather than a high-level hardware abstraction library.

### Pin Configuration

| Microcontroller Pin | Function |
|---|---|
| PA0 | TIM2_CH1 – Motor driver input IN1 |
| PA1 | TIM2_CH2 – Motor driver input IN2 |
| PA2 | ADC1 Channel 2 – Position sensor input |
| PB0 | Direction switch input 1 |
| PB1 | Direction switch input 2 |
| PA6 | Additional GPIO output |

### Motor Driver – DRV8871

The DRV8871 controls the DC motor using two logic inputs.

The microcontroller generates PWM signals using TIM2.

| IN1 | IN2 | Motor Behaviour |
|---|---|---|
| PWM | HIGH | One direction |
| HIGH | PWM | Opposite direction |
| HIGH | HIGH | Brake |
| LOW | LOW | Coast |

The actual forward and backward directions depend on motor wiring and mechanical installation.

### Position Sensor

A potentiometer is used during firmware testing to simulate the output of the Hall effect position sensor.

- Sensor output is connected to PA2.
- PA2 is configured as an analog input.
- ADC1 Channel 2 is used to measure the sensor voltage.
- The ADC operates with a 12 MHz ADC clock.

The potentiometer allows the position measurement and travel calculation to be tested without requiring the final sensor assembly.

## 3. Brake Bias Position Measurement

The ADC reading is mapped to a calibrated travel percentage.

The current calibration values are:

| Parameter | ADC Value |
|---|---:|
| Minimum calibrated position | 993 |
| Maximum calibrated position | 3103 |
| ADC range | 2110 |

The position percentage is calculated using:

\[
Travel(\%) =
\frac{ADC_{mapped}-993}{3103-993}
\times 100
\]

The ADC reading is constrained to the calibrated range for percentage calculation.

The raw ADC reading is retained separately for monitoring and potential sensor fault detection.

## 4. Driver Input and Motor Control

A three-position switch is connected to PB0 and PB1.

Both inputs use internal pull-up resistors. The switch pulls the corresponding input to ground when activated.

### Switch Logic

| PB0 | PB1 | Motor Command |
|---|---|---|
| HIGH | HIGH | Stop |
| LOW | HIGH | Backward |
| HIGH | LOW | Forward |
| LOW | LOW | Stop (invalid state) |

### Travel Limits

Software limits prevent the motor from being commanded further in a direction once the corresponding calibrated endpoint is reached.

- Backward movement is permitted while the ADC reading is above 993.
- Forward movement is permitted while the ADC reading is below 3103.
- The motor is stopped when the relevant limit is reached.

The direction-to-position relationship must be verified against the physical actuator before operation.

## 5. PWM Configuration

Motor control PWM is generated using TIM2.

Current timer configuration:

| Parameter | Value |
|---|---:|
| System clock | 72 MHz |
| Timer prescaler | 0 |
| Auto-reload value | 7199 |
| PWM frequency | 10 kHz |
| PWM duty cycle | Approximately 76.19% |

PWM is generated independently on TIM2 Channel 1 and Channel 2 to control the two DRV8871 inputs.

## 6. Firmware Structure

The project is divided into three primary source files.

### `main.c`

Contains the main application logic:

- ADC initialization and calibration.
- GPIO configuration.
- Position sensor acquisition.
- Switch state acquisition.
- Travel percentage calculation.
- Motor direction selection.
- Software travel limit enforcement.

### `clock.h`

Contains:

- Clock register definitions.
- HSE initialization.
- PLL configuration.
- System clock switching.
- Timer-based delay implementation.

### `driver.h`

Contains:

- GPIO and TIM2 register definitions.
- PWM initialization.
- Motor forward command.
- Motor backward command.
- Motor braking command.

## 7. Development Status

The project is currently in the firmware development and testing stage.

| Feature | Status |
|---|---|
| 72 MHz system clock configuration | Implemented |
| ADC initialization | Implemented |
| Potentiometer position measurement | Implemented |
| PB0/PB1 switch input | Implemented |
| TIM2 PWM generation | Implemented |
| DRV8871 motor control logic | Implemented |
| Software travel limits | Implemented |
| Brake bias percentage calculation | Implemented |
| Hall effect sensor integration | Pending |
| Sensor fault detection | Pending |
| ADC noise filtering | Pending |
| Switch debouncing | Pending |
| Automatic target-position control | Future development |
| Independent hardware travel protection | Pending |

## 8. Future Improvements

Planned improvements include:

- Replace the testing potentiometer with the final Hall effect position sensor.
- Implement ADC filtering to reduce sensor noise.
- Introduce switch debouncing.
- Implement sensor disconnection and out-of-range detection.
- Add independent hardware travel limit protection.
- Develop automatic brake bias positioning based on a target percentage.
- Improve fault handling and safe startup behaviour.

## 9. Safety Considerations

This project controls a mechanical component of the vehicle's braking system.

The current firmware is a development prototype and is not validated
