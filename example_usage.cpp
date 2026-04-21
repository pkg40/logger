/* ************************************************************************************
  * example_usage.cpp
  ************************************************************************************
  * Example of how to use the new logging system in your main application
  ************************************************************************************
  * Copyright (c)       2025 Peter K  Green            - pkg40@yahoo.com
  ************************************************************************************/

#include "logger.hpp"

// Example of how to integrate with your existing config system
void setupLogging() {
    // Initialize logging system
    setGlobalLogLevel(LOG_LEVEL_DEBUG);
    setLogIncludeTimestamp(true);
    setLogIncludeLocation(false);
    
    // Set category-specific levels
    setCategoryLogLevel(LOG_CAT_MOTOR, LOG_LEVEL_TRACE);  // Verbose motor logging
    setCategoryLogLevel(LOG_CAT_WIFI, LOG_LEVEL_ERROR);   // Only errors for WiFi
    setCategoryLogLevel(LOG_CAT_MQTT, LOG_LEVEL_INFO);    // Info level for MQTT
    
    // Log system information
    logSystemInfo();
    
    LOG_INFO(LOG_CAT_SYSTEM, "Logging system initialized");
}

// Example of how your existing functions would look with new logging
void processMotor(int speed) {
    // No more verbose parameter needed!
    LOG_DEBUG(LOG_CAT_MOTOR, "Processing motor speed: %d", speed);
    
    if (speed < 0 || speed > 1000) {
        LOG_ERROR(LOG_CAT_MOTOR, "Invalid motor speed: %d (range: 0-1000)", speed);
        return;
    }
    
    // Simulate motor processing
    delay(10);
    
    LOG_DEBUG(LOG_CAT_MOTOR, "Motor speed set to: %d", speed);
}

void connectToWiFi(const char* ssid, const char* password) {
    LOG_CONNECTING("WiFi");
    
    // Simulate WiFi connection
    bool connected = true; // Your actual WiFi connection code
    
    if (connected) {
        LOG_CONNECTED("WiFi");
    } else {
        LOG_CONNECTION_FAILED("WiFi", "Invalid credentials");
    }
}

void handleMQTTMessage(const char* topic, const char* payload) {
    LOG_DATA_RECV(strlen(payload), topic);
    
    if (strcmp(topic, "motor/setpoint") == 0) {
        int setpoint = atoi(payload);
        LOG_MOTOR_SETPOINT(setpoint);
        processMotor(setpoint);
    } else {
        LOG_WARN(LOG_CAT_MQTT, "Unknown topic: %s", topic);
    }
}

void stateMachineExample() {
    LOG_STATE_ENTRY(IDLE);
    
    // State transition
    LOG_STATE_TRANSITION(IDLE, RUNNING);
    
    // Do some work
    LOG_DEBUG(LOG_CAT_STATE, "Processing state machine");
    
    LOG_STATE_EXIT(RUNNING);
}

void performanceExample() {
    PERF_START("data_processing");
    
    // Simulate some work
    delay(50);
    
    PERF_END("data_processing");
    
    // Log memory usage
    LOG_MEMORY(LOG_CAT_SYSTEM);
}

void errorHandlingExample() {
    // Example of error handling with logging
    bool result = false; // Simulate some operation
    
    if (!result) {
        LOG_AND_RETURN_FALSE(LOG_CAT_SYSTEM, "Operation failed");
    }
    
    // Or with custom return value
    int* ptr = nullptr; // Simulate allocation failure
    if (!ptr) {
        LOG_AND_RETURN_NULL(LOG_CAT_SYSTEM, "Memory allocation failed");
    }
}

void configurationExample() {
    // Example of configuration logging
    LOG_CONFIG_READ("motor", "max_speed", "1000");
    LOG_CONFIG_WRITE("motor", "current_speed", "500");
    
    // EEPROM logging
    LOG_EEPROM_READ(0x100, 42);
    LOG_EEPROM_WRITE(0x100, 43);
}

