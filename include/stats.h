#ifndef STATS_H
#define STATS_H

#include "config.h"

// ==================== Statistics Structure ====================
typedef struct {
    double hashrate_5s_gh;
    double hashrate_avg_gh;
    double hashrate_1m_gh;
    double hashrate_5m_gh;
    double hashrate_15m_gh;
    double mhs_5s;
    double mhs_avg;
    int temp_max;
    int temp_avg;
    int temp_min;
    int fan_speeds[MAX_FANS];
    int fan_pct[MAX_FANS];
    double power;
    double voltage;
    int freq;
    int hw_errors;
    unsigned int accepted;
    unsigned int rejected;
    unsigned int stale;
    unsigned int discarded;
    unsigned int getworks;
    int getfailures;
    int found_blocks;
    unsigned int local_work;
    int remote_failures;
    unsigned int network_blocks;
    double total_mh;
    double work_utility;
    double difficulty_accepted;
    double difficulty_rejected;
    double difficulty_stale;
    unsigned long best_share;
    double utility;
    int uptime;
    time_t last_share_time;
    double reject_ratio;
    char rate_unit[8];
    int miner_mode;
    int freq_level;
} MinerStats;

extern MinerStats g_stats;
extern pthread_mutex_t stats_mutex;

void init_stats(void);
void update_stats(void);
void get_stats(MinerStats *out);
void reset_stats(void);

#endif // STATS_H