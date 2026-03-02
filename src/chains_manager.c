#include "cgminer.h"

// ==================== Initialize Chains ====================
void init_chains(void) {
    if (!current_profile) return;
    pthread_mutex_lock(&g_stats_mutex);
    
    for (int i = 0; i < MAX_CHAINS; i++) {
        g_chains[i].chain_id = i;
        
        if (i < current_profile->chain_count) {
            g_chains[i].asic_num = current_profile->asic_per_chain;
            g_chains[i].status = 1;
            g_chains[i].rate_ideal = current_profile->nominal_hashrate_gh / current_profile->chain_count;
            g_chains[i].rate_real = g_chains[i].rate_ideal;
            g_chains[i].freq = current_profile->default_freq;
            strncpy(g_chains[i].asic_status, current_profile->asic_status_pattern, sizeof(g_chains[i].asic_status) - 1);
            g_chains[i].asic_status[sizeof(g_chains[i].asic_status) - 1] = '\0';
            
            // Initialize temps
            for (int j = 0; j < 4; j++) {
                g_chains[i].temp_pic[j] = g_stats.temp_avg + rand_range(-2, 2);
                g_chains[i].temp_pcb[j] = g_chains[i].temp_pic[j] + rand_range(10, 15);
                g_chains[i].temp_chip[j] = g_chains[i].temp_pcb[j] + rand_range(5, 10);
            }
            
            // Assign tpl pointers from profile
            g_chains[i].tpl_rows = current_profile->tpl_rows_ptr;
            g_chains[i].tpl_cols = current_profile->tpl_cols_ptr;
            g_chains[i].tplArr = current_profile->tplArr_ptr;
            g_chains[i].tplArr_len = current_profile->tplArr_len;
        } else {
            g_chains[i].asic_num = 0;
            g_chains[i].status = 0;
            g_chains[i].rate_ideal = 0;
            g_chains[i].rate_real = 0;
        }
        
        g_chains[i].hw_errors = 0;
        g_chains[i].pcb_state = "o";
        g_chains[i].pcb_stateXnum = 0;
        g_chains[i].chain_enabled = true;
        g_chains[i].init_time = time(NULL);
        g_chains[i].nonce_errors = 0;
        g_chains[i].timeout_errors = 0;
        g_chains[i].communication_errors = 0;
        g_chains[i].voltage_offset = 0;
    }
    
    pthread_mutex_unlock(&g_stats_mutex);
}

// ==================== Build ASIC Status Pattern ====================
void build_chain_acs_pattern(char *buf, size_t size, int asic_count) {
    if (!buf || size < 2) return;
    
    char *p = buf;
    size_t remaining = size;
    int count = 0;
    
    // Add leading space (matches Bitmain format)
    *p++ = ' ';
    remaining--;
    
    for (int i = 0; i < asic_count && remaining > 4; i++) {
        if (count > 0 && count % 9 == 0 && remaining > 3) {
            *p++ = ' ';
            remaining--;
        }
        *p++ = 'o';
        remaining--;
        count++;
    }
    *p = '\0';
}

// ==================== Build ASIC Chip Array ====================
void build_asic_array(char *buf, size_t size, int chain_idx, int asic_count) {
    if (!buf || size < 10) {
        snprintf(buf, size, "[]");
        return;
    }
    
    char *p = buf;
    size_t remaining = size;
    p += snprintf(p, remaining, "[");
    remaining -= 1;
    
    for (int i = 0; i < asic_count && i < MAX_ASICS_PER_CHAIN && remaining > 50; i++) {
        if (i > 0) {
            p += snprintf(p, remaining, ", ");
            remaining -= 2;
        }
        
        // Simulate chip temperature (80-105°C range with variation)
        int chip_temp = 80 + (rand() % 25) + (chain_idx * 2);
        if (chip_temp > 110) chip_temp = 110;
        
        // Simulate chip status (mostly 'o', occasionally 'x' for errors)
        char status = (rand() % 100 < 2) ? 'x' : 'o';
        
        // Simulate chip frequency
        int chip_freq = g_conf_freq + (rand() % 20) - 10;
        if (chip_freq < g_conf_freq - 50) chip_freq = g_conf_freq - 50;
        if (chip_freq > g_conf_freq + 50) chip_freq = g_conf_freq + 50;
        
        int written = snprintf(p, remaining,
            "{\"id\":%d,\"temp\":%d,\"status\":\"%c\",\"freq\":%d}",
            i, chip_temp, status, chip_freq);
        p += written;
        remaining -= written;
    }
    
    snprintf(p, remaining, "]");
}

