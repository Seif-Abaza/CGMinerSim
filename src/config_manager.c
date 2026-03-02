#include "cgminer.h"

void parse_pools_from_json(const char *json)
{
    const char *p = json;
    int pool_idx = 0;
    int found_valid_pool = 0;
    log_message("DEBUG", "Parsing pools from JSON");
    // Temporary pools
    PoolInfo temp_pools[MAX_POOLS];
    memset(temp_pools, 0, sizeof(temp_pools));

    // Try to read pools from JSON
    while (pool_idx < MAX_POOLS && p && *p)
    {
        char *url_start = strstr(p, "\"url\"");
        if (!url_start)
            break;

        url_start += 5;
        while (*url_start == ' ' || *url_start == '\t')
            url_start++;
        if (*url_start == ':')
            url_start++;
        while (*url_start == ' ' || *url_start == '\t')
            url_start++;

        if (*url_start != '"')
        {
            p = url_start;
            continue;
        }
        url_start++;

        char *url_end = strchr(url_start, '"');
        if (!url_end)
            break;

        char url[256] = {0};
        size_t url_len = url_end - url_start;
        if (url_len >= sizeof(url))
            url_len = sizeof(url) - 1;
        strncpy(url, url_start, url_len);

        // Skip empty URL
        if (url[0] == '\0' || strcmp(url, "null") == 0 || strcmp(url, "undefined") == 0)
        {
            p = url_end + 1;
            continue;
        }

        p = url_end + 1;
        char *user_start = strstr(p, "\"user\"");
        if (!user_start)
            break;

        user_start += 6;
        while (*user_start == ' ' || *user_start == '\t')
            user_start++;
        if (*user_start == ':')
            user_start++;
        while (*user_start == ' ' || *user_start == '\t')
            user_start++;

        if (*user_start != '"')
            continue;
        user_start++;

        char *user_end = strchr(user_start, '"');
        if (!user_end)
            break;

        char user[256] = {0};
        size_t user_len = user_end - user_start;
        if (user_len >= sizeof(user))
            user_len = sizeof(user) - 1;
        strncpy(user, user_start, user_len);

        // Skip empty user
        if (user[0] == '\0')
        {
            p = user_end + 1;
            continue;
        }

        p = user_end + 1;
        char *pass_start = strstr(p, "\"pass\"");
        char pass[64] = "x";

        if (pass_start)
        {
            pass_start += 6;
            while (*pass_start == ' ' || *pass_start == '\t')
                pass_start++;
            if (*pass_start == ':')
                pass_start++;
            while (*pass_start == ' ' || *pass_start == '\t')
                pass_start++;

            if (*pass_start == '"')
            {
                pass_start++;
                char *pass_end = strchr(pass_start, '"');
                if (pass_end)
                {
                    size_t pass_len = pass_end - pass_start;
                    if (pass_len < sizeof(pass))
                    {
                        strncpy(pass, pass_start, pass_len);
                        pass[pass_len] = '\0';
                    }
                    p = pass_end + 1;
                }
            }
        }

        // Save valid pool to temporary array
        strncpy(temp_pools[pool_idx].url, url, 255);
        strncpy(temp_pools[pool_idx].user, user, 255);
        strncpy(temp_pools[pool_idx].pass, pass[0] ? pass : "x", 63);
        strncpy(temp_pools[pool_idx].stratum_url, url, 255);
        temp_pools[pool_idx].priority = pool_idx;
        temp_pools[pool_idx].has_stratum = 1;

        log_message("INFO", "Parsed pool %d: %s", pool_idx, url);
        pool_idx++;
        found_valid_pool = 1;
    }

    if (found_valid_pool)
    {
        memcpy(g_pools, temp_pools, sizeof(g_pools));
        g_pools[0].status = 1;
        g_pools[0].stratum_active = 1;
        log_message("INFO", "Loaded %d valid pools from config", pool_idx);
    }
    else
    {
        log_message("WARN", "No valid pools found in config, keeping existing or using defaults");
        if (strlen(g_pools[0].url) > 1)
        {
            set_default_pools();
        }
    }
}

