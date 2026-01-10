#include "doomkeys.h"

#include "doomgeneric.h"

#include <ctype.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/socket.h>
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

int interface_socket = -1;
uint32_t* buffer = NULL;
uint64_t buffer_size = DOOMGENERIC_RESX * DOOMGENERIC_RESY * 4;

uint64_t ms_at_init;

typedef struct {
  uint64_t type;
  uint64_t size_bytes;
} message_t;

void DG_Init()
{
  interface_socket = socket();
  connect(interface_socket, "/interface/listener");
  ms_at_init = get_nanos_since_boot() / 1000000;
}

void enqueue_scancode(uint8_t scancode) {
  s_KeyQueue[s_KeyQueueWriteIndex] = scancode;
  s_KeyQueueWriteIndex++;
  s_KeyQueueWriteIndex %= KEYQUEUE_SIZE;
}

void handle_events() {
  message_t message;
  int bytes_read;
  while (bytes_read = read(interface_socket, &message, sizeof(message_t)) > 0) {
    if (message.type == 1919) {
      uint8_t key_buffer[32];
      read(interface_socket, key_buffer, message.size_bytes);
      for (int i = 0; i < message.size_bytes; i++) {
	enqueue_scancode(key_buffer[i]);
      }
    } else if (message.type == 2929) {
      char buffer_path[64];
      uint64_t bytes_read = read(interface_socket, buffer_path, message.size_bytes);
      int buffer_fd = open(buffer_path, "r");
      buffer = (uint32_t*)mmap(buffer_size, buffer_fd);
    }
  }
}

void DG_DrawFrame()
{
  if (buffer) {
    memcpy(buffer, DG_ScreenBuffer, buffer_size);
    uint64_t message = 100;
    write(interface_socket, &message, sizeof(message));
  }
  
  handle_events();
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
