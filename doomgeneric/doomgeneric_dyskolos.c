#include "doomkeys.h"

#include "doomgeneric.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>

#include <libc.h>

#define KEYQUEUE_SIZE 16

static unsigned short s_KeyQueue[KEYQUEUE_SIZE];
static unsigned int s_KeyQueueWriteIndex = 0;
static unsigned int s_KeyQueueReadIndex = 0;

static unsigned char convertToDoomKey(unsigned int key)
{
  unsigned int scancode = (key >= 128) ? key - 128 : key;
  switch (scancode) {
  case 0x48: return KEY_UPARROW;
  case 0x50: return KEY_DOWNARROW;
  case 0x4b: return KEY_LEFTARROW;
  case 0x4d: return KEY_RIGHTARROW;
  case 57:   return KEY_FIRE;
  case 1:    return KEY_ESCAPE;
  case 28:   return KEY_ENTER;
  case 44:   return KEY_USE;
  case 0x38: return KEY_RALT;
  }
  return 0;
}

static void addKeyToQueue(int pressed, unsigned int keyCode)
{

}

uint32_t* buffers[2];
uint8_t current_buffer_index = 0;
uint64_t ms_at_init;
FILE* keyboard_file;

void DG_Init()
{
  gui_window_create(DOOMGENERIC_RESX, DOOMGENERIC_RESY);
  buffers[0] = malloc(DOOMGENERIC_RESX * DOOMGENERIC_RESY * 4);
  buffers[1] = malloc(DOOMGENERIC_RESX * DOOMGENERIC_RESY * 4);
  ms_at_init = get_nanos_since_boot() / 1000000;
  keyboard_file = fopen("/dev/keyboard", "r");
}


void DG_DrawFrame()
{
  uint32_t* current_buffer = buffers[1 - current_buffer_index];
  memcpy(current_buffer, DG_ScreenBuffer, DOOMGENERIC_RESX * DOOMGENERIC_RESY * 4);
  gui_surface_commit(current_buffer);

  unsigned char scancode;
  while (fread(&scancode, 1, 1, keyboard_file)) {
    if (scancode != 224) {
      s_KeyQueue[s_KeyQueueWriteIndex] = scancode;
      s_KeyQueueWriteIndex++;
      s_KeyQueueWriteIndex %= KEYQUEUE_SIZE;
    }
  }
}

void DG_SleepMs(uint32_t ms)
{
  sleep_ms(ms);
}

uint32_t DG_GetTicksMs()
{
  return (get_nanos_since_boot() / 1000000) - ms_at_init;
}

int DG_GetKey(int* pressed, unsigned char* doomKey)
{
  if (s_KeyQueueReadIndex == s_KeyQueueWriteIndex) {
    return 0;
  } else {
    unsigned char scancode = s_KeyQueue[s_KeyQueueReadIndex];
    s_KeyQueueReadIndex++;
    s_KeyQueueReadIndex %= KEYQUEUE_SIZE;

    *pressed = (scancode >= 128) ? 0 : 1;
    *doomKey = convertToDoomKey(scancode);

    return 1;
  }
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