int apply_config_from_json(const char *json)
{
    pthread_mutex_lock(&stats_mutex);

    log_message("INFO", "Applying new configuration...");

    parse_pools_from_json(json);

    char val[256];
    if (json_get_string(json, "api-allow", val, sizeof(val)))
        strncpy(cgminer_opts.api_allow, val, 255);
    if (json_get_string(json, "api-groups", val, sizeof(val)))
        strncpy(cgminer_opts.api_groups, val, 255);

    cgminer_opts.api_listen = json_get_bool(json, "api-listen", cgminer_opts.api_listen);
    cgminer_opts.api_network = json_get_bool(json, "api-network", cgminer_opts.api_network);

    int port = json_get_int(json, "api-port", -1);
    if (port > 0)
        cgminer_opts.api_port = port;

    int fan_pwm = json_get_int(json, "bitmain-fan-pwm", -1);
    if (fan_pwm >= 0)
        g_stats.fan_pct[0] = fan_pwm;

    int freq = json_get_int(json, "bitmain-freq", -1);
    if (freq > 0)
        g_stats.freq = freq;

    if (json_get_string(json, "bitmain-voltage", val, sizeof(val)))
    {
        g_stats.voltage = atof(val) / 1000.0;
    }

    if (current_profile)
    {
        current_profile->default_fan_ctrl = json_get_bool(json, "bitmain-fan-ctrl", current_profile->default_fan_ctrl);

        if (json_get_string(json, "bitmain-hashrate-percent", val, sizeof(val)))
            strncpy(current_profile->bitmain_hashrate_percent, val, 7);
        if (json_get_string(json, "bitmain-work-mode", val, sizeof(val)))
            strncpy(current_profile->bitmain_work_mode, val, 7);
        if (json_get_string(json, "bitmain-freq-level", val, sizeof(val)))
            strncpy(current_profile->bitmain_freq_level, val, 7);
        if (json_get_string(json, "bitmain-ccdelay", val, sizeof(val)))
            strncpy(current_profile->bitmain_ccdelay, val, 7);
        if (json_get_string(json, "bitmain-pwth", val, sizeof(val)))
            strncpy(current_profile->bitmain_pwth, val, 7);
    }

    pthread_mutex_unlock(&stats_mutex);

#if AUTO_SAVE_CONFIG
    log_message("DEBUG", "==== 1-Saving CGMiner  ====");
    save_cgminer_conf();
#else
    log_message("INFO", "Configuration applied (not saved - auto-save disabled)");
#endif

    log_message("INFO", "Configuration applied and saved");
    return 0;
}

void load_cgminer_conf(void)
{
    char buf[16384];
    buf[0] = '\0';  // Initialize buffer

    fprintf(stderr, "DEBUG: load_cgminer_conf - reading file\n");
    fflush(stderr);
    
    int read_result = read_file_content(CGMINER_CONF, buf, sizeof(buf));
    fprintf(stderr, "DEBUG: read_file_content returned %d\n", read_result);
    fflush(stderr);
    
    if (read_result <= 0)
    {
        log_message("INFO", "Creating default %s", CGMINER_CONF);

        // Set default pools regardless of g_pools state
        set_default_pools();
        
        // Note: buf is empty, so json_get_* will return defaults
        int freq = json_get_int(buf, "bitmain-freq", -1);
        if (freq > 0) g_conf_freq = freq;
        
        char volt_str[32];
        if (json_get_string(buf, "bitmain-voltage", volt_str, sizeof(volt_str))) {
            g_conf_voltage = atoi(volt_str);
        }
        
        int fan_pwm = json_get_int(buf, "bitmain-fan-pwm", -1);
        if (fan_pwm >= 0) g_conf_fan_pwm = fan_pwm;
    }
    else
    {
        log_message("INFO", "Loaded %s", CGMINER_CONF);
        parse_pools_from_json(buf);

        char val[256];
        if (json_get_string(buf, "api-allow", val, sizeof(val)))
            strncpy(cgminer_opts.api_allow, val, 255);
            cgminer_opts.api_allow[255] = '\0';  // ← Ensure null termination
        if (json_get_string(buf, "api-groups", val, sizeof(val)))
            strncpy(cgminer_opts.api_groups, val, 255);
            cgminer_opts.api_groups[255] = '\0';  // ← Ensure null termination

        cgminer_opts.api_listen = json_get_bool(buf, "api-listen", 1);
        cgminer_opts.api_network = json_get_bool(buf, "api-network", 1);

        int port = json_get_int(buf, "api-port", -1);
        if (port > 0)
            cgminer_opts.api_port = port;

        log_message("DEBUG", "Parsed cgminer.conf successfully");
    }
    
    fprintf(stderr, "DEBUG: load_cgminer_conf done\n");
    fflush(stderr);
}


