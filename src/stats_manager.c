#include "cgminer.h"

pthread_mutex_t stats_mutex = PTHREAD_MUTEX_INITIALIZER;
// MinerStats g_stats = {0};

void init_stats(void) {
    if (!current_profile) return;
    pthread_mutex_lock(&stats_mutex);
    memset(&g_stats, 0, sizeof(g_stats));
    g_stats.hashrate_5s_gh = current_profile->nominal_hashrate_gh;
    g_stats.hashrate_avg_gh = current_profile->nominal_hashrate_gh;
    g_stats.freq = current_profile->default_freq;
    g_stats.temp_max = (current_profile->temp_min + current_profile->temp_max) / 2;
    g_stats.temp_avg = g_stats.temp_max - 3;
    g_stats.power = current_profile->power_max * 0.9;
    g_stats.voltage = current_profile->voltage;
    
    for (int i = 0; i < MAX_FANS; i++) {
        if (i < current_profile->fan_count) {
            g_stats.fan_speeds[i] = (current_profile->fan_min + current_profile->fan_max) / 2;
        } else {
            g_stats.fan_speeds[i] = 0;
        }
    }

    for (int i = 0; i < current_profile->chain_count; i++) {
        // Initialize temperatures properly
        int base_temp = 65 + (i * 3);  // Different temp per chain
        for (int j = 0; j < 4; j++) {
            g_chains[i].temp_pic[j] = base_temp + rand_range(-2, 2);
            g_chains[i].temp_pcb[j] = g_chains[i].temp_pic[j] + rand_range(10, 15);
            g_chains[i].temp_chip[j] = g_chains[i].temp_pcb[j] + rand_range(5, 10);
        }
        
        // Calculate averages
        g_chains[i].temp_pic_avg = (g_chains[i].temp_pic[0] + g_chains[i].temp_pic[1] + 
                                    g_chains[i].temp_pic[2] + g_chains[i].temp_pic[3]) / 4;
        g_chains[i].temp_pcb_avg = (g_chains[i].temp_pcb[0] + g_chains[i].temp_pcb[1] + 
                                    g_chains[i].temp_pcb[2] + g_chains[i].temp_pcb[3]) / 4;
        g_chains[i].temp_chip_avg = (g_chains[i].temp_chip[0] + g_chains[i].temp_chip[1] + 
                                    g_chains[i].temp_chip[2] + g_chains[i].temp_chip[3]) / 4;
        
        // Initialize freq
        g_chains[i].freq = current_profile->default_freq;
    }
    
    pthread_mutex_unlock(&stats_mutex);
}

void update_stats(void) {
    if (!current_profile) return;
    pthread_mutex_lock(&stats_mutex);
    
    // Simulate hashrate fluctuations
    double variation = 0.995 + (0.01 * (rand() / (double)RAND_MAX));
    g_stats.hashrate_5s_gh = current_profile->nominal_hashrate_gh * variation;
    
    // Update temperatures
    g_stats.temp_max = g_stats.temp_avg + rand_range(0, 5);
    
    pthread_mutex_unlock(&stats_mutex);
}

void *stats_thread(void *arg) {
    (void)arg;
    while (g_running) {
        update_stats();
        sleep(10);
    }
    return NULL;
}

void get_stats(MinerStats *out) {
    pthread_mutex_lock(&stats_mutex);
    memcpy(out, &g_stats, sizeof(g_stats));
    pthread_mutex_unlock(&stats_mutex);
}