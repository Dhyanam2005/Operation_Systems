#include "syscall.h"

int main() {
    int i;
    char buffer[12];

    PrintString("===Reading from left process output===:");
    ReadString(buffer, 11);
    buffer[11] = '\0';
    for (i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] >= 'A' && buffer[i] <= 'Z') {
            buffer[i] = buffer[i] + 32;
        }
    }
    PrintString(buffer);
    PrintString("\n");
    return 0;
}