void load_network_conf(void)
{
    char buf[1024];

    fprintf(stderr, "DEBUG: load_network_conf - start\n");
    fflush(stderr);
    
    if (read_file_content(NETWORK_CONF, buf, sizeof(buf)) < 0)
    {
        fprintf(stderr, "DEBUG: Creating default network conf\n");
        fflush(stderr);
        
        log_message("INFO", "Creating default %s", NETWORK_CONF);

        fprintf(stderr, "DEBUG: snprintf for network conf\n");
        fflush(stderr);
        
        snprintf(buf, sizeof(buf),
                 "hostname=%s\n"
                 "ipaddress=%s\n"
                 "netmask=%s\n"
                 "gateway=%s\n"
                 "dnsservers=%s\n",
                 g_network.hostname,
                 g_network.ipaddress,
                 g_network.netmask,
                 g_network.gateway,
                 g_network.dnsservers);

        fprintf(stderr, "DEBUG: write_file_content for network, buf len=%zu\n", strlen(buf));
        fflush(stderr);
        
        int result = write_file_content(NETWORK_CONF, buf);
        
        fprintf(stderr, "DEBUG: write_file_content returned %d\n", result);
        fflush(stderr);
    }
    else
    {
        log_message("INFO", "Loaded %s", NETWORK_CONF);

        char *line = strtok(buf, "\n");
        while (line)
        {
            if (strncmp(line, "hostname=", 9) == 0)
                strncpy(g_network.hostname, line + 9, sizeof(g_network.hostname) - 1);
            else if (strncmp(line, "ipaddress=", 10) == 0)
                strncpy(g_network.ipaddress, line + 10, sizeof(g_network.ipaddress) - 1);
            else if (strncmp(line, "netmask=", 8) == 0)
                strncpy(g_network.netmask, line + 8, sizeof(g_network.netmask) - 1);
            else if (strncmp(line, "gateway=", 8) == 0)
                strncpy(g_network.gateway, line + 8, sizeof(g_network.gateway) - 1);
            else if (strncmp(line, "dnsservers=", 11) == 0)
                strncpy(g_network.dnsservers, line + 11, sizeof(g_network.dnsservers) - 1);
            else if (strncmp(line, "dhcp=", 5) == 0)
            {
                if (strstr(line, "true"))
                    strcpy(g_network.nettype, "DHCP");
                else
                    strcpy(g_network.nettype, "Static");
            }
            line = strtok(NULL, "\n");
        }
    }
    
    fprintf(stderr, "DEBUG: load_network_conf done\n");
    fflush(stderr);
}

void save_network_conf(void)
{
    char buf[1024];

    if (strcmp(g_network.nettype, "DHCP") == 0 || strcmp(g_network.nettype, "1") == 0)
    {
        snprintf(buf, sizeof(buf),
                 "dhcp=true\n"
                 "hostname=%s\n",
                 g_network.hostname);
    }
    else
    {
        snprintf(buf, sizeof(buf),
                 "hostname=%s\n"
                 "ipaddress=%s\n"
                 "netmask=%s\n"
                 "gateway=%s\n"
                 "dnsservers=%s\n",
                 g_network.hostname,
                 g_network.ipaddress,
                 g_network.netmask,
                 g_network.gateway,
                 g_network.dnsservers);
    }

    write_file_content(NETWORK_CONF, buf);
}

void load_bitmain_category(void)
{
    char buf[1024];
    
    fprintf(stderr, "DEBUG: load_bitmain_category - start\n");
    fflush(stderr);

    if (read_file_content(BITMAIN_CATEGORY, buf, sizeof(buf)) < 0)
    {
        fprintf(stderr, "DEBUG: Creating default bitmain_category\n");
        fflush(stderr);
        
        log_message("INFO", "Creating default %s", BITMAIN_CATEGORY);

        fprintf(stderr, "DEBUG: current_profile=%p\n", (void*)current_profile);
        fflush(stderr);
        
        const char *model_name = current_profile ? current_profile->model_name : "Unknown";
        const char *asic_type = current_profile ? current_profile->asic_type : "Unknown";
        const char *hw_version = current_profile ? current_profile->hw_version : "1.0.0";
        const char *serial_prefix = current_profile ? current_profile->serial_prefix : "UNK";
        
        fprintf(stderr, "DEBUG: model_name=%s, asic_type=%s\n", model_name, asic_type);
        fflush(stderr);

        snprintf(buf, sizeof(buf),
                 "category=%s\n"
                 "model=%s\n"
                 "vendor=%s\n"
                 "version=%s\n"
                 "hw_version=%s\n"
                 "serial_prefix=%s\n"
                 "asic_type=%s\n"
                 "asic_count=%d\n"
                 "chain_count=%d\n",
                 model_name,
                 model_name,
                 current_profile ? (current_profile->vendor == VENDOR_BITMAIN ? "Bitmain" : current_profile->vendor == VENDOR_CANAAN ? "Canaan"
                                                                                        : current_profile->vendor == VENDOR_MICROBT  ? "MicroBT"
                                                                                                                                     : "Unknown")
                                 : "Unknown",
                 VERSION,
                 hw_version,
                 serial_prefix,
                 asic_type,
                 current_profile ? current_profile->asic_count : 0,
                 current_profile ? current_profile->chain_count : 0);

        fprintf(stderr, "DEBUG: snprintf done, len=%zu\n", strlen(buf));
        fflush(stderr);
        
        write_file_content(BITMAIN_CATEGORY, buf);
        
        fprintf(stderr, "DEBUG: write_file_content done\n");
        fflush(stderr);
    }
    
    fprintf(stderr, "DEBUG: load_bitmain_category done\n");
    fflush(stderr);
}

