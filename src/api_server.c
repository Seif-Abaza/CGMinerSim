#include "cgminer.h"
#include <arpa/inet.h> 
// ==================== API Server Thread ====================
void *api_server_thread(void *arg) {
    int port = *(int *)arg;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    
    if (fd < 0) {
        log_message("ERROR", "API socket failed: %s", strerror(errno));
        return NULL;
    }
    
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        log_message("ERROR", "API bind failed on port %d: %s", port, strerror(errno));
        close(fd);
        return NULL;
    }
    
    listen(fd, MAX_CLIENTS);
    log_message("INFO", "API server on port %d", port);
    
    while (g_running) {
        struct sockaddr_in client;
        socklen_t len = sizeof(client);
        int cfd = accept(fd, (struct sockaddr *)&client, &len);
        
        if (cfd >= 0) {
            char client_ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &client.sin_addr, client_ip, INET_ADDRSTRLEN);
            
            char buf[16384];
            struct timeval tv = {5, 0};
            setsockopt(cfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            
            int n = recv(cfd, buf, sizeof(buf) - 1, 0);
            if (n > 0) {
                buf[n] = '\0';
                char *cmd = buf;
                while (*cmd == '\n' || *cmd == '\r' || *cmd == ' ' || *cmd == '\t')
                    cmd++;
                log_message("DEBUG", "From %s: %.100s", client_ip, cmd);
                handle_api_command(cfd, cmd);
            }
            close(cfd);
        }
    }
    
    close(fd);
    return NULL;
}

// ==================== Handle API Command ====================
void handle_api_command(int fd, const char *command) {
    char resp[BUFFER_SIZE];
    char send_buf[BUFFER_SIZE + 256];
    
    log_message("DEBUG", "API command: %s", command);
    
    char cmd[64] = "";
    char param[8192] = "";
    int pool_id = -1;
    
    if (command[0] == '{') {
        sscanf(command, "{\"command\":\"%63[^\"]\"", cmd);
        char *param_start = strstr(command, "\"parameter\":");
        if (param_start) {
            param_start += 12;
            while (*param_start == ' ' || *param_start == '\t')
                param_start++;
            if (*param_start == '"') {
                param_start++;
                char *end = strchr(param_start, '"');
                if (end) {
                    size_t len = end - param_start;
                    if (len >= sizeof(param))
                        len = sizeof(param) - 1;
                    strncpy(param, param_start, len);
                    param[len] = '\0';
                }
            }
        }
        if (strstr(command, "\"parameter\":")) {
            sscanf(command, "%*[^\"]\"parameter\":%d", &pool_id);
        }
    } else {
        char *pipe = strchr(command, '|');
        if (pipe) {
            size_t len = pipe - command;
            if (len > 63)
                len = 63;
            strncpy(cmd, command, len);
            cmd[len] = '\0';
            strcpy(param, pipe + 1);
            pool_id = atoi(param);
        } else {
            strncpy(cmd, command, 63);
            cmd[63] = '\0';
        }
    }
    
    char cmd_lower[64];
    strncpy(cmd_lower, cmd, 63);
    cmd_lower[63] = '\0';
    for (int i = 0; cmd_lower[i]; i++) {
        cmd_lower[i] = tolower(cmd_lower[i]);
    }
    
    if (strcmp(cmd_lower, "summary") == 0) {
        build_api_summary(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "stats") == 0 || strcmp(cmd_lower, "estats") == 0) {
        build_api_stats(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "pools") == 0) {
        build_api_pools(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "version") == 0) {
        build_api_version(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "devs") == 0) {
        build_api_devs(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "config") == 0) {
        build_api_config(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "warning") == 0 || strcmp(cmd_lower, "warnings") == 0) {
        build_api_warning(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "rate") == 0 || strcmp(cmd_lower, "hashrate") == 0) {
        build_api_rate(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "coin") == 0) {
        build_api_coin(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "lcd") == 0) {
        build_api_lcd(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "asccount") == 0) {
        build_api_asccount(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "asc") == 0) {
        build_api_asc(resp, sizeof(resp), pool_id >= 0 ? pool_id : atoi(param));
    } else if (strcmp(cmd_lower, "edevs") == 0) {
        build_api_edevs(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "check") == 0) {
        build_api_check(resp, sizeof(resp), param[0] ? param : "summary");
    } else if (strcmp(cmd_lower, "notify") == 0) {
        build_api_notify(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "devdetails") == 0) {
        build_api_devdetails(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "privileged") == 0) {
        build_api_privileged(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "restart") == 0) {
        handle_restart(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "reload") == 0) {
        handle_reload(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "sleep") == 0) {
        handle_sleep(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "quit") == 0 || strcmp(cmd_lower, "exit") == 0) {
        handle_quit(resp, sizeof(resp));
    } else if (strcmp(cmd_lower, "debug") == 0) {
        handle_debug(resp, sizeof(resp), param);
    } else if (strcmp(cmd_lower, "switchpool") == 0) {
        handle_switchpool(resp, sizeof(resp), pool_id >= 0 ? pool_id : atoi(param));
    } else if (strcmp(cmd_lower, "addpool") == 0) {
        handle_addpool(resp, sizeof(resp), param, "user", "pass");
    } else if (strcmp(cmd_lower, "removepool") == 0) {
        handle_removepool(resp, sizeof(resp), pool_id >= 0 ? pool_id : atoi(param));
    } else if (strcmp(cmd_lower, "setconfig") == 0) {
        handle_setconfig(resp, sizeof(resp), param);
    } else {
        snprintf(resp, sizeof(resp),
            "{\"STATUS\":[{\"STATUS\":\"E\",\"When\":%ld,\"Code\":14,\"Msg\":\"Invalid command\"}],\"id\":1}",
            time(NULL));
    }
    
    snprintf(send_buf, sizeof(send_buf), "%s\n", resp);
    send(fd, send_buf, strlen(send_buf), 0);
}

