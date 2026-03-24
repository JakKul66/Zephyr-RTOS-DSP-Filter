#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

/* Register the logging module for the DSP system */
LOG_MODULE_REGISTER(dsp_system, LOG_LEVEL_INF);

/* Filter Configuration */
#define FILTER_WINDOW 5
#define SAMPLING_INTERVAL_MS 100 // 10 Hz sampling rate

/* Data Structure for Sensor Telemetry */
struct sensor_data {
    int16_t raw_x;
    uint32_t ts;
};

/* * Message Queue Definition:
 * Capacity: 10 items
 * Alignment: 4-byte
 */
K_MSGQ_DEFINE(data_q, sizeof(struct sensor_data), 10, 4);

/**
 * @brief Producer Thread: Mock Sensor Simulation
 * Generates a base signal with superimposed noise and periodic spikes.
 */
void prod_run(void *p1, void *p2, void *p3) {
    struct sensor_data pkt;
    int16_t base_signal = 5000;
    
    /* Static noise pattern to simulate environmental variance */
    int16_t noise_pattern[] = {120, -280, 150, -90, 310, -150, 80, -200, 100, -50};
    int noise_idx = 0;

    while (1) {
        /* * Signal Logic:
         * Every 5 seconds, simulate a high-impact event (spike) 
         * by increasing the base signal to 8000.
         */
        if ((k_uptime_get_32() / 100) % 50 < 10) {
            base_signal = 8000;
        } else {
            base_signal = 5000;
        }

        /* Assemble data packet */
        pkt.raw_x = base_signal + noise_pattern[noise_idx];
        pkt.ts = k_uptime_get_32();
        
        /* Iterate through noise pattern circularly */
        noise_idx = (noise_idx + 1) % 10;

        /* Push data to queue; drop packet if queue is saturated (K_NO_WAIT) */
        k_msgq_put(&data_q, &pkt, K_NO_WAIT);
        
        /* Control sampling frequency */
        k_msleep(SAMPLING_INTERVAL_MS);
    }
}

/**
 * @brief Consumer Thread: DSP Signal Processing
 * Implements a Moving Average Filter to suppress high-frequency noise.
 */
void cons_run(void *p1, void *p2, void *p3) {
    struct sensor_data pkt;
    int16_t x_hist[FILTER_WINDOW] = {0}; // Circular buffer for window samples
    int idx = 0;                         // Current buffer pointer
    int32_t x_sum = 0;                   // Optimized running sum

    while (1) {
        /* Wait indefinitely for incoming telemetry data */
        if (k_msgq_get(&data_q, &pkt, K_FOREVER) == 0) {
            
            /* --- Optimized Moving Average Algorithm --- */
            
            /* 1. Remove the oldest sample from the cumulative sum */
            x_sum -= x_hist[idx]; 
            
            /* 2. Update buffer with the latest raw sample */
            x_hist[idx] = pkt.raw_x; 
            
            /* 3. Add the new sample to the cumulative sum */
            x_sum += x_hist[idx]; 
            
            /* 4. Advance the index and wrap around (Circular Buffer logic) */
            idx = (idx + 1) % FILTER_WINDOW; 
            
            /* 5. Compute the filtered result */
            int16_t filtered_x = (int16_t)(x_sum / FILTER_WINDOW);

            /* * Output Telemetry: 
             * Format compatible with the Python Visualization Bridge.
             */
            LOG_INF("Raw X: %4d | Filtered X: %4d", pkt.raw_x, filtered_x);
        }
    }
}

/* Thread Initialization */
K_THREAD_DEFINE(prod_id, 1024, prod_run, NULL, NULL, NULL, 7, 0, 0);
K_THREAD_DEFINE(cons_id, 1024, cons_run, NULL, NULL, NULL, 7, 0, 0);

int main(void) {
    LOG_INF("Zephyr RTOS DSP System initialized successfully.");
    return 0;
}