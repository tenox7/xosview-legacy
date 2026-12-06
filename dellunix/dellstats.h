/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

#ifndef _DELLSTATS_H_
#define _DELLSTATS_H_

/*
 *  The meters read every statistic through this interface, implemented in
 *  dellunix/dellstats.c on top of /dev/kmem and swapctl(2).  /dev/kmem is
 *  mode 440, group sys, so xosview runs as root or setgid sys; without it
 *  only the swap meter works.
 *
 *  Every call returns 0 when its statistic can not be obtained.  Meters
 *  disable themselves in that case rather than fail to start.
 */

/*  Load averages over the last 1, 5 and 15 minutes, in processes.  */
int dellstats_load(double avg[3]);

/*  Cumulative cpu ticks: user, system, io wait, idle.  */
int dellstats_cpu(double ticks[4]);

/*  Real memory in bytes.  */
int dellstats_memory(double *totalp, double *freep);

/*  Swap in bytes, totalled over every swap area.  */
int dellstats_swap(double *totalp, double *freep);

/*  Cumulative pages paged in and out.  */
int dellstats_paging(double *inp, double *outp);

/*  Processors online: always 1.  */
int dellstats_cpus(void);

#endif
