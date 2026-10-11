/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

/*  SINIX and Reliant UNIX answer all of these through statis(2), the
 *  interface sar(1), netstat(1) and uptime(1) read, except swap, which
 *  comes from swapctl(2).  The kernel is LP64 while gcc builds o32
 *  programs, so a facility holding kernel longs arrives as pairs of big
 *  endian words.  sysinfo and vminfo arrive in the 32 bit layout of the
 *  headers, one record per processor.  */

#include "sinixstats.h"

#include <sys/types.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/statis.h>
#include <sys/sysinfo.h>
#include <sys/io_stat.h>
#include <sys/swap.h>
#include <net/if.h>
#include <net/netstatis.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/*  avenrun is fixed point; this is the scale /usr/ucb/uptime divides by.  */
#define LOAD_SCALE 200.0

/*  "vm total" is struct vmtotal with LP64 longs; t_free, the free page
 *  count averaged over a minute, is the low word of the last of them.  */
#define VMTOTAL_WORDS 24

#define MAX_CPUS 64
#define MAX_DISKS 64
#define MAX_FACILITIES 4096

static const char DISK_PREFIX[] = "iostat_gen ";

/*  Records of the per processor facilities, recsz bytes apart.  */
static double recbuf[MAX_CPUS * 64];
static int recsz;

#define RECORD(type, i) ((const type *)((const char *)recbuf + (i) * recsz))

static char disks[MAX_DISKS][STATIS_FACLEN];
static int ndisks = -1;

static double pagesize(void) {
  static long size = 0;

  if (size <= 0)
    size = sysconf(_SC_PAGESIZE);
  return (double)size;
}

/*  Read count kernel longs out of fac.  */
static int klongs(const char *fac, double *v, int count) {
  unsigned int w[16];
  int i;

  if (statis(fac, STATIS_GET, w, count * 8) < count * 8)
    return 0;

  for (i = 0; i < count; i++)
    v[i] = w[2 * i] * 4294967296.0 + w[2 * i + 1];

  return 1;
}

/*  Fetch a facility the kernel keeps once per processor into recbuf.  size
 *  is the structure the caller reads out of each record.  Returns the number
 *  of records, 0 on failure.  */
static int percpu(const char *fac, size_t size) {
  int n = sinixstats_cpus();

  if (statis(fac, STATIS_SIZ, &recsz, sizeof recsz) < 0
      || recsz < (int)size || n * recsz > (int)sizeof recbuf)
    return 0;

  return statis(fac, STATIS_GET, recbuf, n * recsz) < 0 ? 0 : n;
}

/*  Every disk registers an iostat_gen facility named after its device.  The
 *  table of contents hands back one facility at a time, the one after the
 *  name it is given.  */
static void finddisks(void) {
  char prev[STATIS_FACLEN], fac[STATIS_FACLEN];
  int i;

  ndisks = 0;
  prev[0] = '\0';

  for (i = 0; i < MAX_FACILITIES && ndisks < MAX_DISKS; i++) {
    memset(fac, 0, sizeof fac);
    if (statis(prev, STATIS_TAB, fac, sizeof fac) <= 0 || !fac[0]
        || strcmp(fac, prev) == 0)
      break;

    if (strncmp(fac, DISK_PREFIX, sizeof DISK_PREFIX - 1) == 0)
      memcpy(disks[ndisks++], fac, sizeof fac);
    memcpy(prev, fac, sizeof fac);
  }
}

int sinixstats_load(double avg[3]) {
  int i;

  if (!klongs("avenrun", avg, 3))
    return 0;

  for (i = 0; i < 3; i++)
    avg[i] /= LOAD_SCALE;

  return 1;
}

int sinixstats_cpu(int cpu, double ticks[4]) {
  int n = percpu("sysinfo", sizeof(struct sysinfo));
  int i;

  if (n == 0 || cpu >= n)
    return 0;

  ticks[0] = ticks[1] = ticks[2] = ticks[3] = 0;

  for (i = 0; i < n; i++) {
    const struct sysinfo *si = RECORD(struct sysinfo, i);

    if (cpu >= 0 && i != cpu)
      continue;

    /*  sxbrk is time spent waiting for memory, so it counts as wait.  */
    ticks[0] += (unsigned int)si->cpu[CPU_USER];
    ticks[1] += (unsigned int)si->cpu[CPU_KERNEL];
    ticks[2] += (unsigned int)si->cpu[CPU_WAIT]
                + (unsigned int)si->cpu[CPU_SXBRK];
    ticks[3] += (unsigned int)si->cpu[CPU_IDLE];
  }

  return 1;
}

int sinixstats_memory(double *totalp, double *freep) {
  unsigned int vmt[VMTOTAL_WORDS];
  double pages;

  if (!klongs("physmem", &pages, 1)
      || statis("vm total", STATIS_GET, vmt, sizeof vmt) < (int)sizeof vmt)
    return 0;

  *totalp = pages * pagesize();
  *freep = vmt[VMTOTAL_WORDS - 1] * pagesize();

  return 1;
}

int sinixstats_swap(double *totalp, double *freep) {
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

int sinixstats_paging(double *inp, double *outp) {
  int n = percpu("vminfo", sizeof(struct vminfo));
  int i;

  *inp = *outp = 0;

  for (i = 0; i < n; i++) {
    *inp += RECORD(struct vminfo, i)->v_pgpgin;
    *outp += RECORD(struct vminfo, i)->v_pgpgout;
  }

  return n > 0;
}

int sinixstats_disk(double *bytesp) {
  struct iostat_gen gen;
  int i;

  if (ndisks < 0)
    finddisks();

  *bytesp = 0;

  /*  These counters are 32 bit and wrap; the caller notices because the
   *  total it keeps moves backwards.  */
  for (i = 0; i < ndisks; i++)
    if (statis(disks[i], STATIS_GET, &gen, sizeof gen) >= 0)
      *bytesp += gen.io_bytes;

  return ndisks > 0;
}

int sinixstats_net(const char *iface, int ignore, double *inp, double *outp) {
  static struct netstatis_stats tab[NETSTATIS_BS
                                    / sizeof(struct netstatis_stats)];
  const int count = sizeof tab / sizeof tab[0];
  int key = 0;
  int i;

  *inp = *outp = 0;

  /*  The table ends at a record of type NETSTATIS_LAST, which carries the
   *  key to fetch the rest with in its upper bits when it did not fit.  */
  do {
    memset(tab, 0, sizeof tab);
    if (statis("netstats", STATIS_GET | (key << 8), tab, sizeof tab) < 0)
      return 0;

    key = 0;
    for (i = 0; i < count; i++) {
      if (VALID_STSCMD(tab[i].type) == NETSTATIS_LAST) {
        key = tab[i].type >> 8;
        break;
      }

      if (iface && (strncmp(iface, tab[i].ifs_name, IFNAMSIZ) == 0) == ignore)
        continue;

      /*  32 bit, and they wrap like the disk counters.  */
      *inp += tab[i].ifs_ibytes;
      *outp += tab[i].ifs_obytes;
    }
  } while (key);

  return 1;
}

int sinixstats_intr(double *countp) {
  int n = percpu("sysinfo", sizeof(struct sysinfo));
  int i;

  *countp = 0;

  for (i = 0; i < n; i++)
    *countp += RECORD(struct sysinfo, i)->devint;

  return n > 0;
}

int sinixstats_cpus(void) {
  static int ncpu = 0;

  if (ncpu < 1
      && (statis("ncpu", STATIS_GET, &ncpu, sizeof ncpu) < 0 || ncpu < 1))
    ncpu = 1;

  return ncpu;
}
