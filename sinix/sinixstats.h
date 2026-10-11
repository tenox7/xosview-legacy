/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

#ifndef _SINIXSTATS_H_
#define _SINIXSTATS_H_

/*
 *  The meters read every statistic through this interface, implemented in
 *  sinix/sinixstats.c on top of statis(2) and swapctl(2).  None of them
 *  need privileges.
 *
 *  Every call returns 0 when its statistic can not be obtained.  Meters
 *  disable themselves in that case rather than fail to start.
 *
 *  Counters that accumulate are returned as doubles holding a byte, page,
 *  tick or interrupt count since boot; callers difference successive
 *  samples themselves.
 */

/*  Load averages over the last 1, 5 and 15 minutes, in processes.  */
int sinixstats_load(double avg[3]);

/*  Cumulative cpu ticks: user, system, wait, idle.  cpu numbers one
 *  processor from 0, or is -1 to total every one of them.  */
int sinixstats_cpu(int cpu, double ticks[4]);

/*  Real memory in bytes.  */
int sinixstats_memory(double *totalp, double *freep);

/*  Swap in bytes, totalled over every swap area.  */
int sinixstats_swap(double *totalp, double *freep);

/*  Cumulative pages paged in and out.  */
int sinixstats_paging(double *inp, double *outp);

/*  Cumulative bytes transferred over every disk, reads and writes
 *  together.  */
int sinixstats_disk(double *bytesp);

/*  Cumulative bytes received and sent.  iface names a single interface to
 *  report on, or is null to total every interface; when ignore is set the
 *  named interface is the only one left out.  */
int sinixstats_net(const char *iface, int ignore, double *inp, double *outp);

/*  Cumulative device interrupts.  */
int sinixstats_intr(double *countp);

/*  Processors, at least 1.  */
int sinixstats_cpus(void);

#endif
