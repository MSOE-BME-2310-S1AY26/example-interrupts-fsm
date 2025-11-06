# Example Interrupts FSM

This program demonstrates how to implement interrupts in a FSM.

In particular, we will use a Timer ISR to control when the FSM should execute. This will replace the `delay()` function we had at the end of our FSM.

Instead of measuring buttons directly at the beginning of the FSM, we will use button interrupts to raise a flag. The FSM can then read this flag to execute transitions. Don't forget to lower the flag in the FSM!

## Advantages using interrupts:

### Timing Consistency

When we use the `delay()` function, we are always going to delay for a fixed amount of time. This does NOT consider the time it took to execute the states. What if one of our states took a few milliseconds to execute (perhaps it was doing some digital filtering)? The total time that the state machine would cycle is the delay time PLUS the time it took to execute the state - so the state machine's timing interval isn't actually what we wanted.

My using a timer interrupt instead, the timer simply says "it has been 50 milliseconds, you now have permission to execute". The state machine could take 1ms to execute, or 10ms to execute. Regardless of how long it takes, the timer is always going to fire the interrupt after its interval. Timers are pretty much STANDARD PRACTICE for implementing the delay system for a state machine.

### Button Interrupts

As was previously seen in the "polling" version of this code (from a previous lab), we had an issue where if we held the button down the system would freak out and keep registering "multiple button presses." This issue ***does not exist*** for interrupts because interrupts only fire on the rising or falling edges of a digital signal, not its raw state like `digitalRead()`. Whenever the button is pressed, the ISR only fires once and sets a `DoButton` flag. This flag is read by the state machine and executes the button-specific code. 

Note that since interrupts only fire on edges, holding the button only ever generates one edge!