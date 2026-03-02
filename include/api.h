#ifndef API_H
#define API_H

#include "config.h"

int g_conf_freq = 400;      // bitmain-freq
int g_conf_voltage = 1370;   // bitmain-voltage
int g_conf_fan_pwm = 100;    // bitmain-fan-pwm

// API Response builders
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

// Extended commands
void build_api_asccount(char *buf, size_t size);
void build_api_asc(char *buf, size_t size, int asc_id);
void build_api_edevs(char *buf, size_t size);
void build_api_check(char *buf, size_t size, const char *command);
void build_api_notify(char *buf, size_t size);
void build_api_devdetails(char *buf, size_t size);
void build_api_privileged(char *buf, size_t size);

// Command handlers
void handle_restart(char *buf, size_t size);
void handle_reload(char *buf, size_t size);
void handle_sleep(char *buf, size_t size);
void handle_quit(char *buf, size_t size);
void handle_switchpool(char *buf, size_t size, int pool_id);
void handle_addpool(char *buf, size_t size, const char *url, const char *user, const char *pass);
void handle_removepool(char *buf, size_t size, int pool_id);
void handle_debug(char *buf, size_t size, const char *param);
void handle_setconfig(char *buf, size_t size, const char *json_param);

// Server
void *api_server_thread(void *arg);
void handle_api_command(int fd, const char *command);

#endif // API_H
