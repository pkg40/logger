/* ************************************************************************************
  * loggerImpl.cpp
  ************************************************************************************
  * Implementation of the unified logging control system
  * This file should be included in your main application, not in libraries
  ************************************************************************************
  * Copyright (c)       2025 Peter K  Green            - pkg40@yahoo.com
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
  ************************************************************************************/

#include "logger.hpp"
#include <Arduino.h>  // For Arduino environment
#include <stdio.h>    // For snprintf functions  
#include <string.h>   // For strcmp, strrchr functions
#include <PKG_timers.hpp>  // For proper time formatting
#include <stdarg.h>

namespace {

void appendToLogBuffer(char* buf, size_t bufSize, int* pPos, const char* fmt, ...) {
    int pos = *pPos;
    if (pos < 0 || (size_t)pos >= bufSize) {
        return;
    }
    size_t rem = bufSize - (size_t)pos;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf + pos, rem, fmt, ap);
    va_end(ap);
    if (n < 0) {
        return;
    }
    if ((size_t)n >= rem) {
        *pPos = (int)bufSize - 1;
    } else {
        *pPos = pos + n;
    }
}

bool parseLogLevelString(const char* levelStr, logLevel_t* outLevel) {
    if (!levelStr || !outLevel) return false;
    if (strcmp(levelStr, "NONE") == 0) {
        *outLevel = LOG_LEVEL_NONE;
        return true;
    }
    if (strcmp(levelStr, "CRITICAL") == 0) {
        *outLevel = LOG_LEVEL_CRITICAL;
        return true;
    }
    if (strcmp(levelStr, "ERROR") == 0) {
        *outLevel = LOG_LEVEL_ERROR;
        return true;
    }
    if (strcmp(levelStr, "WARN") == 0) {
        *outLevel = LOG_LEVEL_WARN;
        return true;
    }
    if (strcmp(levelStr, "INFO") == 0) {
        *outLevel = LOG_LEVEL_INFO;
        return true;
    }
    if (strcmp(levelStr, "DEBUG") == 0) {
        *outLevel = LOG_LEVEL_DEBUG;
        return true;
    }
    if (strcmp(levelStr, "TRACE") == 0) {
        *outLevel = LOG_LEVEL_TRACE;
        return true;
    }
    return false;
}

}  // namespace

// Global configuration variables
static logLevel_t _globalLogLevel = LOG_LEVEL_INFO;
static logLevel_t _categoryLogLevels[LOG_CAT_MAX] = {
    LOG_LEVEL_NONE,  // LOG_CAT_SYSTEM
    LOG_LEVEL_NONE,  // LOG_CAT_MOTOR
    LOG_LEVEL_NONE,  // LOG_CAT_WIFI
    LOG_LEVEL_NONE,  // LOG_CAT_MQTT
    LOG_LEVEL_NONE,  // LOG_CAT_DISPLAY
    LOG_LEVEL_NONE,  // LOG_CAT_CONFIG
    LOG_LEVEL_INFO,  // LOG_CAT_STATE — state machine / event visibility
    LOG_LEVEL_DEBUG,  // LOG_CAT_HANDLER — handler registration and LOG_INFO traces
    LOG_LEVEL_NONE,  // LOG_CAT_EEPROM
    LOG_LEVEL_WARN   // LOG_CAT_ESP_NOW — warnings/errors only
};
static bool _includeTimestamp = true;
static bool _includeLocation = false;
// Use Stream* for compatibility with both HardwareSerial and USB CDC (HWCDC)
static Stream* _logOutput = &Serial;
static char _logBuffer[256];

// Log level names
static const char* _levelNames[LOG_LEVEL_TRACE + 1] = {
    "NONE", "CRITICAL", "ERROR", "WARN", "INFO", "DEBUG", "TRACE"
};
static constexpr size_t LEVEL_COUNT = LOG_LEVEL_TRACE + 1;
static uint32_t _logCounts[LEVEL_COUNT] = {0}; // Count for each log level
static uint32_t _totalLogs = 0;

// Category names
static const char* _categoryNames[LOG_CAT_MAX] = {
    "[SYSTEM]", "[MOTOR]", "[WIFI]", "[MQTT]", 
    "[DISPLAY]", "[CONFIG]", "[STATE]", "[HANDLER]", 
    "[EEPROM]", "[ESP_NOW]"
};

