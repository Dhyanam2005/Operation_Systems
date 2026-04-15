#include "syscall.h"

int main() {
    SpaceId newProc;
    SpaceId leftProc, rightProc;
    OpenFileId input = _ConsoleInput;
    OpenFileId output = _ConsoleOutput;
    char prompt[2], buffer[600];
    char leftCmd[100], rightCmd[100];
    int hasPipe = -1;
    int i, j, k;

    prompt[0] = '-';
    prompt[1] = '-';

    while (1) {
        Write(prompt, 2, output);

        i = 0;

        do {
            Read(&buffer[i], 1, input);
            if (buffer[i] == '|') hasPipe = i;
        } while (buffer[i++] != '\n');

        buffer[--i] = '\0';

        if (hasPipe != -1) {
            CreateFile("Pipe_Cmd_Support");

            for (j = 0; j < hasPipe && j < 99; j++) {
                leftCmd[j] = buffer[j];
            }
            while (j > 0 && leftCmd[j - 1] == ' ') j--;
            leftCmd[j] = '\0';

            k = 0;
            for (j = hasPipe + 1; j < i && buffer[j] == ' '; j++) {
            }
            for (; j < i && k < 99; j++, k++) {
                rightCmd[k] = buffer[j];
            }
            rightCmd[k] = '\0';

            leftProc = ExecPipe(leftCmd, "left", "Pipe_Cmd_Support");
            if (leftProc >= 0) Join(leftProc);

            rightProc = ExecPipe(rightCmd, "right", "Pipe_Cmd_Support");
            if (rightProc >= 0) Join(rightProc);

            hasPipe = -1;
        } else if (i > 0) {
            newProc = Exec(buffer);
            Join(newProc);
        }
    }
}
