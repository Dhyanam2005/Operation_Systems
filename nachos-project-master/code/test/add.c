/* add.c
 *	Simple program to test whether the systemcall interface works.
 *
 *	Just do a add syscall that adds two values and returns the result.
 *
 */

#include "syscall.h"

int main() {
    int parentPd, childPd, result, pid;

    Pipe(&parentPd, &childPd);
    result = Add(-11, 1);
    pipeWrite(parentPd, (char*)&result, 4);

    pid = ExecP("../test/abs", childPd);
    if (pid < 0) {
        PrintString("Exec failed\n");
        Halt();
    }
    Join(pid);
    Halt();
}