// Implementation of global functions
void _logMessage(logLevel_t level, logCategory_t category, 
                const char* file, int line, const char* function,
                const char* format, ...) {
    
    // Build log message
    int pos = 0;

    logLevel_t safeLevel = level;
    if (safeLevel < LOG_LEVEL_NONE || safeLevel > LOG_LEVEL_TRACE) {
        safeLevel = LOG_LEVEL_ERROR;
    }

    if (level >= 0 && static_cast<size_t>(level) < LEVEL_COUNT) {
        _logCounts[level]++;
    } else {
        _logCounts[safeLevel]++;
    }
    _totalLogs++;

    logCategory_t safeCat = category;
    if (safeCat < LOG_CAT_SYSTEM || safeCat >= LOG_CAT_MAX) {
        safeCat = LOG_CAT_SYSTEM;
    }
    
    // Timestamp
    if (_includeTimestamp) {
        char tmpStr[12];
        myTimer::makeTimeString(tmpStr, millis()/10, 0, true, false);
        appendToLogBuffer(_logBuffer, sizeof(_logBuffer), &pos, "[%s] ", tmpStr);
    }
    
    // Level and category
    appendToLogBuffer(_logBuffer, sizeof(_logBuffer), &pos, "%s:%s ",
                      _levelNames[safeLevel], _categoryNames[safeCat]);
    
    // Location (always include for TRACE and DEBUG levels, or if _includeLocation is true)
    if (_includeLocation || safeLevel >= LOG_LEVEL_DEBUG) {
        // Extract just the filename from the full path
        const char* filename = strrchr(file, '/');
        if (filename) filename++;
        else filename = strrchr(file, '\\');
        if (filename) filename++;
        else filename = file;
        
        appendToLogBuffer(_logBuffer, sizeof(_logBuffer), &pos, "%s:%d:%s ",
                          filename, line, function);
    }
    
    // Message (user format) — detect truncation; do not let pos run past buffer
    if (pos < 0) {
        pos = 0;
    }
    if ((size_t)pos >= sizeof(_logBuffer)) {
        pos = (int)sizeof(_logBuffer) - 1;
    }
    size_t space = sizeof(_logBuffer) - (size_t)pos;
    va_list args;
    va_start(args, format);
    int n = vsnprintf(_logBuffer + pos, space, format, args);
    va_end(args);
    if (n < 0) {
        snprintf(_logBuffer + pos, space, "<log format error>");
    } else if (space > 0 && (size_t)n >= space) {
        const char marker[] = "...";
        const size_t ml = sizeof(marker) - 1;
        size_t z = (size_t)pos + space - 1;
        if (z >= (size_t)pos + ml) {
            memcpy(_logBuffer + z - ml, marker, ml);
        }
        _logBuffer[(size_t)pos + space - 1] = '\0';
    }
    
    _logBuffer[sizeof(_logBuffer) - 1] = '\0';
    
    // Output
    _logOutput->println(_logBuffer);
}

bool _isLogEnabled(logLevel_t level, logCategory_t category) {
    if (category < LOG_CAT_SYSTEM || category >= LOG_CAT_MAX) {
        return false;
    }
    return (level <= _globalLogLevel) && (level <= _categoryLogLevels[category]);
}

// Configuration functions
void setGlobalLogLevel(logLevel_t level) {
    _globalLogLevel = level;
}

void setCategoryLogLevel(logCategory_t category, logLevel_t level) {
    if (category < LOG_CAT_MAX) {
        _categoryLogLevels[category] = level;
    }
}

void setLogOutput(HardwareSerial* serial) {
    _logOutput = serial;
}

void setLogIncludeTimestamp(bool include) {
    _includeTimestamp = include;
}

void setLogIncludeLocation(bool include) {
    _includeLocation = include;
}

// Utility function to dump current logging configuration
void dumpLogConfig() {
    _logOutput->println("=== Logging Configuration ===");
    _logOutput->printf("Global level: %s\n", _levelNames[_globalLogLevel]);
    _logOutput->printf("Include timestamp: %s\n", _includeTimestamp ? "yes" : "no");
    _logOutput->printf("Include location: %s\n", _includeLocation ? "yes" : "no");
    _logOutput->println("Category levels:");
    
    for (int i = 0; i < LOG_CAT_MAX; i++) {
        _logOutput->printf("  %s: %s\n", _categoryNames[i], _levelNames[_categoryLogLevels[i]]);
    }
    _logOutput->println("=============================");
}

// Function to set logging from configuration strings
void setLogLevelFromString(const char* levelStr) {
    logLevel_t level = LOG_LEVEL_INFO;
    if (parseLogLevelString(levelStr, &level)) {
        setGlobalLogLevel(level);
    }
}

void setCategoryLogLevelFromString(logCategory_t category, const char* levelStr) {
    logLevel_t level = LOG_LEVEL_INFO;
    (void)parseLogLevelString(levelStr, &level);
    setCategoryLogLevel(category, level);
}

// Function to get current log level as string
const char* getLogLevelString(logLevel_t level) {
    if (level >= 0 && static_cast<size_t>(level) < LEVEL_COUNT) {
        return _levelNames[level];
    }
    return "UNKNOWN";
}

// Function to get category name as string
const char* getCategoryString(logCategory_t category) {
    if (category < LOG_CAT_MAX) return _categoryNames[category];
    return "UNKNOWN";
}

// Performance monitoring helpers
static unsigned long _perfTimers[10] = {0};
static const char* _perfNames[10] = {nullptr};
static int _perfCount = 0;

void startPerformanceTimer(const char* name) {
    if (_perfCount < 10) {
        _perfTimers[_perfCount] = millis();
        _perfNames[_perfCount] = name;
        _perfCount++;
    }
}

