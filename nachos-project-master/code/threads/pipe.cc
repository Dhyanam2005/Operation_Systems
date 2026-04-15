#include "pipe.h"

#include <cstring>

PipeBuffer::PipeBuffer() {
    data = new char[BUFFER_SIZE];
    memset(data, 0, BUFFER_SIZE);
    readPos = 0;
    writePos = 0;
    refCount = 0;
}

Descriptor::Descriptor(char *type, char *perm, PipeBuffer *buffer) {
    pipeBuffer = buffer;
    desType = type;
    permission = perm;
    if (pipeBuffer != NULL) pipeBuffer->refCount++;
}

Descriptor::~Descriptor() {
    if (pipeBuffer != NULL) {
        pipeBuffer->refCount--;
        if (pipeBuffer->refCount == 0) {
            delete[] pipeBuffer->data;
            delete pipeBuffer;
        }
    }
}

PipeDescriptors::PipeDescriptors() {
    for (int i = 0; i < MAX_NUM_DESCRIPTORS; i++) descriptors[i] = NULL;
}

PipeDescriptors::~PipeDescriptors() {
    for (int i = 0; i < MAX_NUM_DESCRIPTORS; i++) {
        delete descriptors[i];
        descriptors[i] = NULL;
    }
}

int PipeDescriptors::createDes(int *x, int *y, char *desType) {
    int first = -1;
    int second = -1;

    for (int i = 0; i < MAX_NUM_DESCRIPTORS; i++) {
        if (descriptors[i] == NULL) {
            if (first < 0)
                first = i;
            else {
                second = i;
                break;
            }
        }
    }

    if (first < 0 || second < 0) return -1;

    PipeBuffer *buffer = new PipeBuffer();
    descriptors[first] = new Descriptor(desType, (char *)"w", buffer);
    descriptors[second] = new Descriptor(desType, (char *)"r", buffer);
    *x = first;
    *y = second;
    return 0;
}

int PipeDescriptors::readDes(int des, char *buf, int numBytes) {
    if (des < 0 || des >= MAX_NUM_DESCRIPTORS || descriptors[des] == NULL) {
        return -1;
    }
    if (strcmp(descriptors[des]->permission, "r") != 0) {
        return -1;
    }

    PipeBuffer *buffer = descriptors[des]->pipeBuffer;
    int available = buffer->writePos - buffer->readPos;
    if (available < 0) available = 0;
    int toRead = numBytes < available ? numBytes : available;

    for (int i = 0; i < toRead; i++) {
        buf[i] = buffer->data[buffer->readPos + i];
    }
    buffer->readPos += toRead;
    return toRead;
}

int PipeDescriptors::writeDes(int des, char *buf, int numBytes) {
    if (des < 0 || des >= MAX_NUM_DESCRIPTORS || descriptors[des] == NULL) {
        return -1;
    }
    if (strcmp(descriptors[des]->permission, "w") != 0) {
        return -1;
    }

    PipeBuffer *buffer = descriptors[des]->pipeBuffer;
    int capacity = BUFFER_SIZE - buffer->writePos;
    int toWrite = numBytes < capacity ? numBytes : capacity;

    for (int i = 0; i < toWrite; i++) {
        buffer->data[buffer->writePos + i] = buf[i];
    }
    buffer->writePos += toWrite;
    return toWrite;
}
