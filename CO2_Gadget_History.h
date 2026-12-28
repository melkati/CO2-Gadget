// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CO2_Gadget_History_h
#define CO2_Gadget_History_h

// The history of a measurement as the charts and the statistics of the screens need it. It reads the buffers of
// CO2_Gadget_CircularBufferManager.h, one value per minute, or the short history of the low power mode.
// Nothing here depends on the type of display. Only for the main loop, which is the one that writes the buffers.

#define HISTORY_GAP UINT16_MAX  // No data
#define HISTORY_MAX_HOURS 24

enum HistoryStat : uint8_t {  // Same order as screenStatNames
    STAT_NONE,
    STAT_MIN,
    STAT_MAX,
    STAT_AVERAGE,
    STAT_PERIOD  // Hours that the chart covers now
};

// The buffers are lost in deep sleep. In low power mode, the CO2 averages of 15 minutes stay in RTC memory
#define SLEEP_HISTORY_INTERVAL 900  // Seconds
#define SLEEP_HISTORY_POINTS (HISTORY_MAX_HOURS * 3600 / SLEEP_HISTORY_INTERVAL)

struct SleepHistory {
    uint32_t end;  // Uptime in seconds of the end of the current interval, or 0 before the first one
    uint32_t sum;  // Readings of the current interval
    uint16_t samples;
    uint16_t count;
    uint16_t values[SLEEP_HISTORY_POINTS];  // The oldest one first

    void push(uint16_t value) {
        if (count == SLEEP_HISTORY_POINTS) memmove(values, values + 1, --count * sizeof(values[0]));
        values[count++] = value;
    }

    void add(uint16_t value, uint32_t now) {
        if ((end == 0) || (now > end + HISTORY_MAX_HOURS * 3600)) *this = {now + SLEEP_HISTORY_INTERVAL, 0, 0, 0, {}};
        if (now + SLEEP_HISTORY_INTERVAL < end) return;  // Already stored
        for (; now >= end; end += SLEEP_HISTORY_INTERVAL) {
            push(samples ? (sum + samples / 2) / samples : HISTORY_GAP);
            sum = samples = 0;
        }
        sum += value;
        samples++;
    }
};
RTC_DATA_ATTR SleepHistory sleepHistory = {};

// Each new reading of a timer wake
void addSleepHistory(uint16_t value) {
    if (value != 0) sleepHistory.add(value, getReliableUptimeSeconds());
}

// 0 is the last value. Returns HISTORY_GAP without data
uint16_t getHistoryValue(uint8_t measurement, uint16_t age) {
#ifdef SUPPORT_CIRCULAR_BUFFER
    if (!longTermBuffer.empty()) {
        const std::vector<uint16_t> &buffer = (measurement == MEASUREMENT_PM25) ? pm25Buffer : longTermBuffer;
        if (age >= buffer.size()) return HISTORY_GAP;
        const uint16_t value = buffer[buffer.size() - 1 - age];
        return ((value == 0) && (measurement == MEASUREMENT_CO2)) ? HISTORY_GAP : value;  // See addCO2Gap()
    }
#endif
    if (measurement != MEASUREMENT_CO2) return HISTORY_GAP;
    if (sleepHistory.samples > 0) {
        if (age == 0) return sleepHistory.sum / sleepHistory.samples;
        age--;
    }
    return (age < sleepHistory.count) ? sleepHistory.values[sleepHistory.count - 1 - age] : HISTORY_GAP;
}

// Seconds of each value, and how many there are
uint16_t getHistoryInterval(uint16_t &count) {
#ifdef SUPPORT_CIRCULAR_BUFFER
    if (!longTermBuffer.empty()) {
        count = longTermBuffer.size();
        return movingAverageInterval;
    }
#endif
    count = sleepHistory.count + (sleepHistory.samples > 0);
    return SLEEP_HISTORY_INTERVAL;
}

// Changes when there is a new value
uint32_t getHistoryId() {
#ifdef SUPPORT_CIRCULAR_BUFFER
    if (!longTermBuffer.empty()) return lastSampleTime;
#endif
    return sleepHistory.end + sleepHistory.samples;
}

#ifdef SUPPORT_CIRCULAR_BUFFER
// Before a deep sleep, if the device was measuring all the time: add its history for the wakes
void keepHistory() {
    const uint32_t now = getReliableUptimeSeconds();
    for (int age = longTermBuffer.size() - 1; age >= 0; age--) {
        const uint32_t before = age * movingAverageInterval;
        const uint16_t value = getHistoryValue(MEASUREMENT_CO2, age);
        if ((value != HISTORY_GAP) && (before < now)) sleepHistory.add(value, now - before);
    }
}
#endif

