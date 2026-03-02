#include "cgminer.h"

void *http_server_thread(void *arg)
{
    int port = *(int *)arg;

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        log_message("ERROR", "HTTP socket failed: %s", strerror(errno));
        return NULL;
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        log_message("ERROR", "HTTP bind failed on port %d: %s", port, strerror(errno));
        close(fd);
        return NULL;
    }

    listen(fd, MAX_CLIENTS);
    log_message("INFO", "HTTP/CGI server on port %d", port);

    while (g_running)
    {
        struct sockaddr_in client;
        socklen_t len = sizeof(client);
        int cfd = accept(fd, (struct sockaddr *)&client, &len);
        if (cfd >= 0)
        {
            handle_http_request(cfd);
        }
    }

    close(fd);
    return NULL;
}


void handle_http_request(int fd)
{
    char buf[16384];
    int n = recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0)
    {
        close(fd);
        return;
    }
    buf[n] = '\0';

    char method[16] = {0};
    char path[256] = {0};
    sscanf(buf, "%15s %255s", method, path);

    log_message("DEBUG", "HTTP %s %s", method, path);

    if (strcmp(method, "OPTIONS") == 0)
    {
        send_http_response(fd, 200, "text/plain", "");
        close(fd);
        return;
    }

    char *body = strstr(buf, "\r\n\r\n");
    if (body)
        body += 4;

    char resp_body[BUFFER_SIZE];

    if (strstr(path, "/cgi-bin/set_miner_conf.cgi") || strstr(path, "/cgi-bin/miner_conf.cgi"))
    {
        if (strcmp(method, "POST") == 0 && body)
        {
            handle_set_miner_conf(fd, body);
        }
        else
        {
            char conf_buf[16384];
            read_file_content(CGMINER_CONF, conf_buf, sizeof(conf_buf));
            send_http_response(fd, 200, "application/json", conf_buf[0] ? conf_buf : "{}");
        }
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/get_miner_conf.cgi"))
    {
        char conf_buf[16384];
        if (read_file_content(CGMINER_CONF, conf_buf, sizeof(conf_buf)) > 0)
        {
            send_http_response(fd, 200, "application/json", conf_buf);
        }
        else
        {
            build_cgi_miner_conf(resp_body, sizeof(resp_body));
            send_http_response(fd, 200, "application/json", resp_body);
        }
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/reload_conf.cgi"))
    {
        reload_pools_from_file();
        send_http_response(fd, 200, "application/json", "{\"success\":true,\"message\":\"Configuration reloaded\"}");
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/summary.cgi"))
    {
        build_api_summary(resp_body, sizeof(resp_body));
        send_http_response(fd, 200, "application/json", resp_body);
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/get_network_info.cgi"))
    {
        build_cgi_network_info(resp_body, sizeof(resp_body));
        send_http_response(fd, 200, "application/json", resp_body);
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/get_system_info.cgi"))
    {
        build_cgi_system_info(resp_body, sizeof(resp_body));
        send_http_response(fd, 200, "application/json", resp_body);
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/miner_type.cgi"))
    {
        build_cgi_miner_type(resp_body, sizeof(resp_body));
        send_http_response(fd, 200, "application/json", resp_body);
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/log.cgi"))
    {
        build_cgi_log(resp_body, sizeof(resp_body));
        send_http_response(fd, 200, "text/plain", resp_body);
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/hlog.cgi"))
    {
        build_cgi_hlog(resp_body, sizeof(resp_body));
        send_http_response(fd, 200, "text/plain", resp_body);
        close(fd);
        return;
    }

    if (strstr(path, "/cgi-bin/reboot.cgi"))
    {
        send_http_response(fd, 200, "application/json",
                           "{\"success\":true,\"message\":\"Rebooting...\"}");
        log_message("INFO", "Reboot requested via CGI");
        close(fd);
        return;
    }

    // Default status page
    snprintf(resp_body, sizeof(resp_body),
             "<html><head><title>%s</title></head>"
             "<body>"
             "<h1>%s Simulator v%s</h1>"
             "<p><b>Model:</b> %s</p>"
             "<p><b>Hashrate:</b> %.2f TH/s</p>"
             "<p><b>Temperature:</b> %d C</p>"
             "<p><b>Power:</b> %.0f W</p>"
             "<p><b>Uptime:</b> %d seconds</p>"
             "<hr>"
             "<p>CGMiner API: Port %d</p>"
             "<p>HTTP/CGI: Port %d</p>"
             "<hr>"
             "<h3>Configuration Endpoints:</h3>"
             "<ul>"
             "<li>GET /cgi-bin/get_miner_conf.cgi - Get current config</li>"
             "<li>POST /cgi-bin/set_miner_conf.cgi - Update config</li>"
             "<li>GET /cgi-bin/reload_conf.cgi - Reload from file</li>"
             "</ul>"
             "</body></html>",
             current_profile ? current_profile->model_name : "Unknown",
             current_profile ? current_profile->model_name : "Unknown",
             VERSION,
             current_profile ? current_profile->model_name : "Unknown",
             g_stats.hashrate_5s_gh / 1000.0,
             g_stats.temp_max,
             g_stats.power,
             g_stats.uptime,
             cgminer_opts.api_port,
             cgminer_opts.http_port);
    send_http_response(fd, 200, "text/html", resp_body);
    close(fd);
}

void send_http_response(int fd, int status, const char *content_type, const char *body)
{
    char resp[BUFFER_SIZE];
    const char *status_text = (status == 200) ? "200 OK" : (status == 400) ? "400 Bad Request"
                                                                           : "404 Not Found";

    snprintf(resp, sizeof(resp),
             "HTTP/1.1 %s\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %zu\r\n"
             "Access-Control-Allow-Origin: *\r\n"
             "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
             "Server: lighttpd/1.4.32\r\n"
             "Access-Control-Allow-Headers: Content-Type\r\n"
             "Connection: close\r\n"
             "\r\n"
             "%s",
             status_text, content_type, strlen(body), body);

    send(fd, resp, strlen(resp), 0);
}

void handle_set_miner_conf(int fd, const char *body)
{
    log_message("INFO", "Received set_miner_conf request");

    char json_data[16384] = {0};

    if (strstr(body, "data=") == body)
    {
        char *data_start = strstr(body, "data=");
        if (data_start)
        {
            data_start += 5;
            char *src = data_start;
            char *dst = json_data;
            while (*src && (size_t)(dst - json_data) < sizeof(json_data) - 1)
            {
                if (*src == '%' && src[1] && src[2])
                {
                    char hex[3] = {src[1], src[2], 0};
                    *dst++ = (char)strtol(hex, NULL, 16);
                    src += 3;
                }
                else if (*src == '+')
                {
                    *dst++ = ' ';
                    src++;
                }
                else
                {
                    *dst++ = *src++;
                }
            }
            *dst = '\0';
        }
    }
    else
    {
        strncpy(json_data, body, sizeof(json_data) - 1);
    }

    log_message("DEBUG", "Config data: %.200s", json_data);

    if (apply_config_from_json(json_data) == 0)
    {
    #if AUTO_SAVE_CONFIG
            const char *msg = "{\"success\":true,\"message\":\"Configuration updated and saved\"}";
    #else
            const char *msg = "{\"success\":true,\"message\":\"Configuration updated (not saved - manual edit required)\"}";
    #endif
        send_http_response(fd, 200, "application/json", msg);
    }
    else
    {
        send_http_response(fd, 400, "application/json",
                           "{\"success\":false,\"message\":\"Failed to update configuration\"}");
    }
}
