#include "cgminer.h"

// ==================== Global Variable Definitions ====================
int current_profile_index = 0;
int g_conf_freq = 550;
int g_conf_voltage = 13800;
int g_conf_fan_pwm = 100;
char g_tpl_type[32] = "";
int g_use_text_format = 0;
volatile int g_running = 1;
pthread_mutex_t g_stats_mutex = PTHREAD_MUTEX_INITIALIZER;
MinerProfile *current_profile = NULL;
MinerStats g_stats = {0};
PoolInfo g_pools[MAX_POOLS] = {0};
ChainInfo g_chains[MAX_CHAINS] = {0};
CgminerOptions cgminer_opts = {0};
NetworkInfo g_network = {0};
time_t start_time = 0;
int debug_logging = 0;
int verbose_logging = 0;
FILE *log_fp = NULL;
double g_network_difficulty = DEFAULT_DIFFICULTY;
time_t g_last_share_time = 0;
double g_share_probability = 0.0;
int g_daemon_mode = 0;
volatile sig_atomic_t g_reload_config = 0;

// ==================== TPL Array Definitions ====================
const int tpl_s19jpro_rows = 12, tpl_s19jpro_cols = 11;
const int tplArr_s19jpro[] = {
    0,3,4,9,10,15,16,21,22,27,28,0,2,5,8,11,14,17,20,23,26,29,0,1,6,7,12,13,
    18,19,24,25,30,61,60,55,54,49,48,43,42,37,36,31,62,59,56,53,50,47,44,41,38,
    35,32,63,58,57,52,51,46,45,40,39,34,33,64,69,70,75,76,81,82,87,88,93,94,65,
    68,71,74,77,80,83,86,89,92,95,66,67,72,73,78,79,84,85,90,91,96,0,126,121,120,
    115,114,109,108,103,102,97,0,125,122,119,116,113,110,107,104,101,98,0,124,123,
    118,117,112,111,106,105,100,99
};
const int tplArr_s19jpro_len = 132;

const int tpl_s21_rows = 12, tpl_s21_cols = 9;
const int tplArr_s21[] = {
    1,6,7,12,13,18,19,24,25,2,5,8,11,14,17,20,23,26,3,4,9,10,15,16,21,22,27,
    52,51,46,45,40,39,34,33,28,53,50,47,44,41,38,35,32,29,54,49,48,43,42,37,
    36,31,30,55,60,61,66,67,72,73,78,79,56,59,62,65,68,71,74,77,80,57,58,63,
    64,69,70,75,76,81,106,105,100,99,94,93,88,87,82,107,104,101,98,95,92,89,
    86,83,108,103,102,97,96,91,90,85,84
};
const int tplArr_s21_len = 108;

