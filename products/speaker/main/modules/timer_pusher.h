/* timer_pusher.h
 * Declarations for the periodic webhook pusher.
 */
#pragma once

// C++ declarations for the periodic webhook pusher.
// These functions are implemented in C++ (timer_pusher.cc).
void timer_pusher_start();
void timer_pusher_stop();

// Interval in milliseconds between webhook posts. Change as needed.
#ifndef TIMER_PUSH_INTERVAL_MS
#define TIMER_PUSH_INTERVAL_MS 10000
#endif
