/* 
This program is the same as the StopLight State Machine from an
earlier lab but instead uses interrupts to improve performance.

This program controls a stop light in a 4-way intersection.
Green signals are long, followed by a short yellow, then
to a short red. A user can press a button to push the system 
into an "emergency" state where for a period of time, both 
directions receive flashing red lights.

You can think of each loop (of the infinite while loop) as a
heartbeat of the system (also called a 'tick'). Parts of this
program that use 'time' will use 'ticks' instead. For example,
instead of waiting X seconds to transition from GREEN to YELLOW,
we wait Y ticks to transition. We use the TICKS_PER_SECOND symbol
to relate seconds and ticks.

This program uses the Arduino Framework. 
*/

#include <Arduino.h>
#include <stdint.h>

// Additional Library that gives us the STM32Timer class to control timer modules
#include <STM32TimerInterrupt.h>

// Application Constants
#define FSM_TICK_TIME_MS    50      // Execute FSM every 50ms
#define EMERGENCY_DURATION  1000    // units of 'ticks'
#define MAX_NORM_STATES     5       // 0-5 (6 total)
#define MAX_EMER_STATES     1       // 0-1 (2 total)
#define TIME_RR             100     // units of 'ticks'
#define TIME_RY             200
#define TIME_RG             400
#define TIME_EM             50

// Hardware Assignments
#define PIN_LED             LED_BUILTIN     // Onboard LED
#define PIN_EMERGENCY       PC13            // Onboard button (blue button) in pullup mode

// North/South Light
#define PIN_RED_1           D5
#define PIN_YELLOW_1        D6
#define PIN_GREEN_1         D7

// East/West Light
#define PIN_RED_2           D8
#define PIN_YELLOW_2        D9
#define PIN_GREEN_2         D10

// Instantiate Timer Object
STM32Timer fsm_timer(TIM6);

// Timer ISR Prototype
void fsm_interval_ISR();

// Button ISR Prototype
void EmergencyButtonISR();

// volatile global variable for FSM tick
volatile bool DoFSM = false;
// volatile global for the button flag
volatile bool DoButton = false;

int main()
{
    // Setup Section

    // Init Arduino Framework
    init();

    // Configure Pins (LED's are outputs)
    pinMode(PIN_RED_1,      OUTPUT);
    pinMode(PIN_YELLOW_1,   OUTPUT);
    pinMode(PIN_GREEN_1,    OUTPUT);
    pinMode(PIN_RED_2,      OUTPUT);
    pinMode(PIN_YELLOW_2,   OUTPUT);
    pinMode(PIN_GREEN_2,    OUTPUT);

    // Configure Button Input Pin
    // The built-in button on our dev board is hardwired to a pull-up resistor (not via software).
    // We must therefore tell the software to 'not' use an internal pull-up resistor.
    pinMode(PIN_EMERGENCY, INPUT);

    // Program Constants

    // Lookup table of all streetlight combinations
    // These array values are represented as binary values!
    // A 0 bit indicates the LED should be OFF and a 1 bit indicates is should be ON.
    // LED Bit Order: g2,y2,r2,g1,y1,r1
    uint8_t normalSequence[] = {
        0b001001,                   // normalSequence[0]
        0b001100,                   // normalSequence[1]
        0b001010,                   // normalSequence[2]
        0b001001,                   // normalSequence[3]
        0b100001,                   // normalSequence[4]
        0b010001                    // normalSequence[5]
    };

    // In VS Code you can hover your mouse over symbol names to see what their values are.

    // The number of ticks each light state should be shown
    uint16_t normalSequenceTimes[] = {
        TIME_RR,
        TIME_RG,
        TIME_RY,
        TIME_RR,
        TIME_RG,
        TIME_RY
    };

    uint8_t emergencySequence[] = {
        0b001001,
        0b000000
    };

    uint16_t emergencySequenceTimes[] = {
        TIME_EM,
        TIME_EM
    };

    // Instantiate/Initialize Variables

    int16_t ticksRemaining = 0;
    uint8_t state = 0;
    uint16_t emergencyTime = 0;
    uint8_t newLightPattern = 0;
    bool bitCheck = 0;

    // Initialize timer
    fsm_timer.attachInterruptInterval(1000*FSM_TICK_TIME_MS, fsm_interval_ISR);

    // Attach button interrupt
    attachInterrupt(PIN_EMERGENCY, EmergencyButtonISR, FALLING); // pullup will generate falling edge when button pressed

    // Main Loop
    while (true) {

        // This code is the replacement for the delay() function that was normally at the end of the FSM
        while(!DoFSM){
          // do nothing until the timer says we should execute the FSM.
          // In an advanced system, we would put the CPU to sleep to save energy. But for us, we will just tell
          // the CPU to execute nothing as fast as possible.
        }

        // We only get here when the timer says we can advance the FSM.
        // Lower the DoFSM flag so we can let the interrupt raise it again for the next cycle.
        DoFSM = false;

        // Now check if any of the other interrupt flags have been raised
        if (DoButton){
          // Button is pushed
          emergencyTime = EMERGENCY_DURATION;
          ticksRemaining = 0;
          // also lower the flag
          DoButton = false;
        }

        ticksRemaining--; // Decrement by 1

        // Second, use logic and perform actions

        if (emergencyTime > 0) {
            // Emergency Operation Mode

            emergencyTime--;
            if (emergencyTime <= 0) {
                // Done with emergency mode
                state = 0;
                ticksRemaining = 0;
            }

            if (ticksRemaining < 0) {
                state++;
                if (state > MAX_EMER_STATES) {
                    state = 0;
                }
                newLightPattern = emergencySequence[state]; // Get a new light combination
                ticksRemaining = emergencySequenceTimes[state]; // Update to new corresponding duration for state
            }

        } else {
            // Normal Operation Mode

            if (ticksRemaining < 0) {
                state++;
                if (state > MAX_NORM_STATES) {
                    state = 0;
                }
                newLightPattern = normalSequence[state]; // Get a new light combination
                ticksRemaining = normalSequenceTimes[state]; // Update to new corresponding duration for state
            }
        }

        // Apply the new stoplight pattern
        // The bitRead function will look at the binary value of newLightPattern taken from the
        // normalSequence or errorSequence arrays and return a specific bit's value (1 or 0).
        // The syntax looks like: bitRead(BinaryValue, BitPosition)

        bitCheck = bitRead(newLightPattern, 0);
        digitalWrite(PIN_RED_1, bitCheck);
        bitCheck = bitRead(newLightPattern, 1);
        digitalWrite(PIN_YELLOW_1, bitCheck);
        bitCheck = bitRead(newLightPattern, 2);
        digitalWrite(PIN_GREEN_1, bitCheck);

        bitCheck = bitRead(newLightPattern, 3);
        digitalWrite(PIN_RED_2, bitCheck);
        bitCheck = bitRead(newLightPattern, 4);
        digitalWrite(PIN_YELLOW_2, bitCheck);
        bitCheck = bitRead(newLightPattern, 5);
        digitalWrite(PIN_GREEN_2, bitCheck);

    }
}

void EmergencyButtonISR(){
  // Raise a flag to signal that a button has been pressed
  DoButton = true;
}

void fsm_interval_ISR(){
  // Raise a flag for the FSM to read
  DoFSM = true;
}