const int tpl_s19_rows = 8, tpl_s19_cols = 10;
const int tplArr_s19[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_s19_len = 80;

const int tpl_l7_rows = 10, tpl_l7_cols = 12;
const int tplArr_l7[] = {
    5,6,15,16,25,26,35,36,45,46,55,56,4,7,14,17,24,27,34,37,44,47,54,57,3,8,13,
    18,23,28,33,38,43,48,53,58,2,9,12,19,22,29,32,39,42,49,52,59,1,10,11,20,21,
    30,31,40,41,50,51,60,120,111,110,101,100,91,90,81,80,71,70,61,119,112,109,
    102,99,92,89,82,79,72,69,62,118,113,108,103,98,93,88,83,78,73,68,63,117,114,
    107,104,97,94,87,84,77,74,67,64,116,115,106,105,96,95,86,85,76,75,66,65
};
const int tplArr_l7_len = 120;

const int tpl_d7_rows = 8, tpl_d7_cols = 9;
const int tplArr_d7[] = {
    1,4,5,8,9,12,13,16,17,2,3,6,7,10,11,14,15,18,35,34,31,30,27,26,23,22,19,
    36,33,32,29,28,25,24,21,20,37,40,41,44,45,48,49,52,53,38,39,42,43,46,47,
    50,51,54,0,70,67,66,63,62,59,58,55,0,69,68,65,64,61,60,57,56
};
const int tplArr_d7_len = 72;

const int tpl_s19hydro_rows = 8, tpl_s19hydro_cols = 13;
const int tplArr_s19hydro[] = {
    0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107
};
const int tplArr_s19hydro_len = 108;

const int tpl_s19plus_rows = 8, tpl_s19plus_cols = 10;
const int tplArr_s19plus[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_s19plus_len = 80;

const int tpl_s19jplus_rows = 12, tpl_s19jplus_cols = 11;
const int tplArr_s19jplus[] = {
    0,3,4,9,10,15,16,21,22,27,28,0,2,5,8,11,14,17,20,23,26,29,0,1,6,7,12,13,
    18,19,24,25,30,61,60,55,54,49,48,43,42,37,36,31,62,59,56,53,50,47,44,41,38,
    35,32,63,58,57,52,51,46,45,40,39,34,33,64,69,70,75,76,81,82,87,88,93,94,65,
    68,71,74,77,80,83,86,89,92,95,66,67,72,73,78,79,84,85,90,91,96,0,126,121,120,
    115,114,109,108,103,102,97,0,125,122,119,116,113,110,107,104,101,98,0,124,123,
    118,117,112,111,106,105,100,99
};
const int tplArr_s19jplus_len = 132;

const int tpl_s18pro_rows = 8, tpl_s18pro_cols = 10;
const int tplArr_s18pro[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_s18pro_len = 80;

const int tpl_t19k_rows = 12, tpl_t19k_cols = 11;
const int tplArr_t19k[] = {
    0,3,4,9,10,15,16,21,22,27,28,0,2,5,8,11,14,17,20,23,26,29,0,1,6,7,12,13,
    18,19,24,25,30,61,60,55,54,49,48,43,42,37,36,31,62,59,56,53,50,47,44,41,38,
    35,32,63,58,57,52,51,46,45,40,39,34,33,64,69,70,75,76,81,82,87,88,93,94,65,
    68,71,74,77,80,83,86,89,92,95,66,67,72,73,78,79,84,85,90,91,96,0,126,121,120,
    115,114,109,108,103,102,97,0,125,122,119,116,113,110,107,104,101,98,0,124,123,
    118,117,112,111,106,105,100,99
};
const int tplArr_t19k_len = 132;

const int tpl_bhb42801_rows = 8, tpl_bhb42801_cols = 10;
const int tplArr_bhb42801[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_bhb42801_len = 80;

const int tpl_bhb42602_rows = 8, tpl_bhb42602_cols = 10;
const int tplArr_bhb42602[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_bhb42602_len = 80;

const int tpl_bhb42803_rows = 8, tpl_bhb42803_cols = 10;
const int tplArr_bhb42803[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_bhb42803_len = 80;

const int tpl_s19a_rows = 8, tpl_s19a_cols = 10;
const int tplArr_s19a[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_s19a_len = 80;

const int tpl_s19apro_rows = 8, tpl_s19apro_cols = 10;
const int tplArr_s19apro[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_s19apro_len = 80;

const int tpl_e9_rows = 8, tpl_e9_cols = 10;
const int tplArr_e9[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_e9_len = 80;

const int tpl_e11_rows = 8, tpl_e11_cols = 10;
const int tplArr_e11[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_e11_len = 80;

const int tpl_z15pro_rows = 8, tpl_z15pro_cols = 10;
const int tplArr_z15pro[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_z15pro_len = 80;

const int tpl_nbt2006_rows = 8, tpl_nbt2006_cols = 10;
const int tplArr_nbt2006[] = {
    0,1,6,7,12,13,18,19,24,25,0,2,5,8,11,14,17,20,23,26,0,3,4,9,10,15,16,21,
    22,27,57,52,51,46,45,40,39,34,33,28,56,53,50,47,44,41,38,35,32,29,55,54,
    49,48,43,42,37,36,31,30,60,61,66,67,72,73,78,79,84,85,59,62,65,68,71,74,
    77,80,83,86,58,63,64,69,70,75,76,81,82,87,0,112,111,106,105,100,99,94,93,
    88,0,113,110,107,104,101,98,95,92,89,0,114,109,108,103,102,97,96,91,90
};
const int tplArr_nbt2006_len = 80;


const int tpl_default_rows = 1, tpl_default_cols = 1;
const int tplArr_default[] = {1};
const int tplArr_default_len = 1;

// ==================== Helper Functions ====================
// void build_tpl_str(const int *tplArr, int len, char *out, size_t out_size) {
//     if (!tplArr || len <= 0) {
//         snprintf(out, out_size, "[]");
//         return;
//     }
//     char *p = out;
//     size_t remaining = out_size;
//     p += snprintf(p, remaining, "[");
//     remaining -= 1;
//     for (int i = 0; i < len && remaining > 5; i++) {
//         int written = snprintf(p, remaining, "%d%s", tplArr[i], (i < len - 1) ? ", " : "");
//         p += written;
//         remaining -= written;
//     }
//     snprintf(p, remaining, "]");
// }

// void build_tpl_2d(const int *tplArr, int rows, int cols, char *out, size_t out_size) {
//     if (!tplArr || rows <= 0 || cols <= 0) {
//         snprintf(out, out_size, "[]");
//         return;
//     }
//     char *p = out;
//     size_t remaining = out_size;
//     p += snprintf(p, remaining, "[");
//     remaining -= 1;
//     for (int r = 0; r < rows && remaining > 10; r++) {
//         p += snprintf(p, remaining, "[");
//         remaining -= 1;
//         for (int c = 0; c < cols && remaining > 5; c++) {
//             int written = snprintf(p, remaining, "%d%s",
//                                    tplArr[r * cols + c],
//                                    (c < cols - 1) ? ", " : "");
//             p += written;
//             remaining -= written;
//         }
//         p += snprintf(p, remaining, "]%s", (r < rows - 1) ? ", " : "");
//         remaining -= 3;
//     }
//     snprintf(p, remaining, "]");
// }

// void build_chain_acs_pattern(char *buf, size_t size, int asic_count) {
//     if (!buf || size < 2) return;
//     char *p = buf;
//     size_t remaining = size;
//     int count = 0;
//     for (int i = 0; i < asic_count && remaining > 2; i++) {
//         if (count > 0 && count % 9 == 0 && remaining > 3) {
//             *p++ = ' ';
//             remaining--;
//         }
//         *p++ = 'o';
//         remaining--;
//         count++;
//     }
//     *p = '\0';
// }

// void build_asic_array(char *buf, size_t size, int chain_idx, int asic_count) {
//     if (!buf || size < 10) {
//         snprintf(buf, size, "[]");
//         return;
//     }
//     char *p = buf;
//     size_t remaining = size;
//     p += snprintf(p, remaining, "[");
//     remaining -= 1;
//     for (int i = 0; i < asic_count && i < MAX_ASICS_PER_CHAIN && remaining > 50; i++) {
//         if (i > 0) {
//             p += snprintf(p, remaining, ", ");
//             remaining -= 2;
//         }
//         int chip_temp = 80 + (rand() % 25) + (chain_idx * 2);
//         if (chip_temp > 110) chip_temp = 110;
//         char status = (rand() % 100 < 2) ? 'x' : 'o';
//         int chip_freq = g_conf_freq + (rand() % 20) - 10;
//         if (chip_freq < g_conf_freq - 50) chip_freq = g_conf_freq - 50;
//         if (chip_freq > g_conf_freq + 50) chip_freq = g_conf_freq + 50;
//         int written = snprintf(p, remaining,
//                                "{\"id\":%d,\"temp\":%d,\"status\":\"%c\",\"freq\":%d}",
//                                i, chip_temp, status, chip_freq);
//         p += written;
//         remaining -= written;
//     }
//     snprintf(p, remaining, "]");
// }
void print_usage(const char *prog) {
    printf("Usage: %s [options] -m <model>\n", prog);
    printf("\nCGMiner-compatible options:\n");
    printf("  -a, --api-port         API port (default: %d)\n", CGMINER_API_PORT);
    printf("      --api-allow         Allow API access\n");
    printf("      --api-groups        API command groups\n");
    printf("      --api-listen        Enable API listener\n");
    printf("      --api-network       Allow API network access\n");
    printf("  -l, --log              Log file\n");
    printf("  -q, --quiet            Quiet mode\n");
    printf("  -v, --verbose          Verbose mode\n");
    printf("  -D, --debug            Debug mode\n");
    printf("  -V, --version          Display version\n");
    printf("  -h, --help             Display this help\n");
    printf("\nSimulator options:\n");
    printf("  -m, --model            Select model (0-%d)\n", NUM_PROFILES - 1);
    printf("  -w, --http-port        HTTP/CGI port (default: %d)\n", HTTP_PORT);
    printf("  -d, --daemon           Run as daemon (background)\n");
    printf("  -p, --pidfile          PID file path (default: %s)\n", DAEMON_PID_FILE);
    printf("      --difficulty       Network difficulty (default: %.2f)\n", DEFAULT_DIFFICULTY);
    printf("\nAvailable models:\n");
    for (size_t i = 0; i < NUM_PROFILES; i++) {
        printf("  %2zu: %-20s (%.1f TH/s)\n",
            i, profiles[i].model_name, profiles[i].max_hashrate_gh / 1000.0);
    }
}

double rand_double(double min, double max) {
    return min + ((double)rand() / RAND_MAX) * (max - min);
}

int rand_range(int min, int max) {
    if (min >= max) return min;
    return min + (rand() % (max - min + 1));
}

void log_message(const char *level, const char *fmt, ...) {
    if (cgminer_opts.quiet && strcmp(level, "ERROR") != 0) return;
    va_list args;
    va_start(args, fmt);
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char time_str[20];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);
    if (!cgminer_opts.quiet) {
        printf("[%s] [%s] ", time_str, level);
        vprintf(fmt, args);
        printf("\n");
        fflush(stdout);
    }
    if (log_fp) {
        fprintf(log_fp, "[%s] [%s] ", time_str, level);
        vfprintf(log_fp, fmt, args);
        fprintf(log_fp, "\n");
        fflush(log_fp);
    }
    va_end(args);
}

int read_file_content(const char *path, char *buf, size_t size) {
    FILE *fp = fopen(path, "r");
    if (!fp) return -1;
    size_t n = fread(buf, 1, size - 1, fp);
    fclose(fp);
    buf[n] = '\0';
    return (int)n;
}

int write_file_content(const char *path, const char *content) {
    FILE *fp = fopen(path, "w");
    if (!fp) {
        log_message("ERROR", "Failed to write %s: %s", path, strerror(errno));
        return -1;
    }
    size_t len = strlen(content);
    size_t n = fwrite(content, 1, len, fp);
    fclose(fp);
    if (n == len) {
        log_message("DEBUG", "Wrote %s", path);
        return 0;
    }
    return -1;
}

void ensure_config_dir(void) {
    struct stat st = {0};
    if (stat(CONFIG_DIR, &st) == -1) {
        mkdir(CONFIG_DIR, 0755);
        log_message("INFO", "Created config directory: %s", CONFIG_DIR);
    }
}

char *json_get_string(const char *json, const char *key, char *out, size_t out_size) {
    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    char *start = strstr(json, pattern);
    if (!start) return NULL;
    start += strlen(pattern);
    while (*start == ' ' || *start == '\t' || *start == ':') start++;
    if (*start == '"') {
        start++;
        char *end = strchr(start, '"');
        if (!end) return NULL;
        size_t len = end - start;
        if (len >= out_size) len = out_size - 1;
        strncpy(out, start, len);
        out[len] = '\0';
        return out;
    }
    return NULL;
}

int json_get_int(const char *json, const char *key, int default_val) {
    char val[64];
    if (json_get_string(json, key, val, sizeof(val))) {
        return atoi(val);
    }
    return default_val;
}

int json_get_bool(const char *json, const char *key, int default_val) {
    char val[32];
    if (json_get_string(json, key, val, sizeof(val))) {
        if (strcasecmp(val, "true") == 0) return 1;
        if (strcasecmp(val, "false") == 0) return 0;
    }
    return default_val;
}

MinerProfile *get_profile_by_id(int id) {
    if (id >= 0 && id < NUM_PROFILES) {
        return &profiles[id];
    }
    return NULL;
}