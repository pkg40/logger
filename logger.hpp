/* ************************************************************************************
  * logger.hpp
  ************************************************************************************
  * Unified Logging Control System for MotorController v6.0
  * Zero-dependency header-only implementation with category filtering
  ************************************************************************************
  * Copyright (c)       2019-2025 Peter K Green            - pkg40@yahoo.com
  ************************************************************************************
  * Permission is hereby granted, free of charge, to any person obtaining a copy of
  * this software and associated documentation files (the "Software"), to deal in
  * the Software without restriction, including without limitation the rights to use,
  * copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the
  * Software, and to permit persons to whom the Software is furnished to do so,
  * subject to the following conditions:
  *
  * The above copyright notice and this permission notice shall be included in all
  * copies or substantial portions of the Software.
  *
  * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
  * INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
  * PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
  * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF
  * CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE
  * OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
  ************************************************************************************
  *
  * ============================================================================
  * OVERVIEW
  * ============================================================================
  *
  * This logging system provides structured, filterable diagnostic output with:
  *
  *   - 7 severity levels (NONE → CRITICAL → ERROR → WARN → INFO → DEBUG → TRACE)
  *   - 10 categories for component-specific filtering
  *   - Compile-time and runtime filtering for performance
  *   - Optional timestamps and source location
  *   - Category-specific convenience macros
  *   - Legacy TRACE.h compatibility layer
  *
  * Log Level Hierarchy:
  *
  *     NONE     ────────────────────────────────▶ No output
  *     CRITICAL ───▶ System failures, requires immediate attention
  *     ERROR    ──────▶ Operation failures, recoverable errors
  *     WARN     ─────────▶ Potential issues, degraded performance
  *     INFO     ────────────▶ Normal operational messages
  *     DEBUG    ───────────────▶ Development debugging
  *     TRACE    ──────────────────▶ Function entry/exit, verbose
  *
  * ============================================================================
  * USAGE PATTERNS
  * ============================================================================
  *
  * 1. Basic Logging:
  *    ```cpp
  *    LOG_INFO(LOG_CAT_MOTOR, "Motor started at speed %d", speed);
  *    LOG_ERROR(LOG_CAT_WIFI, "Connection failed: %s", error);
  *    LOG_DEBUG(LOG_CAT_CONFIG, "Loading config from %s", path);
  *    ```
  *
  * 2. Conditional Logging (with verboseFlag):
  *    ```cpp
  *    bool verboseFlag = true;
  *    VLOG_INFO(LOG_CAT_STATE, "State transition: %d -> %d", from, to);
  *    ```
  *
  * 3. Setting Log Levels:
  *    ```cpp
  *    setGlobalLogLevel(LOG_LEVEL_INFO);              // Default for all
  *    setCategoryLogLevel(LOG_CAT_MOTOR, LOG_LEVEL_DEBUG);  // More detail
  *    setCategoryLogLevel(LOG_CAT_WIFI, LOG_LEVEL_WARN);    // Less noise
  *    ```
  *
  * 4. State Machine Logging (special macros):
  *    ```cpp
  *    LOG_STATE_TRANSITION(IDLE, RUNNING);
  *    LOG_STATE_ENTRY(RUNNING);
  *    ```
  *
  * 5. Error Handling Macros:
  *    ```cpp
  *    if (!valid) LOG_AND_RETURN_FALSE(LOG_CAT_CONFIG, "Invalid config");
  *    if (!ptr) LOG_AND_RETURN_NULL(LOG_CAT_SYSTEM, "Allocation failed");
  *    ```
  *
  * ============================================================================
  * PERFORMANCE CONSIDERATIONS
  * ============================================================================
  *
  * - Log level check is inline: _isLogEnabled() before formatting
  * - Avoid DEBUG/TRACE in hot paths unless needed
  * - Serial output at 115200 baud: ~1ms per 12 characters
  * - Use ENABLE_SERIAL_DEBUG build flag for conditional compilation
  *
  * ============================================================================
  * IMPLEMENTATION NOTES
  * ============================================================================
  *
  * - Header-only: Implementation in logger.cpp (main application)
  * - Forward declares _logMessage() and _isLogEnabled() for linker
  * - Uses do-while(0) idiom for safe macro expansion
  * - Variadic macros use ##__VA_ARGS__ for zero-argument compatibility
  *
  ************************************************************************************/
