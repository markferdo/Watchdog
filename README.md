# Rotary Encoder and Task Watchdog Monitoring System

## Overview

This project implements a rotary encoder monitoring system using ESP32-C6 and FreeRTOS. The main idea is to monitor whether FreeRTOS tasks are running as expected using a custom watchdog mechanism.

The system uses FreeRTOS tasks, queues, event groups, and mutexes to handle hardware events, monitor task execution, and synchronize shared data.

## Features

- Detecting rotary encoder signals using GPIO interrupts.

- Sending interrupt events to a FreeRTOS task through a queue.

- Task monitoring through heartbeats.

- Custom watchdog implementation using FreeRTOS Event Groups.

- Rotary encoder activity monitoring.

- Using mutexes to protect shared data between tasks.

- Template for extending the system with additional monitored tasks.

## Hardware

- ESP32-C6

- Rotary encoder

## How It Works

- GPIO interrupts detect changes in the rotary encoder signals.

- The ISR sends the GPIO information to a queue.

- A separate FreeRTOS task receives and handles these events.

- The task periodically sends a heartbeat to the watchdog.

- The watchdog checks whether the task is still reporting its heartbeat.

- It also checks whether any rotary encoder activity was detected during the monitoring period.

## Acknowledgements

Some parts of the code are based on or adapted from ESP-IDF examples provided by Espressif.
