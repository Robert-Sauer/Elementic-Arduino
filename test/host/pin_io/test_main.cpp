// Compile the actual production translation units, not copied/reimplemented logic.
#include "output.cpp"
#include "input.cpp"
#include "ElementicPinAssignment.cpp"

static void reset() {
    OutputCounter = SwitchCounter = 0;
    pinCallCount = mqttFeedback = serialFeedback = dmxWrites = dmxFlushes = 0;
    DMXstartupTimer = 0;
    testMillis = 0;
    for (int i = 0; i < 8; ++i) {
        OutputPin[i] = OutputRelay[i] = OutputType[i] = 0;
        OutputValueActual[i] = OutputValueMemory[i] = 0;
        OutputMinValue[i] = OutputMaxValue[i] = OutputDefaultValue[i] = 0;
        OutputSignalCountdown[i] = OutputChannel[i] = 0;
        OutputSignalLastTickMs[i] = 0;
        SwitchPin[i] = InOutMatrixCouter[i] = SwitchTimer[i] = 0;
        SwitchPressed[i] = SwitchPressedExternal[i] = SwitchDimDirection[i] = false;
        for (int j = 0; j < 8; ++j) InOutMatrix[i][j] = 0;
    }
    for (int i = 0; i < 256; ++i) readLevel[i] = LOW;
}
static bool touchedZero() {
    if (pinCallCount > 1024) return true;
    for (int i = 0; i < pinCallCount; ++i) if (pinCalls[i].pin == 0) return true;
    return false;
}
static void pwm(int pin) {
    OutputCounter = 1; OutputType[1] = 2; OutputPin[1] = pin; OutputValueActual[1] = 3;
    for (int i = 0; i < 3; ++i) output();
    OutputValueActual[1] = 0;
    for (int i = 0; i < 3; ++i) output();
}
static void signal(int pin, int flags) {
    OutputCounter = 1; OutputType[1] = 7; OutputPin[1] = pin;
    OutputDefaultValue[1] = flags; OutputMinValue[1] = 12; OutputValueActual[1] = 1;
    for (int i = 0; i <= 12; ++i) { output10ms(); testMillis += 10; }
}
extern "C" int test_pwm_unassigned() {
    reset(); pwm(0);
    return touchedZero() || pinCallCount != 0 || OutputValueMemory[1] != 0;
}
extern "C" int test_pwm_assigned() {
    reset(); pwm(6);
    const int expected[] = {1, 2, 3, 2, 1, 0};
    if (pinCallCount != 6 || OutputValueMemory[1] != 0) return 1;
    for (int i = 0; i < 6; ++i)
        if (pinCalls[i].kind != 4 || pinCalls[i].pin != 6 || pinCalls[i].value != expected[i]) return 2;
    return 0;
}
extern "C" int test_signal_unassigned() {
    for (int flags = 0; flags < 4; ++flags) {
        reset(); signal(0, flags);
        if (touchedZero() || pinCallCount || OutputSignalCountdown[1] ||
            OutputValueActual[1] || OutputValueMemory[1] || mqttFeedback != 2 || serialFeedback != 1) return flags + 1;
        output10ms();
        if (mqttFeedback != 2 || serialFeedback != 1) return 10;
    }
    return 0;
}
extern "C" int test_signal_assigned() {
    for (int flags = 0; flags < 4; ++flags) {
        reset(); signal(9, flags);
        if (pinCallCount != 13 || OutputSignalCountdown[1] || mqttFeedback != 2 || serialFeedback != 1) return 1;
        for (int i = 0; i < 12; ++i) {
            const int countdown = 12 - i;
            const bool normallyOn = (flags & 1) != 0;
            const bool active = (flags & 2) ? (((countdown % blinkingTimer) < (blinkingTimer / 2)) ^ normallyOn) : !normallyOn;
            if (pinCalls[i].kind != 3 || pinCalls[i].pin != 9 || pinCalls[i].value != (active ? HIGH : LOW)) return 2;
        }
        if (pinCalls[12].value != ((flags & 1) ? HIGH : LOW)) return 3;
    }
    return 0;
}
extern "C" int test_shared_relay_and_setup() {
    reset();
    OutputCounter = 2;
    OutputType[1] = OutputType[2] = 2;
    OutputRelay[1] = OutputRelay[2] = 4;
    OutputValueActual[1] = 2;
    output();
    if (touchedZero() || OutputValueMemory[1] != 1 || pinCallCount != 2) return 1;
    for (int i = 0; i < 2; ++i) if (pinCalls[i].pin != 4 || pinCalls[i].value != HIGH) return 2;
    OutputValueActual[1] = 0; output();
    if (pinCalls[pinCallCount - 1].value != LOW) return 3;
    SwitchCounter = 2; SwitchPin[2] = 5; pinCallCount = 0;
    setrelays();
    if (touchedZero() || pinCallCount != 3 || pinCalls[2].kind != 1 || pinCalls[2].pin != 5) return 4;
    return 0;
}
extern "C" int test_input_unassigned_and_assigned() {
    reset(); SwitchCounter = 2; SwitchPin[2] = 10;
    SwitchPressedExternal[1] = true; readLevel[10] = HIGH; input();
    if (touchedZero() || SwitchPressed[1] || !SwitchPressed[2]) return 1;
    readLevel[10] = LOW; input();
    return touchedZero() || SwitchPressed[2];
}
extern "C" int test_dmx_pinless() {
    reset(); OutputCounter = 1; OutputType[1] = 4; OutputChannel[1] = 5; OutputValueActual[1] = 1;
    output();
    return touchedZero() || pinCallCount || OutputValueMemory[1] != 1 || dmxWrites != 1 || dmxFlushes != 1;
}
extern "C" int test_remove_assignment() {
    reset(); OutputCounter = 1; OutputType[1] = 2; OutputPin[1] = 6; OutputValueActual[1] = 2; output();
    OutputPin[1] = 0; pinCallCount = 0; output();
    return touchedZero() || pinCallCount || OutputValueMemory[1] != 2;
}
extern "C" int test_signal_zero_and_long_duration() {
    const int durations[] = {0, 1, 260};
    for (int duration : durations) {
        reset(); OutputCounter = 1; OutputType[1] = 7; OutputValueActual[1] = 1;
        OutputMinValue[1] = duration & 255; OutputMaxValue[1] = duration >> 8;
        for (int tick = 0; tick <= duration; ++tick) { output10ms(); testMillis += 10; }
        if (touchedZero() || pinCallCount || OutputSignalCountdown[1] ||
            OutputValueActual[1] || mqttFeedback != 2 || serialFeedback != 1) return 1;
    }
    return 0;
}
extern "C" int test_no_global_zero_filter() {
    reset(); digitalWrite(0, HIGH);
    return pinCallCount != 1 || pinCalls[0].pin != 0;
}
extern "C" uint32_t assigned_trace() {
    uint32_t hash = 2166136261U;
    for (int scenario = 0; scenario < 5; ++scenario) {
        reset(); if (scenario == 0) pwm(6); else signal(9, scenario - 1);
        for (int i = 0; i < pinCallCount; ++i) {
            hash = (hash ^ pinCalls[i].kind) * 16777619U;
            hash = (hash ^ pinCalls[i].pin) * 16777619U;
            hash = (hash ^ pinCalls[i].value) * 16777619U;
        }
        hash = (hash ^ mqttFeedback) * 16777619U;
        hash = (hash ^ serialFeedback) * 16777619U;
    }
    return hash;
}
