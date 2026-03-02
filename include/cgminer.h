#ifndef CGMINER_H
#define CGMINER_H

#define VERSION "20.1.6"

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

#include "globals.h"
#include "config.h"
#include "profiles.h"
#include "stats.h"
#include "pools.h"
#include "chains.h"

// Global state (declared in globals.h)
// No need to redeclare here

// Core functions
int cgminer_init(int model_id);
void cgminer_cleanup(void);
void cgminer_run(void);

#endif // CGMINER_H