void save_bitmain_category(void)
{
    char buf[1024];
    snprintf(buf, sizeof(buf),
             "category=%s\n"
             "model=%s\n"
             "vendor=%s\n"
             "version=%s\n"
             "hw_version=%s\n"
             "serial_prefix=%s\n"
             "asic_type=%s\n"
             "asic_count=%d\n"
             "chain_count=%d\n"
             "current_hashrate_gh=%.2f\n"
             "avg_hashrate_gh=%.2f\n"
             "current_temp=%d\n"
             "current_power=%.0f\n"
             "uptime=%d\n",
             current_profile ? current_profile->model_name : "Unknown",
             current_profile ? current_profile->model_name : "Unknown",
             current_profile ? (current_profile->vendor == VENDOR_BITMAIN ? "Bitmain" : current_profile->vendor == VENDOR_CANAAN ? "Canaan"
                                                                                    : current_profile->vendor == VENDOR_MICROBT  ? "MicroBT"
                                                                                                                                 : "Unknown")
                             : "Unknown",
             VERSION,
             current_profile ? current_profile->hw_version : "1.0.0",
             current_profile ? current_profile->serial_prefix : "UNK",
             current_profile ? current_profile->asic_type : "Unknown",
             current_profile ? current_profile->asic_count : 0,
             current_profile ? current_profile->chain_count : 0,
             g_stats.hashrate_5s_gh,
             g_stats.hashrate_avg_gh,
             g_stats.temp_max,
             g_stats.power,
             g_stats.uptime);
    write_file_content(BITMAIN_CATEGORY, buf);
}

void load_topol_conf(void)
{
    char buf[16384];
    buf[0] = '\0';  // Initialize buffer
    
    fprintf(stderr, "DEBUG: load_topol_conf - start\n");
    fflush(stderr);
    
    if (read_file_content(TOPOL_CONF, buf, sizeof(buf)) < 0)
    {
        fprintf(stderr, "DEBUG: Creating default topol.conf\n");
        fflush(stderr);
        
        log_message("INFO", "Creating default %s", TOPOL_CONF);
        
        fprintf(stderr, "DEBUG: snprintf for topol\n");
        fflush(stderr);
        
        snprintf(buf, sizeof(buf),
                 "topology=chain\n"
                 "chain_count=%d\n"
                 "asic_per_chain=%d\n"
                 "fan_count=%d\n"
                 "power_max=%d\n"
                 "power_min=%d\n",
                 current_profile ? current_profile->chain_count : 3,
                 current_profile ? current_profile->asic_per_chain : 77,
                 current_profile ? current_profile->fan_count : 4,
                 current_profile ? current_profile->power_max : 3000,
                 current_profile ? current_profile->power_min : 2000);

        fprintf(stderr, "DEBUG: write_file_content for topol, len=%zu\n", strlen(buf));
        fflush(stderr);
        
        write_file_content(TOPOL_CONF, buf);
        
        fprintf(stderr, "DEBUG: write_file_content for topol done\n");
        fflush(stderr);
    }
    
    fprintf(stderr, "DEBUG: load_topol_conf done\n");
    fflush(stderr);
}

void save_topol_conf(void)
{
    char buf[1024];

    snprintf(buf, sizeof(buf),
             "topology=chain\n"
             "chain_count=%d\n"
             "asic_per_chain=%d\n"
             "fan_count=%d\n"
             "power_max=%d\n"
             "power_min=%d\n"
             "current_freq=%d\n"
             "current_voltage=%.0f\n",
             current_profile ? current_profile->chain_count : 3,
             current_profile ? current_profile->asic_per_chain : 77,
             current_profile ? current_profile->fan_count : 4,
             current_profile ? current_profile->power_max : 3000,
             current_profile ? current_profile->power_min : 2000,
             g_stats.freq,
             g_stats.voltage * 1000);

    write_file_content(TOPOL_CONF, buf);
}