// Hours of the chart: 1, 2, 4... up to the maximum, as the history grows. If not, it would be almost empty for hours
uint8_t getHistoryPeriod(uint8_t maxHours) {
    uint16_t count;
    const uint32_t seconds = getHistoryInterval(count) * (uint32_t)count;
    uint8_t hours = 1;
    while ((hours < maxHours) && (hours * 3600UL < seconds)) hours *= 2;
    return min(hours, maxHours);
}

uint16_t getHistoryPoints(uint8_t maxHours) {
    uint16_t count;
    const uint16_t interval = getHistoryInterval(count);
    return interval ? getHistoryPeriod(maxHours) * 3600UL / interval : 0;
}

// Returns HISTORY_GAP without data
uint16_t getHistoryStat(uint8_t measurement, uint8_t stat, uint8_t maxHours) {
    if (stat == STAT_PERIOD) return getHistoryPeriod(maxHours);
    // All the ones of a screen are asked every time it is drawn
    static uint16_t results[STAT_AVERAGE + 1];
    static uint32_t resultsId = 0;
    const uint32_t id = getHistoryId() * 256 + maxHours * 8 + measurement;
    if (id != resultsId) {
        resultsId = id;
        uint32_t sum = 0;
        uint16_t samples = 0, lowest = HISTORY_GAP, highest = 0;
        for (uint16_t age = getHistoryPoints(maxHours); age-- > 0;) {
            const uint16_t value = getHistoryValue(measurement, age);
            if (value == HISTORY_GAP) continue;
            sum += value;
            samples++;
            lowest = min(lowest, value);
            highest = max(highest, value);
        }
        results[STAT_MIN] = lowest;
        results[STAT_MAX] = samples ? highest : HISTORY_GAP;
        results[STAT_AVERAGE] = samples ? (sum + samples / 2) / samples : HISTORY_GAP;
    }
    return results[stat];
}

// Where the color of the measurement changes
void getHistoryLimits(uint8_t measurement, uint16_t &orange, uint16_t &red) {
    orange = (measurement == MEASUREMENT_PM25) ? 15 : co2OrangeRange;
    red = (measurement == MEASUREMENT_PM25) ? 37 : co2RedRange;
}

// One chart of some columns and rows, to be drawn by each type of display. Only fixed steps in the vertical scale:
// small changes do not fill the chart, and it does not move with every value
struct HistoryChart {
    uint8_t measurement;
    uint16_t columns;
    uint16_t rows;
    uint16_t points;
    uint16_t bottom;
    uint16_t top;

    HistoryChart(uint8_t measurement, uint8_t maxHours, uint16_t columns, uint16_t rows) : measurement(measurement), columns(columns), rows(rows) {
        static const uint16_t co2Tops[] = {1200, 1600, 2000, 3000, 5000, 10000};
        static const uint16_t pm25Tops[] = {25, 50, 100, 250, 500, 1000};
        const bool isPM25 = (measurement == MEASUREMENT_PM25);
        const uint16_t *tops = isPM25 ? pm25Tops : co2Tops;
        const uint16_t highest = getHistoryStat(measurement, STAT_MAX, maxHours);
        uint8_t step = 0;
        while ((highest != HISTORY_GAP) && (step < 5) && (tops[step] < highest)) step++;
        bottom = isPM25 ? 0 : 400;
        top = tops[step];
        points = getHistoryPoints(maxHours);
    }

    // The highest value of a column, so that the peaks are always seen. The last column is now
    uint16_t getValue(uint16_t column) const {
        const uint32_t first = (uint32_t)column * points / columns;
        const uint32_t end = max(first + 1, (uint32_t)(column + 1) * points / columns);
        uint16_t highest = HISTORY_GAP;
        for (uint32_t i = first; i < end; i++) {
            const uint16_t value = getHistoryValue(measurement, points - 1 - i);
            if ((value != HISTORY_GAP) && ((highest == HISTORY_GAP) || (value > highest))) highest = value;
        }
        return highest;
    }

    // Rows from the bottom, 1 at least. 0 without data
    uint16_t getHeight(uint16_t value) const {
        if (value == HISTORY_GAP) return 0;
        value = constrain(value, bottom, top);
        return 1 + (uint32_t)(value - bottom) * (rows - 1) / (top - bottom);
    }

    // The rows to paint of a column, from the bottom: first <= row < end. previous is the height of the column before
    // it, to join them when only the line is drawn. Returns the height
    uint16_t getRows(uint16_t value, uint16_t previous, bool fill, uint16_t &first, uint16_t &end) const {
        const uint16_t height = getHeight(value);
        first = 0;
        end = height;
        if (fill || (height == 0)) return height;
        first = (height > 2) ? height - 2 : 0;
        if (previous > 0) {
            first = min(first, (uint16_t)(previous - 1));
            end = max(end, previous);
        }
        return height;
    }
};

#endif  // CO2_Gadget_History_h
