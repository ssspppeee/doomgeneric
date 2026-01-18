#include "doomkeys.h"

#include "doomgeneric.h"

#include <ctype.h>
#include <fcntl.h>
#include <interface.h>
#include <stdbool.h>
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

typedef struct {
  uint64_t width;
  uint64_t height;
  int socket;
  int buffer_fd;
  uint32_t* buffer;
  bool created;
  bool dirty;
} window_t;

typedef struct {
  uint16_t x;
  uint16_t y;
  uint16_t width;
  uint16_t height;
} position_t;

window_t* window = NULL;
// uint64_t buffer_size = DOOMGENERIC_RESX * DOOMGENERIC_RESY * 4;

uint64_t ms_at_init;

void send_commit_message(window_t* window) {
  message_t message;
  message.type = INTERFACE_MESSAGE_COMMIT_BUFFER;
  message.size_bytes = 0;
  write(window->socket, &message, sizeof(message));
  window->dirty = false;
}

void send_create_buffer_message(window_t* window) {
  message_t message;
  message.type = INTERFACE_MESSAGE_CREATE_BUFFER;
  message.size_bytes = 0;
  write(window->socket, &message, sizeof(message));
  int fds_written = send_file_descriptors(window->socket, &window->buffer_fd, 1);
}

window_t* create_window() {
  window_t* window = malloc(sizeof(*window));
  window->width = 0;
  window->height = 0;
  window->socket = socket();
  window->buffer_fd = 0x100000;
  window->buffer = NULL;
  window->created = false;
  window->dirty = false;

  // printf("client: connecting...\n");
  connect(window->socket, "/interface/listener");
  // printf("client: connection established\n");
  return window;
}

void DG_Init()
{
  window = create_window();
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
  while (bytes_read = read(window->socket, &message, sizeof(message_t)) > 0) {
    if (message.type == INTERFACE_MESSAGE_KEYBOARD_EVENTS) {
      uint8_t key_buffer[32];
      read(window->socket, key_buffer, message.size_bytes);
      for (int i = 0; i < message.size_bytes; i++) {
	enqueue_scancode(key_buffer[i]);
      }
    } else if (message.type == INTERFACE_MESSAGE_RESIZE) {
      // printf("client: resize\n");
      position_t position;
      uint64_t bytes_read = read(window->socket, &position, message.size_bytes);
      uint16_t width = position.width;
      uint16_t height = position.height;
      uint64_t buffer_size = width * height * sizeof(uint32_t);
      int old_buffer_fd = window->buffer_fd;
      uint32_t* old_buffer = window->buffer;
      window->buffer_fd = create_shared_memory_fd(buffer_size);
      window->buffer = (uint32_t*)mmap(buffer_size, window->buffer_fd);
      window->width = width;
      window->height = height;
      // printf("client: draw %ux%u\n", width, height);
      // draw(window);
      memset(window->buffer, 0xFF00FF00, buffer_size);
      send_create_buffer_message(window);
      send_commit_message(window);
      if (window->created) {
	uint64_t old_size = window->width * window->height * sizeof(uint32_t);
	// munmap(old_buffer, old_size);
	// printf("client: close %u\n", old_buffer_fd);
	close(old_buffer_fd);
      }
      window->created = true;
      window->dirty = true;
    }
  }
}

void DG_DrawFrame()
{
  if (window->buffer) {
    memcpy(window->buffer, DG_ScreenBuffer, window->height * window->width * sizeof(uint32_t));
    message_t message;
    message.type = INTERFACE_MESSAGE_COMMIT_BUFFER;
    message.size_bytes = 0;
    write(window->socket, &message, sizeof(message));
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
