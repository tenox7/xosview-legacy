/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

/*  Dell UNIX System V Release 4.0 has no kstat, statis or MAS: sar(1) and
 *  uptime(1) read their figures out of kernel memory, at the addresses of
 *  the kernel symbols in /stand/unix, and so does this.  Swap comes from
 *  swapctl(2).  */

#include "dellstats.h"

#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysinfo.h>
#include <sys/swap.h>
#include <fcntl.h>
#include <nlist.h>
#include <stdlib.h>
#include <unistd.h>

#define KERNEL "/stand/unix"
#define KMEM "/dev/kmem"

/*  avenrun has 8 fraction bits: uptime prints 80 as 0.31.  */
#define LOAD_SCALE 256.0

#define K_SYSINFO 0
#define K_VMINFO 1
#define K_AVENRUN 2
#define K_FREEMEM 3
#define K_PHYSMEM 4

static struct nlist knl[] = {
  { "sysinfo" },
  { "vminfo" },
  { "avenrun" },
  { "freemem" },
  { "physmem" },
  { 0 }
};

static int kmemfd = -1;
static int kmemtried = 0;

static double pagesize(void) {
  static long size = 0;

  if (size <= 0)
    size = sysconf(_SC_PAGESIZE);
  return (double)size;
}

static int kread(int sym, void *buf, int len) {
  if (!kmemtried) {
    kmemtried = 1;
    if (nlist(KERNEL, knl) == 0)
      kmemfd = open(KMEM, O_RDONLY);
  }

  if (kmemfd < 0 || knl[sym].n_value == 0)
    return 0;

  /*  Kernel addresses are above 2 GB, so the offset is negative: /dev/kmem
   *  takes it.  */
  if (lseek(kmemfd, (off_t)knl[sym].n_value, SEEK_SET) == (off_t)-1)
    return 0;

  return read(kmemfd, buf, len) == len;
}

int dellstats_load(double avg[3]) {
  long av[3];
  int i;

  if (!kread(K_AVENRUN, av, sizeof av))
    return 0;

  for (i = 0; i < 3; i++)
    avg[i] = av[i] / LOAD_SCALE;

  return 1;
}

int dellstats_cpu(double ticks[4]) {
  struct sysinfo si;

  if (!kread(K_SYSINFO, &si, sizeof si))
    return 0;

  /*  sxbrk is time spent waiting for memory, so it counts as wait.  */
  ticks[0] = (unsigned long)si.cpu[CPU_USER];
  ticks[1] = (unsigned long)si.cpu[CPU_KERNEL];
  ticks[2] = (double)(unsigned long)si.cpu[CPU_WAIT]
             + (unsigned long)si.cpu[CPU_SXBRK];
  ticks[3] = (unsigned long)si.cpu[CPU_IDLE];

  return 1;
}

int dellstats_memory(double *totalp, double *freep) {
  long phys, freemem;

  if (!kread(K_PHYSMEM, &phys, sizeof phys)
      || !kread(K_FREEMEM, &freemem, sizeof freemem)
      || phys <= 0 || freemem < 0 || freemem > phys)
    return 0;

  *totalp = phys * pagesize();
  *freep = freemem * pagesize();

  return 1;
}

int dellstats_swap(double *totalp, double *freep) {
  swaptbl_t *swt;
  char *paths;
  int ok = 0;
  int n, i;

  *totalp = *freep = 0;

  n = swapctl(SC_GETNSWP, 0);
  if (n < 0)
    return 0;
  if (n == 0)
    return 1;

  swt = (swaptbl_t *)malloc(sizeof(int) + n * sizeof(swapent_t));
  /*  swapctl() writes the path of each area back through these pointers, so
   *  every entry has to be given somewhere to put one.  */
  paths = (char *)malloc(n * MAXPATHLEN);

  if (swt && paths) {
    swt->swt_n = n;
    for (i = 0; i < n; i++)
      swt->swt_ent[i].ste_path = paths + i * MAXPATHLEN;

    if (swapctl(SC_LIST, swt) >= 0) {
      for (i = 0; i < swt->swt_n; i++) {
        *totalp += (double)swt->swt_ent[i].ste_pages * pagesize();
        *freep += (double)swt->swt_ent[i].ste_free * pagesize();
      }
      ok = 1;
    }
  }

  free(paths);
  free(swt);

  return ok;
}

int dellstats_paging(double *inp, double *outp) {
  struct vminfo vi;

  if (!kread(K_VMINFO, &vi, sizeof vi))
    return 0;

  *inp = (unsigned long)vi.v_pgpgin;
  *outp = (unsigned long)vi.v_pgpgout;

  return 1;
}

int dellstats_cpus(void) {
  return 1;
}
