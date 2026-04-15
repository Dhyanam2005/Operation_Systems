#include "syscall.h"

int main() {
    int pd, value, result;
    char buf[4];

    pd = GetPD();
    pipeRead(pd, buf, 4);
    value = ReadInt(buf);
    result = Abs(value);
    PrintNum(result);
    PrintString("\n");
    Halt();
}