#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdlib.h>

/**
 * @enum logLevel_t
 * @brief Severity levels for log messages (ordered from most to least critical)
 * 
 * Messages are output if their level is <= the configured level for their category.
 * NONE disables all output; TRACE enables maximum verbosity.
 */
typedef enum {
    LOG_LEVEL_NONE = 0,      ///< Logging disabled entirely
    LOG_LEVEL_CRITICAL = 1,  ///< System failures requiring immediate attention
    LOG_LEVEL_ERROR = 2,     ///< Operation failures (recoverable)
    LOG_LEVEL_WARN = 3,      ///< Potential issues or degraded performance
    LOG_LEVEL_INFO = 4,      ///< Normal operational information
    LOG_LEVEL_DEBUG = 5,     ///< Detailed debugging information
    LOG_LEVEL_TRACE = 6      ///< Function entry/exit, very verbose
} logLevel_t;

/**
 * @enum logCategory_t
 * @brief Component categories for filtering log output
 * 
 * Each subsystem has its own category, allowing fine-grained control over
 * which components produce log output. Set per-category levels with
 * setCategoryLogLevel().
 */
typedef enum {
    LOG_CAT_SYSTEM = 0,  ///< Core system, startup, general operations
    LOG_CAT_MOTOR,       ///< Motor control, PWM, movement
    LOG_CAT_WIFI,        ///< WiFi connection, SSID, signal strength
    LOG_CAT_MQTT,        ///< MQTT broker connection, publish/subscribe
    LOG_CAT_DISPLAY,     ///< Display updates, graphics, menus
    LOG_CAT_CONFIG,      ///< Configuration loading/saving, JSON
    LOG_CAT_STATE,       ///< State machine transitions, events
    LOG_CAT_HANDLER,     ///< Handler registration and execution
    LOG_CAT_EEPROM,      ///< EEPROM/flash storage operations
    LOG_CAT_ESP_NOW,     ///< ESP-NOW transport, peer discovery
    LOG_CAT_MAX = LOG_CAT_ESP_NOW + 1  ///< category count; valid indices 0 .. LOG_CAT_ESP_NOW
} logCategory_t;

// Forward declarations for global functions
void _logMessage(logLevel_t level, logCategory_t category, 
                const char* file, int line, const char* function,
                const char* format, ...);

bool _isLogEnabled(logLevel_t level, logCategory_t category);

// Global configuration functions (implemented in main application)
void setGlobalLogLevel(logLevel_t level);
void setCategoryLogLevel(logCategory_t category, logLevel_t level);
void setLogOutput(HardwareSerial* serial);
void setLogIncludeTimestamp(bool include);
void setLogIncludeLocation(bool include);

// Convenience macros - these are the main interface
#define LOG_CRITICAL(cat, fmt, ...) \
    do { \
        _logMessage(LOG_LEVEL_CRITICAL, cat, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__); \
    } while(0)

#define LOG_ERROR(cat, fmt, ...) \
    do { if (_isLogEnabled(LOG_LEVEL_ERROR, cat)) { \
        _logMessage(LOG_LEVEL_ERROR, cat, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__); \
    } } while(0)
#define VLOG_ERROR(...) do { if (verboseFlag) LOG_ERROR(__VA_ARGS__); } while (0)

// Expression version of LOG_ERROR for use in ternary operators
#define LOG_ERROR_EXPR(cat, fmt, ...) \
    (_isLogEnabled(LOG_LEVEL_ERROR, cat) ? \
        (_logMessage(LOG_LEVEL_ERROR, cat, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__), false) : false)