// ==================== Build TPL String Array ====================
void build_tpl_str(const int *tplArr, int len, char *out, size_t out_size) {
    if (!tplArr || len <= 0) {
        snprintf(out, out_size, "[]");
        return;
    }
    
    char *p = out;
    size_t remaining = out_size;
    p += snprintf(p, remaining, "[");
    remaining -= 1;
    
    for (int i = 0; i < len && remaining > 5; i++) {
        int written = snprintf(p, remaining, "%d%s", tplArr[i], (i < len - 1) ? ", " : "");
        p += written;
        remaining -= written;
    }
    
    snprintf(p, remaining, "]");
}

// ==================== Build TPL 2D Array ====================
void build_tpl_2d(const int *tplArr, int rows, int cols, char *out, size_t out_size) {
    if (!tplArr || rows <= 0 || cols <= 0) {
        snprintf(out, out_size, "[]");
        return;
    }
    
    char *p = out;
    size_t remaining = out_size;
    p += snprintf(p, remaining, "[");
    remaining -= 1;
    
    for (int r = 0; r < rows && remaining > 10; r++) {
        p += snprintf(p, remaining, "[");
        remaining -= 1;
        
        for (int c = 0; c < cols && remaining > 5; c++) {
            int written = snprintf(p, remaining, "%d%s",
                tplArr[r * cols + c],
                (c < cols - 1) ? ", " : "");
            p += written;
            remaining -= written;
        }
        
        p += snprintf(p, remaining, "]%s", (r < rows - 1) ? ", " : "");
        remaining -= 3;
    }
    
    snprintf(p, remaining, "]");
}

