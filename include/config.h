#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <limits.h>
#include <stdarg.h>

// ==================== Constants ====================
#define VERSION "20.1.6"
#define MAX_POOLS 3
#define MAX_CHAINS 8
#define MAX_FANS 4
#define MAX_ASICS_PER_CHAIN 120
#define CGMINER_API_PORT 4028
#define HTTP_PORT 80
#define BUFFER_SIZE 600000
#define MAX_CLIENTS 32

// ==================== Paths ====================
#define CONFIG_DIR "/config"
#define CGMINER_CONF "/config/cgminer.conf"
#define NETWORK_CONF "/config/network.conf"
#define BITMAIN_CATEGORY "/config/bitmain_category.conf"
#define TOPOL_CONF "/config/topol.conf"
#define LOG_FILE "/tmp/cgminer.log"
#define PID_FILE "/var/run/cgminer-sim.pid"
#define DAEMON_PID_FILE "/var/run/cgminer-sim.pid"

// ==================== Options ====================
#define AUTO_SAVE_CONFIG 0
#define DEFAULT_DIFFICULTY 83750964741977.16

// ==================== Configuration Structure ====================
typedef struct {
    int api_port;
    int http_port;
    char api_allow[256];
    char api_groups[256];
    char log_file[256];
    int api_listen;
    int api_network;
    int quiet;
    int verbose;
} CgminerOptions;

extern CgminerOptions cgminer_opts;

#include "profiles.h"
#include "stats.h"
#include "pools.h"
#include "chains.h"
// ==================== Config Functions ====================
void load_cgminer_conf(void);
void save_cgminer_conf(void);
void load_network_conf(void);
void save_network_conf(void);
void load_bitmain_category(void);
void save_bitmain_category(void);
void load_topol_conf(void);
void save_topol_conf(void);
void reload_pools_from_file(void);
void set_default_pools(void);
void parse_pools_from_json(const char *json);
int apply_config_from_json(const char *json);
// ==================== CGI Functions ====================
void build_cgi_miner_conf(char *buf, size_t size);
void build_cgi_network_info(char *buf, size_t size);
void build_cgi_system_info(char *buf, size_t size);
void build_cgi_miner_type(char *buf, size_t size);
void build_cgi_log(char *buf, size_t size);
void build_cgi_hlog(char *buf, size_t size);

#endif // CONFIG_H