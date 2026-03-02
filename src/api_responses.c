#include "cgminer.h"

void build_api_summary(char *buf, size_t size) {
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    double total_rate_th = g_stats.hashrate_5s_gh / 1000.0;
    double avg_rate_th = g_stats.hashrate_avg_gh / 1000.0;
    double reject_ratio = (g_stats.accepted + g_stats.rejected > 0) ? 
        (double)g_stats.rejected / (g_stats.accepted + g_stats.rejected) * 100.0 : 0.0;
    
    // Uptime breakdown
    int days = g_stats.uptime / 86400;
    int hours = (g_stats.uptime % 86400) / 3600;
    int mins = (g_stats.uptime % 3600) / 60;
    int secs = g_stats.uptime % 60;
    
    // Generate serial number
    char serial_num[32];
    snprintf(serial_num, sizeof(serial_num), "%s%08d", 
             current_profile ? current_profile->serial_prefix : "UNK", 
             rand_range(10000000, 99999999));
    
    snprintf(buf, size,
        "{"
        "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":11,\"Msg\":\"Summary\"}],"
        "\"SUMMARY\":[{"
        "\"Elapsed\":%d,"
        "\"elapsed\":{\"day\":%d,\"hour\":%d,\"min\":%d,\"sec\":%d},"
        "\"GHS 5s\":%.2f,"
        "\"GHS av\":%.2f,"
        "\"MHS 5s\":%.2f,"
        "\"MHS av\":%.2f,"
        "\"MHS 1m\":%.2f,"
        "\"MHS 5m\":%.2f,"
        "\"MHS 15m\":%.2f,"
        "\"rate_5s\":%.2f,"
        "\"rate_avg\":%.2f,"
        "\"rate_unit\":\"TH/s\","
        "\"reject_ratio\":%.2f,"
        "\"Accepted\":%u,"
        "\"Rejected\":%u,"
        "\"Hardware Errors\":%d,"
        "\"Temperature\":%.1f,"
        "\"temp_max\":%d,"
        "\"temp_avg\":%d,"
        "\"Power\":%.0f,"
        "\"power\":%.0f,"
        "\"Voltage\":%.1f,"
        "\"fan_num\":%d,"
        "\"fan1\":%d,\"fan2\":%d,\"fan3\":%d,\"fan4\":%d,"
        "\"miner_mode\":%d,"
        "\"freq_level\":%d,"
        "\"Found Blocks\":%d,"
        "\"Getworks\":%u,"
        "\"Stale\":%u,"
        "\"Discarded\":%u,"
        "\"Utility\":%.2f,"
        "\"Work Utility\":%.2f,"
        "\"Total MH\":%.2f,"
        "\"Difficulty Accepted\":%.2f,"
        "\"Difficulty Rejected\":%.2f,"
        "\"Best Share\":%lu,"
        "\"Device Hardware%%\":%.4f,"
        "\"Device Rejected%%\":%.4f,"
        "\"miner_type\":\"%s\","
        "\"serial_number\":\"%s\""
        "}],"
        "\"id\":1"
        "}",
        t, g_stats.uptime, days, hours, mins, secs,
        g_stats.hashrate_5s_gh,
        g_stats.hashrate_avg_gh,
        g_stats.hashrate_5s_gh * 1000.0,
        g_stats.hashrate_avg_gh * 1000.0,
        g_stats.hashrate_1m_gh * 1000.0,
        g_stats.hashrate_5m_gh * 1000.0,
        g_stats.hashrate_15m_gh * 1000.0,
        total_rate_th, avg_rate_th,
        reject_ratio,
        g_stats.accepted, g_stats.rejected, g_stats.hw_errors,
        (double)g_stats.temp_avg, g_stats.temp_max, g_stats.temp_avg,
        g_stats.power, g_stats.power, g_stats.voltage,
        current_profile ? current_profile->fan_count : 4,
        g_stats.fan_speeds[0], g_stats.fan_speeds[1], 
        g_stats.fan_speeds[2], g_stats.fan_speeds[3],
        current_profile ? atoi(current_profile->bitmain_work_mode) : 0,
        current_profile ? atoi(current_profile->bitmain_freq_level) : 100,
        g_stats.found_blocks,
        g_stats.getworks,
        g_stats.stale,
        g_stats.discarded,
        g_stats.utility,
        g_stats.work_utility,
        g_stats.total_mh,
        g_stats.difficulty_accepted,
        g_stats.difficulty_rejected,
        g_stats.best_share,
        g_stats.hw_errors > 0 ? (double)g_stats.hw_errors / (g_stats.accepted + 1) * 100.0 : 0.0,
        reject_ratio,
        current_profile ? current_profile->model_name : "Unknown",
        serial_num
    );
    
    pthread_mutex_unlock(&stats_mutex);
}


