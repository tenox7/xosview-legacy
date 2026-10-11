/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

#include "MeterMaker.h"
#include "xosview.h"

#include "cpumeter.h"
#include "diskmeter.h"
#include "intratemeter.h"
#include "loadmeter.h"
#include "memmeter.h"
#include "netmeter.h"
#include "pagemeter.h"
#include "sinixstats.h"
#include "swapmeter.h"

#include <stdlib.h>
#include <string.h>

static void makeCPUMeters(XOSView *xos) {
  const char *format = xosview_getresource(xos, "cpuFormat");
  int ncpu = sinixstats_cpus();
  int single = strncmp(format, "single", 2) == 0;
  int both = strncmp(format, "both", 2) == 0;
  int all = strncmp(format, "all", 2) == 0;
  int i;

  if (strncmp(format, "auto", 2) == 0) {
    single = ncpu == 1 || ncpu > 4;
    all = !single;
  }

  if (single || both)
    xosview_addmeter(xos, cpumeter_new(xos, -1));

  if (all || both)
    for (i = 0; i < ncpu; i++)
      xosview_addmeter(xos, cpumeter_new(xos, i));
}

void makeMeters(XOSView *xos) {
  if (xosview_isresourcetrue(xos, "load"))
    xosview_addmeter(xos, loadmeter_new(xos));

  if (xosview_isresourcetrue(xos, "cpu"))
    makeCPUMeters(xos);

  if (xosview_isresourcetrue(xos, "mem"))
    xosview_addmeter(xos, memmeter_new(xos));

  if (xosview_isresourcetrue(xos, "swap"))
    xosview_addmeter(xos, swapmeter_new(xos));

  if (xosview_isresourcetrue(xos, "page"))
    xosview_addmeter(xos,
                     pagemeter_new(xos,
                                   atof(xosview_getresource(xos,
                                        "pageBandwidth"))));

  if (xosview_isresourcetrue(xos, "disk"))
    xosview_addmeter(xos,
                     diskmeter_new(xos,
                                   atof(xosview_getresource(xos,
                                        "diskBandwidth"))));

  if (xosview_isresourcetrue(xos, "net"))
    xosview_addmeter(xos,
                     netmeter_new(xos,
                                  atof(xosview_getresource(xos,
                                       "netBandwidth"))));

  if (xosview_isresourcetrue(xos, "irqrate"))
    xosview_addmeter(xos, irqratemeter_new(xos));
}
