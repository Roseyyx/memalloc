#include <stddef.h>
#include <pthread.h>
#include <sys/mman.h>
#include <string.h>

typedef char ALIGN[16];

union header {
  struct {
    size_t size;
    unsigned is_free;
    union header *next;
  } s;
  ALIGN stub;
};

typedef union header header_t;

header_t *head, *tail;
pthread_mutex_t global_malloc_lock;

header_t *get_free_block(size_t size) {
  header_t *curr = head;
  while (curr) {
    if (curr->s.is_free && curr->s.size >= size)
        return curr;

    curr = curr->s.next;
  }
  return NULL;
}

void *malloc(size_t size) {
  size_t total_size;
  void *block;
  header_t *header;

  if (!size)
      return NULL;
  
  pthread_mutex_lock(&global_malloc_lock);
  header = get_free_block(size);
  
  if (header) {
    header->s.is_free = 0;
    pthread_mutex_unlock(&global_malloc_lock);
    return (void*)(header + 1);
  }

  total_size = sizeof(header_t) + size;
  block = mmap(NULL, total_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  
  if (block == (void*) -1) {
    pthread_mutex_unlock(&global_malloc_lock);
    return NULL;
  }

  header = block;
  header->s.size = size;
  header->s.is_free = 0;
  header->s.next = NULL;

  if (!head)
      head = header;
  if (tail)
    tail->s.next = header;

  tail = header;
  pthread_mutex_unlock(&global_malloc_lock);
  return (void*)(header + 1);
}

void free(void *block) {
  header_t *header;

  if (!block)
    return;

  pthread_mutex_lock(&global_malloc_lock);

  header = (header_t*)block - 1;

  if (header->s.next == NULL) {
    if (munmap(header, sizeof(header_t) + header->s.size) == -1) 
      return;

    if (head == header) {
      head = NULL;
    } else {
      header_t *tmp = head;

      while (tmp) {
        if (tmp->s.next == header) {
          tmp->s.next = NULL;
          break;
        }

        tmp = tmp->s.next;
      }
    }
  } else {
    header->s.is_free = 1;
  }

  pthread_mutex_unlock(&global_malloc_lock);
}

void *calloc(size_t num, size_t nsize) {
  size_t size;
  void *block;

  if (!num || !nsize)
    return NULL;

  size = num * nsize;

  // Check mul overflow
  
  if (nsize != size / num) 
    return NULL;

  block = malloc(size);
  
  if (!block)
    return NULL;

  memset(block, 0, size);

  return block;
}

void *realloc(void *block, size_t size) {
  header_t *header;
  void *ret;

  if (!block || !size) 
    return malloc(size);

  header = (header_t*)block - 1;

  if (header->s.size >= size)
    return block;

  ret = malloc(size);

  if (ret) {
    memcpy(ret, block, header->s.size);
    free(block);
  }

  return ret;
}

