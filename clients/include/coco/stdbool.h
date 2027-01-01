#ifndef _STDBOOL_H
#define _STDBOOL_H

#define true 1
#define false 0

#ifndef bool // fujinet-int.h may have defined it already
typedef unsigned char bool;
#endif

#endif