void build_api_stats_text_format(char *buf, size_t size) {
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    if (!current_profile) {
        pthread_mutex_unlock(&stats_mutex);
        snprintf(buf, size, "STATUS=E,\nMsg=No profile selected\n");
        return;
    }
    
    char *p = buf;
    size_t remaining = size;
    int written;
    
    // STATUS section
    written = snprintf(p, remaining,
        "STATUS=S,\n"
        "When=%ld,\n"
        "Code=70,\n"
        "Msg=CGMiner stats,\n"
        "Description=cgminer 1.0.0|BMMiner=1.0.0,\n"
        "Miner=uart_trans.1.3,\n"
        "CompileTime=%s,\n"
        "Type=Antminer %s|,\n",
        t,
        current_profile->compile_time ? current_profile->compile_time : __DATE__ " " __TIME__,
        current_profile->model_name
    );
    p += written;
    remaining -= written;
    
    // STATS section
    written = snprintf(p, remaining,
        "STATS=0,\n"
        "ID=BTM_SOC0,\n"
        "Elapsed=%d,\n"
        "Calls=0,\n"
        "Wait=0,\n"
        "Max=0,\n"
        "Min=99999999,\n"
        "GHS 5s=%.2f,\n"
        "GHS av=%.2f,\n"
        "rate_30m=%.2f,\n"
        "Mode=%d,\n"
        "miner_count=%d,\n"
        "frequency=%d,\n",
        g_stats.uptime,
        g_stats.hashrate_5s_gh,
        g_stats.hashrate_avg_gh,
        g_stats.hashrate_avg_gh * 0.98,
        atoi(current_profile->bitmain_work_mode),
        current_profile->chain_count,
        g_stats.freq
    );
    p += written;
    remaining -= written;
    
    // Fans
    written = snprintf(p, remaining,
        "fan_num=%d,\n"
        "fan1=%d,\n"
        "fan2=%d,\n"
        "fan3=%d,\n"
        "fan4=%d,\n",
        current_profile->fan_count,
        g_stats.fan_speeds[0],
        g_stats.fan_speeds[1],
        g_stats.fan_speeds[2],
        g_stats.fan_speeds[3]
    );
    p += written;
    remaining -= written;
    
    // Temperatures
    written = snprintf(p, remaining,
        "temp_num=%d,\n",
        current_profile->chain_count
    );
    p += written;
    remaining -= written;
    
    for (int i = 0; i < current_profile->chain_count && i < 4; i++) {
        written = snprintf(p, remaining,
            "temp%d=%d,\n"
            "temp2_%d=%d,\n",
            i+1, g_chains[i].temp_pic[0],
            i+1, g_chains[i].temp_pic[1]
        );
        p += written;
        remaining -= written;
    }
    
    // temp_pcb, temp_chip, temp_pic arrays for each chain
    for (int i = 0; i < current_profile->chain_count && i < 4; i++) {
        written = snprintf(p, remaining,
            "temp_pcb%d=%d-%d-%d-%d,\n"
            "temp_chip%d=%d-%d-%d-%d,\n"
            "temp_pic%d=%d-%d-%d-%d,\n",
            i+1,
            g_chains[i].temp_pcb[0], g_chains[i].temp_pcb[1],
            g_chains[i].temp_pcb[2], g_chains[i].temp_pcb[3],
            i+1,
            g_chains[i].temp_chip[0], g_chains[i].temp_chip[1],
            g_chains[i].temp_chip[2], g_chains[i].temp_chip[3],
            i+1,
            g_chains[i].temp_pic[0], g_chains[i].temp_pic[1],
            g_chains[i].temp_pic[2], g_chains[i].temp_pic[3]
        );
        p += written;
        remaining -= written;
    }
    
    // Totals
    written = snprintf(p, remaining,
        "total_rateideal=%.2f,\n"
        "rate_unit=GH,\n"
        "total_freqavg=%d,\n"
        "total_acn=%d,\n"
        "total rate=%.2f,\n"
        "temp_max=%d,\n"
        "no_matching_work=%d,\n",
        current_profile->nominal_hashrate_gh,
        g_stats.freq,
        current_profile->chain_count * current_profile->asic_per_chain,
        g_stats.hashrate_avg_gh,
        g_stats.temp_max,
        rand_range(500, 1000)
    );
    p += written;
    remaining -= written;
    
    // Chain data
    for (int i = 0; i < current_profile->chain_count && i < 4; i++) {
        written = snprintf(p, remaining,
            "chain_acn%d=%d,"
            "chain_hw%d=%d,"
            "chain_rate%d=%.2f,"
            "freq%d=%d,",
            i+1, current_profile->asic_per_chain,
            i+1, g_chains[i].hw_errors,
            i+1, g_chains[i].rate_real,
            i+1, g_chains[i].freq
        );
        p += written;
        remaining -= written;
        
        // chain_acs pattern
        char acs[512];
        build_chain_acs_pattern(acs, sizeof(acs), current_profile->asic_per_chain);
        written = snprintf(p, remaining, "chain_acs%d= %s,", i+1, acs);
        p += written;
        remaining -= written;
    }
    
    // Miner info
    written = snprintf(p, remaining,
        "miner_version=uart_trans.1.3,\n"
        "miner_id=no miner id\n"
        );
    
    pthread_mutex_unlock(&stats_mutex);
}