void networkExample() {
    uint8_t mac[6] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC};
    const char* data = "Hello World";
    
    LOG_NETWORK_SEND(mac, data);
    LOG_NETWORK_RECV(mac, data);
}

void conditionalLoggingExample() {
    bool debugMode = true;
    int errorCount = 0;
    
    // Conditional logging
    LOG_IF(debugMode, DEBUG, LOG_CAT_SYSTEM, "Debug mode is enabled");
    LOG_UNLESS(errorCount == 0, ERROR, LOG_CAT_SYSTEM, "Errors detected: %d", errorCount);
}

void loopTimingExample() {
    // This would be called in your main loop
    LOG_LOOP_TIME();
}

void initializationExample() {
    LOG_INIT("Motor Controller");
    
    // Simulate initialization steps
    bool success = true;
    
    if (success) {
        LOG_INIT_SUCCESS("Motor Controller");
    } else {
        LOG_INIT_FAILED("Motor Controller", "Hardware not detected");
    }
}

void todoExample() {
    // These will show up as warnings/errors for task tracking
    LOG_TODO("Implement error recovery for motor failures");
    LOG_FIXME("Memory leak in display buffer");
    LOG_HACK("Temporary workaround for ESP32-C3 touch issue");
}

void buildInfoExample() {
    LOG_VERSION("v5.0");
    LOG_BUILD_INFO();
    LOG_PLATFORM_ESP32(); // or LOG_PLATFORM_ESP8266()
}

// Example of how to replace your existing TRACE/VERBOSE usage
void oldStyleFunction() {
    // Old way:
    // TRACE()
    // VERBOSE(Serial.printf("Processing data\n");)
    
    // New way:
    FUNC_ENTRY();
    LOG_DEBUG(LOG_CAT_SYSTEM, "Processing data");
    FUNC_EXIT();
}

// Example of how to integrate with your existing config system
void setupLoggingFromConfig() {
    // This would integrate with your GETM_w() macros
    /*
    String logLevel = GETM_w("logging", "level");
    setLogLevelFromString(logLevel.c_str());
    
    String motorLevel = GETM_w("logging", "motor_level");
    setCategoryLogLevelFromString(LOG_CAT_MOTOR, motorLevel.c_str());
    
    setLogIncludeTimestamp(GETM_w("logging", "include_timestamp") == "true");
    setLogIncludeLocation(GETM_w("logging", "include_location") == "true");
    
    if (GETM_w("logging", "mqtt_enabled") == "true") {
        enableRemoteLogging(GETM_w("logging", "mqtt_topic").c_str());
    }
    */
    
    LOG_INFO(LOG_CAT_SYSTEM, "Logging configured from config file");
}

// Example of how to add logging to your existing libraries
// In any library file, just include logger.hpp and use the macros:

/*
// In lib/motorController/smartServo.cpp
#include "logger.hpp"

void smartServo::moveMotor(int32_t angle, bool enable) {
    LOG_DEBUG(LOG_CAT_MOTOR, "Moving servo to angle: %d, enable: %s", 
             angle, enable ? "true" : "false");
    
    if (enable) {
        this->writeMicroseconds(angle);
        LOG_DEBUG(LOG_CAT_MOTOR, "Servo command sent: %d microseconds", angle);
    } else {
        LOG_DEBUG(LOG_CAT_MOTOR, "Servo disabled");
    }
}
*/

// Example of how to replace verbose parameters in existing functions
/*
// Old function signature:
bool saveConfig(bool verbose = false);

// New function signature (no verbose parameter needed):
bool saveConfig();

// Implementation:
bool saveConfig() {
    LOG_DEBUG(LOG_CAT_CONFIG, "Saving configuration");
    
    // ... save logic ...
    
    if (success) {
        LOG_INFO(LOG_CAT_CONFIG, "Configuration saved successfully");
        return true;
    } else {
        LOG_ERROR(LOG_CAT_CONFIG, "Failed to save configuration");
        return false;
    }
}
*/
