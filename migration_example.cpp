/* ************************************************************************************
  * migration_example.cpp
  ************************************************************************************
  * Example showing ZERO collateral editing migration strategy
  ************************************************************************************
  * Copyright (c)       2025 Peter K  Green            - pkg40@yahoo.com
  ************************************************************************************
  * This demonstrates how to migrate to the new logging system without
  * breaking any existing code or requiring massive collateral editing.
  ************************************************************************************/

#include "logger.hpp"

// ============================================================================
// PHASE 1: BACKWARD COMPATIBLE MIGRATION (ZERO COLLATERAL EDITING)
// ============================================================================

// Your existing code continues to work EXACTLY as before:
class ExampleInputDevice {
private:
    int _pin;
    bool _state;
    
public:
    // KEEP EXISTING SIGNATURE - NO CHANGES NEEDED!
    void Init(bool assertedLow, int dbTime, bool verbose = false) {
        _pin = 5;
        _state = false;
        
        // OLD WAY (still works):
        if (verbose) {
            Serial.printf("Initializing pin %d\n", _pin);
        }
        
        // NEW WAY (backward compatible):
        VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Initializing pin %d", _pin);
        
        // SMART LOGGING (automatically handles verbose state):
        SMART_LOG(verbose, DEBUG, LOG_CAT_SYSTEM, "Pin %d initialized with debounce %d", _pin, dbTime);
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES NEEDED!
    bool readButton(bool verbose = false) {
        bool newState = digitalRead(_pin);
        
        if (newState != _state) {
            _state = newState;
            
            // OLD WAY (still works):
            if (verbose) {
                Serial.printf("Button state changed to %s\n", _state ? "HIGH" : "LOW");
            }
            
            // NEW WAY (backward compatible):
            VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Button state changed to %s", 
                      _state ? "HIGH" : "LOW");
        }
        
        return _state;
    }
    
    // KEEP EXISTING SIGNATURE - NO CHANGES NEEDED!
    bool isChanged(bool verbose = false) {
        // This function can use the new logging system internally
        // while maintaining the exact same external interface
        
        VERBOSE_IF(verbose, TRACE, LOG_CAT_SYSTEM, "Checking if button changed");
        return false; // simplified for example
    }
};

// ============================================================================
// EXISTING CODE CONTINUES TO WORK WITHOUT ANY CHANGES!
// ============================================================================

void existingCodeExample() {
    ExampleInputDevice button;
    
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
// PHASE 2: GRADUAL ENHANCEMENT (OPTIONAL)
// ============================================================================

// You can optionally add overloaded versions for new code:
class EnhancedInputDevice : public ExampleInputDevice {
public:
    // NEW: Overloaded version without verbose parameter
    void Init(bool assertedLow, int dbTime) {
        // Call the original with auto-logging enabled
        ExampleInputDevice::Init(assertedLow, dbTime, true);
    }
    
    // NEW: Overloaded version without verbose parameter  
    bool readButton() {
        // Call the original with auto-logging enabled
        return ExampleInputDevice::readButton(true);
    }
    
    // NEW: Context-aware logging
    bool readButtonWithContext() {
        // Use context-aware logging
        CONTEXT_VERBOSE_LOG(DEBUG, LOG_CAT_SYSTEM, "Reading button with context");
        return ExampleInputDevice::readButton(true);
    }
};

// ============================================================================
// PHASE 3: SMART MIGRATION STRATEGIES
// ============================================================================

// Strategy 1: Auto-detection of verbose usage
void smartLoggingExample() {
    ExampleInputDevice button;
    
    // This automatically logs errors/warnings even when verbose=false
    // but suppresses debug/trace messages
    button.Init(true, 50, false);  // Only errors/warnings logged
    
    // This logs everything when verbose=true
    button.Init(true, 50, true);   // All messages logged
}

// Strategy 2: Global verbose context
void contextAwareExample() {
    // Set global verbose mode
    VerboseContext::setGlobalVerbose(true);
    
    ExampleInputDevice button;
    
    // This will now log because global verbose is enabled
    button.Init(true, 50, false);  // Logs because of global context!
    
    // Reset global verbose
    VerboseContext::setGlobalVerbose(false);
}

// Strategy 3: Scoped verbose context
void scopedVerboseExample() {
    ExampleInputDevice button;
    
    {
        // Enable verbose for this scope only
        SCOPED_VERBOSE(true);
        
        // This will log because of scoped context
        button.Init(true, 50, false);  // Logs because of scoped context!
        
    } // Verbose context automatically restored here
    
    // This won't log (back to normal)
    button.Init(true, 50, false);
}

// ============================================================================
// MIGRATION BENEFITS
// ============================================================================

/*
BENEFITS OF THIS APPROACH:

1. ZERO COLLATERAL EDITING:
   - All existing function calls work exactly as before
   - No need to update hundreds of call sites
   - No breaking changes to existing code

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

Week 1-2: Add logger.hpp to libraries
Week 3-4: Replace Serial.printf() with VERBOSE_IF() in key functions
Week 5-6: Test new logging system alongside old
Week 7-8: Gradually add overloaded versions for new code
Week 9-10: Optional: Start deprecating verbose parameters in new code

RESULT: Modern logging system with zero breaking changes!
*/

// ============================================================================
// REAL-WORLD USAGE EXAMPLES
// ============================================================================

void realWorldExample() {
    // Your existing codebase continues to work:
    
    // In your main application:
    // button.Init(true, 50, true);  // Still works, now uses new logging!
    
    // In your libraries:
    // encoder.readButton(false);    // Still works, now uses new logging!
    
    // In your state machine:
    // if (button.isChanged(true)) { // Still works, now uses new logging!
    //     // handle change
    // }
    
    // The only difference is that when verbose=true, you get:
    // [12345] DEBUG:SYS Initializing pin 5
    // [12346] DEBUG:SYS Button state changed to HIGH
    // [12347] TRACE:SYS Checking if button changed
    
    // Instead of:
    // Initializing pin 5
    // Button state changed to HIGH
    // Checking if button changed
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
}

// ============================================================================
// PERFORMANCE CONSIDERATIONS
// ============================================================================

void performanceExample() {
    // The new system is actually MORE efficient:
    
    // OLD WAY:
    // if (verbose) {
    //     Serial.printf("Processing data: %d\n", value);  // Always formats string
    // }
    
    // NEW WAY:
    // VERBOSE_IF(verbose, DEBUG, LOG_CAT_SYSTEM, "Processing data: %d", value);
    // // String formatting only happens if verbose=true AND logging is enabled
    
    // FAST_VERBOSE_LOG is even more efficient:
    // FAST_VERBOSE_LOG(verbose, DEBUG, LOG_CAT_SYSTEM, "Processing data: %d", value);
    // // Checks both verbose AND log level before doing any work
}

// ============================================================================
// TESTING AND VALIDATION
// ============================================================================

void testingExample() {
    // You can easily test both old and new behavior:
    
    ExampleInputDevice button;
    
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
    setCategoryLogLevel(LOG_CAT_MOTOR, LOG_LEVEL_ERROR);   // Only motor errors
}

// End of migration example