// ==================== NEW: Text Format for POOLS command ====================
void build_api_pools_text_format(char *buf, size_t size) {
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    char *p = buf;
    size_t remaining = size;
    int written;
    
    // STATUS section
    written = snprintf(p, remaining,
        "STATUS=S,\n"
        "When=%ld,\n"
        "Code=7,\n"
        "Msg=3 Pool(s),\n"
        "Description=cgminer 1.0.0|",
        t
    );
    p += written;
    remaining -= written;
    
    // Pool entries
    for (int i = 0; i < MAX_POOLS; i++) {
        // Calculate last share time string
        char lstime_str[32];
        if (g_pools[i].status && g_pools[i].last_share_time > 0) {
            time_t diff = t - g_pools[i].last_share_time;
            if (diff < 60) 
                snprintf(lstime_str, sizeof(lstime_str), "0:00:%02ld", diff);
            else if (diff < 3600) 
                snprintf(lstime_str, sizeof(lstime_str), "0:%02ld:%02ld", diff / 60, diff % 60);
            else 
                snprintf(lstime_str, sizeof(lstime_str), "%ld:%02ld:%02ld", diff / 3600, (diff % 3600) / 60, diff % 60);
        } else {
            strcpy(lstime_str, "0");
        }
        
        // Calculate difficulty values
        double diff_accepted = (double)g_pools[i].accepted * 524288.0;
        double diff_rejected = (double)g_pools[i].rejected * 524288.0;
        double diff_stale = (double)g_pools[i].stale * 524288.0;
        
        written = snprintf(p, remaining,
            "POOL=%d,\n"
            "URL=stratum+tcp://%s,\n"
            "Status=%s,\n"
            "Priority=%d,\n"
            "Quota=1,\n"
            "Long Poll=N,\n"
            "Getworks=%u,\n"
            "Accepted=%u,\n"
            "Rejected=%u,\n"
            "Discarded=%u,\n"
            "Stale=%u,\n"
            "Get Failures=%d,\n"
            "Remote Failures=%d,\n"
            "User=%s,\n"
            "Last Share Time=%s,\n"
            "Diff=524K,\n"
            "Diff1 Shares=0,\n"
            "Proxy Type=,\n"
            "Proxy=,\n"
            "Difficulty Accepted=%.2f,\n"
            "Difficulty Rejected=%.2f,\n"
            "Difficulty Stale=%.2f,\n"
            "Last Share Difficulty=524288.00,\n"
            "Has Stratum=true,\n"
            "Stratum Active=%s,\n"
            "Stratum URL=%s,\n"
            "Has GBT=false,\n"
            "Best Share=%.2f,\n"
            "Pool Rejected%%=0.00,\n"
            "Pool Stale%%=0.00|",
            i,
            g_pools[i].url,
            g_pools[i].status ? "Alive" : "Dead",
            g_pools[i].priority,
            g_pools[i].getworks,
            g_pools[i].accepted,
            g_pools[i].rejected,
            g_pools[i].discarded,
            g_pools[i].stale,
            g_pools[i].getfailures,
            g_pools[i].remotefailures,
            g_pools[i].user,
            lstime_str,
            diff_accepted,
            diff_rejected,
            diff_stale,
            g_pools[i].stratum_active ? "true" : "false",
            g_pools[i].stratum_url,
            (double)g_pools[i].best_share
        );
        p += written;
        remaining -= written;
        
        if (remaining < 100) break;
    }
    
    pthread_mutex_unlock(&stats_mutex);
}

