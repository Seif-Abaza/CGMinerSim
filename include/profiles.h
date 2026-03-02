#ifndef PROFILES_H
#define PROFILES_H

#include "config.h"

// ==================== Miner Model Enum ====================
typedef enum {
    TYPE_ANTMINER_S9,
    TYPE_ANTMINER_S9K,
    TYPE_ANTMINER_S9SE,
    TYPE_ANTMINER_S19,
    TYPE_ANTMINER_S19PRO,
    TYPE_ANTMINER_S19J,
    TYPE_ANTMINER_S19JPRO,
    TYPE_ANTMINER_S19KPRO,
    TYPE_ANTMINER_S19XP,
    TYPE_ANTMINER_S21,
    TYPE_ANTMINER_S21PRO,
    TYPE_ANTMINER_S21XPHYD,
    TYPE_ANTMINER_T19,
    TYPE_ANTMINER_L7,
    TYPE_ANTMINER_D7,
    TYPE_ANTMINER_K7,
    TYPE_ANTMINER_KS5,
    TYPE_AVALON_NANO3,
    TYPE_AVALON_NANO3S,
    TYPE_AVALON_MINI3,
    TYPE_AVALON_A1346,
    TYPE_AVALON_A1366,
    TYPE_WHATSAMINER_M30S,
    TYPE_WHATSAMINER_M31S,
    TYPE_WHATSAMINER_M50,
    TYPE_UNKNOWN
} MinerModel;

// ==================== Vendor Enum ====================
typedef enum {
    VENDOR_BITMAIN,
    VENDOR_CANAAN,
    VENDOR_MICROBT,
    VENDOR_UNKNOWN
} MinerVendor;

// ==================== ASIC Chip Structure ====================
typedef struct {
    int chip_id;
    char status;
    int temp;
    int freq;
    int voltage;
    int hw_errors;
    int nonces_found;
    double hashrate;
    time_t last_nonce;
    bool throttled;
} AsicChip;

// ==================== Miner Profile Structure ====================
typedef struct {
    MinerModel model;
    MinerVendor vendor;
    const char *model_name;
    const char *asic_id;
    const char *power_type;
    const char *miner_type;
    const char *miner_version;
    const char *cgminer_version;
    const char *api_version;
    const char *compile_time;
    int chain_count;
    int asic_per_chain;
    int fan_count;
    double max_hashrate_gh;
    double nominal_hashrate_gh;
    int freq_min, freq_max, freq_nominal;
    int temp_min, temp_max, temp_critical;
    int fan_min, fan_max;
    int power_max, power_min;
    int voltage;
    float power_efficiency;
    const char *asic_type;
    int asic_count;
    const char *asic_status_pattern;
    const char *serial_prefix;
    const char *hw_version;
    bool has_pll, has_ata, has_pvt, has_auto_tune;
    int work_levels;
    int default_freq, default_voltage, default_fan_pwm;
    bool default_fan_ctrl;
    char bitmain_hashrate_percent[8];
    char bitmain_fan_pwm[8];
    char bitmain_work_mode[8];
    char bitmain_freq_level[8];
    char bitmain_ccdelay[8];
    char bitmain_pwth[8];
    char bitmain_voltage[8];
    const int *tpl_rows_ptr;
    const int *tpl_cols_ptr;
    const int *tplArr_ptr;
    int tplArr_len;
} MinerProfile;

// ==================== Profile Functions ====================
extern MinerProfile profiles[];
extern const int NUM_PROFILES;

MinerProfile *get_profile_by_id(int id);
MinerProfile *get_profile_by_name(const char *name);
void print_profile_list(void);

#endif // PROFILES_H