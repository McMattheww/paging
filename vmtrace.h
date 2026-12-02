#pragma once

enum policy { p_fifo, p_lru, p_clock, p_lfu };

void vmfifo(char *args[], bool quiet, bool verbose, unsigned int max_alloc);
void vmlru(char *args[], bool quiet, bool verbose, unsigned int max_alloc);
void vmclock(char *args[], bool quiet, bool verbose, unsigned int max_alloc);
void vmlfu(char *args[], bool quiet, bool verbose, unsigned int max_alloc);