// ==================== for Dashboard ====================
void build_api_stats(char *buf, size_t size) {
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    if (!current_profile) {
        pthread_mutex_unlock(&stats_mutex);
        snprintf(buf, size,
            "{"
            "\"STATUS\":{\"STATUS\":\"E\",\"when\":%ld,\"Msg\":\"No profile\",\"api_version\":\"1.0.0\"},"
            "\"INFO\":{\"miner_version\":\"%s\",\"CompileTime\":\"%s\",\"type\":\"%s\"}"
            "}",
            t,
            current_profile ? current_profile->miner_version : "Unknown",
            current_profile && current_profile->compile_time ? current_profile->compile_time : __DATE__ " " __TIME__,
            current_profile ? current_profile->model_name : "Unknown");
        return;
    }
    
    // Build chain array
    static char chains_buffer[262144];
    chains_buffer[0] = '\0';
    size_t chains_len = 0;
    
    for (int i = 0; i < current_profile->chain_count && i < MAX_CHAINS; i++) {
        ChainInfo *ch = &g_chains[i];
        
        // Build ASIC status pattern (string, not array)
        char acs_pattern[512];
        build_chain_acs_pattern(acs_pattern, sizeof(acs_pattern), current_profile->asic_per_chain);
        
        // Build TPL (2D array)
        char tpl_json[8192] = "[]";
        if (current_profile->tplArr_ptr) {
            int tpl_rows = current_profile->tpl_rows_ptr ? *current_profile->tpl_rows_ptr : 1;
            int tpl_cols = current_profile->tpl_cols_ptr ? *current_profile->tpl_cols_ptr : 1;
            if (tpl_rows > 1) {
                build_tpl_2d(current_profile->tplArr_ptr, tpl_rows, tpl_cols, tpl_json, sizeof(tpl_json));
            } else {
                build_tpl_str(current_profile->tplArr_ptr, current_profile->tplArr_len, tpl_json, sizeof(tpl_json));
            }
        }
        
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
        
        // Generate serial number
        char serial[32];
        snprintf(serial, sizeof(serial), "%s%08d",
                 current_profile->serial_prefix, rand_range(10000000, 99999999));
        
        // Calculate rates (in GH/s - large numbers like 53056)
        double rate_ideal = (current_profile->nominal_hashrate_gh / current_profile->chain_count) * 1000.0;  // Convert to GH/s
        double rate_real = (ch->rate_real > 0 ? ch->rate_real : current_profile->nominal_hashrate_gh / current_profile->chain_count) * 1000.0;
        
        char chain_buf[20480];
        int written = snprintf(chain_buf, sizeof(chain_buf),
            "%s{"
            "\"index\":%d,"
            "\"freq_avg\":%d,"
            "\"rate_ideal\":%.0f,"
            "\"rate_real\":%.0f,"
            "\"asic_num\":%d,"
            "\"asic\":\" %s\","
            "\"temp_pic\":[%d,%d,%d,%d],"
            "\"temp_pcb\":[%d,%d,%d,%d],"
            "\"temp_chip\":[%d,%d,%d,%d],"
            "\"hw\":%d,"
            "\"eeprom_loaded\":true,"
            "\"sn\":\"%s\","
            "\"hwp\":0,"
            "\"tpl\":%s"
            "}",
            (i > 0) ? "," : "",
            i,
            ch->freq,                                      // freq_avg
            rate_ideal,                                    // rate_ideal (GH/s)
            rate_real,                                     // rate_real (GH/s)
            current_profile->asic_per_chain,               // asic_num
            acs_pattern,                                   // asic (string pattern)
            ch->temp_pic[0], ch->temp_pic[1], ch->temp_pic[2], ch->temp_pic[3],// temp_pic array
            temp_pcb_avg, temp_pcb_avg, temp_pcb_avg, temp_pcb_avg,  // temp_pcb array
            temp_chip_avg, temp_chip_avg, temp_chip_avg, temp_chip_avg,  // temp_chip array
            ch->hw_errors,                                 // hw
            serial,                                        // sn
            tpl_json                                       // tpl (2D array)
        );
        
        if (chains_len + written < sizeof(chains_buffer) - 1) {
            strcat(chains_buffer, chain_buf);
            chains_len += written;
        }
    }
    
    // Build fan array
    char fan_str[256] = "";
    int fan_pos = 0;
    for (int i = 0; i < current_profile->fan_count && i < MAX_FANS; i++) {
        if (i > 0) {
            fan_str[fan_pos++] = ',';
        }
        fan_pos += snprintf(fan_str + fan_pos, sizeof(fan_str) - fan_pos, "%d", g_stats.fan_speeds[i]);
    }
    
    // Calculate rates (in GH/s - large numbers)
    double rate_5s = g_stats.hashrate_5s_gh * 1000.0;
    double rate_30m = g_stats.hashrate_avg_gh * 1000.0;
    double rate_avg = g_stats.hashrate_avg_gh * 1000.0;
    double rate_ideal = current_profile->nominal_hashrate_gh * 1000.0;
    
    // Build complete response (Bitmain/BMMiner format)
    snprintf(buf, size,
        "{"
        "\"STATUS\":{"
            "\"STATUS\":\"S\","
            "\"when\":%ld,"
            "\"Msg\":\"stats\","
            "\"api_version\":\"1.0.0\""
        "},"
        "\"INFO\":{"
            "\"miner_version\":\"%s\","
            "\"CompileTime\":\"%s\","
            "\"type\":\"%s\""
        "},"
        "\"STATS\":["
        "{"
            "\"elapsed\":%d,"
            "\"rate_5s\":%.0f,"
            "\"rate_30m\":%.0f,"
            "\"rate_avg\":%.0f,"
            "\"rate_ideal\":%.0f,"
            "\"rate_unit\":\"GH/s\","
            "\"chain_num\":%d,"
            "\"fan_num\":%d,"
            "\"fan\":[%s],"
            "\"hwp_total\":0,"
            "\"miner-mode\":%d,"
            "\"freq-level\":%d,"
            "\"chain\":[%s]"
        "}"
        "]"
        "}",
        t,                                                      // when
        current_profile->miner_version,                        // miner_version
        current_profile->compile_time ? current_profile->compile_time : __DATE__ " " __TIME__,  // CompileTime
        current_profile->model_name,                           // type
        g_stats.uptime,                                        // elapsed
        rate_5s,                                               // rate_5s (GH/s)
        rate_30m,                                              // rate_30m (GH/s)
        rate_avg,                                              // rate_avg (GH/s)
        rate_ideal,                                            // rate_ideal (GH/s)
        current_profile->chain_count,                         // chain_num
        current_profile->fan_count,                           // fan_num
        fan_str,                                               // fan array
        atoi(current_profile->bitmain_work_mode),             // miner-mode
        atoi(current_profile->bitmain_freq_level),            // freq-level
        chains_buffer                                          // chain array
    );
    
    pthread_mutex_unlock(&stats_mutex);
}
// ==================== UPDATED build_api_pools for Dashboard ====================
void build_api_pools(char *buf, size_t size)
{
    time_t t = time(NULL);
    char pools_array[65536] = "";  // This will be the POOLS array directly
    
    for (int i = 0; i < MAX_POOLS; i++)
    {
        char pool[8192];
        
        // Calculate time string for lstime
        char lstime_str[32];
        if (g_pools[i].status && g_pools[i].last_share_time > 0) {
            time_t diff = t - g_pools[i].last_share_time;
            if (diff < 60) strcpy(lstime_str, "Just now");
            else if (diff < 3600) snprintf(lstime_str, sizeof(lstime_str), "%ldm ago", diff / 60);
            else snprintf(lstime_str, sizeof(lstime_str), "%ldh ago", diff / 3600);
        } else {
            strcpy(lstime_str, "Never");
        }
        
        // Calculate difficulty values
        double diff_accepted = (double)g_pools[i].accepted * 500000.0;
        double diff_rejected = (double)g_pools[i].rejected * 500000.0;
        double diff_stale = (double)g_pools[i].stale * 500000.0;
        
        // Calculate percentages
        double total_shares = g_pools[i].accepted + g_pools[i].rejected + g_pools[i].stale;
        double pool_rejected_pct = total_shares > 0 ? (g_pools[i].rejected / total_shares) * 100.0 : 0.0;
        double pool_stale_pct = total_shares > 0 ? (g_pools[i].stale / total_shares) * 100.0 : 0.0;
        
        // Build pool object with ALL fields Dashboard expects
        snprintf(pool, sizeof(pool),
            "%s{"
            "\"POOL\":%d,"
            "\"index\":%d,"
            "\"URL\":\"%s\","
            "\"url\":\"%s\","
            "\"Status\":\"%s\","
            "\"status\":\"%s\","
            "\"Priority\":%d,"
            "\"priority\":%d,"
            "\"Quota\":1,"
            "\"quota\":1,"
            "\"Long Poll\":\"N\","
            "\"long_poll\":\"N\","
            "\"Getworks\":%u,"
            "\"getworks\":%u,"
            "\"Accepted\":%u,"
            "\"accepted\":%u,"
            "\"Rejected\":%u,"
            "\"rejected\":%u,"
            "\"Works\":%u,"
            "\"works\":%u,"
            "\"Discarded\":%u,"
            "\"discarded\":%u,"
            "\"Stale\":%u,"
            "\"stale\":%u,"
            "\"Get Failures\":%d,"
            "\"getfailures\":%d,"
            "\"Remote Failures\":%d,"
            "\"remotefailures\":%d,"
            "\"User\":\"%s\","
            "\"user\":\"%s\","
            "\"Pass\":\"%s\","
            "\"pass\":\"%s\","
            "\"Last Share Time\":%ld,"
            "\"lstime\":\"%s\","
            "\"Diff\":\"131072\","
            "\"diff\":\"131072\","
            "\"Diff1 Shares\":0,"
            "\"diff1_shares\":0,"
            "\"Proxy Type\":\"\","
            "\"proxy_type\":\"\","
            "\"Proxy\":\"\","
            "\"proxy\":\"\","
            "\"Difficulty Accepted\":%.2f,"
            "\"diffa\":%.2f,"
            "\"Difficulty Rejected\":%.2f,"
            "\"diffr\":%.2f,"
            "\"Difficulty Stale\":%.2f,"
            "\"diffs\":%.2f,"
            "\"Last Share Difficulty\":131072,"
            "\"lsdiff\":131072,"
            "\"Has Stratum\":true,"
            "\"has_stratum\":true,"
            "\"Stratum Active\":%s,"
            "\"stratum_active\":%s,"
            "\"Stratum URL\":\"%s\","
            "\"stratum_url\":\"%s\","
            "\"Has GBT\":false,"
            "\"has_gbt\":false,"
            "\"Best Share\":%u,"
            "\"best_share\":%u,"
            "\"Pool Rejected%%\":%.2f,"
            "\"pool_rejected%%\":%.2f,"
            "\"Pool Stale%%\":%.2f,"
            "\"pool_stale%%\":%.2f"
            "}",
            (i > 0) ? "," : "",
            i, i,
            g_pools[i].url, g_pools[i].url,
            g_pools[i].status ? "Alive" : "Dead",
            g_pools[i].status ? "Alive" : "Dead",
            g_pools[i].priority, g_pools[i].priority,
            g_pools[i].getworks, g_pools[i].getworks,
            g_pools[i].accepted, g_pools[i].accepted,
            g_pools[i].rejected, g_pools[i].rejected,
            g_pools[i].accepted + g_pools[i].rejected,
            g_pools[i].accepted + g_pools[i].rejected,
            g_pools[i].discarded, g_pools[i].discarded,
            g_pools[i].stale, g_pools[i].stale,
            g_pools[i].getfailures, g_pools[i].getfailures,
            g_pools[i].remotefailures, g_pools[i].remotefailures,
            g_pools[i].user, g_pools[i].user,
            g_pools[i].pass, g_pools[i].pass,
            g_pools[i].status ? (long)g_pools[i].last_share_time : 0,
            lstime_str,
            diff_accepted, diff_accepted,
            diff_rejected, diff_rejected,
            diff_stale, diff_stale,
            g_pools[i].status ? "true" : "false",
            g_pools[i].status ? "true" : "false",
            g_pools[i].stratum_url, g_pools[i].stratum_url,
            g_pools[i].best_share, g_pools[i].best_share,
            pool_rejected_pct, pool_rejected_pct,
            pool_stale_pct, pool_stale_pct
        );
        
        strcat(pools_array, pool);
    }

    // Standard cgminer-api format - Dashboard will extract .POOLS array
    snprintf(buf, size,
        "{"
        "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":7,\"Msg\":\"Pool %d\",\"Description\":\"%s %s\"}],"
        "\"POOLS\":[%s],"
        "\"pool_count\":%d,"
        "\"id\":1"
        "}",
        t,
        MAX_POOLS,
        current_profile ? current_profile->miner_version : "Unknown",
        VERSION,
        pools_array,
        MAX_POOLS
    );
}

