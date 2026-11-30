#include <limits.h>
#include <stdio.h>

// Changed 32 bits for unsigned int to exactly 18
unsigned position(const char *s)
{
    unsigned h = 0;
    while (*s) {
        h = (h * 67 + (unsigned char)*s++) & 0x3FFFFu; /* 2^18 - 1 */
    }
    return h;
}

void diagnostics(void)
{
    printf("== Diagnostics: ==\n");
    printf(" unsigned has %d bits\n", (int)(sizeof(unsigned) * CHAR_BIT));
    printf(" check value: %u\n", position("X5O!P%@AP[4\\PZX54(P^)7CC)7}$EICAR-STANDARD-ANTIVIRUS-TEST-FILE!$H+H*"));
    printf("== End of Diagnostics ==\n\n");
}

void add_data(char* document, const char* data)
{
    unsigned pos = position(data);
    document[pos] = *data;
}

void decrypt_document(void)
{
    char document[69] = {0};

    add_data(document, "_1yII");
    add_data(document, "D0djD");
    add_data(document, "00BEh");
    add_data(document, "O0CDO");
    add_data(document, "_0GVh");
    add_data(document, "H0HaR");
    add_data(document, "l0oTk");
    add_data(document, "_0GW8");
    add_data(document, "52Vor");
    add_data(document, "_0GVl");
    add_data(document, "T0i9T");
    add_data(document, "_0GVq");
    add_data(document, "10Ikz");
    add_data(document, "41WrJ");
    add_data(document, "o0KiK");
    add_data(document, "T2WnM");
    add_data(document, "D0djH");
    add_data(document, "D0dit");
    add_data(document, "I0PDN");
    add_data(document, "D0diz");
    add_data(document, "g1A7g");
    add_data(document, "e0tqV");
    add_data(document, "w0MrP");
    add_data(document, "O0CDc");
    add_data(document, "00BEe");
    add_data(document, "_0GVv");
    add_data(document, "c0ehx");
    add_data(document, "h0QBj");
    add_data(document, "y1TRq");
    add_data(document, "90Ktl");
    add_data(document, "d02t9");
    add_data(document, "_0GVc");
    add_data(document, "o0KiO");

    printf("== Decrypted Document: ==\n");
    printf("cctf{%s}\n", document);
    printf("== End of Decrypted Document ==\n\n");
}

int main()
{
    diagnostics();

    printf("Attempting to decrypt the document...\n");

    decrypt_document();

    return 0;
}