void endPerformanceTimer(const char* name) {
    for (int i = 0; i < _perfCount; i++) {
        if (_perfNames[i] && strcmp(_perfNames[i], name) == 0) {
            unsigned long duration = millis() - _perfTimers[i];
            LOG_DEBUG(LOG_CAT_SYSTEM, "PERF: %s took %lu ms", name, duration);
            
            // Remove this timer
            for (int j = i; j < _perfCount - 1; j++) {
                _perfTimers[j] = _perfTimers[j + 1];
                _perfNames[j] = _perfNames[j + 1];
            }
            _perfCount--;
            break;
        }
    }
}

// Memory monitoring
void logMemoryUsage() {
    LOG_DEBUG(LOG_CAT_SYSTEM, "Memory: Heap=%d, PSRAM=%d, MinHeap=%d", 
             ESP.getFreeHeap(), ESP.getFreePsram(), ESP.getMinFreeHeap());
}

// System information logging
void logSystemInfo() {
    LOG_INFO(LOG_CAT_SYSTEM, "=== System Information ===");
    LOG_INFO(LOG_CAT_SYSTEM, "Chip: %s", ESP.getChipModel());
    LOG_INFO(LOG_CAT_SYSTEM, "CPU Frequency: %d MHz", ESP.getCpuFreqMHz());
    LOG_INFO(LOG_CAT_SYSTEM, "Flash Size: %d bytes", ESP.getFlashChipSize());
    LOG_INFO(LOG_CAT_SYSTEM, "Free Heap: %d bytes", ESP.getFreeHeap());
    LOG_INFO(LOG_CAT_SYSTEM, "Free PSRAM: %d bytes", ESP.getFreePsram());
    LOG_INFO(LOG_CAT_SYSTEM, "SDK Version: %s", ESP.getSdkVersion());
    LOG_INFO(LOG_CAT_SYSTEM, "Build: %s %s", __DATE__, __TIME__);
    LOG_INFO(LOG_CAT_SYSTEM, "==========================");
}

// Log rotation and management
static const char* _logFileName = nullptr;
static bool _logToFile = false;

void enableFileLogging(const char* filename) {
    _logFileName = filename;
    _logToFile = true;
    LOG_INFO(LOG_CAT_SYSTEM, "File logging enabled: %s", filename);
}

void disableFileLogging() {
    _logToFile = false;
    _logFileName = nullptr;
    LOG_INFO(LOG_CAT_SYSTEM, "File logging disabled");
}

// Remote logging support (MQTT/ESP-NOW)
static bool _remoteLoggingEnabled = false;
static char _remoteLogTopic[64] = {0};

void enableRemoteLogging(const char* topic) {
    strncpy(_remoteLogTopic, topic, sizeof(_remoteLogTopic) - 1);
    _remoteLoggingEnabled = true;
    LOG_INFO(LOG_CAT_SYSTEM, "Remote logging enabled: %s", topic);
}

void disableRemoteLogging() {
    _remoteLoggingEnabled = false;
    LOG_INFO(LOG_CAT_SYSTEM, "Remote logging disabled");
}

// Log statistics

void getLogStatistics(uint32_t* counts, uint32_t* total) {
    for (size_t i = 0; i < LEVEL_COUNT; i++) {
        counts[i] = _logCounts[i];
    }
    *total = _totalLogs;
}

void resetLogStatistics() {
    for (size_t i = 0; i < LEVEL_COUNT; i++) {
        _logCounts[i] = 0;
    }
    _totalLogs = 0;
}

void logStatistics() {
    LOG_INFO(LOG_CAT_SYSTEM, "=== Log Statistics ===");
    LOG_INFO(LOG_CAT_SYSTEM, "Total logs: %lu", _totalLogs);
    for (size_t i = 0; i < LEVEL_COUNT; i++) {
        if (_logCounts[i] > 0) {
            LOG_INFO(LOG_CAT_SYSTEM, "%s: %lu", _levelNames[i], _logCounts[i]);
        }
    }
    LOG_INFO(LOG_CAT_SYSTEM, "=====================");
}


// Configuration from your existing config system
void setupLoggingFromConfig() {
    // Example integration with your existing config system
    // This would use your GETM_w() macros
    
    // Set global level
    // String logLevel = GETM_w("logging", "level");
    // setLogLevelFromString(logLevel.c_str());
    
    // Set category levels
    // String motorLevel = GETM_w("logging", "motor_level");
    // setCategoryLogLevelFromString(LOG_CAT_MOTOR, motorLevel.c_str());
    
    // Set output options
    // setLogIncludeTimestamp(GETM_w("logging", "include_timestamp") == "true");
    // setLogIncludeLocation(GETM_w("logging", "include_location") == "true");
    
    // Enable remote logging if configured
    // if (GETM_w("logging", "mqtt_enabled") == "true") {
    //     enableRemoteLogging(GETM_w("logging", "mqtt_topic").c_str());
    // }
    
    // Enable file logging if configured
    // if (GETM_w("logging", "file_enabled") == "true") {
    //     enableFileLogging(GETM_w("logging", "file_name").c_str());
    // }
    
    LOG_INFO(LOG_CAT_SYSTEM, "Logging system initialized");
    dumpLogConfig();
}