#define LOG_WARN(cat, fmt, ...) \
    do { if (_isLogEnabled(LOG_LEVEL_WARN, cat)) { \
        _logMessage(LOG_LEVEL_WARN, cat, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__); \
    } } while(0)
#define VLOG_WARN(...) do { if (verboseFlag) LOG_WARN(__VA_ARGS__); } while (0)

#define LOG_INFO(cat, fmt, ...) \
    do { if (_isLogEnabled(LOG_LEVEL_INFO, cat)) { \
        _logMessage(LOG_LEVEL_INFO, cat, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__); \
    } } while(0)
#define VLOG_INFO(...) do { if (verboseFlag) LOG_INFO(__VA_ARGS__); } while (0)

#define LOG_DEBUG(cat, fmt, ...) \
    do { if (_isLogEnabled(LOG_LEVEL_DEBUG, cat)) { \
        _logMessage(LOG_LEVEL_DEBUG, cat, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__); \
    } } while(0)

#define VLOG_DEBUG(...) do { if (verboseFlag) LOG_DEBUG(__VA_ARGS__); } while (0)

#define LOG_TRACE(cat, fmt, ...) \
    do { if (_isLogEnabled(LOG_LEVEL_TRACE, cat)) { \
        _logMessage(LOG_LEVEL_TRACE, cat, __FILE__, __LINE__, __FUNCTION__, fmt, ##__VA_ARGS__); \
    } } while(0)
#define VLOG_TRACE(...) do { if (verboseFlag) LOG_TRACE(__VA_ARGS__); } while (0)

// Legacy compatibility macros (renamed to avoid conflicts with existing TRACE system)
#define LOG_TRACE_ENTRY() LOG_TRACE(LOG_CAT_SYSTEM, "Function entry")
#define LOG_VERBOSE(x) do { if (_isLogEnabled(LOG_LEVEL_DEBUG, LOG_CAT_SYSTEM)) { x; } } while(0)

// Legacy TRACE.h compatibility macros
#define VERBOSE_FLAG (_isLogEnabled(LOG_LEVEL_DEBUG, LOG_CAT_SYSTEM))
#define VERBOSE(x) do { if (VERBOSE_FLAG) { x } } while(0)
#define VERBOSE1(x) do { if (VERBOSE_FLAG) { x } } while(0)
#define TRACE() do { if (_isLogEnabled(LOG_LEVEL_TRACE, LOG_CAT_SYSTEM)) { Serial.printf("[%lu] %s:%d\n", millis(), __FILE__, __LINE__); } } while(0)

// Performance monitoring macros (renamed to avoid conflicts with ESP32 system)
#define LOG_PERF_START(name) \
    do { \
        static unsigned long _perf_start_##name = 0; \
        _perf_start_##name = millis(); \
        LOG_DEBUG(LOG_CAT_SYSTEM, "PERF_START: %s", #name); \
    } while(0)

#define LOG_PERF_END(name) \
    do { \
        static unsigned long _perf_start_##name = 0; \
        unsigned long _perf_duration = millis() - _perf_start_##name; \
        LOG_DEBUG(LOG_CAT_SYSTEM, "PERF_END: %s took %lu ms", #name, _perf_duration); \
    } while(0)

// Memory monitoring
#define LOG_MEMORY(cat) \
    do { \
        LOG_DEBUG(cat, "Free heap: %d bytes, Free PSRAM: %d bytes", \
                 ESP.getFreeHeap(), ESP.getFreePsram()); \
    } while(0)

// Conditional logging based on build flags
#if defined(ENABLE_SERIAL_DEBUG)
    #define DEBUG_LOG(cat, fmt, ...) LOG_DEBUG(cat, fmt, ##__VA_ARGS__)
#else
    #define DEBUG_LOG(cat, fmt, ...) do {} while(0)
#endif

// Function entry/exit tracing
#define FUNC_ENTRY() LOG_TRACE(LOG_CAT_SYSTEM, ">>> %s", __FUNCTION__)
#define FUNC_EXIT() LOG_TRACE(LOG_CAT_SYSTEM, "<<< %s", __FUNCTION__)

// Error handling macros
#define LOG_AND_RETURN_ERROR(cat, retval, fmt, ...) \
    do { \
        LOG_ERROR(cat, fmt, ##__VA_ARGS__); \
        return retval; \
    } while(0)

#define LOG_AND_RETURN_FALSE(cat, fmt, ...) \
    LOG_AND_RETURN_ERROR(cat, false, fmt, ##__VA_ARGS__)

#define LOG_AND_RETURN_NULL(cat, fmt, ...) \
    LOG_AND_RETURN_ERROR(cat, nullptr, fmt, ##__VA_ARGS__)

// Assertion with logging
#define LOG_ASSERT(condition, cat, fmt, ...) \
    do { \
        if (!(condition)) { \
            LOG_ERROR(cat, "ASSERTION FAILED: " fmt, ##__VA_ARGS__); \
            abort(); \
        } \
    } while(0)

// Category-specific convenience macros
#define LOG_MOTOR(level, fmt, ...) LOG_##level(LOG_CAT_MOTOR, fmt, ##__VA_ARGS__)
#define LOG_WIFI(level, fmt, ...) LOG_##level(LOG_CAT_WIFI, fmt, ##__VA_ARGS__)
#define LOG_MQTT(level, fmt, ...) LOG_##level(LOG_CAT_MQTT, fmt, ##__VA_ARGS__)
#define LOG_DISPLAY(level, fmt, ...) LOG_##level(LOG_CAT_DISPLAY, fmt, ##__VA_ARGS__)
#define LOG_CONFIG(level, fmt, ...) LOG_##level(LOG_CAT_CONFIG, fmt, ##__VA_ARGS__)
#define LOG_STATE(level, fmt, ...) LOG_##level(LOG_CAT_STATE, fmt, ##__VA_ARGS__)

// State machine specific logging
#define LOG_STATE_TRANSITION(from, to) \
    LOG_INFO(LOG_CAT_STATE, "State transition: %s -> %s", #from, #to)

#define LOG_STATE_ENTRY(state) \
    LOG_DEBUG(LOG_CAT_STATE, "Entering state: %s", #state)

#define LOG_STATE_EXIT(state) \
    LOG_DEBUG(LOG_CAT_STATE, "Exiting state: %s", #state)

// Network/communication logging
#define LOG_ESP_NOW(level, fmt, ...) LOG_##level(LOG_CAT_ESP_NOW, fmt, ##__VA_ARGS__)
#define LOG_NETWORK_SEND(dest, data) \
    LOG_DEBUG(LOG_CAT_ESP_NOW, "Sending to %02X:%02X:%02X:%02X:%02X:%02X: %s", \
             dest[0], dest[1], dest[2], dest[3], dest[4], dest[5], data)

#define LOG_NETWORK_RECV(src, data) \
    LOG_DEBUG(LOG_CAT_ESP_NOW, "Received from %02X:%02X:%02X:%02X:%02X:%02X: %s", \
             src[0], src[1], src[2], src[3], src[4], src[5], data)

// Configuration logging (never pass secrets as value — mask or omit at call site)
#define LOG_CONFIG_READ(section, key, value) \
    LOG_DEBUG(LOG_CAT_CONFIG, "Config read: %s.%s = %s", section, key, value)

#define LOG_CONFIG_WRITE(section, key, value) \
    LOG_DEBUG(LOG_CAT_CONFIG, "Config write: %s.%s = %s", section, key, value)

// EEPROM logging
#define LOG_EEPROM_READ(address, value) \
    LOG_DEBUG(LOG_CAT_EEPROM, "EEPROM read: addr=%d, value=%d", address, value)

#define LOG_EEPROM_WRITE(address, value) \
    LOG_DEBUG(LOG_CAT_EEPROM, "EEPROM write: addr=%d, value=%d", address, value)

// Motor control logging
#define LOG_MOTOR_SETPOINT(setpoint) \
    LOG_DEBUG(LOG_CAT_MOTOR, "Motor setpoint: %d", setpoint)

#define LOG_MOTOR_ACTUAL(actual) \
    LOG_DEBUG(LOG_CAT_MOTOR, "Motor actual: %d", actual)

#define LOG_MOTOR_ERROR(error) \
    LOG_ERROR(LOG_CAT_MOTOR, "Motor error: %s", error)

// Display logging
#define LOG_DISPLAY_UPDATE(element, value) \
    LOG_DEBUG(LOG_CAT_DISPLAY, "Display update: %s = %s", element, value)

#define LOG_DISPLAY_ERROR(error) \
    LOG_ERROR(LOG_CAT_DISPLAY, "Display error: %s", error)

// Utility macros for common patterns
#define LOG_IF(condition, level, cat, fmt, ...) \
    do { if (condition) { LOG_##level(cat, fmt, ##__VA_ARGS__); } } while(0)

#define LOG_UNLESS(condition, level, cat, fmt, ...) \
    do { if (!(condition)) { LOG_##level(cat, fmt, ##__VA_ARGS__); } } while(0)

// Loop timing
#define LOG_LOOP_TIME() \
    do { \
        static unsigned long _last_loop_time = 0; \
        unsigned long _current_time = millis(); \
        if (_last_loop_time > 0) { \
            unsigned long _loop_duration = _current_time - _last_loop_time; \
            if (_loop_duration > 100) { /* Only log slow loops */ \
                LOG_WARN(LOG_CAT_SYSTEM, "Slow loop detected: %lu ms", _loop_duration); \
            } \
        } \
        _last_loop_time = _current_time; \
    } while(0)

// Initialization logging
#define LOG_INIT(component) \
    LOG_INFO(LOG_CAT_SYSTEM, "Initializing %s", component)

#define LOG_INIT_SUCCESS(component) \
    LOG_INFO(LOG_CAT_SYSTEM, "%s initialized successfully", component)

#define LOG_INIT_FAILED(component, reason) \
    LOG_ERROR(LOG_CAT_SYSTEM, "%s initialization failed: %s", component, reason)

// Shutdown logging
#define LOG_SHUTDOWN(component) \
    LOG_INFO(LOG_CAT_SYSTEM, "Shutting down %s", component)

#define LOG_SHUTDOWN_SUCCESS(component) \
    LOG_INFO(LOG_CAT_SYSTEM, "%s shutdown complete", component)

// Connection logging
#define LOG_CONNECTING(service) \
    LOG_INFO(LOG_CAT_SYSTEM, "Connecting to %s...", service)

#define LOG_CONNECTED(service) \
    LOG_INFO(LOG_CAT_SYSTEM, "Connected to %s", service)

#define LOG_DISCONNECTED(service) \
    LOG_WARN(LOG_CAT_SYSTEM, "Disconnected from %s", service)

#define LOG_CONNECTION_FAILED(service, reason) \
    LOG_ERROR(LOG_CAT_SYSTEM, "Failed to connect to %s: %s", service, reason)

// Data logging
#define LOG_DATA_SEND(size, dest) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "Sending %d bytes to %s", size, dest)

#define LOG_DATA_RECV(size, src) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "Received %d bytes from %s", size, src)

// Error recovery
#define LOG_RETRY(operation, attempt, max_attempts) \
    LOG_WARN(LOG_CAT_SYSTEM, "Retrying %s (attempt %d/%d)", operation, attempt, max_attempts)

#define LOG_RETRY_SUCCESS(operation, attempts) \
    LOG_INFO(LOG_CAT_SYSTEM, "%s succeeded after %d attempts", operation, attempts)

#define LOG_RETRY_FAILED(operation, max_attempts) \
    LOG_ERROR(LOG_CAT_SYSTEM, "%s failed after %d attempts", operation, max_attempts)

#define LOG_TODO(message) \
    LOG_WARN(LOG_CAT_SYSTEM, "TODO: %s", message)

#define LOG_FIXME(message) \
    LOG_ERROR(LOG_CAT_SYSTEM, "FIXME: %s", message)

#define LOG_HACK(message) \
    LOG_WARN(LOG_CAT_SYSTEM, "HACK: %s", message)

// Version and build info logging
#define LOG_VERSION(version) \
    LOG_INFO(LOG_CAT_SYSTEM, "Version: %s", version)

#define LOG_BUILD_INFO() \
    do { \
        LOG_INFO(LOG_CAT_SYSTEM, "Build: %s %s", __DATE__, __TIME__); \
        LOG_INFO(LOG_CAT_SYSTEM, "Free heap: %d bytes", ESP.getFreeHeap()); \
        LOG_INFO(LOG_CAT_SYSTEM, "Chip: %s", ESP.getChipModel()); \
    } while(0)

// Conditional compilation helpers
#if defined(ESP32)
    #define LOG_PLATFORM_ESP32() LOG_INFO(LOG_CAT_SYSTEM, "Platform: ESP32")
#elif defined(ESP8266)
    #define LOG_PLATFORM_ESP8266() LOG_INFO(LOG_CAT_SYSTEM, "Platform: ESP8266")
#endif

// Feature detection logging
#define LOG_FEATURE_ENABLED(feature) \
    LOG_INFO(LOG_CAT_SYSTEM, "Feature enabled: %s", feature)

#define LOG_FEATURE_DISABLED(feature) \
    LOG_INFO(LOG_CAT_SYSTEM, "Feature disabled: %s", feature)

// Memory allocation logging
#define LOG_MALLOC(size, ptr) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "malloc(%d) -> %p", size, ptr)

#define LOG_FREE(ptr) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "free(%p)", ptr)

// File system logging
#define LOG_FS_READ(file, size) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "FS read: %s (%d bytes)", file, size)

#define LOG_FS_WRITE(file, size) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "FS write: %s (%d bytes)", file, size)

#define LOG_FS_ERROR(file, error) \
    LOG_ERROR(LOG_CAT_SYSTEM, "FS error: %s - %s", file, error)

// Timer and scheduling
#define LOG_TIMER_START(name, interval) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "Timer started: %s (interval: %lu ms)", name, interval)

#define LOG_TIMER_STOP(name) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "Timer stopped: %s", name)

#define LOG_TIMER_EXPIRED(name) \
    LOG_DEBUG(LOG_CAT_SYSTEM, "Timer expired: %s", name)

// Interrupt logging — do not use from an ISR: Serial/formatting are not ISR-safe.
#define LOG_ISR_ENTRY(isr_name) \
    LOG_TRACE(LOG_CAT_SYSTEM, "ISR entry: %s", isr_name)

#define LOG_ISR_EXIT(isr_name) \
    LOG_TRACE(LOG_CAT_SYSTEM, "ISR exit: %s", isr_name)

// Watchdog logging
#define LOG_WATCHDOG_FEED() \
    LOG_TRACE(LOG_CAT_SYSTEM, "Watchdog fed")

#define LOG_WATCHDOG_RESET() \
    LOG_ERROR(LOG_CAT_SYSTEM, "Watchdog reset occurred")

// Power management
#define LOG_POWER_SAVE() \
    LOG_INFO(LOG_CAT_SYSTEM, "Entering power save mode")

#define LOG_POWER_WAKE() \
    LOG_INFO(LOG_CAT_SYSTEM, "Waking from power save mode")

// OTA logging
#define LOG_OTA_START() \
    LOG_INFO(LOG_CAT_SYSTEM, "OTA update started")

#define LOG_OTA_PROGRESS(percent) \
    LOG_INFO(LOG_CAT_SYSTEM, "OTA progress: %d%%", percent)

#define LOG_OTA_SUCCESS() \
    LOG_INFO(LOG_CAT_SYSTEM, "OTA update completed successfully")

#define LOG_OTA_FAILED(reason) \
    LOG_ERROR(LOG_CAT_SYSTEM, "OTA update failed: %s", reason)

// End of header-only logging system
