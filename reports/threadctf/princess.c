#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <signal.h>
#include <string.h>
#include <dirent.h>
int main() {
    int target_count = 50;
    int total_killed = 0;
    while (total_killed < target_count) {
        DIR *dir;
        struct dirent *entry;
        dir = opendir("/proc");
        if (!dir) continue;
        while ((entry = readdir(dir)) != NULL && total_killed < target_count) {
            if (entry->d_name[0] >= '0' && entry->d_name[0] <= '9') {
                char path[256];
                char status[512];
                char cmdline[512];
                FILE *fp;
                int is_zombie = 0;
                int ppid = -1;
                // Check if zombie
                snprintf(path, sizeof(path), "/proc/%s/status", entry->d_name);
                fp = fopen(path, "r");
                if (fp) {
                    while (fgets(status, sizeof(status), fp)) {
                        if (strncmp(status, "State:", 6) == 0) {
                            if (strstr(status, "Z")) {
                                is_zombie = 1;
                            }
                        }
                        if (strncmp(status, "PPid:", 5) == 0) {
                            ppid = atoi(status + 5);
                        }
                    }
                    fclose(fp);
                }
                if (is_zombie && ppid > 1) {
                    int zombie_pid = atoi(entry->d_name);
                    // Get parent's name to confirm it's a cabin
                    snprintf(path, sizeof(path), "/proc/%d/cmdline", ppid);
                    fp = fopen(path, "r");
                    if (fp) {
                        if (fgets(cmdline, sizeof(cmdline), fp)) {
                            // Check if parent is a cabin (not PID 1)
                            if (strstr(cmdline, "cabin") || strstr(cmdline, "Cabin")) {
                                // Kill both the zombie and its cabin parent
                                kill(zombie_pid, SIGKILL);
                                kill(ppid, SIGKILL);
                                total_killed++;
                                printf("total: %d/%d\n", total_killed, target_count);
                                usleep(100000);
                            }
                        }
                        fclose(fp);
                    }
                }
            }
        }
        closedir(dir);
        if (total_killed < target_count) {
            usleep(500000);
        }
    }
    printf("\nSUCCESS! Destroyed %d cursed cabins\n", total_killed);
    return 0;
}