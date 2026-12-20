// envtest.c - what can ::getenv() see?
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char **environ;

static void show(const char *name)
{
    const char *v = getenv(name);
    printf("getenv(%-22s) = %s%s%s\n", name,
           v ? "\"" : "", v ? v : "(null)", v ? "\"" : "");
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    puts("--- variables set outside the program ---");
    show("TESTVAR_ENV");        // set with: SetEnv TESTVAR_ENV global
    show("TESTVAR_LOCAL");      // set with: Set TESTVAR_LOCAL local
    show("TESTVAR_SAVED");      // set with: SetEnv SAVE TESTVAR_SAVED saved
    show("QT_PLUGIN_PATH");
    show("QT_QPA_PLATFORM");
    show("PATH");
    show("HOME");

    puts("\n--- variables set inside the program ---");
    int r = setenv("TESTVAR_SETENV", "via-setenv", 1);
    printf("setenv returned %d\n", r);
    show("TESTVAR_SETENV");

    static char put[] = "TESTVAR_PUTENV=via-putenv";
    r = putenv(put);
    printf("putenv returned %d\n", r);
    show("TESTVAR_PUTENV");

    unsetenv("TESTVAR_SETENV");
    show("TESTVAR_SETENV");     // should be (null) now

    // puts("\n--- environ[] ---");
    // int n = 0;
    // if (environ)
    //     for (char **e = environ; *e && n < 200; ++e, ++n)
    //         if (n < 15) printf("  %s\n", *e);
    // printf("environ entries: %d%s\n", n, environ ? "" : " (environ is NULL)");

    return 0;
}