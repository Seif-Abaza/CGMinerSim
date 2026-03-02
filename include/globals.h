#ifndef GLOBALS_H
#define GLOBALS_H

#include "config.h"

// ==================== Network Info Structure ====================
typedef struct {
    char nettype[16];
    char hostname[64];
    char ipaddress[16];
    char netmask[16];
    char gateway[16];
    char dnsservers[64];
    char macaddr[18];
} NetworkInfo;

// ==================== Global Variable Declarations ====================
// Use extern - these are DEFINED in globals.c ONLY
extern int current_profile_index;
extern int g_conf_freq;
extern int g_conf_voltage;
extern int g_conf_fan_pwm;
extern char g_tpl_type[32];
extern int g_use_text_format;
extern volatile int g_running;
extern pthread_mutex_t g_stats_mutex;
extern MinerProfile *current_profile;
extern MinerStats g_stats;
extern PoolInfo g_pools[MAX_POOLS];
extern ChainInfo g_chains[MAX_CHAINS];
extern CgminerOptions cgminer_opts;
extern NetworkInfo g_network;
extern time_t start_time;
extern int debug_logging;
extern int verbose_logging;
extern FILE *log_fp;
extern double g_network_difficulty;
extern time_t g_last_share_time;
extern double g_share_probability;
extern int g_daemon_mode;
extern volatile sig_atomic_t g_reload_config;

// ==================== TPL Array Length Constants ====================
// MUST be #define for compile-time constants (used in static initializers)
// ALL 25+ Miner Types Supported
#define TPLARR_S19JPRO_LEN      132
#define TPLARR_S21_LEN          108
#define TPLARR_S19_LEN          80
#define TPLARR_L7_LEN           120
#define TPLARR_D7_LEN           72
#define TPLARR_DEFAULT_LEN      1
#define TPLARR_S19HYDRO_LEN     104
#define TPLARR_S19JPLUS_LEN     108
#define TPLARR_S18PRO_LEN       120
#define TPLARR_T19K_LEN         80
#define TPLARR_BHB42801_LEN     88
#define TPLARR_BHB42602_LEN     156
#define TPLARR_BHB42803_LEN     84
#define TPLARR_S19PLUS_LEN      80
#define TPLARR_S19A_LEN         72
#define TPLARR_S19APRO_LEN      100
#define TPLARR_E9_LEN           8
#define TPLARR_E11_LEN          8
#define TPLARR_Z15PRO_LEN       6
#define TPLARR_NBT2006_LEN      72
#define TPLARR_S9_LEN           1
#define TPLARR_S9K_LEN          1
#define TPLARR_S9SE_LEN         1
#define TPLARR_S19XP_LEN        80
#define TPLARR_S21PRO_LEN       108
#define TPLARR_S21XPHYD_LEN     108
#define TPLARR_T19_LEN          80
#define TPLARR_K7_LEN           80
#define TPLARR_KS5_LEN          80
#define TPLARR_AVALON_LEN       1
#define TPLARR_WHATSMinER_LEN   1

// ==================== Buffer Size Constants ====================
// CRITICAL: These must match cgminer-sim-v20.c specifications
#define CHAINS_BUFFER_SIZE 524288       // 512KB for all chains (was 262144 - TOO SMALL)
#define ASIC_ARRAY_BUFFER_SIZE 32768    // 32KB per chain for 120 ASICs (was 16384 - TOO SMALL)
#define CHAIN_BUF_SIZE 40960            // 40KB per chain object
#define POOLS_BUFFER_SIZE 65536         // 64KB for pools array
#define TPL_JSON_SIZE 8192              // 8KB for TPL JSON
#define ACS_PATTERN_SIZE 512            // 512B for ASIC status pattern

// ==================== TPL Array Declarations ====================
// S19j Pro
extern const int tpl_s19jpro_rows;
extern const int tpl_s19jpro_cols;
extern const int tplArr_s19jpro[];
extern const int tplArr_s19jpro_len;

// S21 / S21 Pro / S21 XP Hyd
extern const int tpl_s21_rows;
extern const int tpl_s21_cols;
extern const int tplArr_s21[];
extern const int tplArr_s21_len;

// S19 / T19 / S19k
extern const int tpl_s19_rows;
extern const int tpl_s19_cols;
extern const int tplArr_s19[];
extern const int tplArr_s19_len;

// L7
extern const int tpl_l7_rows;
extern const int tpl_l7_cols;
extern const int tplArr_l7[];
extern const int tplArr_l7_len;

// D7 / D7e
extern const int tpl_d7_rows;
extern const int tpl_d7_cols;
extern const int tplArr_d7[];
extern const int tplArr_d7_len;

// S19 Hydro
extern const int tpl_s19hydro_rows;
extern const int tpl_s19hydro_cols;
extern const int tplArr_s19hydro[];
extern const int tplArr_s19hydro_len;

// S19+ (S19 Plus)
extern const int tpl_s19plus_rows;
extern const int tpl_s19plus_cols;
extern const int tplArr_s19plus[];
extern const int tplArr_s19plus_len;

// S19j+
extern const int tpl_s19jplus_rows;
extern const int tpl_s19jplus_cols;
extern const int tplArr_s19jplus[];
extern const int tplArr_s19jplus_len;

// S18 Pro
extern const int tpl_s18pro_rows;
extern const int tpl_s18pro_cols;
extern const int tplArr_s18pro[];
extern const int tplArr_s18pro_len;

// T19k / S19i
extern const int tpl_t19k_rows;
extern const int tpl_t19k_cols;
extern const int tplArr_t19k[];
extern const int tplArr_t19k_len;