void build_api_version(char *buf, size_t size)
{
    time_t t = time(NULL);

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{"
             "\"STATS\":\"S\","
             "\"When\":%ld,"
             "\"Code\":22,"
             "\"Msg\":\"CGMiner versions\","
             "\"Description\":\"%s %s\""
             "}],"
             "\"VERSION\":[{"
             "\"cgminer\":\"%s\","
             "\"api\":\"%s\","
             "\"miner\":\"%s\","
             "\"compile_time\":\"%s\","
             "\"type\":\"%s\","
             "\"api_ver\":\"%s\","
             "\"SemVersion\":\"%s\","
             "\"fw_ver\":\"%s\""
             "}],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             current_profile ? current_profile->cgminer_version : "4.11.1",
             current_profile ? current_profile->api_version : "3.7",
             current_profile ? current_profile->miner_type : "Unknown",
             current_profile && current_profile->compile_time ? current_profile->compile_time : __DATE__ " " __TIME__,
             current_profile ? current_profile->model_name : "Unknown",
             VERSION,VERSION,VERSION);
}

void build_api_devs(char *buf, size_t size)
{
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);

    char devs_data[16384] = "";
    if (current_profile)
    {
        for (int i = 0; i < current_profile->chain_count && i < MAX_CHAINS; i++)
        {
            char dev[4096];
            snprintf(dev, sizeof(dev),
                     "%s{"
                     "\"ASC\":%d,"
                     "\"Name\":\"BC%d\","
                     "\"ID\":%d,"
                     "\"Enabled\":\"Y\","
                     "\"Status\":\"Alive\","
                     "\"Temperature\":%d,"
                     "\"MHS av\":%.2f,"
                     "\"MHS 5s\":%.2f,"
                     "\"Accepted\":%u,"
                     "\"Rejected\":%u,"
                     "\"Hardware Errors\":%d,"
                     "\"Utility\":%.2f,"
                     "\"Last Share Pool\":0,"
                     "\"Last Share Time\":%ld,"
                     "\"Total MH\":%.2f,"
                     "\"Frequency\":%d,"
                     "\"Fan Speed\":%d,"
                     "\"Fan Percent\":%d,"
                     "\"Device Hardware%%\":%.4f,"
                     "\"Device Rejected%%\":%.4f,"
                     "\"Device Elapsed\":%d"
                     "}",
                     (i > 0) ? "," : "",
                     i, i, i,
                     g_chains[i].temp_pic[0],
                     g_chains[i].rate_real * 1000.0,
                     g_chains[i].rate_real * 1000.0,
                     g_stats.accepted / (current_profile->chain_count > 0 ? current_profile->chain_count : 1),
                     g_stats.rejected / (current_profile->chain_count > 0 ? current_profile->chain_count : 1),
                     g_stats.hw_errors / (current_profile->chain_count > 0 ? current_profile->chain_count : 1),
                     rand_double(5.0, 15.0),
                     (long)(t - rand_range(0, 60)),
                     g_chains[i].rate_real * 1000.0 * g_stats.uptime,
                     g_chains[i].freq,
                     g_stats.fan_speeds[0],
                     g_stats.fan_pct[0],
                     0.0001,
                     0.001,
                     g_stats.uptime);
            strcat(devs_data, dev);
        }
    }

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":9,\"Msg\":\"ASCs\",\"Description\":\"%s %s\"}],"
             "\"DEVS\":[%s],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             devs_data);

    pthread_mutex_unlock(&stats_mutex);
}

