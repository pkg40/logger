# Unified Logging Control System

A header-only logging system designed for embedded systems (ESP32/ESP8266) that provides structured logging with zero library dependencies and full backward compatibility.

## Features

- **Zero Library Dependencies**: Header-only design, no coupling between libraries
- **Backward Compatible**: Works with existing verbose parameter patterns
- **Structured Output**: Easy to parse and post-process logs
- **Category Filtering**: Enable/disable logging per subsystem
- **Performance Monitoring**: Built-in timing and memory tracking
- **Cross-Platform**: Supports both ESP32 and ESP8266
- **Memory Efficient**: Zero overhead when disabled, minimal overhead when enabled

## Quick Start

### 1. Include the Header
In any library file:
```cpp
#include "logger.hpp"
```

### 2. Use with Existing Code
Your existing code continues to work exactly as before:
```cpp
void myFunction(bool verbose = false) {
    // OLD WAY (still works):
    if (verbose) {
        Serial.printf("Processing data: %d\n", value);
    }
    
    // NEW WAY (backward compatible):
    VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Processing data: %d", value);
}
```

### 3. Configure in Main Application
In your main application file:
```cpp
#include "loggerImpl.cpp"  // Include the implementation

void setup() {
    // Configure logging
    setGlobalLogLevel(LOG_LEVEL_DEBUG);
    setCategoryLogLevel(LOG_CAT_MOTOR, LOG_LEVEL_TRACE);
    
    // Your existing setup code...
}
```

## Log Levels

- `LOG_LEVEL_NONE` (0): No logging (acts as a disabled state)
- `LOG_LEVEL_CRITICAL` (1): Always-on critical alerts
- `LOG_LEVEL_ERROR` (2): Error conditions
- `LOG_LEVEL_WARN` (3): Warning conditions
- `LOG_LEVEL_INFO` (4): Informational messages
- `LOG_LEVEL_DEBUG` (5): Debug-level messages
- `LOG_LEVEL_TRACE` (6): Trace-level messages

## Log Categories

- `LOG_CAT_SYSTEM`: General system messages
- `LOG_CAT_MOTOR`: Motor control related
- `LOG_CAT_WIFI`: WiFi and network
- `LOG_CAT_MQTT`: MQTT communication
- `LOG_CAT_DISPLAY`: Display and UI
- `LOG_CAT_CONFIG`: Configuration management
- `LOG_CAT_STATE`: State machine
- `LOG_CAT_EEPROM`: EEPROM operations
- `LOG_CAT_ESP_NOW`: ESP-NOW communication

## Backward Compatibility

This system is designed to work with your existing verbose parameter patterns:

```cpp
// Your existing function signatures work unchanged:
void Init(bool assertedLow, int dbTime, bool verbose = false);
bool readButton(bool verbose = false);
bool isChanged(bool verbose = false);

// All existing calls work exactly as before:
button.Init(true, 50, false);        // No verbose output
button.Init(true, 50, true);         // Verbose output (now uses new logging!)
button.Init(true, 50);               // Default verbose=false
```

## Migration Strategy

### Phase 1: Add Include (Week 1)
```cpp
// In your library header:
#include "logger.hpp"
```
No other changes needed. All existing code continues to work.

### Phase 2: Add New Logging (Week 2-3)
```cpp
void myFunction(bool verbose = false) {
    // Keep existing code:
    if (verbose) {
        Serial.printf("Processing: %d\n", value);
    }
    
    // Add new logging alongside:
    VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Processing: %d", value);
}
```

### Phase 3: Test and Validate (Week 4)
Test both old and new logging systems working together.

### Phase 4: Gradual Replacement (Week 5-6)
Replace old logging with new logging one function at a time.

### Phase 5: Optional Enhancement (Week 7+)
Add overloaded versions without verbose parameters for new code.

## Configuration

### Global Configuration
```cpp
setGlobalLogLevel(LOG_LEVEL_DEBUG);
setLogIncludeTimestamp(true);
setLogIncludeLocation(false);
setLogOutput(&Serial);
```

### Category-Specific Configuration
```cpp
setCategoryLogLevel(LOG_CAT_MOTOR, LOG_LEVEL_TRACE);
setCategoryLogLevel(LOG_CAT_WIFI, LOG_LEVEL_ERROR);
```

### From Configuration File
```cpp
// Integration with your existing config system
String logLevel = GETM_w("logging", "level");
setLogLevelFromString(logLevel.c_str());
```

## Output Format

The new system provides structured output:
```
[12345] INFO:MOTOR Processing motor speed: 150
[12346] DEBUG:STATE State transition: IDLE -> RUNNING
[12347] ERROR:WIFI Connection failed: timeout
```

Instead of the old ad-hoc format:
```
Processing motor speed: 150
State transition: IDLE -> RUNNING
Connection failed: timeout
```

## Performance

- **Zero overhead when disabled**: Logging is completely compiled out when level is set to NONE
- **Minimal overhead when enabled**: Only timestamp and string formatting
- **No dynamic allocation**: Uses static buffer for log messages
- **Fast category checking**: Simple integer comparison

## Examples

See the `examples/` directory for:
- `basicUsage.cpp`: Basic logging examples
- `backwardCompatibility.cpp`: How to maintain existing APIs
- `migrationExample.cpp`: Step-by-step migration guide

## Integration with Existing Libraries

This system is designed to integrate with your existing libraries without breaking changes:

```cpp
// In PKG_inputs library:
#include "logger.hpp"

void inputButton::Init(bool assertedLow, int dbTime, bool verbose = false) {
    // Existing code continues to work:
    if (verbose) {
        Serial.printf("Initializing pin %d\n", _pin);
    }
    
    // New logging can be added alongside:
    VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Initializing pin %d", _pin);
}
```

## File Structure

```
lib/logging/
├── src/
│   ├── logger.hpp          # Header-only interface
│   └── logger.hpp          # Main logging system
│   └── loggerImpl.cpp      # Implementation (include in main app)
├── examples/
│   ├── basicUsage.cpp
│   ├── backwardCompatibility.cpp
│   └── migrationExample.cpp
├── test/
│   └── test_logging.cpp
├── documents/
│   └── API_Reference.md
├── library.json
└── README.md
```

## License

MIT License - see LICENSE file for details.

## Contributing

When contributing to this library:
1. Maintain backward compatibility
2. Follow the established migration strategy
3. Test with both old and new logging systems
4. Update documentation for any API changes

## Support

For questions or issues:
- Check the examples in the `examples/` directory
- Review the migration guide in `migrationExample.cpp`
- Open an issue on the project repository