#ifndef PERSEOS_DEBUGGER_H
#define PERSEOS_DEBUGGER_H

#ifndef CHECKPOINT_TIME
#define CHECKPOINT_TIME 3000
#endif

void debug_checkpoint(const char* msg);
void debug_timed_checkpoint(const char* msg);
#if DEBUG_HALT
#define CHECKPOINT(msg) debug_checkpoint(msg)
#define TIMED_CHECKPOINT(msg) debug_timed_checkpoint(msg)
#else
#define CHECKPOINT(msg) ((void)0)
#define TIMED_CHECKPOINT(msg) ((void)0)
#endif
#endif