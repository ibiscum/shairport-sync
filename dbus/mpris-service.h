
#ifndef MPRIS_SERVICE_H
#define MPRIS_SERVICE_H

#include "config.h"

#ifdef CONFIG_MPRIS_INTERFACE
#include "mpris-interface.h"

extern MediaPlayer2 *mprisPlayerSkeleton;
extern MediaPlayer2Player *mprisPlayerPlayerSkeleton;
#endif

int start_mpris_service();
void stop_mpris_service();

#endif /* #ifndef MPRIS_SERVICE_H */
