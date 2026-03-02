#ifndef CHAINS_H
#define CHAINS_H

#include "config.h"
#include "profiles.h"

// ==================== Chain Structure ====================
typedef struct {
    int chain_id;
    int asic_num;
    int status;
    double rate_ideal;
    double rate_real;
    int freq;
    char asic_status[512];
    int temp_pic[4];
    int temp_pcb[4];
    int temp_chip[4];
    int hw_errors;
    int fan_speed;
    int fan_percent;
    char* pcb_state;
    int pcb_stateXnum;
    int temp_pic_avg;
    int temp_chip_avg;
    int temp_pcb_avg;
    double rate_unit;
    const int *tpl_rows;
    const int *tpl_cols;
    const int *tplArr;
    int tplArr_len;
    AsicChip chips[MAX_ASICS_PER_CHAIN];
    int voltage_offset;
    bool chain_enabled;
    time_t init_time;
    int nonce_errors;
    int timeout_errors;
    int communication_errors;
} ChainInfo;

extern ChainInfo g_chains[MAX_CHAINS];

void init_chains(void);
void update_chain_stats(int chain_id);
void build_chain_data(char *buffer, size_t size, int chain_idx);
void build_chain_acs_pattern(char *buf, size_t size, int asic_count);
void build_asic_array(char *buf, size_t size, int chain_idx, int asic_count);
int build_all_chains_data(char *buffer, size_t size);

#endif // CHAINS_H