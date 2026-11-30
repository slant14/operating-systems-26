#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_TERMS 1048576
#define MAX_FUNCS 65536
#define MAX_STACK 512
#define errorf(fmt, ...) do { \
    printf("ERROR: " fmt "\n", ##__VA_ARGS__); \
} while (0)
struct term {
    char ty;
    union {
        struct term *target;
        unsigned char val;
    };
    char *name;
    // Added 'name' field. 
    // Original stored function names directly in func->name pointing to temporary strings from strsep, 
    // which became invalid after the function returned. 
};
struct func {
    char *name;
    struct term *body;
};
struct term terms[MAX_TERMS] = {0};
struct func funcs[MAX_FUNCS] = {0};
struct term *termp = terms;
struct func *funcp = funcs;
struct term *fs[MAX_STACK] = {0};
unsigned char vs[MAX_STACK] = {0};
struct term **fsp = fs;
unsigned char *vsp = vs;
// Added global flag to track if a command was explicitly run. 
// This allows main() to decide whether to auto-run the last defined function at EOF.
int ran_cmd = 0;
struct func *find_func(const char *name)
{
    for (struct func *f = funcs; f < funcp; f++)
        if (f->name && strcmp(f->name, name) == 0)
            return f;
    return NULL;
}
// Added resolve_all() function. 
// Original tried to resolve function addresses during definition time (xdef). 
// This failed for forward references (calling a function defined later). 
// Now, we resolve all 'C' terms to their actual body pointers just before execution.
void resolve_all(void)
{
    for (struct term *t = terms; t < termp; t++) {
        if (t->ty == 'C') {
            struct func *f = find_func(t->name);
            t->target = f ? f->body : NULL;
        }
    }
}
void run(struct term *t)
{
    unsigned l, r;
    fsp = fs;
    vsp = vs;
    while (1) {
        switch (t->ty) {
        case '+':
            l = *--vsp;
            r = *--vsp;
            *vsp++ = (l + r) % 251;
            break;
        case '*':
            l = *--vsp;
            r = *--vsp;
            *vsp++ = (l * r) % 251;
            break;
        case ':':
            l = *--vsp;
            *vsp++ = l;
            *vsp++ = l;
            break;
        case '.':
            vsp--;
            break;
        case 'P':
            *vsp++ = t->val;
            break;
        case 'C':
            // Added lazy resolution and error checking. 
            // Original crashed if target was NULL (undefined function). 
            // Now it checks if target is NULL, tries to find the function, 
            // and prints an error if still not found instead of crashing.
            if (t->target == NULL) {
                struct func *f = find_func(t->name);
                if (!f) {
                    printf("ERROR: func %s undefined\n",
                           t->name ? t->name : "?");
                    return;
                }
                t->target = f->body;
            }
            *fsp++ = t;
            t = t->target - 1;
            break;
        case 'R':
            if (fsp == fs) {
                for (vsp = vs; *vsp; putchar(*vsp++));
                putchar('\n');
                return;
            }
            t = *--fsp;
            break;
        default:
            printf("ERROR: bad term %c\n", t->ty);
            return;
        }
        t++;
    }
}
void xcmd(char *s)
{
    char *name = strsep(&s, "!");
    struct func *f = find_func(name);
    if (!f) {
        errorf("func %s undefined", name);
        return;
    }
    // Set flag indicating a command was explicitly run.
    ran_cmd = 1;
    // Resolve all forward references before running.
    resolve_all();
    run(f->body);
}
void xdef(const char *sp)
{
    char *s = strdup(sp);
    char *name = strsep(&s, ":");
    if (!name || !*name)
        return;
    // Check if function already exists to support redefinition. 
    // Original always incremented funcp, potentially leaking memory or creating duplicates.
    struct func *func = find_func(name);
    if (!func) {
        if (funcp >= funcs + MAX_FUNCS) {
            errorf("too many funcs");
            return;
        }
        func = funcp++;
        // Use strdup for function name to avoid dangling pointer to temporary string.
        func->name = strdup(name);
    }
    struct term *ftermp = termp;
    func->body = ftermp;
    while (s != NULL) {
        char *term = strsep(&s, " ");
        if (*term == 0)
            continue;
        unsigned char val;
        char *endp;
        if (term[0] == '+' || term[0] == '*' ||
            term[0] == ':' || term[0] == '.') {
            ftermp->ty = term[0];
            // Explicitly set name to NULL for non-call terms.
            ftermp->name = NULL;
        } else if ((val = strtol(term, &endp, 10)), endp != term) {
            ftermp->ty = 'P';
            // Apply modulo 251 to literal values as per language spec.
            ftermp->val = val % 251;
            ftermp->name = NULL;
        } else {
            ftermp->ty = 'C';
            // Store the name of the function to call. 
            ftermp->name = strdup(term);
            ftermp->target = NULL;
        }
        ftermp++;
    }
    ftermp->ty = 'R';
    // Ensure return term also has name set to NULL.
    ftermp->name = NULL;
    ftermp++;
    termp = ftermp;
    // Original incorrectly incremented funcp here even for redefinitions. 
    // Fixed by moving funcp++ only when creating a new function above.
}
void xline(char *s)
{
    // Added check for empty string to prevent issues with strsep/strchr on empty input.
    if (*s == 0)
        return;
    if (strchr(s, '!') != NULL)
        xcmd(s);
    else if (strchr(s, ':') != NULL)
        xdef(s);
    else
        errorf("Failed to parse %s: [command!] or "
               "[definition: body] expected", s);
}
int main(void)
{
    char buf[640 * 1024];
    // Removed hardcoded "hello" example. 
    // Program now reads strictly from stdin.
    while (1) {
        if (fgets(buf, sizeof(buf), stdin) == NULL)
            break;
        char *p = strchr(buf, '\n');
        if (p)
            *p = 0;
        xline(buf);
    }
    // If no explicit command was run (!), but functions were defined, 
    // automatically run the last defined function. This matches typical REPL/interpreter behavior.
    if (!ran_cmd && funcp > funcs) {
        resolve_all();
        run((funcp - 1)->body);
    }
    return 0;
}