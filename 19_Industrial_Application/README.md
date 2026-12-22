# FreeRTOS-Based Industrial Temperature Monitoring and Emergency Alert System

## Project Overview

This project demonstrates a real-time industrial temperature monitoring and emergency alert system using an ESP32 microcontroller and FreeRTOS.

The system simulates temperature monitoring using a potentiometer and provides an emergency alert mechanism using a push button and LED.

FreeRTOS is used to divide the application into multiple independent tasks, allowing sensor monitoring, data handling, and emergency management to operate concurrently.

## Objectives

- Understand task creation and task scheduling in FreeRTOS.
- Implement inter-task communication using queues.
- Understand synchronization using binary semaphores.
- Protect shared resources using mutexes.
- Handle external events using interrupts.
- Explore task priorities in real-time embedded applications.

## Hardware Requirements

- ESP32 Development Board
- Potentiometer
- Push Button
- LED
- Resistor
- Breadboard
- Jumper Wires

## Software Requirements

- Arduino IDE
- FreeRTOS (ESP32 Arduino framework)
- Wokwi Simulator (for simulation)

## Pin Configuration

Component| ESP32 GPIO
Potentiometer| GPIO 34
Emergency Push Button| GPIO 4
Alarm LED| GPIO 2

## FreeRTOS Concepts Implemented

## 1. Tasks

The application is divided into three independent tasks:

- Sensor Task: Reads the analog input and calculates the simulated temperature.
- Logger Task: Receives sensor readings from the queue and displays the information in the Serial Monitor.
- Emergency Task: Handles emergency button events and controls the emergency state.

## 2. Queue

A queue is used to transfer sensor data from the Sensor Task to the Logger Task.

### Functions used:

- "xQueueCreate()"
- "xQueueSend()"
- "xQueueReceive()"

## 3. Binary Semaphore

A binary semaphore is used to notify the Emergency Task when an emergency button event occurs.

### Functions used:

- "xSemaphoreCreateBinary()"
- "xSemaphoreGiveFromISR()"
- "xSemaphoreTake()"

## 4. Mutex

A mutex is used to protect shared resources and prevent multiple tasks from accessing the Serial Monitor simultaneously.

### Functions used:

- "xSemaphoreCreateMutex()"
- "xSemaphoreTake()"
- "xSemaphoreGive()"

## 5. Interrupt Handling

An external interrupt is configured for the emergency push button. When the button is pressed, the ISR signals the Emergency Task using a binary semaphore.

## 6. Task Priorities

Task| Priority
Emergency Task| 3
Sensor Task| 2
Logger Task| 1

Higher-priority tasks receive preference when multiple tasks are ready to run.

## Working Principle

1. The potentiometer provides an analog input to the ESP32.
2. The Sensor Task reads the ADC value and converts it into a simulated temperature value.
3. The sensor information is sent to the queue.
4. The Logger Task receives the data and displays the readings in the Serial Monitor.
5. If the simulated temperature exceeds 40°C, a high-temperature warning is generated and the alarm LED is activated.
6. When the emergency push button is pressed, an interrupt occurs.
7. The ISR gives the binary semaphore to notify the Emergency Task.
8. The Emergency Task handles the emergency state and alarm indication.

## Temperature Calculation

The project uses a potentiometer to simulate temperature input.

temperatureC = (rawADC / 4095.0) * 60.0;

- ADC resolution: 12-bit
- ADC range: 0–4095
- Simulated temperature range: 0–60°C
- High-temperature threshold: Above 40°C

Note: This is a simulated temperature conversion, not an actual temperature sensor measurement.

## Learning Outcomes

Through this project, we understand how FreeRTOS concepts work together in a practical embedded application.

- Multitasking and task management
- Inter-task communication
- Task synchronization
- Shared resource protection
- Interrupt-driven event handling
- Priority-based scheduling

## Applications

The concepts demonstrated in this project are relevant to:

- Industrial automation
- Machine monitoring systems
- IoT-based monitoring applications
- Embedded control systems
- Automotive electronics

## Conclusion

This project provides a practical introduction to FreeRTOS using ESP32. It demonstrates how multiple tasks can work together through queues, semaphores, mutexes, and interrupts to build a structured real-time embedded application.

The main objective is to understand not only individual FreeRTOS functions but also how different RTOS mechanisms coordinate to perform a complete application.
