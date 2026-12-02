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
#define MAVLINK_MESSAGE_CRCS {{0, 50, 9, 9, 0, 0, 0}, {29, 115, 14, 16, 0, 0, 0}, {76, 152, 33, 33, 3, 30, 31}, {77, 143, 3, 10, 3, 8, 9}, {110, 84, 254, 254, 3, 1, 2}, {137, 195, 14, 16, 0, 0, 0}, {181, 157, 30, 30, 0, 0, 0}, {50151, 218, 186, 186, 0, 0, 0}, {50152, 172, 12, 12, 0, 0, 0}, {50153, 165, 14, 14, 0, 0, 0}, {50154, 246, 9, 9, 0, 0, 0}, {50155, 28, 24, 24, 0, 0, 0}, {50156, 98, 10, 10, 0, 0, 0}}
#endif

#include "../protocol.h"

#define MAVLINK_ENABLED_XL300

// ENUM DEFINITIONS


/** @brief  */
#ifndef HAVE_ENUM_MAV_XL_MODE
#define HAVE_ENUM_MAV_XL_MODE
typedef enum MAV_XL_MODE
{
   MAV_STANDBY_MODE=0, /*  | */
   MAV_AUTO_MODE=1, /*  | */
   MAV_SEMIAUTO_MODE=2, /*  | */
   MAV_MANUAL_MODE=3, /*  | */
   MAV_XL_MODE_ENUM_END=4, /*  | */
} MAV_XL_MODE;
#endif

/** @brief  */
#ifndef HAVE_ENUM_COMMAND_FROM_ROC
#define HAVE_ENUM_COMMAND_FROM_ROC
typedef enum COMMAND_FROM_ROC
{
   SET_DO_MBT_OPERATION=0, /*  | */
   SET_DO_VBT_OPERATION=2, /*  | */
   COMMAND_FROM_ROC_ENUM_END=3, /*  | */
} COMMAND_FROM_ROC;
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

/** @brief  */
#ifndef HAVE_ENUM_MBT_OPERATION_SEQUENCE
#define HAVE_ENUM_MBT_OPERATION_SEQUENCE
typedef enum MBT_OPERATION_SEQUENCE
{
   MBT_OPERATION_SEQUENCE1=0, /*  | */
   MBT_OPERATION_SEQUENCE2=1, /*  | */
   MBT_OPERATION_SEQUENCE3=2, /*  | */
   MBT_OPERATION_SEQUENCE4=3, /*  | */
   MBT_OPERATION_MANUAL=4, /*  | */
   MBT_OPERATION_PAIR=5, /*  | */
   MBT_OPERATION_SEQUENCE_ENUM_END=6, /*  | */
} MBT_OPERATION_SEQUENCE;
#endif

/** @brief  */
#ifndef HAVE_ENUM_MBT_PAIR
#define HAVE_ENUM_MBT_PAIR
typedef enum MBT_PAIR
{
   MBT_PAIR1=0, /*  | */
   MBT_PAIR2=1, /*  | */
   MBT_PAIR3=2, /*  | */
   MBT_PAIR4=3, /*  | */
   MBT_PAIR_ENUM_END=4, /*  | */
} MBT_PAIR;
#endif

/** @brief  */
#ifndef HAVE_ENUM_TBSS_ACTION
#define HAVE_ENUM_TBSS_ACTION
typedef enum TBSS_ACTION
{
   DO_BALLAST=0, /*  | */
   CLOSE_VENT=1, /*  | */
   DO_HPA_BLOW=2, /*  | */
   STOP_HPA_BLOW=3, /*  | */
   BUOYANCY_ADJUSTMENT=4, /*  | */
   TRIM_ADJUSTMENT=5, /*  | */
   STOP_ADJUSTMENT=6, /*  | */
   TBSS_ACTION_ENUM_END=7, /*  | */
} TBSS_ACTION;
#endif

/** @brief  */
#ifndef HAVE_ENUM_VBT_ACTION
#define HAVE_ENUM_VBT_ACTION
typedef enum VBT_ACTION
{
   PUMP_IN=0, /*  | */
   PUMP_OUT=1, /*  | */
   BOW_UP=2, /*  | */
   BOW_DOWN=3, /*  | */
   VBT_ACTION_ENUM_END=4, /*  | */
} VBT_ACTION;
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
#include "./mavlink_msg_tbss_data.h"
#include "./mavlink_msg_overview_data.h"
#include "./mavlink_msg_health_status_data.h"
#include "./mavlink_msg_semi_auto_data.h"
#include "./mavlink_msg_propulsion_status.h"
#include "./mavlink_msg_fin_angle.h"
#include "./mavlink_msg_hydraulic_status.h"
// Standard common-dialect pressure messages used by the XL300 HSS screen.
#include "../common/mavlink_msg_scaled_pressure.h"
#include "../common/mavlink_msg_scaled_pressure2.h"

// Include the full MAVLink common dialect as the base so standard ROC messages
// (COMMAND_LONG, COMMAND_ACK, FTP, mission commands, etc.) coexist with XL300 messages.
#include "../minimal/minimal.h"
#include "../common/common.h"


#if MAVLINK_XL300_XML_HASH == MAVLINK_PRIMARY_XML_HASH
# define MAVLINK_MESSAGE_INFO {MAVLINK_MESSAGE_INFO_HEARTBEAT, MAVLINK_MESSAGE_INFO_TBSS_DATA, MAVLINK_MESSAGE_INFO_OVERVIEW_DATA, MAVLINK_MESSAGE_INFO_HEALTH_STATUS_DATA, MAVLINK_MESSAGE_INFO_SEMI_AUTO_DATA, MAVLINK_MESSAGE_INFO_PROPULSION_STATUS, MAVLINK_MESSAGE_INFO_FIN_ANGLE, MAVLINK_MESSAGE_INFO_HYDRAULIC_STATUS}
# define MAVLINK_MESSAGE_NAMES {{ "FIN_ANGLE", 50155 }, { "HEALTH_STATUS_DATA", 50152 }, { "HEARTBEAT", 0 }, { "HYDRAULIC_STATUS", 50156 }, { "OVERVIEW_DATA", 50151 }, { "PROPULSION_STATUS", 50154 }, { "SEMI_AUTO_DATA", 50153 }, { "TBSS_DATA", 181 }}
# if MAVLINK_COMMAND_24BIT
#  include "../mavlink_get_info.h"
# endif
#endif

#ifdef __cplusplus
}
#endif // __cplusplus
#endif // MAVLINK_XL300_H