void set_default_pools(void)
{
    log_message("INFO", "Setting default pool configuration");

    memset(g_pools, 0, sizeof(g_pools));

    strcpy(g_pools[0].url, "stratum+tcp://btc.f2pool.com:3333");
    strcpy(g_pools[0].user, "minergate.worker1");
    strcpy(g_pools[0].pass, "x");
    g_pools[0].status = 1;
    g_pools[0].priority = 0;
    g_pools[0].has_stratum = 1;
    g_pools[0].stratum_active = 1;
    strcpy(g_pools[0].stratum_url, "stratum+tcp://btc.f2pool.com:3333");

    strcpy(g_pools[1].url, "stratum+tcp://stratum.antpool.com:3333");
    strcpy(g_pools[1].user, "minergate.worker2");
    strcpy(g_pools[1].pass, "x");
    g_pools[1].priority = 1;
    g_pools[1].has_stratum = 1;
    strcpy(g_pools[1].stratum_url, "stratum+tcp://stratum.antpool.com:3333");

    strcpy(g_pools[2].url, "stratum+tcp://btc.viabtc.com:3333");
    strcpy(g_pools[2].user, "minergate.worker3");
    strcpy(g_pools[2].pass, "x");
    g_pools[2].priority = 2;
    g_pools[2].has_stratum = 1;
    strcpy(g_pools[2].stratum_url, "stratum+tcp://btc.viabtc.com:3333");

#if AUTO_SAVE_CONFIG
    // Save default settings immediately
    log_message("DEBUG", "==== 3-Saving CGMiner  ====");
    save_cgminer_conf();
#else
    log_message("INFO", "Default pools loaded (not saved - auto-save disabled)");
#endif
    log_message("INFO", "Default pools saved to %s", CGMINER_CONF);
}

void reload_pools_from_file(void)
{
    char buf[16384];

    pthread_mutex_lock(&stats_mutex);

    if (read_file_content(CGMINER_CONF, buf, sizeof(buf)) > 0)
    {
        log_message("INFO", "Reloading configuration from file...");
        log_message("DEBUG", "Configuration: %s", buf);

        parse_pools_from_json(buf);

        char val[256];
        if (json_get_string(buf, "api-allow", val, sizeof(val)))
        {
            strncpy(cgminer_opts.api_allow, val, 255);
        }
        if (json_get_string(buf, "api-groups", val, sizeof(val)))
        {
            strncpy(cgminer_opts.api_groups, val, 255);
        }

        cgminer_opts.api_listen = json_get_bool(buf, "api-listen", cgminer_opts.api_listen);
        cgminer_opts.api_network = json_get_bool(buf, "api-network", cgminer_opts.api_network);

        int port = json_get_int(buf, "api-port", -1);
        if (port > 0)
            cgminer_opts.api_port = port;

        int fan_pwm = json_get_int(buf, "bitmain-fan-pwm", -1);
        if (fan_pwm >= 0)
            g_stats.fan_pct[0] = fan_pwm;

        int freq = json_get_int(buf, "bitmain-freq", -1);
        if (freq > 0)
            g_stats.freq = freq;

        if (json_get_string(buf, "bitmain-voltage", val, sizeof(val)))
        {
            g_stats.voltage = atof(val) / 1000.0;
        }

        if (current_profile)
        {
            current_profile->default_fan_ctrl = json_get_bool(buf, "bitmain-fan-ctrl", current_profile->default_fan_ctrl);

            if (json_get_string(buf, "bitmain-hashrate-percent", val, sizeof(val)))
                strncpy(current_profile->bitmain_hashrate_percent, val, 7);
            if (json_get_string(buf, "bitmain-work-mode", val, sizeof(val)))
                strncpy(current_profile->bitmain_work_mode, val, 7);
            if (json_get_string(buf, "bitmain-freq-level", val, sizeof(val)))
                strncpy(current_profile->bitmain_freq_level, val, 7);
            if (json_get_string(buf, "bitmain-ccdelay", val, sizeof(val)))
                strncpy(current_profile->bitmain_ccdelay, val, 7);
            if (json_get_string(buf, "bitmain-pwth", val, sizeof(val)))
                strncpy(current_profile->bitmain_pwth, val, 7);
        }

        log_message("INFO", "Configuration reloaded successfully");
    }
    else
    {
        log_message("ERROR", "Failed to read configuration file");
    }

    pthread_mutex_unlock(&stats_mutex);
}