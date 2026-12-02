/** @file
 *  @brief MAVLink comm protocol generated from XL300.xml
 *  @see http://mavlink.org
 */

#pragma once

#include <array>
#include <cstdint>
#include <sstream>

#ifndef MAVLINK_STX
#define MAVLINK_STX 253
#endif

#include "../message.hpp"

namespace mavlink {
namespace XL300 {

/**
 * Array of msg_entry needed for @p mavlink_parse_char() (through @p mavlink_get_msg_entry())
 */
constexpr std::array<mavlink_msg_entry_t, 8> MESSAGE_ENTRIES {{ {0, 50, 9, 9, 0, 0, 0}, {181, 157, 30, 30, 0, 0, 0}, {50151, 218, 186, 186, 0, 0, 0}, {50152, 172, 12, 12, 0, 0, 0}, {50153, 165, 14, 14, 0, 0, 0}, {50154, 246, 9, 9, 0, 0, 0}, {50155, 28, 24, 24, 0, 0, 0}, {50156, 98, 10, 10, 0, 0, 0} }};

//! MAVLINK VERSION
constexpr auto MAVLINK_VERSION = 3;


// ENUM DEFINITIONS


/** @brief  */
enum class MAV_XL_MODE : uint8_t
{
    STANDBY_MODE=0, /*  | */
    AUTO_MODE=1, /*  | */
    SEMIAUTO_MODE=2, /*  | */
    MANUAL_MODE=3, /*  | */
};

//! MAV_XL_MODE ENUM_END
constexpr auto MAV_XL_MODE_ENUM_END = 4;

/** @brief  */
enum class COMMAND_FROM_ROC
{
    SET_DO_MBT_OPERATION=0, /*  | */
    SET_DO_VBT_OPERATION=2, /*  | */
};

//! COMMAND_FROM_ROC ENUM_END
constexpr auto COMMAND_FROM_ROC_ENUM_END = 3;

/** @brief  */
enum class CHARGING_STATE : uint8_t
{
    UNKNOWN=0, /*  | */
    DISCHARGING=1, /*  | */
    CHARGING=2, /*  | */
    IDLE=3, /*  | */
};

//! CHARGING_STATE ENUM_END
constexpr auto CHARGING_STATE_ENUM_END = 4;

/** @brief  */
enum class HEALTH_STATUS : uint8_t
{
    UNKNOWN=0, /*  | */
    NOMINAL=1, /*  | */
    DEGRADED=2, /*  | */
    FAULT=3, /*  | */
};

//! HEALTH_STATUS ENUM_END
constexpr auto HEALTH_STATUS_ENUM_END = 4;

/** @brief  */
enum class COMPONENT_HEALTH : uint8_t
{
    UNKNOWN=0, /*  | */
    OK=1, /*  | */
    DEGRADED=2, /*  | */
    FAULT=3, /*  | */
    OFFLINE=4, /*  | */
    STANDBY=5, /*  | */
};

//! COMPONENT_HEALTH ENUM_END
constexpr auto COMPONENT_HEALTH_ENUM_END = 6;

/** @brief  */
enum class MBT_OPERATION_SEQUENCE
{
    SEQUENCE1=0, /*  | */
    SEQUENCE2=1, /*  | */
    SEQUENCE3=2, /*  | */
    SEQUENCE4=3, /*  | */
    MANUAL=4, /*  | */
    PAIR=5, /*  | */
};

//! MBT_OPERATION_SEQUENCE ENUM_END
constexpr auto MBT_OPERATION_SEQUENCE_ENUM_END = 6;

/** @brief  */
enum class MBT_PAIR
{
    PAIR1=0, /*  | */
    PAIR2=1, /*  | */
    PAIR3=2, /*  | */
    PAIR4=3, /*  | */
};

//! MBT_PAIR ENUM_END
constexpr auto MBT_PAIR_ENUM_END = 4;

/** @brief  */
enum class TBSS_ACTION
{
    DO_BALLAST=0, /*  | */
    CLOSE_VENT=1, /*  | */
    DO_HPA_BLOW=2, /*  | */
    STOP_HPA_BLOW=3, /*  | */
    BUOYANCY_ADJUSTMENT=4, /*  | */
    TRIM_ADJUSTMENT=5, /*  | */
    STOP_ADJUSTMENT=6, /*  | */
};

//! TBSS_ACTION ENUM_END
constexpr auto TBSS_ACTION_ENUM_END = 7;

/** @brief  */
enum class VBT_ACTION
{
    PUMP_IN=0, /*  | */
    PUMP_OUT=1, /*  | */
    BOW_UP=2, /*  | */
    BOW_DOWN=3, /*  | */
};

//! VBT_ACTION ENUM_END
constexpr auto VBT_ACTION_ENUM_END = 4;


} // namespace XL300
} // namespace mavlink

// MESSAGE DEFINITIONS
#include "./mavlink_msg_tbss_data.hpp"
#include "./mavlink_msg_overview_data.hpp"
#include "./mavlink_msg_health_status_data.hpp"
#include "./mavlink_msg_semi_auto_data.hpp"
#include "./mavlink_msg_propulsion_status.hpp"
#include "./mavlink_msg_fin_angle.hpp"
#include "./mavlink_msg_hydraulic_status.hpp"

// base include
#include "../minimal/minimal.hpp"
