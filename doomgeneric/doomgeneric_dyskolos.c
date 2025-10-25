#include "doomkeys.h"

#include "doomgeneric.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>

#define KEYQUEUE_SIZE 16

static unsigned short s_KeyQueue[KEYQUEUE_SIZE];
static unsigned int s_KeyQueueWriteIndex = 0;
static unsigned int s_KeyQueueReadIndex = 0;

static unsigned char convertToDoomKey(unsigned int key)
{

}

static void addKeyToQueue(int pressed, unsigned int keyCode)
{

}

void DG_Init()
{

}


void DG_DrawFrame()
{

}

void DG_SleepMs(uint32_t ms)
{

}

uint32_t DG_GetTicksMs()
{

}

int DG_GetKey(int* pressed, unsigned char* doomKey)
{

}

void DG_SetWindowTitle(const char * title)
{

}

int main(int argc, char **argv)
{
    doomgeneric_Create(argc, argv);

    while(1)
    {
      doomgeneric_Tick(); 
    }

    return 0;
}
