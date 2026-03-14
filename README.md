# Dual-STM32-CAN-RTOS-Control-System

## Overview

This project demonstrates a **dual microcontroller control system** built using two STM32 boards communicating over the **CAN Bus**.

The system is designed to show how **real-time operating systems (FreeRTOS)** can be integrated with **inter-microcontroller communication** to control actuators and display real-time data.

The architecture consists of:

* **STM32F413ZH** running **FreeRTOS**
* **STM32F103** running a standard firmware loop
* **CAN communication** via **TJA1051 CAN transceivers**

The system reads analog inputs from a **joystick** and **potentiometer**, transmits control data over CAN, drives a **DC motor via L298N**, and controls a **servo motor** while displaying real-time information on an **OLED screen**.

---

# System Architecture Diagram

```
                +----------------------+
                |    STM32F413ZH       |
                |   (FreeRTOS System)  |
                |                      |
Joystick -----> | ADC Read Task        |
Potentiometer-> | ADC Read Task        |
                |                      |
                | CAN Transmit Task    |
                |                      |
                | OLED Display Task    |
                |                      |
                | Servo PWM Control    |
                +----------+----------+
                           |
                           | CAN Bus (250 kbps)
                           |
                    +------v------+
                    |  TJA1051    |
                    +------^------+
                           |
                           |
                    +------v------+
                    |  TJA1051    |
                    +------^------+
                           |
                +----------+----------+
                |       STM32F103     |
                |                     |
                | CAN Receive        |
                | Motor Control      |
                | PWM + GPIO Dir     |
                +----------+----------+
                           |
                           |
                       +---v----+
                       | L298N  |
                       +---+----+
                           |
                           |
                        DC Motor
```

---

# Hardware Components

| Component            | Description                      |
| -------------------- | -------------------------------- |
| STM32F413ZH          | Main controller running FreeRTOS |
| STM32F103            | Motor control microcontroller    |
| TJA1051              | CAN Bus transceiver              |
| Analog Joystick      | User control input               |
| Potentiometer        | Servo control input              |
| SG90 Servo Motor     | Position control actuator        |
| L298N Motor Driver   | DC motor driver                  |
| DC Motor             | Output actuator                  |
| SSD1306 OLED Display | Real-time data display           |

---

# CAN Communication

## Configuration

| Parameter  | Value       |
| ---------- | ----------- |
| Protocol   | CAN 2.0     |
| Bitrate    | 250 kbps    |
| Frame Type | Standard ID |

---

# CAN Data Protocol

The STM32F413ZH sends joystick data to the STM32F103.

ADC values are transmitted as **two bytes**.

Example encoding:

```c
ToCan[0] = (uint8_t)((uint16_t)recvADC[1] >> 8);
ToCan[1] = (uint8_t)((uint16_t)recvADC[1] & 0xFF);
```

| Byte   | Description            |
| ------ | ---------------------- |
| Byte 0 | High byte of ADC value |
| Byte 1 | Low byte of ADC value  |

Reconstruction on the receiver side:

```
ADC_value = (Byte0 << 8) | Byte1
```

---

# FreeRTOS Task Architecture

The STM32F413ZH runs three independent tasks.

| Task                | Description                                     |
| ------------------- | ----------------------------------------------- |
| `StartADCReadTask`  | Reads joystick and potentiometer values via ADC |
| `StartCANBusTask`   | Sends ADC values over CAN bus                   |
| `StartOLEDShowTask` | Displays analog values on the OLED screen       |

---

# RTOS Task Diagram

```
               FreeRTOS Scheduler
                       |
      -------------------------------------
      |                |                  |
StartADCReadTask  StartCANBusTask  StartOLEDShowTask
      |                |                  |
   Read ADC        Send CAN Data     Update OLED
```

---

# Servo Control

The **SG90 servo motor** is controlled directly by the STM32F413ZH.

Control method:

* PWM based control
* Pulse width range:

| Pulse Width | Servo Position   |
| ----------- | ---------------- |
| 1.0 ms      | Minimum position |
| 1.5 ms      | Center           |
| 2.0 ms      | Maximum position |

The potentiometer value is mapped to the PWM pulse width.

---

# Motor Control (STM32F103)

The STM32F103 receives joystick data via CAN and controls a **DC motor using L298N**.

Control scheme:

| Signal | Function          |
| ------ | ----------------- |
| PWM    | Speed control     |
| GPIO1  | Direction control |
| GPIO2  | Direction control |

---

# OLED Display

The system displays real-time analog values on a **SSD1306 OLED display** connected via **I2C**.

Displayed information:

* Joystick ADC value
* Potentiometer ADC value

This allows monitoring of sensor inputs in real-time.

---

# Hardware Wiring Overview

## STM32F413ZH

| Peripheral | Function                     |
| ---------- | ---------------------------- |
| ADC        | Joystick input               |
| ADC        | Potentiometer input          |
| PWM Timer  | Servo control                |
| I2C        | OLED display                 |
| CAN        | Communication with STM32F103 |

---

## STM32F103

| Peripheral | Function             |
| ---------- | -------------------- |
| CAN        | Receive control data |
| PWM        | Motor speed control  |
| GPIO       | Motor direction      |

---

# Repository Structure

```
Dual-STM32-CAN-RTOS-Control-System
│
├── F413ZH
│   └── FreeRTOS based firmware
│
├── F103
│   └── Motor control firmware
│
└── docs
    └── project documentation
```

---

# Development Environment

| Tool         | Purpose                    |
| ------------ | -------------------------- |
| STM32CubeIDE | Development environment    |
| HAL Drivers  | Hardware abstraction layer |
| FreeRTOS     | Real-time operating system |

---

# Future Improvements

Possible improvements for this project:

* CAN message filtering
* PID based motor speed control
* CAN error handling implementation
* RTOS queue-based communication
* Telemetry logging
* Integration with ROS systems
* Remote monitoring interface

---

# Educational Purpose

This project demonstrates:

* **Real-time embedded system design**
* **Multi-microcontroller communication**
* **CAN bus protocol usage**
* **FreeRTOS task management**
* **Motor and servo control**

It can be used as a reference for students learning **embedded systems and real-time control architectures**.

---

# License

This project is released for educational and experimental purposes.
