/* Shared includes/macros for the barrier implementations of exercise 1.5 */
#ifndef BARRIER_COMMON_H
#define BARRIER_COMMON_H
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <stdalign.h>

#define MAXT 1024

#if defined(__x86_64__) || defined(__i386__)
#define cpu_relax() __builtin_ia32_pause()
#else
#define cpu_relax() ((void)0)
#endif
#endif
