#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#define MAX_FILES        20000
#define MAX_REPLICAS     32
#define LAUNCH_SAFETY    10.5
static double now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}
static const char *base(const char *p) {
    const char *b = strrchr(p, '/');
    return b ? b + 1 : p;
}
static int is_regular(const char *p) {
    struct stat st;
    return stat(p, &st) == 0 && S_ISREG(st.st_mode);
}
static int same_file(const char *a, const char *b) {
    char ra[PATH_MAX], rb[PATH_MAX];
    if (!realpath(a, ra) || !realpath(b, rb)) return 0;
    return strcmp(ra, rb) == 0;
}
static int extract_index(const char *n) {
    while (*n && !(*n >= '0' && *n <= '9')) n++;
    if (!*n) return -1;
    return (int)strtol(n, NULL, 10);
}
typedef struct {
    char  path[PATH_MAX];
    char  out[MAX_REPLICAS][PATH_MAX];
    char  err[PATH_MAX];
    int   index;
    int   pending;
    pid_t pids[MAX_REPLICAS];
    int   status[MAX_REPLICAS];
    int   winner;
} Shard;
static char (*found_files)[PATH_MAX];
static int   nfound;
static char  workdir[PATH_MAX];
static char  decryptor[PATH_MAX];
static char  dec_dir[PATH_MAX];
static Shard *shards;
static int   nshards;
static int   debug_mode, use_stdin_mode, n_replicas;
static char  subcommand[64], extra_flag[64];
static void walk(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char path[PATH_MAX];
        int n = snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        if (n <= 0 || n >= (int)sizeof path) continue;
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) walk(path);
        else if (S_ISREG(st.st_mode) && nfound < MAX_FILES) {
            strncpy(found_files[nfound], path, PATH_MAX - 1);
            found_files[nfound][PATH_MAX - 1] = 0;
            nfound++;
        }
    }
    closedir(d);
}
static int shard_cmp(const void *a, const void *b) {
    const Shard *sa = a, *sb = b;
    if (sa->index < 0 && sb->index < 0) return strcmp(sa->path, sb->path);
    if (sa->index < 0) return 1;
    if (sb->index < 0) return -1;
    if (sa->index != sb->index) return sa->index - sb->index;
    return strcmp(sa->path, sb->path);
}
static void dump_file(const char *tag, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "    [%s] (none)\n", tag); return; }
    fprintf(stderr, "    [%s]\n", tag);
    char buf[1024]; int lines = 0;
    while (fgets(buf, sizeof buf, f) && lines < 10) {
        fprintf(stderr, "      %s", buf); lines++;
    }
    fclose(f);
}
int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr,
            "usage: %s shards.tar.gz [decryptor]\n"
            "env: SUBCOMMAND=decrypt  EXTRA_FLAG=  USE_STDIN=1  DEBUG=1\n"
            "     BUDGET=28  REPLICAS=6\n",
            argv[0]);
        return 1;
    }
    debug_mode     = getenv("DEBUG")     && *getenv("DEBUG")     != '0';
    use_stdin_mode = getenv("USE_STDIN") && *getenv("USE_STDIN") != '0';
    const char *sc = getenv("SUBCOMMAND");
    if (sc) { if (!*sc || *sc == '0') subcommand[0] = 0; else strncpy(subcommand, sc, 63); }
    else strcpy(subcommand, "decrypt");
    const char *ef = getenv("EXTRA_FLAG");
    if (ef) strncpy(extra_flag, ef, 63);
    double budget = 28.0;
    if (getenv("BUDGET")) { double b = atof(getenv("BUDGET")); if (b > 1) budget = b; }
    double deadline = now_s() + budget;
    snprintf(workdir, sizeof workdir, "/tmp/flag_XXXXXX");
    if (!mkdtemp(workdir)) { perror("mkdtemp"); return 1; }
    // extract
    {
        pid_t pid = fork();
        if (pid == 0) {
            execlp("tar", "tar", "xzf", argv[1], "-C", workdir, (char *)NULL);
            _exit(127);
        }
        int status; waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fprintf(stderr, "[!] tar failed\n"); return 1;
        }
    }
    found_files = malloc(sizeof(*found_files) * MAX_FILES);
    if (!found_files) return 1;
    walk(workdir);
    fprintf(stderr, "[*] extracted %d files\n", nfound);
    // find decryptor
    decryptor[0] = 0;
    if (argc >= 3 && is_regular(argv[2])) {
        char abs[PATH_MAX];
        if (realpath(argv[2], abs)) strncpy(decryptor, abs, PATH_MAX - 1);
        else strncpy(decryptor, argv[2], PATH_MAX - 1);
    }
    if (!decryptor[0])
        for (int i = 0; i < nfound; i++)
            if (argv[2] && !strcmp(base(found_files[i]), argv[2])) {
                strncpy(decryptor, found_files[i], PATH_MAX - 1); break;
            }
    if (!decryptor[0])
        for (int i = 0; i < nfound; i++) {
            const char *b = base(found_files[i]);
            if (strcasestr(b, "decrypt") || strcasestr(b, "decrap")) {
                strncpy(decryptor, found_files[i], PATH_MAX - 1); break;
            }
        }
    if (!decryptor[0]) {
        const char *c[] = { "decrapinator-x86_64-linux", "./decrapinator-x86_64-linux", NULL };
        for (int i = 0; c[i]; i++) if (is_regular(c[i])) {
            char abs[PATH_MAX];
            if (realpath(c[i], abs)) strncpy(decryptor, abs, PATH_MAX - 1);
            else strncpy(decryptor, c[i], PATH_MAX - 1);
            break;
        }
    }
    if (!decryptor[0]) { fprintf(stderr, "[!] decryptor not found\n"); return 1; }
    { char abs[PATH_MAX]; if (realpath(decryptor, abs)) strncpy(decryptor, abs, PATH_MAX - 1); }
    chmod(decryptor, 0755);
    strncpy(dec_dir, decryptor, PATH_MAX - 1);
    { char *s = strrchr(dec_dir, '/'); if (s) *s = 0; else strcpy(dec_dir, "."); }
    // collect shards
    shards = malloc(sizeof(*shards) * MAX_FILES);
    if (!shards) return 1;
    for (int i = 0; i < nfound; i++) {
        if (same_file(found_files[i], decryptor)) continue;
        if (!strcmp(found_files[i], decryptor)) continue;
        Shard *s = &shards[nshards];
        memset(s, 0, sizeof *s);
        strncpy(s->path, found_files[i], PATH_MAX - 1);
        s->index = extract_index(base(found_files[i]));
        s->pending = 1; s->winner = -1;
        for (int r = 0; r < MAX_REPLICAS; r++) {
            snprintf(s->out[r], PATH_MAX, "%s/.o_%d_%d_%d", workdir, s->index, nshards, r);
            s->status[r] = -2;
        }
        snprintf(s->err, PATH_MAX, "%s/.e_%d_%d", workdir, s->index, nshards);
        nshards++;
    }
    qsort(shards, nshards, sizeof(Shard), shard_cmp);
    // replica count
    n_replicas = 6;
    if (getenv("REPLICAS")) {
        int x = atoi(getenv("REPLICAS"));
        if (x > 0 && x <= MAX_REPLICAS) n_replicas = x;
    }
    {
        int cap = 500 / (nshards > 0 ? nshards : 1);
        if (cap < 2) cap = 2;
        if (cap > MAX_REPLICAS) cap = MAX_REPLICAS;
        if (n_replicas > cap) n_replicas = cap;
    }
    fprintf(stderr,
        "[*] subcommand='%s' flag='%s' mode=%s debug=%s budget=%.1fs replicas=%d shards=%d\n",
        subcommand, extra_flag, use_stdin_mode ? "stdin" : "arg",
        debug_mode ? "on" : "off", budget, n_replicas, nshards);
    if (!nshards) return 1;
    // waves with parallel replicas
    double t0 = now_s();
    int total_attempts = 0;
    for (int wave = 0; wave < 4; wave++) {
        if (wave > 0 && now_s() + LAUNCH_SAFETY >= deadline) break;
        int remaining = 0;
        for (int i = 0; i < nshards; i++) if (shards[i].pending) remaining++;
        if (!remaining) break;
        int launched = 0;
        for (int i = 0; i < nshards; i++) {
            Shard *s = &shards[i];
            if (!s->pending) continue;
            for (int r = 0; r < n_replicas; r++) {
                if (s->status[r] != -2) continue;
                pid_t pid = fork();
                if (pid < 0) { s->status[r] = -1; continue; }
                if (pid == 0) {
                    if (chdir(dec_dir) != 0) {}
                    if (use_stdin_mode) {
                        int in = open(s->path, O_RDONLY);
                        if (in < 0) _exit(1);
                        dup2(in, 0); close(in);
                    }
                    int fd = open(s->out[r], O_WRONLY|O_CREAT|O_TRUNC, 0644);
                    if (fd < 0) _exit(1);
                    dup2(fd, 1); close(fd);
                    if (debug_mode) {
                        int ef = open(s->err, O_WRONLY|O_CREAT|O_TRUNC, 0644);
                        if (ef >= 0) { dup2(ef, 2); close(ef); }
                    } else {
                        int dn = open("/dev/null", O_WRONLY);
                        if (dn >= 0) { dup2(dn, 2); close(dn); }
                    }
                    char *av[8]; int n = 0;
                    av[n++] = decryptor;
                    if (subcommand[0]) av[n++] = subcommand;
                    if (extra_flag[0]) av[n++] = extra_flag;
                    if (!use_stdin_mode) av[n++] = s->path;
                    av[n] = NULL;
                    execv(decryptor, av);
                    _exit(127);
                }
                s->pids[r] = pid;
                s->status[r] = 0;
                launched++;
                total_attempts++;
            }
        }
        fprintf(stderr, "[*] wave %d: launched %d procs (%d shards x %d replicas)\n",
                wave, launched, remaining, n_replicas);
        double wave_end = now_s() + 11.5;
        if (wave_end > deadline) wave_end = deadline;
        while (now_s() < wave_end) {
            int any_running = 0;
            for (int i = 0; i < nshards; i++) {
                Shard *s = &shards[i];
                if (!s->pending) continue;
                int found_ok = 0, ok_r = -1;
                for (int r = 0; r < n_replicas; r++) {
                    if (s->status[r] != 0) continue;
                    any_running = 1;
                    int st;
                    pid_t w = waitpid(s->pids[r], &st, WNOHANG);
                    if (w == s->pids[r]) {
                        if (WIFEXITED(st) && WEXITSTATUS(st) == 0) {
                            struct stat fst;
                            if (stat(s->out[r], &fst) == 0 && fst.st_size > 0) {
                                s->status[r] = 1;
                                if (!found_ok) { found_ok = 1; ok_r = r; }
                            } else s->status[r] = -1;
                        } else s->status[r] = -1;
                    } else if (w < 0 && errno == ECHILD) {
                        s->status[r] = -1;
                    }
                }
                if (found_ok && s->pending) {
                    s->pending = 0;
                    s->winner = ok_r;
                    for (int r2 = 0; r2 < n_replicas; r2++) {
                        if (r2 != ok_r && s->status[r2] == 0) {
                            kill(s->pids[r2], SIGKILL);
                            waitpid(s->pids[r2], NULL, 0);
                            s->status[r2] = -1;
                        }
                    }
                }
            }
            if (!any_running) break;
            struct timespec ts = {0, 20 * 1000000L};
            nanosleep(&ts, NULL);
        }
        for (int i = 0; i < nshards; i++) {
            Shard *s = &shards[i];
            for (int r = 0; r < n_replicas; r++) {
                if (s->status[r] == 0) {
                    kill(s->pids[r], SIGKILL);
                    waitpid(s->pids[r], NULL, 0);
                    s->status[r] = -1;
                }
            }
            if (s->pending)
                for (int r = 0; r < n_replicas; r++) s->status[r] = -2;
        }
        int done = 0, still = 0;
        for (int i = 0; i < nshards; i++)
            if (shards[i].pending) still++; else done++;
        fprintf(stderr, "[*] wave %d: done=%d still=%d\n", wave, done, still);
        if (!still) break;
        if (wave == 0 && done == 0 && debug_mode) {
            fprintf(stderr, "[!] nothing worked. child stderr of shard 0:\n");
            dump_file("stderr", shards[0].err);
        }
    }
    // assemble
    int ok = 0, missing = 0;
    for (int i = 0; i < nshards; i++) {
        Shard *s = &shards[i];
        if (s->pending) {
            missing++;
            fprintf(stderr, "[!] MISSING: %s (index=%d)\n", base(s->path), s->index);
            continue;
        }
        const char *out_path = (s->winner >= 0) ? s->out[s->winner] : s->out[0];
        FILE *f = fopen(out_path, "rb");
        if (!f) { missing++; continue; }
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz > 0) {
            char *buf = malloc((size_t)sz);
            if (buf && fread(buf, 1, (size_t)sz, f) == (size_t)sz) {
                while (sz > 0 && (buf[sz-1] == '\n' || buf[sz-1] == '\r')) sz--;
                fwrite(buf, 1, (size_t)sz, stdout);
            }
            free(buf);
        }
        fclose(f);
        ok++;
    }
    fputc('\n', stdout);
    fflush(stdout);
    fprintf(stderr, "[*] wall=%.1fs total_procs=%d ok=%d missing=%d\n",
            now_s() - t0, total_attempts, ok, missing);
    return missing ? 2 : 0;
}