// ==================== Build Chain Data ====================
void build_chain_data(char *buffer, size_t size, int chain_idx) {
    if (!buffer || size < 1024) return;
    if (!current_profile) {
        snprintf(buffer, size,
            "{\"error\":\"No profile selected\",\"index\":%d}",
            chain_idx);
        return;
    }
    if (chain_idx < 0 || chain_idx >= current_profile->chain_count) {
        snprintf(buffer, size,
            "{\"error\":\"Invalid chain index\",\"index\":%d}",
            chain_idx);
        return;
    }
    
    ChainInfo *ch = &g_chains[chain_idx];
    
    // ==================== Build TPL JSON ====================
    char tpl_json[8192] = "[]";
    const int *tpl_arr = current_profile->tplArr_ptr;
    int tpl_rows = current_profile->tpl_rows_ptr ? *current_profile->tpl_rows_ptr : 1;
    int tpl_cols = current_profile->tpl_cols_ptr ? *current_profile->tpl_cols_ptr : 1;
    // int tpl_len = current_profile->tplArr_len;
    int tpl_len = 0;
    
    // Override with dynamic TPL if configured (from g_tpl_type)
    if (strlen(g_tpl_type) > 0) {
        if (strcmp(g_tpl_type, "s19jpro") == 0) {
            tpl_arr = tplArr_s19jpro;
            tpl_rows = tpl_s19jpro_rows;
            tpl_cols = tpl_s19jpro_cols;
            // tpl_len = TPLARR_S19JPRO_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s21") == 0) {
            tpl_arr = tplArr_s21;
            tpl_rows = tpl_s21_rows;
            tpl_cols = tpl_s21_cols;
            // tpl_len = TPLARR_S21_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s19") == 0) {
            tpl_arr = tplArr_s19;
            tpl_rows = tpl_s19_rows;
            tpl_cols = tpl_s19_cols;
            // tpl_len = TPLARR_S19_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "l7") == 0) {
            tpl_arr = tplArr_l7;
            tpl_rows = tpl_l7_rows;
            tpl_cols = tpl_l7_cols;
            // tpl_len = TPLARR_L7_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "d7") == 0) {
            tpl_arr = tplArr_d7;
            tpl_rows = tpl_d7_rows;
            tpl_cols = tpl_d7_cols;
            // tpl_len = TPLARR_D7_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s19hydro") == 0) {
            tpl_arr = tplArr_s19hydro;
            tpl_rows = tpl_s19hydro_rows;
            tpl_cols = tpl_s19hydro_cols;
            // tpl_len = TPLARR_S19HYDRO_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s19plus") == 0) {
            tpl_arr = tplArr_s19plus;
            tpl_rows = tpl_s19plus_rows;
            tpl_cols = tpl_s19plus_cols;
            // tpl_len = TPLARR_S19PLUS_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s19jplus") == 0) {
            tpl_arr = tplArr_s19jplus;
            tpl_rows = tpl_s19jplus_rows;
            tpl_cols = tpl_s19jplus_cols;
            // tpl_len = TPLARR_S19JPLUS_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s18pro") == 0) {
            tpl_arr = tplArr_s18pro;
            tpl_rows = tpl_s18pro_rows;
            tpl_cols = tpl_s18pro_cols;
            // tpl_len = TPLARR_S18PRO_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "t19k") == 0) {
            tpl_arr = tplArr_t19k;
            tpl_rows = tpl_t19k_rows;
            tpl_cols = tpl_t19k_cols;
            // tpl_len = TPLARR_T19K_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "bhb42801") == 0) {
            tpl_arr = tplArr_bhb42801;
            tpl_rows = tpl_bhb42801_rows;
            tpl_cols = tpl_bhb42801_cols;
            // tpl_len = TPLARR_BHB42801_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "bhb42602") == 0) {
            tpl_arr = tplArr_bhb42602;
            tpl_rows = tpl_bhb42602_rows;
            tpl_cols = tpl_bhb42602_cols;
            // tpl_len = TPLARR_BHB42602_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "bhb42803") == 0) {
            tpl_arr = tplArr_bhb42803;
            tpl_rows = tpl_bhb42803_rows;
            tpl_cols = tpl_bhb42803_cols;
            // tpl_len = TPLARR_BHB42803_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s19a") == 0) {
            tpl_arr = tplArr_s19a;
            tpl_rows = tpl_s19a_rows;
            tpl_cols = tpl_s19a_cols;
            // tpl_len = TPLARR_S19A_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "s19apro") == 0) {
            tpl_arr = tplArr_s19apro;
            tpl_rows = tpl_s19apro_rows;
            tpl_cols = tpl_s19apro_cols;
            // tpl_len = TPLARR_S19APRO_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "e9") == 0) {
            tpl_arr = tplArr_e9;
            tpl_rows = tpl_e9_rows;
            tpl_cols = tpl_e9_cols;
            // tpl_len = TPLARR_E9_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "e11") == 0) {
            tpl_arr = tplArr_e11;
            tpl_rows = tpl_e11_rows;
            tpl_cols = tpl_e11_cols;
            // tpl_len = TPLARR_E11_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "z15pro") == 0) {
            tpl_arr = tplArr_z15pro;
            tpl_rows = tpl_z15pro_rows;
            tpl_cols = tpl_z15pro_cols;
            // tpl_len = TPLARR_Z15PRO_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        } else if (strcmp(g_tpl_type, "nbt2006") == 0) {
            tpl_arr = tplArr_nbt2006;
            tpl_rows = tpl_nbt2006_rows;
            tpl_cols = tpl_nbt2006_cols;
            // tpl_len = TPLARR_NBT2006_LEN;
            tpl_len = sizeof(tpl_arr)/sizeof(int);
        }
        // Add more TPL types as needed for other models
    }else{
        tpl_len = current_profile->tplArr_len;
    }
    
    // Build TPL JSON array
    if (tpl_arr) {
        if (tpl_rows > 1) {
            build_tpl_2d(tpl_arr, tpl_rows, tpl_cols, tpl_json, sizeof(tpl_json));
        } else {
            build_tpl_str(tpl_arr, tpl_len, tpl_json, sizeof(tpl_json));
        }
    }
    
    // ==================== Build ASIC Status Pattern ====================
    char acs_pattern[512];
    build_chain_acs_pattern(acs_pattern, sizeof(acs_pattern), current_profile->asic_per_chain);
    
    // ==================== Build ASIC Chip Array ====================
    char asic_array[16384];
    build_asic_array(asic_array, sizeof(asic_array), chain_idx, current_profile->asic_per_chain);
    
    // ==================== Calculate Temperature Averages ====================
    int temp_pic_avg = 0, temp_pcb_avg = 0, temp_chip_avg = 0;
    for (int j = 0; j < 4; j++) {
        temp_pic_avg += ch->temp_pic[j];
        temp_pcb_avg += ch->temp_pcb[j];
        temp_chip_avg += ch->temp_chip[j];
    }
    temp_pic_avg /= 4;
    temp_pcb_avg /= 4;
    temp_chip_avg /= 4;
    
    // ==================== Generate Unique Serial Number ====================
    char board_sn[64];
    snprintf(board_sn, sizeof(board_sn), "SIM-%s-%s-CH%d",
        current_profile->serial_prefix,
        current_profile->model_name,
        chain_idx);
    
    // ==================== Calculate Hash Rate ====================
    double rate_ideal = current_profile->nominal_hashrate_gh / current_profile->chain_count;
    double rate_real = ch->rate_real > 0 ? ch->rate_real : rate_ideal * 0.98;
    
    // ==================== Build Complete Chain JSON ====================
    snprintf(buffer, size,
        "{"
        "\"index\":%d,"
        "\"chain_acn\":%d,"
        "\"chain_acs\":\"%s\","
        "\"chain_hw\":%d,"
        "\"chain_rate\":%.2f,"
        "\"chain_rate_ideal\":%.2f,"
        "\"temp2\":%.1f,"
        "\"temp3\":%.1f,"
        "\"temp_pcb\":[%d,%d,%d,%d],"
        "\"temp_chip\":[%d,%d,%d,%d],"
        "\"temp_pic\":[%d,%d,%d,%d],"
        "\"freq\":%d,"
        "\"freq_avg\":%d,"
        "\"voltage\":%.1f,"
        "\"asic_num\":%d,"
        "\"asic\":%s,"
        "\"asic_status\":\"%s\","
        "\"pcb_state\":\"%s\","
        "\"pcb_stateXnum\":%d,"
        "\"hashrate\":%.2f,"
        "\"chips\":%d,"
        "\"inlet_temp\":%.1f,"
        "\"outlet_temp\":%.1f,"
        "\"temp\":%.1f,"
        "\"chip_temp\":%.1f,"
        "\"rate_unit\":\"%s\","
        "\"status\":\"%s\","
        "\"enabled\":true,"
        "\"sn\":\"%s\","
        "\"tpl\":%s,"
        "\"hw_errors\":%d,"
        "\"nonce_errors\":%d,"
        "\"timeout_errors\":%d,"
        "\"communication_errors\":%d,"
        "\"chain_enabled\":%s,"
        "\"init_time\":%ld,"
        "\"voltage_offset\":%d"
        "}",
        chain_idx,
        current_profile->asic_per_chain,
        acs_pattern,
        ch->hw_errors,
        rate_real,
        rate_ideal,
        (double)temp_pic_avg,
        (double)temp_chip_avg,
        ch->temp_pcb[0], ch->temp_pcb[1], ch->temp_pcb[2], ch->temp_pcb[3],
        ch->temp_chip[0], ch->temp_chip[1], ch->temp_chip[2], ch->temp_chip[3],
        ch->temp_pic[0], ch->temp_pic[1], ch->temp_pic[2], ch->temp_pic[3],
        ch->freq,
        ch->freq,
        g_stats.voltage,
        current_profile->asic_per_chain,
        asic_array,
        ch->asic_status,
        (ch->pcb_state != "o") ? "x" : "o",
        ch->pcb_stateXnum,
        rate_real,
        current_profile->asic_per_chain,
        (double)temp_pic_avg,
        (double)temp_chip_avg,
        (double)((temp_pic_avg + temp_chip_avg) / 2.0),
        (double)temp_chip_avg,
        (current_profile->max_hashrate_gh >= 1000.0) ? "TH" : "GH",
        (ch->status == 1) ? "Alive" : "Dead",
        ch->chain_enabled ? "true" : "false",
        board_sn,
        tpl_json,
        ch->hw_errors,
        ch->nonce_errors,
        ch->timeout_errors,
        ch->communication_errors,
        ch->chain_enabled ? "true" : "false",
        (long)ch->init_time,
        ch->voltage_offset
    );
}

