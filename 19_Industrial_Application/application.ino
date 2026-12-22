#include <Arduino.h>

// Pin Definitions

#define SENSOR_PIN     34  // Analog input (ADC1)

#define EMERGENCY_PIN  4   // Push button (Active LOW)

#define ALARM_LED_PIN  2   // Built-in LED / External Buzzer

// Data Structure for Queue

typedef struct {

  int rawADC;

  float temperatureC;

  uint32_t timestampMs;

} SensorData_t;

// RTOS Handles

QueueHandle_t xSensorQueue;             // Passes sensor structs between tasks

SemaphoreHandle_t xEmergencySemaphore;  // Signals emergency button press from ISR

SemaphoreHandle_t xBusMutex;            // Protects shared Serial/Communication bus

// Shared State Flag

volatile bool systemHalted = false;

// ---------------------------------------------------------

// 1. HARDWARE INTERRUPT (ISR) - Emergency Button

// ---------------------------------------------------------

void IRAM_ATTR onEmergencyISR() {

  static uint32_t lastInterruptTime = 0;

  uint32_t currentTime = millis();

  // Simple 200ms debounce inside ISR

  if (currentTime - lastInterruptTime > 200) {

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    // Wake up vEmergencyTask immediately

    xSemaphoreGiveFromISR(xEmergencySemaphore, &xHigherPriorityTaskWoken);

    if (xHigherPriorityTaskWoken) {

      portYIELD_FROM_ISR();

    }

    lastInterruptTime = currentTime;

  }

}

// ---------------------------------------------------------

// 2. HIGHEST PRIORITY TASK (Priority 3): Emergency Handler

// ---------------------------------------------------------

void vEmergencyTask(void *pvParameters) {

  for (;;) {

    // Block indefinitely until the button ISR gives the semaphore

    if (xSemaphoreTake(xEmergencySemaphore, portMAX_DELAY) == pdTRUE) {

      systemHalted = !systemHalted; // Toggle emergency state

      digitalWrite(ALARM_LED_PIN, systemHalted ? HIGH : LOW);

      // Lock the shared bus before sending critical alert

      if (xSemaphoreTake(xBusMutex, portMAX_DELAY) == pdTRUE) {

        Serial.println("\n==========================================");

        if (systemHalted) {

          Serial.println("[CRITICAL ALERT] EMERGENCY STOP ACTIVATED!");

          Serial.println("[ACTION] Alarm LED ON. Monitoring paused.");

        } else {

          Serial.println("[SYSTEM RESET] Emergency cleared. Resuming...");

        }

        Serial.println("==========================================\n");

        // Release the shared bus

        xSemaphoreGive(xBusMutex);

      }

    }

  }

}

// ---------------------------------------------------------

// 3. MEDIUM PRIORITY TASK (Priority 2): Sensor Acquisition

// ---------------------------------------------------------

void vSensorTask(void *pvParameters) {

  SensorData_t currentReading;

  for (;;) {

    if (!systemHalted) {

      // Read 12-bit ADC (0 - 4095) and map to 0.0°C - 60.0°C

      currentReading.rawADC = analogRead(SENSOR_PIN);

      currentReading.temperatureC = (currentReading.rawADC / 4095.0) * 60.0;

      currentReading.timestampMs = millis();

      // Send reading to the Queue (wait up to 10ms if queue is full)

      xQueueSend(xSensorQueue, &currentReading, pdMS_TO_TICKS(10));

    }

    // Sample every 500 milliseconds

    vTaskDelay(pdMS_TO_TICKS(500));

  }

}

// ---------------------------------------------------------

// 4. LOWEST PRIORITY TASK (Priority 1): Telemetry Logger

// ---------------------------------------------------------

void vLoggerTask(void *pvParameters) {

  SensorData_t receivedData;

  for (;;) {

    // Wait until new sensor data arrives in the Queue

    if (xQueueReceive(xSensorQueue, &receivedData, portMAX_DELAY) == pdTRUE) {

      

      // Lock the shared bus before printing telemetry

      if (xSemaphoreTake(xBusMutex, portMAX_DELAY) == pdTRUE) {

        Serial.printf("[%lu ms] ADC: %4d | Temp: %5.2f C",

                      receivedData.timestampMs,

                      receivedData.rawADC,

                      receivedData.temperatureC);

        // Check threshold warning

        if (receivedData.temperatureC > 40.0) {

          Serial.print("  --> [WARNING: HIGH TEMP!]");

          digitalWrite(ALARM_LED_PIN, HIGH);

        } else if (!systemHalted) {

          digitalWrite(ALARM_LED_PIN, LOW);

        }

        Serial.println();

        // Release the shared bus

        xSemaphoreGive(xBusMutex);

      }

    }

  }

}

// ---------------------------------------------------------

// SETUP

// ---------------------------------------------------------

void setup() {

  Serial.begin(115200);

  delay(1000);

  pinMode(SENSOR_PIN, INPUT);

  pinMode(EMERGENCY_PIN, INPUT_PULLUP);

  pinMode(ALARM_LED_PIN, OUTPUT);

  digitalWrite(ALARM_LED_PIN, LOW);

  // 1. Create Queue (holds up to 10 SensorData_t items)

  xSensorQueue = xQueueCreate(10, sizeof(SensorData_t));

  // 2. Create Binary Semaphore & Mutex

  xEmergencySemaphore = xSemaphoreCreateBinary();

  xBusMutex = xSemaphoreCreateMutex();

  if (xSensorQueue != NULL && xEmergencySemaphore != NULL && xBusMutex != NULL) {

    Serial.println("--- Real-Time Industrial Monitor Started ---");

    // 3. Create Tasks with distinct priorities

    xTaskCreate(vEmergencyTask, "EmergencyTask", 2048, NULL, 3, NULL);

    xTaskCreate(vSensorTask,    "SensorTask",    2048, NULL, 2, NULL);

    xTaskCreate(vLoggerTask,    "LoggerTask",    2048, NULL, 1, NULL);

    // 4. Attach Hardware Interrupt to GPIO 4

    attachInterrupt(digitalPinToInterrupt(EMERGENCY_PIN), onEmergencyISR, FALLING);

  } else {

    Serial.println("Failed to allocate RTOS resources!");

  }

}

void loop() {

  // FreeRTOS scheduler manages all tasks; delete empty loop() task

  vTaskDelete(NULL);

}