void build_api_config(char *buf, size_t size)
{
    time_t t = time(NULL);

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":33,\"Msg\":\"CGMiner config\",\"Description\":\"%s %s\"}],"
             "\"CONFIG\":[{"
             "\"ASC Count\":%d,"
             "\"PGA Count\":0,"
             "\"Pool Count\":%d,"
             "\"Strategy\":\"Failover\","
             "\"Log Interval\":5,"
             "\"Device Code\":\"\","
             "\"OS\":\"Linux\","
             "\"Failover-Only\":false,"
             "\"ScanTime\":60,"
             "\"Queue\":9999,"
             "\"Expiry\":120"
             "}],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             current_profile ? current_profile->chain_count : 3,
             MAX_POOLS);
}

void build_api_warning(char *buf, size_t size)
{
    time_t t = time(NULL);

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Warnings\",\"Description\":\"%s %s\"}],"
             "\"WARNING\":[],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION);
}

// UPDATED build_api_rate to support chart
void build_api_rate(char *buf, size_t size)
{
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    if (!current_profile) {
        pthread_mutex_unlock(&stats_mutex);
        snprintf(buf, size, "{\"error\":\"No profile\"}");
        return;
    }
    
    // Generate xAxis labels (last 20 points, each representing 3 minutes)
    char xAxis[1024] = "";
    int now_hour = (t / 3600) % 24;
    int now_min = (t / 60) % 60;
    for (int i = 0; i < 20; i++) {
        if (i > 0) strcat(xAxis, ",");
        int minute = now_min - (19 - i) * 3;
        int hour = now_hour;
        while (minute < 0) {
            minute += 60;
            hour = (hour - 1 + 24) % 24;
        }
        char time_str[16];
        snprintf(time_str, sizeof(time_str), "\"%02d:%02d\"", hour, minute);
        strcat(xAxis, time_str);
    }
    
    // Generate series data for each chain
    char series[16384] = "";
    for (int c = 0; c < current_profile->chain_count; c++) {
        if (c > 0) strcat(series, ",");
        char chain_series[4096] = "";
        snprintf(chain_series, sizeof(chain_series),
            "{"
            "\"name\":\"Chain %d\","
            "\"type\":\"line\","
            "\"smooth\":true,"
            "\"data\":[",
            c+1);
        // Generate 20 random points based on current rate
        double base_rate = g_chains[c].rate_real * 1000.0; // in GH/s? Actually we want TH/s? dashboard uses TH/s
        // chain rate in stats is in TH/s, so keep it TH/s
        for (int i = 0; i < 20; i++) {
            if (i > 0) strcat(chain_series, ",");
            double variation = 0.9 + 0.2 * ((double)rand() / RAND_MAX);
            double val = base_rate * variation;
            char val_str[32];
            snprintf(val_str, sizeof(val_str), "%.2f", val);
            strcat(chain_series, val_str);
        }
        strcat(chain_series, "]}");
        strcat(series, chain_series);
    }
    
    snprintf(buf, size,
        "{"
        "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Hashrate\",\"Description\":\"%s %s\"}],"
        "\"RATE\":[{"
        "\"unit\":\"TH/s\","
        "\"xAxis\":[%s],"
        "\"series\":[%s]"
        "}],"
        "\"id\":1"
        "}",
        t,
        current_profile ? current_profile->miner_version : "Unknown",
        VERSION,
        xAxis,
        series);
    
    pthread_mutex_unlock(&stats_mutex);
}

void build_api_coin(char *buf, size_t size)
{
    time_t t = time(NULL);

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":78,\"Msg\":\"Coin\",\"Description\":\"%s %s\"}],"
             "\"COIN\":[{\""
             "Hash Method\":\"sha256d\","
             "\"Current Block Time\":%ld,"
             "\"Current Block Hash\":\"000000000000000000%08x%08x\","
             "\"LP\":true,"
             "\"Network Difficulty\":%.4f"
             "}],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             t,
             rand(), rand(),
             83750964741977.16);
}

void build_api_lcd(char *buf, size_t size)
{
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"LCD\",\"Description\":\"%s %s\"}],"
             "\"LCD\":[{"
             "\"Elapsed\":%d,"
             "\"GHS av\":%.2f,"
             "\"Temperature\":%d,"
             "\"Fan Speed\":%d,"
             "\"Accepted\":%u,"
             "\"Rejected\":%u,"
             "\"Best Share\":%lu"
             "}],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             g_stats.uptime,
             g_stats.hashrate_avg_gh,
             g_stats.temp_avg,
             g_stats.fan_speeds[0],
             g_stats.accepted,
             g_stats.rejected,
             g_stats.best_share);

    pthread_mutex_unlock(&stats_mutex);
}

