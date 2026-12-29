// a35-loader: a small front loader for Wine on macOS. speedup.sh installs it as engine/bin/wine in a private clone of the engine.
// The real Wine loader moves to engine/bin2/wine. It keeps the name "wine", so its child processes come back through here.
// Job: start the game process through x87sidecar (https://github.com/athei/x87sidecar, cooperative mode, no password),
// which makes x87 floating-point code fast under Rosetta. Every other process is started unchanged.
//   A35_X87          folder that holds x87sidecar and libx87coop.dylib; empty or 0 = no acceleration
//   A35_X87_MATCH    end of the program name to accelerate (default: FirefallClient.exe)
//   A35_VARIANT_FILE test hook: file of NAME=value lines applied to the game process only; A35_LOADER_LOG test hook: log of started processes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>
#include <mach-o/dyld.h>
int main(int argc, char **argv) {
    char self[4096], real[4096], target[4200], side[4200], lib[4200]; uint32_t n = sizeof self; int i, game = 0;
    if (_NSGetExecutablePath(self, &n) || !realpath(self, real)) { fprintf(stderr, "a35-loader: cannot find my own path\n"); return 127; }
    snprintf(target, sizeof target, "%s/../bin2/wine", dirname(real));   /* the real loader keeps the name "wine": its children come back here */
    const char *log = getenv("A35_LOADER_LOG"), *x = getenv("A35_X87"), *match = getenv("A35_X87_MATCH");
    if (!match) match = "FirefallClient.exe";
    if (argc > 1) { size_t la = strlen(argv[1]), lm = strlen(match); game = la >= lm && !strcasecmp(argv[1] + la - lm, match); }   /* only the started program counts */
    const char *vf = getenv("A35_VARIANT_FILE");
    if (game && vf) {   /* test settings for the game only: NAME=value lines (NAME= removes the variable) */
        FILE *f = fopen(vf, "r"); char line[2048];
        if (f) { while (fgets(line, sizeof line, f)) { char *eq; line[strcspn(line, "\r\n")] = 0; if (!line[0] || line[0] == '#' || !(eq = strchr(line, '='))) continue; *eq = 0; if (eq[1]) setenv(line, eq + 1, 1); else unsetenv(line); } fclose(f); }
        x = getenv("A35_X87");
    }
    if (log) { FILE *f = fopen(log, "a"); if (f) { fprintf(f, "%d%s", (int)getpid(), game ? " [x87]" : ""); for (i = 1; i < argc; i++) fprintf(f, " %s", argv[i]); fputc('\n', f); fclose(f); } }
    if (game && x && *x && strcmp(x, "0")) {
        snprintf(side, sizeof side, "%s/x87sidecar", x); snprintf(lib, sizeof lib, "%s/libx87coop.dylib", x);
        if (!access(side, X_OK) && !access(lib, R_OK)) {
            char **a = calloc(argc + 3, sizeof *a); a[0] = side; a[1] = "--cooperative"; a[2] = target;
            for (i = 1; i < argc; i++) a[i + 2] = argv[i];
            setenv("DYLD_INSERT_LIBRARIES", lib, 1); execv(side, a); unsetenv("DYLD_INSERT_LIBRARIES");
        }
    }
    argv[0] = target; execv(target, argv); perror("a35-loader"); return 127;
}
