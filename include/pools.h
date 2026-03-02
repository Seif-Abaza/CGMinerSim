#ifndef POOLS_H
#define POOLS_H

#include "config.h"

// ==================== Pool Structure ====================
typedef struct {
    char url[256];
    char user[256];
    char pass[64];
    int status;
    int priority;
    int has_stratum;
    int stratum_active;
    char stratum_url[256];
    unsigned int accepted;
    unsigned int rejected;
    unsigned int stale;
    unsigned int getworks;
    unsigned int discarded;
    int getfailures;
    int remotefailures;
    time_t last_share_time;
    double difficulty_accepted;
    double difficulty_rejected;
    double difficulty_stale;
    unsigned int best_share;
} PoolInfo;

extern PoolInfo g_pools[MAX_POOLS];

void set_default_pools(void);
void update_pool_stats(int pool_id);
int get_active_pool_count(void);

#endif // POOLS_H