// ==================== Extended API Commands ====================

void build_api_asccount(char *buf, size_t size)
{
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    int total_asics = 0;
    if (current_profile) {
        total_asics = current_profile->chain_count * current_profile->asic_per_chain;
    }

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":1,\"Msg\":\"ASC count\",\"Description\":\"%s %s\"}],"
             "\"ASCS\":[{\"Count\":%d}],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             total_asics);

    pthread_mutex_unlock(&stats_mutex);
}

void build_api_asc(char *buf, size_t size, int asc_id)
{
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    if (!current_profile || asc_id < 0 || asc_id >= current_profile->chain_count) {
        snprintf(buf, size,
                 "{\"STATUS\":[{\"STATS\":\"E\",\"When\":%ld,\"Code\":15,\"Msg\":\"Invalid ASC id %d\",\"Description\":\"%s %s\"}],\"id\":1}",
                 t, asc_id,
                 current_profile ? current_profile->miner_version : "Unknown",
                 VERSION);
        pthread_mutex_unlock(&stats_mutex);
        return;
    }

    ChainInfo *chain = &g_chains[asc_id];
    
    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":9,\"Msg\":\"ASC%d\",\"Description\":\"%s %s\"}],"
             "\"ASC\":[{"
             "\"ASC\":%d,"
             "\"Name\":\"%s\","
             "\"ID\":%d,"
             "\"Enabled\":\"Y\","
             "\"Status\":\"Alive\","
             "\"Temperature\":%.2f,"
             "\"MHS av\":%.2f,"
             "\"MHS 5s\":%.2f,"
             "\"MHS 1m\":%.2f,"
             "\"MHS 5m\":%.2f,"
             "\"MHS 15m\":%.2f,"
             "\"Accepted\":%u,"
             "\"Rejected\":%u,"
             "\"Hardware Errors\":%d,"
             "\"Utility\":%.2f,"
             "\"Last Share Pool\":%d,"
             "\"Last Share Time\":%ld,"
             "\"Total MH\":%.4f,"
             "\"Diff1 Work\":%u,"
             "\"Difficulty Accepted\":%.2f,"
             "\"Difficulty Rejected\":%.2f,"
             "\"Last Share Difficulty\":%.2f,"
             "\"Last Valid Work\":%ld,"
             "\"Device Hardware%%\":%.4f,"
             "\"Device Rejected%%\":%.4f,"
             "\"Device Elapsed\":%d"
             "}],"
             "\"id\":1"
             "}",
             t, asc_id,
             current_profile->miner_version,
             VERSION,
             asc_id,
             current_profile->asic_type,
             asc_id,
             (double)chain->temp_chip_avg,
             chain->rate_real * 1000.0,
             chain->rate_real * 1000.0,
             chain->rate_real * 1000.0 * 0.98,
             chain->rate_real * 1000.0 * 0.97,
             chain->rate_real * 1000.0 * 0.96,
             g_stats.accepted / current_profile->chain_count,
             g_stats.rejected / current_profile->chain_count,
             chain->hw_errors,
             g_stats.utility / current_profile->chain_count,
             0,
             g_stats.last_share_time,
             g_stats.total_mh / current_profile->chain_count,
             g_stats.accepted / current_profile->chain_count,
             g_stats.difficulty_accepted / current_profile->chain_count,
             g_stats.difficulty_rejected / current_profile->chain_count,
             500000.0,
             g_stats.last_share_time,
             chain->hw_errors > 0 ? (double)chain->hw_errors / (g_stats.accepted + g_stats.rejected + chain->hw_errors) * 100.0 : 0.0,
             g_stats.reject_ratio / current_profile->chain_count,
             g_stats.uptime);

    pthread_mutex_unlock(&stats_mutex);
}

void build_api_edevs(char *buf, size_t size)
{
    // Extended device stats - similar to devs but with more details
    build_api_devs(buf, size);
}

void build_api_check(char *buf, size_t size, const char *command)
{
    time_t t = time(NULL);
    
    // Check if command exists
    const char *valid_commands[] = {
        "summary", "stats", "pools", "version", "devs", "config",
        "warning", "rate", "coin", "lcd", "restart", "reload",
        "sleep", "quit", "debug", "switchpool", "addpool", "removepool",
        "setconfig", "asccount", "asc", "edevs", "check", "notify",
        "devdetails", "privileged", NULL
    };
    
    bool found = false;
    for (int i = 0; valid_commands[i] != NULL; i++) {
        if (strcasecmp(command, valid_commands[i]) == 0) {
            found = true;
            break;
        }
    }
    
    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"%s\",\"When\":%ld,\"Code\":%d,\"Msg\":\"%s\",\"Description\":\"%s %s\"}],"
             "\"CHECK\":[{\"Exists\":\"%s\",\"Access\":\"%s\"}],"
             "\"id\":1"
             "}",
             found ? "S" : "E",
             t,
             found ? 60 : 14,
             found ? "Command exists" : "Invalid command",
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             found ? "Y" : "N",
             found ? "Y" : "N");
}

void build_api_notify(char *buf, size_t size)
{
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":60,\"Msg\":\"Notify\",\"Description\":\"%s %s\"}],"
             "\"NOTIFY\":[{"
             "\"NOTIFY\":0,"
             "\"Name\":\"ASC\","
             "\"ID\":0,"
             "\"Last Well\":%ld,"
             "\"Last Not Well\":%ld,"
             "\"Reason Not Well\":\"None\","
             "\"*Thread Fail Init\":0,"
             "\"*Thread Zero Hash\":0,"
             "\"*Thread Fail Queue\":0,"
             "\"*Dev Sick Idle 60s\":0,"
             "\"*Dev Dead Idle 600s\":0,"
             "\"*Dev Nostart\":0,"
             "\"*Dev Over Heat\":0,"
             "\"*Dev Thermal Cutoff\":0,"
             "\"*Dev Comms Error\":0,"
             "\"*Dev Throttle\":0"
             "}],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             t,
             (long)0);

    pthread_mutex_unlock(&stats_mutex);
}

