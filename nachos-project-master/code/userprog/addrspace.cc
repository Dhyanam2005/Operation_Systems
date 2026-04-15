// addrspace.cc
//	Routines to manage address spaces (executing user programs).
//
//	In order to run a user program, you must:
//
//	1. link with the -n -T 0 option
//	2. run coff2noff to convert the object file to Nachos format
//		(Nachos object code format is essentially just a simpler
//		version of the UNIX executable object code format)
//	3. load the NOFF file into the Nachos file system
//		(if you are using the "stub" file system, you
//		don't need to do this last step)
//
// Copyright (c) 1992-1996 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "main.h"
#include "addrspace.h"
#include "machine.h"
#include "noff.h"
#include "synch.h"

static void SwapHeader(NoffHeader *noffH) {
    noffH->noffMagic = WordToHost(noffH->noffMagic);
    noffH->code.size = WordToHost(noffH->code.size);
    noffH->code.virtualAddr = WordToHost(noffH->code.virtualAddr);
    noffH->code.inFileAddr = WordToHost(noffH->code.inFileAddr);
#ifdef RDATA
    noffH->readonlyData.size = WordToHost(noffH->readonlyData.size);
    noffH->readonlyData.virtualAddr =
        WordToHost(noffH->readonlyData.virtualAddr);
    noffH->readonlyData.inFileAddr = WordToHost(noffH->readonlyData.inFileAddr);
#endif
    noffH->initData.size = WordToHost(noffH->initData.size);
    noffH->initData.virtualAddr = WordToHost(noffH->initData.virtualAddr);
    noffH->initData.inFileAddr = WordToHost(noffH->initData.inFileAddr);
    noffH->uninitData.size = WordToHost(noffH->uninitData.size);
    noffH->uninitData.virtualAddr = WordToHost(noffH->uninitData.virtualAddr);
    noffH->uninitData.inFileAddr = WordToHost(noffH->uninitData.inFileAddr);

#ifdef RDATA
    DEBUG(dbgAddr, "code = " << noffH->code.size
                             << " readonly = " << noffH->readonlyData.size
                             << " init = " << noffH->initData.size
                             << " uninit = " << noffH->uninitData.size << "\n");
#endif
}

AddrSpace::AddrSpace() {
    pageTable = NULL;
    numPages = 0;
    executable = NULL;
}

AddrSpace::~AddrSpace() {
    int i;
    for (i = 0; i < numPages; i++) {
        if (pageTable[i].valid && pageTable[i].physicalPage >= 0) {
            kernel->gPhysPageBitMap->Clear(pageTable[i].physicalPage);
        }
    }
    delete executable;
    delete[] pageTable;
}

AddrSpace::AddrSpace(char *fileName) {
    pageTable = NULL;
    numPages = 0;
    executable = NULL;
    executable = kernel->fileSystem->Open(fileName);
    NoffHeader noffH;
    unsigned int i, size;

    if (executable == NULL) {
        DEBUG(dbgFile, "\n Error opening file.");
        numPages = 0;
        pageTable = NULL;
        return;
    }

    executable->ReadAt((char *)&noffH, sizeof(noffH), 0);
    if ((noffH.noffMagic != NOFFMAGIC) &&
        (WordToHost(noffH.noffMagic) == NOFFMAGIC)) {
        SwapHeader(&noffH);
    }
    ASSERT(noffH.noffMagic == NOFFMAGIC);

    kernel->addrLock->P();
    size = noffH.code.size + noffH.initData.size + noffH.uninitData.size +
           UserStackSize;
    numPages = divRoundUp(size, PageSize);
    size = numPages * PageSize;

    DEBUG(dbgAddr, "Initializing address space: " << numPages << ", " << size);
    pageTable = new TranslationEntry[numPages];
    for (i = 0; i < numPages; i++) {
        pageTable[i].virtualPage = i;
        pageTable[i].physicalPage = -1;
        pageTable[i].valid = FALSE;
        pageTable[i].use = FALSE;
        pageTable[i].dirty = FALSE;
        pageTable[i].readOnly = FALSE;
    }
    noffHeader = noffH;
    kernel->addrLock->V();
}

