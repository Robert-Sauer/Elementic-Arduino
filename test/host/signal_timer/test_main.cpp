// Actual output.cpp plus the production safety/deletion blocks, with a controlled clock.
#include "output.cpp"
#include "ElementicPinAssignment.cpp"
static uint8_t OutputRedValue[8], OutputGreenValue[8], OutputBlueValue[8];
static uint8_t OutputRedMemory[8], OutputGreenMemory[8], OutputBlueMemory[8];
static char Output_Name[8][16], Input_Name[8][16];
static int DeleteOutput;
extern "C" void* memset(void* ptr, int value, __SIZE_TYPE__ n) {
    auto p = static_cast<unsigned char*>(ptr);
    for (__SIZE_TYPE__ i = 0; i < n; ++i) p[i] = value;
    return ptr;
}
static char* strcpy(char* dst, const char* src) {
    char* result = dst; while ((*dst++ = *src++)) {} return result;
}
static void ResetDynamicVariables() {}
#include "lifecycle-under-test.inc"

static void resetTimer() {
    ClearRuntimeConfiguration();
    // Isolate each case even on the pre-fix implementation, whose clear is deficient.
    for (int i = 0; i < 8; ++i) OutputSignalCountdown[i] = OutputSignalLastTickMs[i] = 0;
    testMillis = 0; DeleteOutput = 0;
    testFeedbackDelayMs = 0;
    pinCallCount = mqttFeedback = serialFeedback = 0;
}
static void configure(unsigned ticks, int item = 1) {
    OutputCounter = item;
    OutputType[item] = 7; OutputPin[item] = item + 8;
    OutputMinValue[item] = ticks & 255; OutputMaxValue[item] = (ticks >> 8) & 255;
    OutputValueActual[item] = 1;
}
extern "C" int test_full_duration_boundaries() {
    const unsigned durations[] = {1, 255, 256, 3000, 32767, 32768, 60000, 65535};
    for (unsigned ticks : durations) {
        resetTimer(); configure(ticks); testMillis = 100; output10ms();
        if (OutputSignalCountdown[1] != ticks || !OutputValueActual[1]) return 1;
        testMillis = 100U + ticks * 10U - 1U; output10ms();
        if (OutputSignalCountdown[1] != 1 || !OutputValueActual[1] || serialFeedback) return 2;
        ++testMillis; output10ms();
        if (OutputSignalCountdown[1] || OutputValueActual[1] || serialFeedback != 1) return 3;
        output10ms(); if (serialFeedback != 1) return 4;
    }
    return 0;
}
extern "C" int test_ten_ms_pulse_holds_active_level() {
    resetTimer(); configure(1); testMillis = 1000; output10ms();
    if (pinCallCount != 1 || pinCalls[0].value != HIGH || serialFeedback) return 1;
    testMillis = 1009; output10ms();
    if (pinCalls[pinCallCount - 1].value != HIGH || serialFeedback) return 2;
    testMillis = 1010; output10ms();
    return pinCalls[pinCallCount - 1].value != LOW || serialFeedback != 1;
}
extern "C" int test_zero_duration_never_asserts_active_level() {
    resetTimer(); configure(0); output10ms();
    return pinCallCount != 1 || pinCalls[0].value != LOW || serialFeedback != 1;
}
extern "C" int test_slow_start_feedback_does_not_shorten_pulse() {
    resetTimer(); configure(1); testFeedbackDelayMs = 25; testMillis = 1000;
    output10ms(); testFeedbackDelayMs = 0;
    testMillis = 1034; output10ms(); if (!OutputValueActual[1]) return 1;
    testMillis = 1035; output10ms(); return OutputValueActual[1] || serialFeedback != 1;
}
extern "C" int test_scheduler_backlog_does_not_consume_new_timer() {
    resetTimer(); configure(100); uint32_t currentMillis = 1000, LastOutput10msInterval = 0;
    testMillis = currentMillis;
    for (int call = 0; call < 100; ++call) {
        if ((uint32_t)(currentMillis - LastOutput10msInterval) >= 10) {
            LastOutput10msInterval += 10; output10ms();
        }
    }
    if (OutputSignalCountdown[1] != 100 || !OutputValueActual[1]) return 1;
    testMillis = 1999; output10ms(); if (!OutputValueActual[1]) return 2;
    testMillis = 2000; output10ms(); return OutputValueActual[1] || serialFeedback != 1;
}
extern "C" int test_fractional_tick_remainder_is_preserved() {
    resetTimer(); configure(100); output10ms();
    testMillis = 9; output10ms(); if (OutputSignalCountdown[1] != 100) return 1;
    testMillis = 10; output10ms(); if (OutputSignalCountdown[1] != 99) return 2;
    testMillis = 19; output10ms(); if (OutputSignalCountdown[1] != 99) return 3;
    testMillis = 20; output10ms(); return OutputSignalCountdown[1] != 98;
}
extern "C" int test_millis_wraparound() {
    resetTimer(); configure(2); testMillis = 0xfffffff8U; output10ms();
    testMillis = 11; output10ms(); if (!OutputValueActual[1]) return 1;
    testMillis = 12; output10ms(); return OutputValueActual[1] || serialFeedback != 1;
}
extern "C" int test_duration_edit_applies_to_next_trigger() {
    resetTimer(); configure(1000); output10ms();
    OutputMinValue[1] = 1; OutputMaxValue[1] = 0;
    testMillis = 500; output10ms(); if (OutputSignalCountdown[1] != 950) return 1;
    testMillis = 10000; output10ms(); if (OutputValueActual[1]) return 2;
    OutputValueActual[1] = 1; output10ms();
    testMillis = 10009; output10ms(); if (!OutputValueActual[1]) return 3;
    testMillis = 10010; output10ms(); return OutputValueActual[1];
}
extern "C" int test_channels_have_independent_start_times() {
    resetTimer(); configure(10); testMillis = 1000; output10ms();
    configure(10, 2); testMillis = 1050; output10ms();
    testMillis = 1100; output10ms();
    if (OutputValueActual[1] || !OutputValueActual[2]) return 1;
    testMillis = 1150; output10ms(); return OutputValueActual[2] || serialFeedback != 2;
}
extern "C" int test_safe_state_clears_all_timer_slots() {
    resetTimer(); configure(100); testMillis = 1000; output10ms();
    OutputSignalCountdown[7] = 99; OutputSignalLastTickMs[7] = 999;
    SetOutputsSafe();
    for (int i = 0; i < 8; ++i)
        if (OutputSignalCountdown[i] || OutputSignalLastTickMs[i]) return 1;
    return 0;
}
extern "C" int test_reload_clear_cannot_revive_previous_timer() {
    resetTimer(); configure(100); testMillis = 1000; output10ms();
    ClearRuntimeConfiguration();
    if (OutputSignalCountdown[1] || OutputSignalLastTickMs[1]) return 1;
    configure(0); OutputValueActual[1] = 0; pinCallCount = 0; output10ms();
    return pinCallCount != 0;
}
extern "C" int test_delete_moves_active_timer_and_clears_tail() {
    resetTimer(); configure(100); testMillis = 1000; output10ms();
    configure(200, 2); testMillis = 1100; output10ms();
    DeleteOutput = 1; deleteRequestedOutput();
    if (OutputCounter != 1 || OutputSignalCountdown[1] != 200 || OutputSignalLastTickMs[1] != 1100) return 1;
    if (OutputSignalCountdown[2] || OutputSignalLastTickMs[2]) return 2;
    testMillis = 3099; output10ms(); if (!OutputValueActual[1]) return 3;
    testMillis = 3100; output10ms(); return OutputValueActual[1];
}
extern "C" int test_delete_last_slot_clears_timer() {
    resetTimer(); configure(100); testMillis = 1000; output10ms();
    DeleteOutput = 1; deleteRequestedOutput();
    return OutputCounter || OutputSignalCountdown[1] || OutputSignalLastTickMs[1];
}