void build_api_devdetails(char *buf, size_t size)
{
    pthread_mutex_lock(&stats_mutex);
    time_t t = time(NULL);
    
    char details[16384] = "";
    if (current_profile) {
        for (int i = 0; i < current_profile->chain_count && i < MAX_CHAINS; i++) {
            char detail[2048];
            snprintf(detail, sizeof(detail),
                     "%s{"
                     "\"DEVDETAILS\":%d,"
                     "\"Name\":\"%s\","
                     "\"ID\":%d,"
                     "\"Driver\":\"%s\","
                     "\"Kernel\":\"N/A\","
                     "\"Model\":\"%s\","
                     "\"Device Path\":\"/dev/bitmain-asic%d\""
                     "}",
                     i > 0 ? "," : "",
                     i,
                     current_profile->asic_type,
                     i,
                     "bitmain",
                     current_profile->model_name,
                     i);
            strncat(details, detail, sizeof(details) - strlen(details) - 1);
        }
    }

    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":69,\"Msg\":\"Device Details\",\"Description\":\"%s %s\"}],"
             "\"DEVDETAILS\":[%s],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION,
             details);

    pthread_mutex_unlock(&stats_mutex);
}

void build_api_privileged(char *buf, size_t size)
{
    time_t t = time(NULL);
    
    snprintf(buf, size,
             "{"
             "\"STATUS\":[{\"STATS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Privileged access OK\",\"Description\":\"%s %s\"}],"
             "\"id\":1"
             "}",
             t,
             current_profile ? current_profile->miner_version : "Unknown",
             VERSION);
}

void handle_restart(char *buf, size_t size) {
    log_message("INFO", "Restarting miner...");
    start_time = time(NULL);
    pthread_mutex_lock(&g_stats_mutex);
    g_stats.accepted = 0;
    g_stats.rejected = 0;
    g_stats.hw_errors = 0;
    g_stats.found_blocks = 0;
    g_stats.getworks = 0;
    g_stats.total_mh = 0;
    pthread_mutex_unlock(&g_stats_mutex);
    
    snprintf(buf, size,
        "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Miner restarted\"}],\"id\":1}",
        time(NULL));
}

void handle_reload(char *buf, size_t size) {
    log_message("INFO", "Reloading configurations...");
    reload_pools_from_file();
    snprintf(buf, size,
        "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Config reloaded\"}],\"id\":1}",
        time(NULL));
}

void handle_sleep(char *buf, size_t size) {
    log_message("INFO", "Miner going to sleep mode...");
    snprintf(buf, size,
        "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Miner sleeping\"}],\"id\":1}",
        time(NULL));
}

void handle_quit(char *buf, size_t size) {
    g_running = 0;
    snprintf(buf, size, "BYE");
}

void handle_switchpool(char *buf, size_t size, int pool_id) {
    time_t t = time(NULL);
    if (pool_id >= 0 && pool_id < MAX_POOLS) {
        for (int i = 0; i < MAX_POOLS; i++) {
            g_pools[i].status = (i == pool_id) ? 1 : 0;
            g_pools[i].stratum_active = (i == pool_id) ? 1 : 0;
        }
        log_message("INFO", "Switched to pool %d", pool_id);
    }
    
    snprintf(buf, size,
        "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Switch pool\"}],\"id\":1}",
        t);
}

void handle_addpool(char *buf, size_t size, const char *url, const char *user, const char *pass) {
    time_t t = time(NULL);
    log_message("INFO", "Add pool: %s", url);
    snprintf(buf, size,
        "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Add pool\"}],\"id\":1}",
        t);
}

void handle_removepool(char *buf, size_t size, int pool_id) {
    time_t t = time(NULL);
    log_message("INFO", "Remove pool %d", pool_id);
    snprintf(buf, size,
        "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Remove pool\"}],\"id\":1}",
        t);
}

void handle_debug(char *buf, size_t size, const char *param) {
    if (param && (strstr(param, "true") || strstr(param, "on"))) {
        debug_logging = 1;
        verbose_logging = 1;
    } else {
        debug_logging = 0;
    }
    snprintf(buf, size,
        "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":79,\"Msg\":\"Debug settings\"}],"
        "\"DEBUG\":[{\"Silent\":false,\"Quiet\":%s,\"Verbose\":%s,\"Debug\":%s}],\"id\":1}",
        time(NULL),
        cgminer_opts.quiet ? "true" : "false",
        verbose_logging ? "true" : "false",
        debug_logging ? "true" : "false");
}

void handle_setconfig(char *buf, size_t size, const char *json_param) {
    log_message("INFO", "Received setconfig command");
    if (json_param && strlen(json_param) > 0) {
        if (apply_config_from_json(json_param) == 0) {
            snprintf(buf, size,
                "{\"STATUS\":[{\"STATUS\":\"S\",\"When\":%ld,\"Code\":0,\"Msg\":\"Configuration updated\"}],\"id\":1}",
                time(NULL));
        } else {
            snprintf(buf, size,
                "{\"STATUS\":[{\"STATUS\":\"E\",\"When\":%ld,\"Code\":1,\"Msg\":\"Failed to update configuration\"}],\"id\":1}",
                time(NULL));
        }
    } else {
        snprintf(buf, size,
            "{\"STATUS\":[{\"STATUS\":\"E\",\"When\":%ld,\"Code\":2,\"Msg\":\"No configuration data provided\"}],\"id\":1}",
            time(NULL));
    }
}