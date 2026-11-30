#include <stdio.h>
#include <string.h>

#define PWLEN 33

static const unsigned char enc[PWLEN] = {
    0x67, 0x6d, 0x3f, 0x6e, 0x02, 0x44, 0x05, 0x4b, 0x58, 0x4f, 0x2e, 0x50, 0x51, 0x44, 0x3f, 0x4b, 0x68, 0x55, 0x32, 0x3c, 0x68, 0x6f, 0x1b, 0x3a, 0x03, 0x4d, 0x05, 0x4b, 0x04, 0x4c, 0x6a, 0x61, 0x64
};

static const unsigned char key[4] = { 0x37, 0x21, 0x5a, 0x0f };

int main(void)
{
    // Added thing from check to get the password
    printf("Password: ");
    for (int i = 0; i < PWLEN; i++) {
        printf("%c",enc[i] ^ key[i % 4]);
    }
    printf("\n");
    char in[64] = {0};

    fputs("crack me!\n", stdout);
    fputs("password: ", stdout);
    if (!fgets(in, sizeof in, stdin))
        return 1;
    in[strcspn(in, "\n")] = '\0';

    if (strlen(in) != PWLEN) {
        puts("nope");
        return 1;
    }

    for (int i = 0; i < PWLEN; i++) {
        if ((unsigned char)in[i] != (enc[i] ^ key[i % 4])) {
            puts("nope");
            return 1;
        }
    }

    printf("correct! flag: cctf{%s}\n", in);
    return 0;
}
