
#include "kernel/types.h"
#include "user/user.h"

#define MAX_THREADS 8
#define STACK_SIZE 8192

// Saved registers for a user-level thread.
struct thread_context {
  uint64 ra;
  uint64 sp;
  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

// Possible states for each thread.
enum thread_state {
  UNUSED,
  RUNNABLE,
  RUNNING,
  TERMINATED
};

// Information stored for each thread.
struct thread {
  struct thread_context context;
  char stack[STACK_SIZE] __attribute__((aligned(16)));
  enum thread_state state;
  int id;
  void (*function)(void *);
  void *arg;
};

// All threads belonging to this process.
static struct thread threads[MAX_THREADS];

// Index of the currently running thread.
static int current_thread = 0;
static int initialized = 0;


void
thread_init(void)
{
  // Clear all thread slots.
  memset(threads, 0, sizeof(threads));

  // The main thread occupies slot 0.
  threads[0].id = 0;
  threads[0].state = RUNNING;

  current_thread = 0;
  initialized = 1;
}


int
thread_self(void)
{
  if (!initialized)
    thread_init();

  return threads[current_thread].id;
}


// Assembly function that saves one thread's context
// and restores another thread's context.
extern void thread_switch(struct thread_context *,
                          struct thread_context *);

// First function executed by a newly created thread.
static void
thread_start(void)
{
  struct thread *t = &threads[current_thread];

  t->function(t->arg);

  // Automatically exit when the function returns.
  thread_exit();
}


int
thread_create(void (*fn)(void *), void *arg)
{
  if (!initialized)
    thread_init();

  // Find an available thread slot.
  for (int i = 1; i < MAX_THREADS; i++) {
    if (threads[i].state == UNUSED) {
      struct thread *t = &threads[i];

      // Store the function and its argument.
      t->id = i;
      t->function = fn;
      t->arg = arg;

      // Clear any saved registers from a previous use of this slot.
      memset(&t->context, 0, sizeof(t->context));

      // Prepare the new thread's stack.
      t->context.sp = (uint64)(t->stack + STACK_SIZE);

      // Set its starting point.
      t->context.ra = (uint64)thread_start;

      // Make the thread eligible to run.
      t->state = RUNNABLE;

      return i;
    }
  }

  // No available thread slots.
  return -1;
}



static void
schedule(int requeue_current)
{
  int old = current_thread;
  int next = -1;

  if (requeue_current)
    threads[old].state = RUNNABLE;

  for (int i = 1; i < MAX_THREADS; i++) {
    int candidate = (old + i) % MAX_THREADS;

    if (threads[candidate].state == RUNNABLE) {
      next = candidate;
      break;
    }
  }

  if (next == -1) {
    if (requeue_current)
      threads[old].state = RUNNING;
    return;
  }

  threads[next].state = RUNNING;
  current_thread = next;

  thread_switch(&threads[old].context,
                &threads[next].context);
}

void
thread_yield(void)
{
  if (!initialized)
    thread_init();

  schedule(1);
}



void
thread_exit(void)
{
  if (!initialized)
    thread_init();

  // Exiting the main thread ends the process.
  if (current_thread == 0)
    exit(0);

  // Mark this thread as terminated.
  threads[current_thread].state = TERMINATED;

  // Switch to another runnable thread.
  schedule(0);

  // If no runnable thread exists, end the process.
  exit(0);
}



int
thread_join(int tid)
{
  if (!initialized)
    thread_init();

  // Thread 0 cannot be joined, and a thread
  // cannot join itself.
  if (tid <= 0 || tid >= MAX_THREADS ||
      tid == current_thread)
    return -1;

  // The requested thread must exist.
  if (threads[tid].state == UNUSED)
    return -1;

  // Wait until the target thread exits.
  while (threads[tid].state != TERMINATED) {
    thread_yield();

    // Check that the target still exists.
    if (threads[tid].state == UNUSED)
      return -1;
  }

  // Reclaim the terminated thread's slot.
  threads[tid].state = UNUSED;

  return 0;
}


void
mutex_lock(struct mutex *m)
{
  while (__sync_lock_test_and_set(&m->locked, 1) != 0) {
    thread_yield();
  }
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}
