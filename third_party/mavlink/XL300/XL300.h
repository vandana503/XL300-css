/** @file
 *  @brief MAVLink comm protocol generated from XL300.xml
 *  @see http://mavlink.org
 */
#pragma once
#ifndef MAVLINK_XL300_H
#define MAVLINK_XL300_H

#ifndef MAVLINK_H
    #error Wrong include order: MAVLINK_XL300.H MUST NOT BE DIRECTLY USED. Include mavlink.h from the same directory instead or set ALL AND EVERY defines from MAVLINK.H manually accordingly, including the #define MAVLINK_H call.
#endif

#define MAVLINK_XL300_XML_HASH -3515200721852993374

#ifdef __cplusplus
extern "C" {
#endif

// MESSAGE LENGTHS AND CRCS

#ifndef MAVLINK_MESSAGE_LENGTHS
#define MAVLINK_MESSAGE_LENGTHS {}
#endif

#ifndef MAVLINK_MESSAGE_CRCS
#define MAVLINK_MESSAGE_CRCS {{0, 50, 9, 9, 0, 0, 0}, {300, 217, 22, 22, 0, 0, 0}, {50151, 218, 186, 186, 0, 0, 0}, {50152, 172, 12, 12, 0, 0, 0}, {50153, 165, 14, 14, 0, 0, 0}, {50154, 246, 9, 9, 0, 0, 0}}
#endif

#include "../protocol.h"

#define MAVLINK_ENABLED_XL300

// ENUM DEFINITIONS


/** @brief  */
#ifndef HAVE_ENUM_AUTONOMY_STATUS
#define HAVE_ENUM_AUTONOMY_STATUS
typedef enum AUTONOMY_STATUS
{
   AUTONOMY_STATUS_UNKNOWN=0, /*  | */
   AUTONOMY_STATUS_MANUAL=1, /*  | */
   AUTONOMY_STATUS_AUTONOMOUS=2, /*  | */
   AUTONOMY_STATUS_STANDBY=3, /*  | */
   AUTONOMY_STATUS_ENUM_END=4, /*  | */
} AUTONOMY_STATUS;
#endif

/** @brief  */
#ifndef HAVE_ENUM_CHARGING_STATE
#define HAVE_ENUM_CHARGING_STATE
typedef enum CHARGING_STATE
{
   CHARGING_STATE_UNKNOWN=0, /*  | */
   CHARGING_STATE_DISCHARGING=1, /*  | */
   CHARGING_STATE_CHARGING=2, /*  | */
   CHARGING_STATE_IDLE=3, /*  | */
   CHARGING_STATE_ENUM_END=4, /*  | */
} CHARGING_STATE;
#endif

/** @brief  */
#ifndef HAVE_ENUM_HEALTH_STATUS
#define HAVE_ENUM_HEALTH_STATUS
typedef enum HEALTH_STATUS
{
   HEALTH_STATUS_UNKNOWN=0, /*  | */
   HEALTH_STATUS_NOMINAL=1, /*  | */
   HEALTH_STATUS_DEGRADED=2, /*  | */
   HEALTH_STATUS_FAULT=3, /*  | */
   HEALTH_STATUS_ENUM_END=4, /*  | */
} HEALTH_STATUS;
#endif

/** @brief  */
#ifndef HAVE_ENUM_COMPONENT_HEALTH
#define HAVE_ENUM_COMPONENT_HEALTH
typedef enum COMPONENT_HEALTH
{
   COMPONENT_HEALTH_UNKNOWN=0, /*  | */
   COMPONENT_HEALTH_OK=1, /*  | */
   COMPONENT_HEALTH_DEGRADED=2, /*  | */
   COMPONENT_HEALTH_FAULT=3, /*  | */
   COMPONENT_HEALTH_OFFLINE=4, /*  | */
   COMPONENT_HEALTH_STANDBY=5, /*  | */
   COMPONENT_HEALTH_ENUM_END=6, /*  | */
} COMPONENT_HEALTH;
#endif

// MAVLINK VERSION

#ifndef MAVLINK_VERSION
#define MAVLINK_VERSION 3
#endif

#if (MAVLINK_VERSION == 0)
#undef MAVLINK_VERSION
#define MAVLINK_VERSION 3
#endif

// MESSAGE DEFINITIONS
#include "./mavlink_msg_overview_data.h"
#include "./mavlink_msg_health_status_data.h"
#include "./mavlink_msg_semi_auto_data.h"
#include "./mavlink_msg_propulsion_status.h"

// base include
#include "../minimal/minimal.h"


#if MAVLINK_XL300_XML_HASH == MAVLINK_PRIMARY_XML_HASH
# define MAVLINK_MESSAGE_INFO {MAVLINK_MESSAGE_INFO_HEARTBEAT, MAVLINK_MESSAGE_INFO_PROTOCOL_VERSION, MAVLINK_MESSAGE_INFO_OVERVIEW_DATA, MAVLINK_MESSAGE_INFO_HEALTH_STATUS_DATA, MAVLINK_MESSAGE_INFO_SEMI_AUTO_DATA, MAVLINK_MESSAGE_INFO_PROPULSION_STATUS}
# define MAVLINK_MESSAGE_NAMES {{ "HEALTH_STATUS_DATA", 50152 }, { "HEARTBEAT", 0 }, { "OVERVIEW_DATA", 50151 }, { "PROPULSION_STATUS", 50154 }, { "PROTOCOL_VERSION", 300 }, { "SEMI_AUTO_DATA", 50153 }}
# if MAVLINK_COMMAND_24BIT
#  include "../mavlink_get_info.h"
# endif
#endif

#ifdef __cplusplus
}
#endif // __cplusplus
#endif // MAVLINK_XL300_H