// ==================== CGI Response Builders ====================
void build_cgi_miner_conf(char *buf, size_t size)
{
    pthread_mutex_lock(&stats_mutex);

    snprintf(buf, size,
             "{"
             "\"pools\":["
             "{\"url\":\"%s\",\"user\":\"%s\",\"pass\":\"%s\"},"
             "{\"url\":\"%s\",\"user\":\"%s\",\"pass\":\"%s\"},"
             "{\"url\":\"%s\",\"user\":\"%s\",\"pass\":\"%s\"}"
             "],"
             "\"api-listen\":%s,"
             "\"api-network\":%s,"
             "\"api-groups\":\"%s\","
             "\"api-allow\":\"%s\","
             "\"bitmain-fan-ctrl\":%s,"
             "\"bitmain-fan-pwm\":\"%d\","
             "\"bitmain-use-vil\":true,"
             "\"bitmain-freq\":\"%d\","
             "\"bitmain-voltage\":\"%.0f\","
             "\"bitmain-ccdelay\":\"%s\","
             "\"bitmain-pwth\":\"%s\","
             "\"bitmain-work-mode\":\"%s\","
             "\"bitmain-freq-level\":\"%s\","
             "\"bitmain-hashrate-percent\":\"%s\""
             "}",
             g_pools[0].url, g_pools[0].user, g_pools[0].pass,
             g_pools[1].url, g_pools[1].user, g_pools[1].pass,
             g_pools[2].url, g_pools[2].user, g_pools[2].pass,
             cgminer_opts.api_listen ? "true" : "false",
             cgminer_opts.api_network ? "true" : "false",
             cgminer_opts.api_groups,
             cgminer_opts.api_allow,
             current_profile ? (current_profile->default_fan_ctrl ? "true" : "false") : "false",
             g_stats.fan_pct[0],
             g_stats.freq,
             g_stats.voltage * 1000,
             current_profile ? current_profile->bitmain_ccdelay : "0",
             current_profile ? current_profile->bitmain_pwth : "3",
             current_profile ? current_profile->bitmain_work_mode : "0",
             current_profile ? current_profile->bitmain_freq_level : "100",
             current_profile ? current_profile->bitmain_hashrate_percent : "100");

    pthread_mutex_unlock(&stats_mutex);
}

