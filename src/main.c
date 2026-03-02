#include "cgminer.h"
// ==================== Signal Handler ====================
void signal_handler(int sig)
{
    switch (sig) {
        case SIGTERM:
        case SIGINT:
            log_message("INFO", "Signal %d received, shutting down...", sig);
            g_running = 0;
            break;
        case SIGHUP:
            log_message("INFO", "SIGHUP received, scheduling config reload...");
            g_reload_config = 1;
            break;
        case SIGUSR1:
            log_message("INFO", "SIGUSR1 received - stats dump requested");
            // Could add stats dump functionality here
            break;
        case SIGUSR2:
            log_message("INFO", "SIGUSR2 received - toggling debug mode");
            debug_logging = !debug_logging;
            break;
        default:
            log_message("INFO", "Signal %d received", sig);
            break;
    }
}

// ==================== Main ====================
int main(int argc, char *argv[])
{
    int model_selected = 0;
    char pidfile_path[256] = DAEMON_PID_FILE;
    
    // Parse command-line arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-m") == 0 || strcmp(argv[i], "--model") == 0)
        {
            if (i + 1 < argc)
            {
                current_profile_index = atoi(argv[++i]);
                if (current_profile_index < 0 || current_profile_index >= (int)NUM_PROFILES)
                {
                    fprintf(stderr, "Error: Invalid model index\n");
                    return 1;
                }
                model_selected = 1;
            }
        }
        else if (strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--api-port") == 0)
        {
            if (i + 1 < argc)
                cgminer_opts.api_port = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "-w") == 0 || strcmp(argv[i], "--http-port") == 0)
        {
            if (i + 1 < argc)
                cgminer_opts.http_port = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "-l") == 0 || strcmp(argv[i], "--log") == 0)
        {
            if (i + 1 < argc)
                strncpy(cgminer_opts.log_file, argv[++i], 255);
        }
        else if (strcmp(argv[i], "--api-allow") == 0)
        {
            if (i + 1 < argc)
                strncpy(cgminer_opts.api_allow, argv[++i], 255);
        }
        else if (strcmp(argv[i], "--api-groups") == 0)
        {
            if (i + 1 < argc)
                strncpy(cgminer_opts.api_groups, argv[++i], 255);
        }
        else if (strcmp(argv[i], "--api-listen") == 0)
        {
            cgminer_opts.api_listen = 1;
        }
        else if (strcmp(argv[i], "--api-network") == 0)
        {
            cgminer_opts.api_network = 1;
        }
        else if (strcmp(argv[i], "-q") == 0 || strcmp(argv[i], "--quiet") == 0)
        {
            cgminer_opts.quiet = 1;
        }
        else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0)
        {
            verbose_logging = 1;
        }
        else if (strcmp(argv[i], "-D") == 0 || strcmp(argv[i], "--debug") == 0)
        {
            debug_logging = 1;
            verbose_logging = 1;
        }
        else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--daemon") == 0)
        {
            g_daemon_mode = 1;
        }
        else if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--pidfile") == 0)
        {
            if (i + 1 < argc)
                strncpy(pidfile_path, argv[++i], sizeof(pidfile_path) - 1);
        }
        else if (strcmp(argv[i], "--difficulty") == 0)
        {
            if (i + 1 < argc)
                g_network_difficulty = atof(argv[++i]);
        }
        else if (strcmp(argv[i], "-V") == 0 || strcmp(argv[i], "--version") == 0)
        {
            printf("CGMiner Simulator v%s\n", VERSION);
            return 0;
        }
        else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0)
        {
            print_usage(argv[0]);
            return 0;
        }
    }

    // Check if model is specified
    if (!model_selected)
    {
        fprintf(stderr, "Error: Model not specified. Use -m <model>\n");
        print_usage(argv[0]);
        return 1;
    }

    // Set current profile
    current_profile = &profiles[current_profile_index];

    fprintf(stderr, "DEBUG: Profile set to %s\n", current_profile->model_name);
    fflush(stderr);

    // Initialize random seed
    start_time = time(NULL);
    srand(start_time);
    srand48(start_time);

    // Daemonize if requested
    if (g_daemon_mode)
    {
        if (daemonize() < 0)
        {
            fprintf(stderr, "Failed to daemonize\n");
            return 1;
        }
        write_pid_file(pidfile_path);
    }

    // Open log file
    if (strcmp(cgminer_opts.log_file, "-") != 0)
    {
        log_fp = fopen(cgminer_opts.log_file, "a");
    }

    fprintf(stderr, "DEBUG: Setting up signals\n");
    fflush(stderr);

    // Setup signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGPIPE, SIG_IGN);
    signal(SIGHUP, signal_handler);
    signal(SIGUSR1, signal_handler);
    signal(SIGUSR2, signal_handler);

    fprintf(stderr, "DEBUG: Calling ensure_config_dir\n");
    fflush(stderr);

    // Ensure config directory exists
    ensure_config_dir();

    fprintf(stderr, "DEBUG: Loading configs\n");
    fflush(stderr);

    // Load configuration files
    load_cgminer_conf();
    load_network_conf();
    load_bitmain_category();
    load_topol_conf();

    fprintf(stderr, "DEBUG: All configs loaded\n");
    fflush(stderr);

    fprintf(stderr, "DEBUG: Calling init_stats\n");
    fflush(stderr);

    // Initialize statistics
    init_stats();

    fprintf(stderr, "DEBUG: init_stats done\n");
    fflush(stderr);

    // Get vendor string
    const char *vendor_str = (current_profile->vendor == VENDOR_BITMAIN) ? "Bitmain" :
                             (current_profile->vendor == VENDOR_CANAAN) ? "Canaan" :
                             (current_profile->vendor == VENDOR_MICROBT) ? "MicroBT" :
                             "Unknown";

    // Print startup message
    log_message("INFO", "========================================");
    log_message("INFO", "CGMiner Simulator v%s", VERSION);
    log_message("INFO", "Vendor: %s", vendor_str);
    log_message("INFO", "Model: %s", current_profile->model_name);
    log_message("INFO", "Hashrate: %.1f TH/s (%d chains x %d ASICs)",
                current_profile->max_hashrate_gh / 1000.0,
                current_profile->chain_count,
                current_profile->asic_per_chain);
    log_message("INFO", "Power: %dW @ %dV", current_profile->power_max, current_profile->voltage);
    log_message("INFO", "Config: %s", CONFIG_DIR);
    log_message("INFO", "========================================");

    // Create threads
    pthread_t stats_th, api_th, http_th;
    pthread_create(&stats_th, NULL, stats_thread, NULL);
    pthread_create(&api_th, NULL, api_server_thread, &cgminer_opts.api_port);
    pthread_create(&http_th, NULL, http_server_thread, &cgminer_opts.http_port);

    log_message("INFO", "API server: port %d", cgminer_opts.api_port);
    log_message("INFO", "HTTP/CGI server: port %d", cgminer_opts.http_port);
    log_message("INFO", "Press Ctrl+C to stop");

    // Main loop
    while (g_running)
    {
        sleep(1);
    }

    log_message("INFO", "Shutting down...");

    // Cancel threads
    pthread_cancel(stats_th);
    pthread_cancel(api_th);
    pthread_cancel(http_th);

    // Wait for threads to finish
    pthread_join(stats_th, NULL);
    pthread_join(api_th, NULL);
    pthread_join(http_th, NULL);

    // Close log file
    if (log_fp)
        fclose(log_fp);

    // Cleanup PID file
    remove_pid_file(pidfile_path);

    log_message("INFO", "Stopped");
    return 0;
}