// BHB42801 / S19jL
extern const int tpl_bhb42801_rows;
extern const int tpl_bhb42801_cols;
extern const int tplArr_bhb42801[];
extern const int tplArr_bhb42801_len;

// BHB42602
extern const int tpl_bhb42602_rows;
extern const int tpl_bhb42602_cols;
extern const int tplArr_bhb42602[];
extern const int tplArr_bhb42602_len;

// BHB42803
extern const int tpl_bhb42803_rows;
extern const int tpl_bhb42803_cols;
extern const int tplArr_bhb42803[];
extern const int tplArr_bhb42803_len;

// S19a
extern const int tpl_s19a_rows;
extern const int tpl_s19a_cols;
extern const int tplArr_s19a[];
extern const int tplArr_s19a_len;

// S19a Pro
extern const int tpl_s19apro_rows;
extern const int tpl_s19apro_cols;
extern const int tplArr_s19apro[];
extern const int tplArr_s19apro_len;

// E9
extern const int tpl_e9_rows;
extern const int tpl_e9_cols;
extern const int tplArr_e9[];
extern const int tplArr_e9_len;

// E11 / E9Pro / E9Pro+
extern const int tpl_e11_rows;
extern const int tpl_e11_cols;
extern const int tplArr_e11[];
extern const int tplArr_e11_len;

// Z15 Pro
extern const int tpl_z15pro_rows;
extern const int tpl_z15pro_cols;
extern const int tplArr_z15pro[];
extern const int tplArr_z15pro_len;

// NBT2006
extern const int tpl_nbt2006_rows;
extern const int tpl_nbt2006_cols;
extern const int tplArr_nbt2006[];
extern const int tplArr_nbt2006_len;

// Default
extern const int tpl_default_rows;
extern const int tpl_default_cols;
extern const int tplArr_default[];
extern const int tplArr_default_len;

// ==================== Miner Profiles ====================
extern MinerProfile profiles[];
extern const int NUM_PROFILES;

// ==================== Function Prototypes ====================
// Utility functions
double rand_double(double min, double max);
int rand_range(int min, int max);
void log_message(const char *level, const char *fmt, ...);

// File operations
int read_file_content(const char *path, char *buf, size_t size);
int write_file_content(const char *path, const char *content);
void print_usage(const char *prog);
void ensure_config_dir(void);

// JSON helpers
char *json_get_string(const char *json, const char *key, char *out, size_t out_size);
int json_get_int(const char *json, const char *key, int default_val);
int json_get_bool(const char *json, const char *key, int default_val);

// TPL builders
void build_tpl_str(const int *tplArr, int len, char *out, size_t out_size);
void build_tpl_2d(const int *tplArr, int rows, int cols, char *out, size_t out_size);

// Chain helpers
void build_chain_acs_pattern(char *buf, size_t size, int asic_count);
void build_asic_array(char *buf, size_t size, int chain_idx, int asic_count);

// Config management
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

// Stats management
void init_stats(void);
void update_stats(void);
void init_chains(void);

// Chain data
void build_chain_data(char *buffer, size_t size, int chain_idx);
int build_all_chains_data(char *buffer, size_t size);

// API builders
void build_api_summary(char *buf, size_t size);
void build_api_stats(char *buf, size_t size);
void build_api_pools(char *buf, size_t size);
void build_api_version(char *buf, size_t size);
void build_api_devs(char *buf, size_t size);
void build_api_config(char *buf, size_t size);
void build_api_warning(char *buf, size_t size);
void build_api_rate(char *buf, size_t size);
void build_api_coin(char *buf, size_t size);
void build_api_lcd(char *buf, size_t size);
void build_api_asccount(char *buf, size_t size);
void build_api_asc(char *buf, size_t size, int asc_id);
void build_api_edevs(char *buf, size_t size);
void build_api_check(char *buf, size_t size, const char *command);
void build_api_notify(char *buf, size_t size);
void build_api_devdetails(char *buf, size_t size);
void build_api_privileged(char *buf, size_t size);

// Command handlers
void handle_api_command(int fd, const char *command);
void handle_restart(char *buf, size_t size);
void handle_reload(char *buf, size_t size);
void handle_sleep(char *buf, size_t size);
void handle_quit(char *buf, size_t size);
void handle_switchpool(char *buf, size_t size, int pool_id);
void handle_addpool(char *buf, size_t size, const char *url, const char *user, const char *pass);
void handle_removepool(char *buf, size_t size, int pool_id);
void handle_debug(char *buf, size_t size, const char *param);
void handle_setconfig(char *buf, size_t size, const char *json_param);

// Server threads
void *api_server_thread(void *arg);
void *http_server_thread(void *arg);
void *stats_thread(void *arg);

// HTTP/CGI
void send_http_response(int fd, int status, const char *content_type, const char *body);
void handle_http_request(int fd);
void handle_set_miner_conf(int fd, const char *body);

// CGI builders
void build_cgi_miner_conf(char *buf, size_t size);
void build_cgi_network_info(char *buf, size_t size);
void build_cgi_system_info(char *buf, size_t size);
void build_cgi_miner_type(char *buf, size_t size);
void build_cgi_log(char *buf, size_t size);
void build_cgi_hlog(char *buf, size_t size);

// Daemon
int daemonize(void);
int write_pid_file(const char *path);
void remove_pid_file(const char *path);

// Profile helper
MinerProfile *get_profile_by_id(int id);

#endif // GLOBALS_H