#include "cgminer.h"

int daemonize(void)
{
    pid_t pid, sid;
    
    pid = fork();
    if (pid < 0) {
        fprintf(stderr, "Failed to fork: %s\n", strerror(errno));
        return -1;
    }
    
    if (pid > 0) {
        // Parent process exits
        exit(EXIT_SUCCESS);
    }
    
    // Create new session
    sid = setsid();
    if (sid < 0) {
        fprintf(stderr, "Failed to create session: %s\n", strerror(errno));
        return -1;
    }
    
    // Change working directory
    if (chdir("/") < 0) {
        fprintf(stderr, "Failed to change directory: %s\n", strerror(errno));
        return -1;
    }
    
    // Close standard file descriptors
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
    
    // Redirect to /dev/null
    open("/dev/null", O_RDONLY);  // stdin
    open("/dev/null", O_WRONLY);  // stdout
    open("/dev/null", O_WRONLY);  // stderr
    
    return 0;
}

// Write PID file
int write_pid_file(const char *path)
{
    FILE *fp = fopen(path, "w");
    if (!fp) {
        log_message("ERROR", "Failed to create PID file %s: %s", path, strerror(errno));
        return -1;
    }
    
    fprintf(fp, "%d\n", getpid());
    fclose(fp);
    return 0;
}

// Remove PID file
void remove_pid_file(const char *path)
{
    unlink(path);
}
