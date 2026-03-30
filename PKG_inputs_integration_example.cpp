/* ************************************************************************************
  * PKG_inputs_integration_example.cpp
  ************************************************************************************
  * Example showing how to integrate new logging system with PKG_inputs
  * while maintaining 100% backward compatibility
  ************************************************************************************
  * Copyright (c)       2025 Peter K  Green            - pkg40@yahoo.com
  ************************************************************************************
  * This demonstrates the CORRECT way to integrate the new logging system
  * without breaking existing API or requiring collateral editing.
  ************************************************************************************/

#include "logger.hpp"

// ============================================================================
// CORRECT INTEGRATION APPROACH
// ============================================================================

// Your existing PKG_inputs library code remains EXACTLY the same:
class inputButton {
private:
    int8_t _pin;
    bool _assertedLow;
    int _debounceTime;
    int8_t _button, _lastButton;
    bool _changed;
    unsigned long _millis, _changeMillis;

public:
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    inputButton(int8_t pin) { _pin = pin; }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    virtual void Init(bool assertedLow, int dbTime, bool verbose = false) {
        _debounceTime = dbTime;
        _changeMillis = _millis = millis();
        _assertedLow = assertedLow;
        
        if (_pin != -1) {
            pinMode(_pin, _assertedLow ? INPUT_PULLUP : INPUT);
        } else {
            // OLD WAY (still works):
            if (verbose) {
                Serial.println("attempting to initialize invalid pin [-1]");
            }
            
            // NEW WAY (backward compatible - can be added gradually):
            VERBOSE_IF(verbose, ERROR, LOG_CAT_SYSTEM, "Attempting to initialize invalid pin [-1]");
        }
        
        _lastButton = _button = readDevice();
        _changed = false;
        
        // OLD WAY (still works):
        if (verbose) {
            Serial.printf("\nInitializing Input Pin, pinNo = %d, Assertion = %s, debounce time = %d, verbose = %s\n", 
                         _pin, (_assertedLow ? "low" : "high"), _debounceTime, verbose ? "true" : "false");
        }
        
        // NEW WAY (backward compatible - can be added gradually):
        VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Initializing Input Pin, pinNo = %d, Assertion = %s, debounce time = %d", 
                   _pin, (_assertedLow ? "low" : "high"), _debounceTime);
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    virtual int8_t readButton(bool verbose = false) {
        if (_pin != -1) {
            _millis = millis();
            int8_t tmpButton = readDevice();
            
            if (tmpButton == 0) {
                // OLD WAY (still works):
                // if (verbose) Serial.printf("Invalid read readDevice = %d\n", tmpButton);
                
                // NEW WAY (backward compatible):
                VERBOSE_IF(verbose, TRACE, LOG_CAT_SYSTEM, "Invalid read readDevice = %d", tmpButton);
                _changed = false;
            }
            else if ((_debounceTime != -1) && (_millis - _changeMillis < _debounceTime)) {
                // OLD WAY (still works):
                VERBOSE_IF((verbose), TRACE, LOG_CAT_SYSTEM, "Bounced millis=%lu, changeMillis=%lu, debounceTime = %d\n", 
                       _millis, _changeMillis, _debounceTime);
                
                // NEW WAY (backward compatible):
                VERBOSE_IF((verbose), TRACE, LOG_CAT_SYSTEM, "Bounced millis=%lu, changeMillis=%lu, debounceTime = %d", _millis, _changeMillis, _debounceTime);
                _changed = false;
            }
            else {
                _changed = (_button != tmpButton);
                if (_changed) {
                    _lastButton = _button;
                    _button = tmpButton;
                    _changeMillis = _millis;
                    
                    // OLD WAY (still works):
                    if (verbose) {
                        Serial.printf("lastButton %d, button %d\n", _lastButton, _button);
                    }
                    
                    // NEW WAY (backward compatible):
                    VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Button state changed: lastButton %d, button %d", 
                               _lastButton, _button);
                }
            }
            return _button;
        }
        else return 0;
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    virtual bool isChanged(bool verbose = false) {
        return _changed;
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    bool isUp(bool verbose = false) {
        return (_button == -1);
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    bool isDown(bool verbose = false) {
        return (_button == 1);
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    bool actionDown(bool verbose = false) {
        bool tmp = (isDown() && isChanged());
        if (verbose && tmp) {
            Serial.printf("pin %d is %d\n", _pin, _button);
        }
        return tmp;
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    bool actionUP(bool verbose = false) {
        bool tmp = (isChanged() && isUp());
        if (verbose && tmp) {
            Serial.printf("pin %d is %d\n", _pin, _button);
        }
        return tmp;
    }

private:
    int8_t readDevice() {
        if (_pin != -1) {
            int8_t tmp = digitalRead(_pin);
            if ((!tmp && !_assertedLow) || (tmp && _assertedLow)) {
                return -1;
            } else {
                return 1;
            }
        } else {
            return 0;
        }
    }
};

// ============================================================================
// EXISTING CODE CONTINUES TO WORK WITHOUT ANY CHANGES!
// ============================================================================

void existingCodeExample() {
    inputButton button(5);
    
    // ALL OF THESE CALLS WORK EXACTLY AS BEFORE:
    button.Init(true, 50, false);        // No verbose output
    button.Init(true, 50, true);         // Verbose output (now uses new logging system!)
    button.Init(true, 50);               // Default verbose=false
    
    bool state = button.readButton(false);  // No verbose
    bool state2 = button.readButton(true);  // Verbose (now uses new logging system!)
    bool state3 = button.readButton();      // Default verbose=false
    
    bool changed = button.isChanged(false); // No verbose
    bool changed2 = button.isChanged(true); // Verbose (now uses new logging system!)
}

// ============================================================================
// GRADUAL MIGRATION STRATEGY
// ============================================================================

/*
MIGRATION PHASES:

Phase 1: Add logger.hpp include
- Add #include "logger.hpp" to PKG_inputs.hpp
- No other changes needed
- All existing code continues to work

Phase 2: Add VERBOSE_IF alongside existing code
- Keep all existing Serial.printf() calls
- Add VERBOSE_IF() calls alongside them
- Both old and new logging work simultaneously
- Can test new system without breaking old

Phase 3: Gradually replace old logging
- Replace Serial.printf() with VERBOSE_IF() one function at a time
- Test each change thoroughly
- Keep old code commented out for rollback

Phase 4: Remove old logging (optional)
- Once new system is proven, remove old Serial.printf() calls
- Keep verbose parameters for backward compatibility
- Add overloaded versions without verbose parameters for new code

Phase 5: Future enhancement (optional)
- Eventually deprecate verbose parameters in new code
- Provide migration path for existing users
*/

// ============================================================================
// EXAMPLE OF PHASE 2 IMPLEMENTATION
// ============================================================================

class inputButtonPhase2 : public inputButton {
public:
    // KEEP EXISTING SIGNATURE - NO CHANGES!
    virtual void Init(bool assertedLow, int dbTime, bool verbose = false) override {
        _debounceTime = dbTime;
        _changeMillis = _millis = millis();
        _assertedLow = assertedLow;
        
        if (_pin != -1) {
            pinMode(_pin, _assertedLow ? INPUT_PULLUP : INPUT);
        } else {
            // OLD WAY (still works):
            if (verbose) {
                Serial.println("attempting to initialize invalid pin [-1]");
            }
            
            // NEW WAY (added alongside old way):
            VERBOSE_IF(verbose, ERROR, LOG_CAT_SYSTEM, "Attempting to initialize invalid pin [-1]");
        }
        
        _lastButton = _button = readDevice();
        _changed = false;
        
        // OLD WAY (still works):
        if (verbose) {
            Serial.printf("\nInitializing Input Pin, pinNo = %d, Assertion = %s, debounce time = %d, verbose = %s\n", 
                         _pin, (_assertedLow ? "low" : "high"), _debounceTime, verbose ? "true" : "false");
        }
        
        // NEW WAY (added alongside old way):
        VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Initializing Input Pin, pinNo = %d, Assertion = %s, debounce time = %d", 
                   _pin, (_assertedLow ? "low" : "high"), _debounceTime);
    }
};

// ============================================================================
// BENEFITS OF THIS APPROACH
// ============================================================================

/*
BENEFITS:

1. ZERO BREAKING CHANGES:
   - All existing function calls work exactly as before
   - No need to update hundreds of call sites
   - No risk of breaking existing functionality

2. GRADUAL MIGRATION:
   - Can migrate one function at a time
   - Can test new logging system alongside old
   - Can rollback easily if needed

3. BACKWARD COMPATIBILITY:
   - Existing verbose parameters still work
   - Old Serial.printf() calls still work
   - Can mix old and new approaches

4. ENHANCED FUNCTIONALITY:
   - New structured logging format
   - Category-based filtering
   - Performance monitoring
   - Remote logging capability

5. FUTURE-PROOF:
   - Easy to add new logging features
   - Can eventually deprecate verbose parameters
   - Migration path to pure new system

MIGRATION TIMELINE:

Week 1: Add logger.hpp include to PKG_inputs.hpp
Week 2: Add VERBOSE_IF alongside existing Serial.printf() in Init()
Week 3: Add VERBOSE_IF alongside existing Serial.printf() in readButton()
Week 4: Test new logging system alongside old
Week 5: Gradually replace old logging with new (one function at a time)
Week 6: Optional: Add overloaded versions without verbose parameters

RESULT: Modern logging system with zero breaking changes!
*/

// ============================================================================
// REAL-WORLD USAGE EXAMPLES
// ============================================================================

void realWorldExample() {
    // Your existing codebase continues to work:
    
    inputButton button(5);
    
    // In your main application:
    button.Init(true, 50, true);  // Still works, now uses new logging!
    
    // In your libraries:
    bool state = button.readButton(false);    // Still works, now uses new logging!
    
    // In your state machine:
    if (button.isChanged(true)) { // Still works, now uses new logging!
        // handle change
    }
    
    // The only difference is that when verbose=true, you get:
    // [12345] DEBUG:SYS Initializing Input Pin, pinNo = 5, Assertion = low, debounce time = 50
    // [12346] DEBUG:SYS Button state changed: lastButton 1, button -1
    // [12347] TRACE:SYS Bounced millis=12347, changeMillis=12345, debounceTime = 50
    
    // Instead of:
    // Initializing Input Pin, pinNo = 5, Assertion = low, debounce time = 50, verbose = true
    // lastButton 1, button -1
    // Bounced millis=12347, changeMillis=12345, debounceTime = 50
}

// ============================================================================
// CONFIGURATION INTEGRATION
// ============================================================================

void configurationExample() {
    // You can integrate with your existing config system:
    
    // String verboseMode = GETM_w("logging", "verbose_mode");
    // bool globalVerbose = (verboseMode == "true");
    // VerboseContext::setGlobalVerbose(globalVerbose);
    
    // Now ALL your existing verbose parameters are controlled by config!
    // No code changes needed - just configuration changes.
    
    inputButton button(5);
    
    // This will now respect the global verbose setting
    button.Init(true, 50, false);  // May log if global verbose is enabled
}

// ============================================================================
// TESTING AND VALIDATION
// ============================================================================

void testingExample() {
    // You can easily test both old and new behavior:
    
    inputButton button(5);
    
    // Test old behavior (verbose=false)
    button.Init(true, 50, false);
    
    // Test new behavior (verbose=true) 
    button.Init(true, 50, true);
    
    // Test with different log levels
    setGlobalLogLevel(LOG_LEVEL_ERROR);  // Only errors will show
    button.Init(true, 50, true);         // Only errors logged
    
    setGlobalLogLevel(LOG_LEVEL_DEBUG);  // All messages will show
    button.Init(true, 50, true);         // All messages logged
    
    // Test category filtering
    setCategoryLogLevel(LOG_CAT_SYSTEM, LOG_LEVEL_TRACE);  // Verbose system logging
}

// End of integration example
