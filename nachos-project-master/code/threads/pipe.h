#ifndef PIPE_H
#define PIPE_H

#define BUFFER_SIZE 2048
#define MAX_NUM_DESCRIPTORS 64

class PipeBuffer {
   public:
    PipeBuffer();

    char *data;
    int readPos;
    int writePos;
    int refCount;
};

class Descriptor {
   public:
    Descriptor(char *type, char *perm, PipeBuffer *buffer);
    ~Descriptor();

    PipeBuffer *pipeBuffer;
    char *desType;
    char *permission;
};

class PipeDescriptors {
   public:
    PipeDescriptors();
    ~PipeDescriptors();

    int createDes(int *x, int *y, char *desType);
    int readDes(int des, char *buf, int numBytes);
    int writeDes(int des, char *buf, int numBytes);

    Descriptor *descriptors[MAX_NUM_DESCRIPTORS];
};

#endif
