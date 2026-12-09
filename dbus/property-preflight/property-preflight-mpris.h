/*
 * property-preflight-mpris.h
 *
 * Property-preflight declarations for the two MPRIS D-Bus interfaces:
 *
 *   - org.mpris.MediaPlayer2         (mostly read-only)
 *   - org.mpris.MediaPlayer2.Player  (remote-player state)
 *
 * See property-preflight.h for the generic machinery this builds on,
 * and property-preflight-shairportsync.h for the separate "native"
 * shairport-sync interfaces.
 *
 */

#ifndef __PROPERTY_PREFLIGHT_MPRIS_H__
#define __PROPERTY_PREFLIGHT_MPRIS_H__

#include "config.h"
#include "property-preflight.h"

double mpris_volume_to_airplay_volume(double sp);

G_BEGIN_DECLS

#ifdef CONFIG_MPRIS_INTERFACE
#include "mpris-interface.h"

/* org.mpris.MediaPlayer2 */
PROPERTY_PREFLIGHT_DECLARE_SKELETON(PropertyPreflightMprisMediaPlayer2Skeleton,
                                    property_preflight_mpris_media_player2_skeleton, MediaPlayer2)

/* org.mpris.MediaPlayer2.Player */
PROPERTY_PREFLIGHT_DECLARE_SKELETON(PropertyPreflightMprisMediaPlayer2PlayerSkeleton,
                                    property_preflight_mpris_media_player2_player_skeleton,
                                    MediaPlayer2Player)
#endif

G_END_DECLS

#endif /* __PROPERTY_PREFLIGHT_MPRIS_H__ */
