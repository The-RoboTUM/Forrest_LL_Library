#ifndef __UTYPES_H__
#define __UTYPES_H__

#include "cc.h"

/* Object dictionary storage */

typedef struct
{
   /* Identity */

   uint32_t serial;

   /* Inputs */

   struct
   {
      float linear_acc_x;
      float linear_acc_y;
      float linear_acc_z;
      float ang_vel_x;
      float ang_vel_y;
      float ang_vel_z;
   } motionstate;

   /* Outputs */

   uint32_t ledperiod;

} _Objects;

extern _Objects Obj;

#endif /* __UTYPES_H__ */