void build_cgi_network_info(char *buf, size_t size)
{
    snprintf(buf, size,
             "{"
             "\"nettype\":\"%s\",\"netdevice\":\"eth0\",\"macaddr\":\"%s\","
             "\"ipaddress\":\"%s\",\"netmask\":\"%s\",\"conf_nettype\":\"%s\","
             "\"conf_hostname\":\"%s\",\"conf_ipaddress\":\"%s\",\"conf_netmask\":\"%s\","
             "\"conf_gateway\":\"%s\",\"conf_dnsservers\":\"%s\""
             "}",
             g_network.nettype, g_network.macaddr, g_network.ipaddress, g_network.netmask, g_network.nettype,
             g_network.hostname, g_network.ipaddress, g_network.netmask,
             g_network.gateway, g_network.dnsservers);
}

void build_cgi_system_info(char *buf, size_t size)
{
    char serial[32];
    snprintf(serial, sizeof(serial), "%s%08d", current_profile ? current_profile->serial_prefix : "UNK", rand_range(10000000, 99999999));
    snprintf(buf, size,
             "{"
             "\"minertype\":\"%s\",\"nettype\":\"%s\",\"netdevice\":\"eth0\",\"macaddr\":\"%s\","
             "\"hostname\":\"%s\",\"ipaddress\":\"%s\",\"netmask\":\"%s\",\"gateway\":\"%s\",\"dnsservers\":\"%s\","
             "\"system_mode\":\"GNU/Linux\",\"system_kernel_version\":\"Linux 4.19.0\","
             "\"system_filesystem_version\":\"Wed Apr 20 10:30:00 CST 2026\",\"firmware_type\":\"Release\",\"serinum\":\"%s\""
             "}",
             current_profile ? current_profile->model_name : "Unknown", g_network.nettype, g_network.macaddr,
             g_network.hostname, g_network.ipaddress, g_network.netmask, g_network.gateway, g_network.dnsservers, serial);
}

void build_cgi_miner_type(char *buf, size_t size)
{
    snprintf(buf, size, "{\"miner_type\":\"%s\",\"subtype\":\"unknown\",\"fw_version\":\"%s\"}",
             current_profile ? current_profile->model_name : "Unknown", current_profile ? current_profile->miner_version : VERSION);
}

void build_cgi_log(char *buf, size_t size)
{
    strcpy(buf, "===========================================Miner log===========================================\n");

    const char *entries[] = {
        "BMMiner: Init BMMiner",
        "BMMiner: Detected %d chain(s)",
        "BMMiner: Chain %d: %d ASICs",
        "driver-btm-api: chip_id = %d",
        "driver-btm-api: set_frequency = %d",
        "power: Power consumption: %.0fW",
        "temp: Temperature: %dC",
        "fan: Fan speed: %d RPM",
        "pool: Accepted share #%d",
        "pool: Stratum difficulty update to 131072"};

    time_t now = time(NULL);
    for (int i = 0; i < 20; i++)
    {
        char entry[256];
        time_t entry_time = now - (20 - i) * 60;
        struct tm *tm_entry = localtime(&entry_time);
        char time_str[20];
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_entry);

        const char *log_entry = entries[rand() % (sizeof(entries) / sizeof(entries[0]))];
        char content[200];
        snprintf(content, sizeof(content), log_entry,
                 current_profile ? current_profile->chain_count : 3,
                 rand_range(0, 3),
                 current_profile ? current_profile->asic_per_chain : 77,
                 rand_range(0, 100),
                 g_stats.freq,
                 g_stats.power,
                 g_stats.temp_max,
                 g_stats.fan_speeds[0],
                 g_stats.accepted);

        snprintf(entry, sizeof(entry), "[%s] %s\n", time_str, content);
        strcat(buf, entry);
    }
}

void build_cgi_hlog(char *buf, size_t size)
{
    snprintf(buf, size,
             "===========================================Error log===========================================\n"
             "[2024-04-20 10:00:00] System boot\n"
             "[2024-04-20 10:00:05] Network connected\n"
             "[2024-04-20 10:00:10] Pool connected\n"
             "[2024-04-20 10:00:15] Mining started\n"
             "[2024-04-20 10:05:22] Warning: Temperature high on chain 0\n"
             "[2024-04-20 10:05:45] Fan speed increased automatically\n"
             "[2024-04-20 10:10:00] Temperature normalized\n");
}