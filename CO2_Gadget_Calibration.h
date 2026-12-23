// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_Calibration_h
#define CO2_Gadget_Calibration_h

// History of the last CO2 readings, to know if the air has been stable for long enough to calibrate
// the sensor. It is always updated, so a calibration does not have to wait if the condition was
// already met when it was requested. No Arduino dependencies: it can be tested on a computer.
// See: https://github.com/melkati/CO2-Gadget/issues/41 and issues/289

#include <stdint.h>
#include <string.h>

// Limits to consider the air stable. The percentage applies when it is greater than the ppm.
#define CAL_MAX_SPREAD_PPM 30  // Between the lowest and the highest reading
#define CAL_MAX_SPREAD_PCT 5
#define CAL_MAX_DRIFT_PPM 10  // Between the averages of the older and the newer half
#define CAL_MAX_DRIFT_PCT 2

// Every group starts at least 1/6 of the window after the previous one, so 7 cover the window.
#define CAL_HISTORY_GROUPS 7

struct CalReadingsGroup {
    uint32_t startSec;  // Time of its first reading
    uint32_t sum;
    uint16_t count;
    uint16_t minPpm;
    uint16_t maxPpm;
};

struct CalHistory {
    CalReadingsGroup groups[CAL_HISTORY_GROUPS];  // Oldest first
    uint8_t used;
    bool firstDiscarded;  // The first reading after the sensor starts is not valid
    bool continuous;      // Way of measuring of these readings: not mixed with the other one
    uint16_t windowSec;
    uint32_t lastSec;
};

enum CalAirState : uint8_t { CAL_AIR_COLLECTING = 0, CAL_AIR_UNSTABLE = 1, CAL_AIR_STABLE = 2 };

struct CalAir {
    CalAirState state;
    uint16_t readings;    // Readings in the window
    uint32_t spanSec;     // Time between the first and the last one
    uint16_t spreadPpm;
    uint16_t driftPpm;
};

inline void calHistoryAdd(CalHistory &h, uint32_t nowSec, uint16_t ppm, bool continuous, uint16_t windowSec, uint32_t maxGapSec) {
    if ((h.windowSec != windowSec) || (h.continuous != continuous)) {
        memset(&h, 0, sizeof(h));
        h.windowSec = windowSec;
        h.continuous = continuous;
    }
    if (!h.firstDiscarded) {
        h.firstDiscarded = true;
        return;
    }
    if (ppm == 0) return;
    if (h.used && (nowSec - h.lastSec > maxGapSec)) h.used = 0;
    h.lastSec = nowSec;
    if (!h.used || (nowSec - h.groups[h.used - 1].startSec >= (windowSec + 5u) / 6)) {
        if (h.used == CAL_HISTORY_GROUPS) {
            memmove(&h.groups[0], &h.groups[1], sizeof(h.groups[0]) * (CAL_HISTORY_GROUPS - 1));
            h.used--;
        }
        h.groups[h.used++] = {nowSec, 0, 0, ppm, ppm};
    }
    CalReadingsGroup &g = h.groups[h.used - 1];
    g.sum += ppm;
    g.count++;
    if (ppm < g.minPpm) g.minPpm = ppm;
    if (ppm > g.maxPpm) g.maxPpm = ppm;
}

// Evaluates the shortest recent period that has the time and the readings required.
inline CalAir calHistoryEvaluate(const CalHistory &h, uint16_t minReadings) {
    CalAir air = {CAL_AIR_COLLECTING, 0, 0, 0, 0};
    uint16_t lowest = UINT16_MAX, highest = 0;
    int8_t first = h.used;
    bool complete = false;
    while ((first > 0) && !complete) {
        const CalReadingsGroup &g = h.groups[--first];
        air.readings += g.count;
        air.spanSec = h.lastSec - g.startSec;
        if (g.minPpm < lowest) lowest = g.minPpm;
        if (g.maxPpm > highest) highest = g.maxPpm;
        complete = (air.readings >= minReadings) && (air.spanSec >= h.windowSec);
    }
    if (!air.readings) return air;
    air.spreadPpm = highest - lowest;

    uint32_t sum[2] = {0, 0}, count[2] = {0, 0};
    const uint8_t middle = first + (h.used - first) / 2;
    for (uint8_t i = first; i < h.used; i++) {
        sum[i >= middle] += h.groups[i].sum;
        count[i >= middle] += h.groups[i].count;
    }
    const uint32_t newer = sum[1] / count[1];
    const uint32_t older = count[0] ? sum[0] / count[0] : newer;
    air.driftPpm = (newer > older) ? newer - older : older - newer;
    if (!complete) return air;

    const uint32_t pctSpread = newer * CAL_MAX_SPREAD_PCT / 100, pctDrift = newer * CAL_MAX_DRIFT_PCT / 100;
    const uint32_t maxSpread = (pctSpread > CAL_MAX_SPREAD_PPM) ? pctSpread : CAL_MAX_SPREAD_PPM;
    const uint32_t maxDrift = (pctDrift > CAL_MAX_DRIFT_PPM) ? pctDrift : CAL_MAX_DRIFT_PPM;
    air.state = ((air.spreadPpm <= maxSpread) && (air.driftPpm <= maxDrift)) ? CAL_AIR_STABLE : CAL_AIR_UNSTABLE;
    return air;
}

#endif  // CO2_Gadget_Calibration_h