static void LoadSegmentSlice(OpenFile *file, int segmentVirtualAddr,
                             int segmentSize, int segmentFileAddr, int pageBase,
                             char *frameBase) {
    if (segmentSize <= 0) return;

    int segmentEnd = segmentVirtualAddr + segmentSize;
    int pageEnd = pageBase + PageSize;
    int overlapStart =
        (pageBase > segmentVirtualAddr) ? pageBase : segmentVirtualAddr;
    int overlapEnd = (pageEnd < segmentEnd) ? pageEnd : segmentEnd;

    if (overlapStart >= overlapEnd) return;

    int bytesToRead = overlapEnd - overlapStart;
    int pageOffset = overlapStart - pageBase;
    int fileOffset = segmentFileAddr + (overlapStart - segmentVirtualAddr);

    file->ReadAt(frameBase + pageOffset, bytesToRead, fileOffset);
}

void AddrSpace::LoadPage(int vaddr) {
    int vpn = vaddr / PageSize;
    ASSERT(vpn >= 0 && (unsigned int)vpn < numPages);

    if (pageTable[vpn].valid) return;

    int physicalPage = kernel->gPhysPageBitMap->FindAndSet();
    ASSERT(physicalPage >= 0);

    pageTable[vpn].physicalPage = physicalPage;
    pageTable[vpn].valid = TRUE;
    pageTable[vpn].use = FALSE;
    pageTable[vpn].dirty = FALSE;

    char *frameBase = &kernel->machine->mainMemory[physicalPage * PageSize];
    bzero(frameBase, PageSize);

    int pageBase = vpn * PageSize;
    LoadSegmentSlice(executable, noffHeader.code.virtualAddr, noffHeader.code.size,
                     noffHeader.code.inFileAddr, pageBase, frameBase);
    LoadSegmentSlice(executable, noffHeader.initData.virtualAddr,
                     noffHeader.initData.size, noffHeader.initData.inFileAddr,
                     pageBase, frameBase);
}

void AddrSpace::Execute() {
    kernel->currentThread->space = this;

    this->InitRegisters();
    this->RestoreState();

    kernel->machine->Run();

    ASSERTNOTREACHED();
}

void AddrSpace::InitRegisters() {
    Machine *machine = kernel->machine;
    int i;

    for (i = 0; i < NumTotalRegs; i++) machine->WriteRegister(i, 0);

    machine->WriteRegister(PCReg, 0);
    machine->WriteRegister(NextPCReg, 4);
    machine->WriteRegister(StackReg, numPages * PageSize - 16);
    DEBUG(dbgAddr, "Initializing stack pointer: " << numPages * PageSize - 16);
}

void AddrSpace::SaveState() {}

void AddrSpace::RestoreState() {
    kernel->machine->pageTable = pageTable;
    kernel->machine->pageTableSize = numPages;
}

ExceptionType AddrSpace::Translate(unsigned int vaddr, unsigned int *paddr,
                                   int isReadWrite) {
    TranslationEntry *pte;
    int pfn;
    unsigned int vpn = vaddr / PageSize;
    unsigned int offset = vaddr % PageSize;

    if (vpn >= numPages) {
        return AddressErrorException;
    }

    pte = &pageTable[vpn];

    if (isReadWrite && pte->readOnly) {
        return ReadOnlyException;
    }

    pfn = pte->physicalPage;

    if (pfn >= NumPhysPages) {
        DEBUG(dbgAddr, "Illegal physical page " << pfn);
        return BusErrorException;
    }

    pte->use = TRUE;

    if (isReadWrite) pte->dirty = TRUE;

    *paddr = pfn * PageSize + offset;

    ASSERT((*paddr < MemorySize));

    return NoException;
}
