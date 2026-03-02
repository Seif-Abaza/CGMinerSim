#ifndef HTTP_H
#define HTTP_H

#include "config.h"

// CGI Response builders
void build_cgi_miner_conf(char *buf, size_t size);
void build_cgi_network_info(char *buf, size_t size);
void build_cgi_system_info(char *buf, size_t size);
void build_cgi_miner_type(char *buf, size_t size);
void build_cgi_log(char *buf, size_t size);
void build_cgi_hlog(char *buf, size_t size);

// Server
void *http_server_thread(void *arg);
void handle_http_request(int fd);
void send_http_response(int fd, int status, const char *content_type, const char *body);
void handle_set_miner_conf(int fd, const char *body);

#endif // HTTP_H