// ==================== Build All Chains Data ====================
int build_all_chains_data(char *buffer, size_t size) {
    if (!buffer || size < 65536) return 0;
    if (!current_profile) return 0;
    
    char *p = buffer;
    size_t remaining = size;
    int chains_written = 0;
    
    p += snprintf(p, remaining, "[");
    remaining -= 1;
    
    for (int i = 0; i < current_profile->chain_count && i < MAX_CHAINS; i++) {
        if (i > 0) {
            p += snprintf(p, remaining, ",");
            remaining -= 1;
        }
        
        ChainInfo *ch = &g_chains[i];
        
        // Build ACS pattern
        char acs_pattern[512];
        build_chain_acs_pattern(acs_pattern, sizeof(acs_pattern), current_profile->asic_per_chain);
        
        // Build ASIC array
        char asic_array[16384];
        build_asic_array(asic_array, sizeof(asic_array), i, current_profile->asic_per_chain);
        
        // Calculate averages
        int temp_pic_avg = 0, temp_pcb_avg = 0, temp_chip_avg = 0;
        for (int j = 0; j < 4; j++) {
            temp_pic_avg += ch->temp_pic[j];
            temp_pcb_avg += ch->temp_pcb[j];
            temp_chip_avg += ch->temp_chip[j];
        }
        temp_pic_avg /= 4;
        temp_pcb_avg /= 4;
        temp_chip_avg /= 4;
        
        double rate_real = ch->rate_real > 0 ? ch->rate_real :
            (current_profile->nominal_hashrate_gh / current_profile->chain_count) * 0.98;
        
        char board_sn[64];
        snprintf(board_sn, sizeof(board_sn), "SIM-%s-CH%d",
            current_profile->serial_prefix, i);
        
        // Build TPL
        char tpl_json[8192] = "[]";
        if (current_profile->tplArr_ptr) {
            int tpl_rows = current_profile->tpl_rows_ptr ? *current_profile->tpl_rows_ptr : 1;
            int tpl_cols = current_profile->tpl_cols_ptr ? *current_profile->tpl_cols_ptr : 1;
            if (tpl_rows > 1) {
                build_tpl_2d(current_profile->tplArr_ptr, tpl_rows, tpl_cols,
                    tpl_json, sizeof(tpl_json));
            } else {
                build_tpl_str(current_profile->tplArr_ptr, current_profile->tplArr_len,
                    tpl_json, sizeof(tpl_json));
            }
        }
        
        int written = snprintf(p, remaining,
            "{"
            "\"index\":%d,"
            "\"chain_acn\":%d,"
            "\"chain_acs\":\"%s\","
            "\"chain_hw\":%d,"
            "\"chain_rate\":%.2f,"
            "\"chain_rate_ideal\":%.2f,"
            "\"temp2\":%.1f,"
            "\"temp3\":%.1f,"
            "\"temp_pcb\":[%d,%d,%d,%d],"
            "\"temp_chip\":[%d,%d,%d,%d],"
            "\"temp_pic\":[%d,%d,%d,%d],"
            "\"freq\":%d,"
            "\"voltage\":%.1f,"
            "\"asic_num\":%d,"
            "\"asic\":%s,"
            "\"hashrate\":%.2f,"
            "\"chips\":%d,"
            "\"inlet_temp\":%.1f,"
            "\"outlet_temp\":%.1f,"
            "\"temp\":%.1f,"
            "\"chip_temp\":%.1f,"
            "\"status\":\"%s\","
            "\"sn\":\"%s\","
            "\"tpl\":%s"
            "}",
            i,
            current_profile->asic_per_chain,
            acs_pattern,
            ch->hw_errors,
            rate_real,
            current_profile->nominal_hashrate_gh / current_profile->chain_count,
            (double)temp_pic_avg,
            (double)temp_chip_avg,
            ch->temp_pcb[0], ch->temp_pcb[1], ch->temp_pcb[2], ch->temp_pcb[3],
            ch->temp_chip[0], ch->temp_chip[1], ch->temp_chip[2], ch->temp_chip[3],
            ch->temp_pic[0], ch->temp_pic[1], ch->temp_pic[2], ch->temp_pic[3],
            ch->freq,
            g_stats.voltage,
            current_profile->asic_per_chain,
            asic_array,
            rate_real,
            current_profile->asic_per_chain,
            (double)temp_pic_avg,
            (double)temp_chip_avg,
            (double)((temp_pic_avg + temp_chip_avg) / 2.0),
            (double)temp_chip_avg,
            (ch->status == 1) ? "Alive" : "Dead",
            board_sn,
            tpl_json
        );
        
        p += written;
        remaining -= written;
        chains_written++;
        
        if (remaining < 1000) break;
    }
    
    snprintf(p, remaining, "]");
    return chains_written;
}