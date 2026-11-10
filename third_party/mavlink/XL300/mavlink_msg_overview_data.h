#pragma once
// MESSAGE OVERVIEW_DATA PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_OVERVIEW_DATA 50151


typedef struct __mavlink_overview_data_t {
 double latitude; /*< [deg] Vehicle latitude*/
 double longitude; /*< [deg] Vehicle longitude*/
 float depth; /*< [m] Depth (diving / Dak)*/
 float altitude; /*< [m] Altitude above seabed (Dbk)*/
 float speed; /*< [m/s] Vehicle speed*/
 float roll_angle; /*< [deg] Roll*/
 float pitch_angle; /*< [deg] Pitch*/
 float yaw_angle; /*< [deg] Yaw / heading*/
 float sog; /*< [m/s] Speed over ground*/
 float cog; /*< [deg] Course over ground*/
 float vel_e; /*< [m/s] East velocity*/
 float vel_n; /*< [m/s] North velocity*/
 uint32_t runtime_sec; /*< [s] Mission runtime*/
 float safety_radius_m; /*< [m] Safety radius*/
 float dist_covered; /*< [m] Covered distance along plan*/
 float dist_travelled; /*< [m] Total distance travelled*/
 float battery_voltage; /*< [mV] Battery voltage*/
 float battery_temp_c; /*< [degC] Battery temperature*/
 float rem_cap_kwh; /*<  Remaining energy*/
 float full_cap_kwh; /*<  Full energy capacity*/
 float water_temp; /*< [degC] Water temperature*/
 float salinity; /*< [%] Water salinity*/
 float sound_velocity; /*< [m/s] Sound velocity*/
 float water_density; /*<  Water density*/
 float current_speed; /*< [m/s] Water current speed*/
 float current_direction; /*< [deg] Water current direction*/
 uint16_t control_mode; /*<  Guidance / control state*/
 uint16_t current_waypoint; /*<  Current waypoint index*/
 uint16_t total_waypoints; /*<  Total waypoints*/
 uint16_t completed_waypoints; /*<  Completed waypoints*/
 uint16_t current_leg; /*<  Current leg number*/
 uint16_t leg_time_sec; /*< [s] Current leg elapsed time*/
 uint16_t endurance_total_min; /*<  Total endurance*/
 uint16_t endurance_elapsed_min; /*<  Elapsed endurance*/
 uint16_t battery_current; /*< [cA] Battery current*/
 uint16_t battery_rem_capacity; /*< [Ah] Remaining capacity*/
 char mission_name[32]; /*<  Mission name*/
 char mission_state[16]; /*<  Mission phase / state*/
 uint8_t autonomy_status; /*<  Autonomy status*/
 uint8_t mission_progress_pct; /*< [%] Mission progress*/
 uint8_t battery_charge; /*< [%] SOC*/
 uint8_t battery_soh; /*< [%] SOH*/
 uint8_t charging_state; /*<  Charging state*/
 uint8_t health_status; /*<  Battery / energy health*/
} mavlink_overview_data_t;

#define MAVLINK_MSG_ID_OVERVIEW_DATA_LEN 186
#define MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN 186
#define MAVLINK_MSG_ID_50151_LEN 186
#define MAVLINK_MSG_ID_50151_MIN_LEN 186

#define MAVLINK_MSG_ID_OVERVIEW_DATA_CRC 218
#define MAVLINK_MSG_ID_50151_CRC 218

#define MAVLINK_MSG_OVERVIEW_DATA_FIELD_MISSION_NAME_LEN 32
#define MAVLINK_MSG_OVERVIEW_DATA_FIELD_MISSION_STATE_LEN 16

#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_OVERVIEW_DATA { \
    50151, \
    "OVERVIEW_DATA", \
    44, \
    {  { "control_mode", NULL, MAVLINK_TYPE_UINT16_T, 0, 112, offsetof(mavlink_overview_data_t, control_mode) }, \
         { "latitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 0, offsetof(mavlink_overview_data_t, latitude) }, \
         { "longitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 8, offsetof(mavlink_overview_data_t, longitude) }, \
         { "depth", NULL, MAVLINK_TYPE_FLOAT, 0, 16, offsetof(mavlink_overview_data_t, depth) }, \
         { "altitude", NULL, MAVLINK_TYPE_FLOAT, 0, 20, offsetof(mavlink_overview_data_t, altitude) }, \
         { "speed", NULL, MAVLINK_TYPE_FLOAT, 0, 24, offsetof(mavlink_overview_data_t, speed) }, \
         { "roll_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 28, offsetof(mavlink_overview_data_t, roll_angle) }, \
         { "pitch_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 32, offsetof(mavlink_overview_data_t, pitch_angle) }, \
         { "yaw_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 36, offsetof(mavlink_overview_data_t, yaw_angle) }, \
         { "sog", NULL, MAVLINK_TYPE_FLOAT, 0, 40, offsetof(mavlink_overview_data_t, sog) }, \
         { "cog", NULL, MAVLINK_TYPE_FLOAT, 0, 44, offsetof(mavlink_overview_data_t, cog) }, \
         { "vel_e", NULL, MAVLINK_TYPE_FLOAT, 0, 48, offsetof(mavlink_overview_data_t, vel_e) }, \
         { "vel_n", NULL, MAVLINK_TYPE_FLOAT, 0, 52, offsetof(mavlink_overview_data_t, vel_n) }, \
         { "mission_name", NULL, MAVLINK_TYPE_CHAR, 32, 132, offsetof(mavlink_overview_data_t, mission_name) }, \
         { "mission_state", NULL, MAVLINK_TYPE_CHAR, 16, 164, offsetof(mavlink_overview_data_t, mission_state) }, \
         { "autonomy_status", NULL, MAVLINK_TYPE_UINT8_T, 0, 180, offsetof(mavlink_overview_data_t, autonomy_status) }, \
         { "runtime_sec", NULL, MAVLINK_TYPE_UINT32_T, 0, 56, offsetof(mavlink_overview_data_t, runtime_sec) }, \
         { "current_waypoint", NULL, MAVLINK_TYPE_UINT16_T, 0, 114, offsetof(mavlink_overview_data_t, current_waypoint) }, \
         { "total_waypoints", NULL, MAVLINK_TYPE_UINT16_T, 0, 116, offsetof(mavlink_overview_data_t, total_waypoints) }, \
         { "completed_waypoints", NULL, MAVLINK_TYPE_UINT16_T, 0, 118, offsetof(mavlink_overview_data_t, completed_waypoints) }, \
         { "current_leg", NULL, MAVLINK_TYPE_UINT16_T, 0, 120, offsetof(mavlink_overview_data_t, current_leg) }, \
         { "leg_time_sec", NULL, MAVLINK_TYPE_UINT16_T, 0, 122, offsetof(mavlink_overview_data_t, leg_time_sec) }, \
         { "safety_radius_m", NULL, MAVLINK_TYPE_FLOAT, 0, 60, offsetof(mavlink_overview_data_t, safety_radius_m) }, \
         { "endurance_total_min", NULL, MAVLINK_TYPE_UINT16_T, 0, 124, offsetof(mavlink_overview_data_t, endurance_total_min) }, \
         { "endurance_elapsed_min", NULL, MAVLINK_TYPE_UINT16_T, 0, 126, offsetof(mavlink_overview_data_t, endurance_elapsed_min) }, \
         { "mission_progress_pct", NULL, MAVLINK_TYPE_UINT8_T, 0, 181, offsetof(mavlink_overview_data_t, mission_progress_pct) }, \
         { "dist_covered", NULL, MAVLINK_TYPE_FLOAT, 0, 64, offsetof(mavlink_overview_data_t, dist_covered) }, \
         { "dist_travelled", NULL, MAVLINK_TYPE_FLOAT, 0, 68, offsetof(mavlink_overview_data_t, dist_travelled) }, \
         { "battery_voltage", NULL, MAVLINK_TYPE_FLOAT, 0, 72, offsetof(mavlink_overview_data_t, battery_voltage) }, \
         { "battery_current", NULL, MAVLINK_TYPE_UINT16_T, 0, 128, offsetof(mavlink_overview_data_t, battery_current) }, \
         { "battery_rem_capacity", NULL, MAVLINK_TYPE_UINT16_T, 0, 130, offsetof(mavlink_overview_data_t, battery_rem_capacity) }, \
         { "battery_charge", NULL, MAVLINK_TYPE_UINT8_T, 0, 182, offsetof(mavlink_overview_data_t, battery_charge) }, \
         { "battery_soh", NULL, MAVLINK_TYPE_UINT8_T, 0, 183, offsetof(mavlink_overview_data_t, battery_soh) }, \
         { "battery_temp_c", NULL, MAVLINK_TYPE_FLOAT, 0, 76, offsetof(mavlink_overview_data_t, battery_temp_c) }, \
         { "rem_cap_kwh", NULL, MAVLINK_TYPE_FLOAT, 0, 80, offsetof(mavlink_overview_data_t, rem_cap_kwh) }, \
         { "full_cap_kwh", NULL, MAVLINK_TYPE_FLOAT, 0, 84, offsetof(mavlink_overview_data_t, full_cap_kwh) }, \
         { "charging_state", NULL, MAVLINK_TYPE_UINT8_T, 0, 184, offsetof(mavlink_overview_data_t, charging_state) }, \
         { "health_status", NULL, MAVLINK_TYPE_UINT8_T, 0, 185, offsetof(mavlink_overview_data_t, health_status) }, \
         { "water_temp", NULL, MAVLINK_TYPE_FLOAT, 0, 88, offsetof(mavlink_overview_data_t, water_temp) }, \
         { "salinity", NULL, MAVLINK_TYPE_FLOAT, 0, 92, offsetof(mavlink_overview_data_t, salinity) }, \
         { "sound_velocity", NULL, MAVLINK_TYPE_FLOAT, 0, 96, offsetof(mavlink_overview_data_t, sound_velocity) }, \
         { "water_density", NULL, MAVLINK_TYPE_FLOAT, 0, 100, offsetof(mavlink_overview_data_t, water_density) }, \
         { "current_speed", NULL, MAVLINK_TYPE_FLOAT, 0, 104, offsetof(mavlink_overview_data_t, current_speed) }, \
         { "current_direction", NULL, MAVLINK_TYPE_FLOAT, 0, 108, offsetof(mavlink_overview_data_t, current_direction) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_OVERVIEW_DATA { \
    "OVERVIEW_DATA", \
    44, \
    {  { "control_mode", NULL, MAVLINK_TYPE_UINT16_T, 0, 112, offsetof(mavlink_overview_data_t, control_mode) }, \
         { "latitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 0, offsetof(mavlink_overview_data_t, latitude) }, \
         { "longitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 8, offsetof(mavlink_overview_data_t, longitude) }, \
         { "depth", NULL, MAVLINK_TYPE_FLOAT, 0, 16, offsetof(mavlink_overview_data_t, depth) }, \
         { "altitude", NULL, MAVLINK_TYPE_FLOAT, 0, 20, offsetof(mavlink_overview_data_t, altitude) }, \
         { "speed", NULL, MAVLINK_TYPE_FLOAT, 0, 24, offsetof(mavlink_overview_data_t, speed) }, \
         { "roll_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 28, offsetof(mavlink_overview_data_t, roll_angle) }, \
         { "pitch_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 32, offsetof(mavlink_overview_data_t, pitch_angle) }, \
         { "yaw_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 36, offsetof(mavlink_overview_data_t, yaw_angle) }, \
         { "sog", NULL, MAVLINK_TYPE_FLOAT, 0, 40, offsetof(mavlink_overview_data_t, sog) }, \
         { "cog", NULL, MAVLINK_TYPE_FLOAT, 0, 44, offsetof(mavlink_overview_data_t, cog) }, \
         { "vel_e", NULL, MAVLINK_TYPE_FLOAT, 0, 48, offsetof(mavlink_overview_data_t, vel_e) }, \
         { "vel_n", NULL, MAVLINK_TYPE_FLOAT, 0, 52, offsetof(mavlink_overview_data_t, vel_n) }, \
         { "mission_name", NULL, MAVLINK_TYPE_CHAR, 32, 132, offsetof(mavlink_overview_data_t, mission_name) }, \
         { "mission_state", NULL, MAVLINK_TYPE_CHAR, 16, 164, offsetof(mavlink_overview_data_t, mission_state) }, \
         { "autonomy_status", NULL, MAVLINK_TYPE_UINT8_T, 0, 180, offsetof(mavlink_overview_data_t, autonomy_status) }, \
         { "runtime_sec", NULL, MAVLINK_TYPE_UINT32_T, 0, 56, offsetof(mavlink_overview_data_t, runtime_sec) }, \
         { "current_waypoint", NULL, MAVLINK_TYPE_UINT16_T, 0, 114, offsetof(mavlink_overview_data_t, current_waypoint) }, \
         { "total_waypoints", NULL, MAVLINK_TYPE_UINT16_T, 0, 116, offsetof(mavlink_overview_data_t, total_waypoints) }, \
         { "completed_waypoints", NULL, MAVLINK_TYPE_UINT16_T, 0, 118, offsetof(mavlink_overview_data_t, completed_waypoints) }, \
         { "current_leg", NULL, MAVLINK_TYPE_UINT16_T, 0, 120, offsetof(mavlink_overview_data_t, current_leg) }, \
         { "leg_time_sec", NULL, MAVLINK_TYPE_UINT16_T, 0, 122, offsetof(mavlink_overview_data_t, leg_time_sec) }, \
         { "safety_radius_m", NULL, MAVLINK_TYPE_FLOAT, 0, 60, offsetof(mavlink_overview_data_t, safety_radius_m) }, \
         { "endurance_total_min", NULL, MAVLINK_TYPE_UINT16_T, 0, 124, offsetof(mavlink_overview_data_t, endurance_total_min) }, \
         { "endurance_elapsed_min", NULL, MAVLINK_TYPE_UINT16_T, 0, 126, offsetof(mavlink_overview_data_t, endurance_elapsed_min) }, \
         { "mission_progress_pct", NULL, MAVLINK_TYPE_UINT8_T, 0, 181, offsetof(mavlink_overview_data_t, mission_progress_pct) }, \
         { "dist_covered", NULL, MAVLINK_TYPE_FLOAT, 0, 64, offsetof(mavlink_overview_data_t, dist_covered) }, \
         { "dist_travelled", NULL, MAVLINK_TYPE_FLOAT, 0, 68, offsetof(mavlink_overview_data_t, dist_travelled) }, \
         { "battery_voltage", NULL, MAVLINK_TYPE_FLOAT, 0, 72, offsetof(mavlink_overview_data_t, battery_voltage) }, \
         { "battery_current", NULL, MAVLINK_TYPE_UINT16_T, 0, 128, offsetof(mavlink_overview_data_t, battery_current) }, \
         { "battery_rem_capacity", NULL, MAVLINK_TYPE_UINT16_T, 0, 130, offsetof(mavlink_overview_data_t, battery_rem_capacity) }, \
         { "battery_charge", NULL, MAVLINK_TYPE_UINT8_T, 0, 182, offsetof(mavlink_overview_data_t, battery_charge) }, \
         { "battery_soh", NULL, MAVLINK_TYPE_UINT8_T, 0, 183, offsetof(mavlink_overview_data_t, battery_soh) }, \
         { "battery_temp_c", NULL, MAVLINK_TYPE_FLOAT, 0, 76, offsetof(mavlink_overview_data_t, battery_temp_c) }, \
         { "rem_cap_kwh", NULL, MAVLINK_TYPE_FLOAT, 0, 80, offsetof(mavlink_overview_data_t, rem_cap_kwh) }, \
         { "full_cap_kwh", NULL, MAVLINK_TYPE_FLOAT, 0, 84, offsetof(mavlink_overview_data_t, full_cap_kwh) }, \
         { "charging_state", NULL, MAVLINK_TYPE_UINT8_T, 0, 184, offsetof(mavlink_overview_data_t, charging_state) }, \
         { "health_status", NULL, MAVLINK_TYPE_UINT8_T, 0, 185, offsetof(mavlink_overview_data_t, health_status) }, \
         { "water_temp", NULL, MAVLINK_TYPE_FLOAT, 0, 88, offsetof(mavlink_overview_data_t, water_temp) }, \
         { "salinity", NULL, MAVLINK_TYPE_FLOAT, 0, 92, offsetof(mavlink_overview_data_t, salinity) }, \
         { "sound_velocity", NULL, MAVLINK_TYPE_FLOAT, 0, 96, offsetof(mavlink_overview_data_t, sound_velocity) }, \
         { "water_density", NULL, MAVLINK_TYPE_FLOAT, 0, 100, offsetof(mavlink_overview_data_t, water_density) }, \
         { "current_speed", NULL, MAVLINK_TYPE_FLOAT, 0, 104, offsetof(mavlink_overview_data_t, current_speed) }, \
         { "current_direction", NULL, MAVLINK_TYPE_FLOAT, 0, 108, offsetof(mavlink_overview_data_t, current_direction) }, \
         } \
}
#endif

/**
 * @brief Pack a overview_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param control_mode  Guidance / control state
 * @param latitude [deg] Vehicle latitude
 * @param longitude [deg] Vehicle longitude
 * @param depth [m] Depth (diving / Dak)
 * @param altitude [m] Altitude above seabed (Dbk)
 * @param speed [m/s] Vehicle speed
 * @param roll_angle [deg] Roll
 * @param pitch_angle [deg] Pitch
 * @param yaw_angle [deg] Yaw / heading
 * @param sog [m/s] Speed over ground
 * @param cog [deg] Course over ground
 * @param vel_e [m/s] East velocity
 * @param vel_n [m/s] North velocity
 * @param mission_name  Mission name
 * @param mission_state  Mission phase / state
 * @param autonomy_status  Autonomy status
 * @param runtime_sec [s] Mission runtime
 * @param current_waypoint  Current waypoint index
 * @param total_waypoints  Total waypoints
 * @param completed_waypoints  Completed waypoints
 * @param current_leg  Current leg number
 * @param leg_time_sec [s] Current leg elapsed time
 * @param safety_radius_m [m] Safety radius
 * @param endurance_total_min  Total endurance
 * @param endurance_elapsed_min  Elapsed endurance
 * @param mission_progress_pct [%] Mission progress
 * @param dist_covered [m] Covered distance along plan
 * @param dist_travelled [m] Total distance travelled
 * @param battery_voltage [mV] Battery voltage
 * @param battery_current [cA] Battery current
 * @param battery_rem_capacity [Ah] Remaining capacity
 * @param battery_charge [%] SOC
 * @param battery_soh [%] SOH
 * @param battery_temp_c [degC] Battery temperature
 * @param rem_cap_kwh  Remaining energy
 * @param full_cap_kwh  Full energy capacity
 * @param charging_state  Charging state
 * @param health_status  Battery / energy health
 * @param water_temp [degC] Water temperature
 * @param salinity [%] Water salinity
 * @param sound_velocity [m/s] Sound velocity
 * @param water_density  Water density
 * @param current_speed [m/s] Water current speed
 * @param current_direction [deg] Water current direction
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_overview_data_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint16_t control_mode, double latitude, double longitude, float depth, float altitude, float speed, float roll_angle, float pitch_angle, float yaw_angle, float sog, float cog, float vel_e, float vel_n, const char *mission_name, const char *mission_state, uint8_t autonomy_status, uint32_t runtime_sec, uint16_t current_waypoint, uint16_t total_waypoints, uint16_t completed_waypoints, uint16_t current_leg, uint16_t leg_time_sec, float safety_radius_m, uint16_t endurance_total_min, uint16_t endurance_elapsed_min, uint8_t mission_progress_pct, float dist_covered, float dist_travelled, float battery_voltage, uint16_t battery_current, uint16_t battery_rem_capacity, uint8_t battery_charge, uint8_t battery_soh, float battery_temp_c, float rem_cap_kwh, float full_cap_kwh, uint8_t charging_state, uint8_t health_status, float water_temp, float salinity, float sound_velocity, float water_density, float current_speed, float current_direction)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OVERVIEW_DATA_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_float(buf, 16, depth);
    _mav_put_float(buf, 20, altitude);
    _mav_put_float(buf, 24, speed);
    _mav_put_float(buf, 28, roll_angle);
    _mav_put_float(buf, 32, pitch_angle);
    _mav_put_float(buf, 36, yaw_angle);
    _mav_put_float(buf, 40, sog);
    _mav_put_float(buf, 44, cog);
    _mav_put_float(buf, 48, vel_e);
    _mav_put_float(buf, 52, vel_n);
    _mav_put_uint32_t(buf, 56, runtime_sec);
    _mav_put_float(buf, 60, safety_radius_m);
    _mav_put_float(buf, 64, dist_covered);
    _mav_put_float(buf, 68, dist_travelled);
    _mav_put_float(buf, 72, battery_voltage);
    _mav_put_float(buf, 76, battery_temp_c);
    _mav_put_float(buf, 80, rem_cap_kwh);
    _mav_put_float(buf, 84, full_cap_kwh);
    _mav_put_float(buf, 88, water_temp);
    _mav_put_float(buf, 92, salinity);
    _mav_put_float(buf, 96, sound_velocity);
    _mav_put_float(buf, 100, water_density);
    _mav_put_float(buf, 104, current_speed);
    _mav_put_float(buf, 108, current_direction);
    _mav_put_uint16_t(buf, 112, control_mode);
    _mav_put_uint16_t(buf, 114, current_waypoint);
    _mav_put_uint16_t(buf, 116, total_waypoints);
    _mav_put_uint16_t(buf, 118, completed_waypoints);
    _mav_put_uint16_t(buf, 120, current_leg);
    _mav_put_uint16_t(buf, 122, leg_time_sec);
    _mav_put_uint16_t(buf, 124, endurance_total_min);
    _mav_put_uint16_t(buf, 126, endurance_elapsed_min);
    _mav_put_uint16_t(buf, 128, battery_current);
    _mav_put_uint16_t(buf, 130, battery_rem_capacity);
    _mav_put_uint8_t(buf, 180, autonomy_status);
    _mav_put_uint8_t(buf, 181, mission_progress_pct);
    _mav_put_uint8_t(buf, 182, battery_charge);
    _mav_put_uint8_t(buf, 183, battery_soh);
    _mav_put_uint8_t(buf, 184, charging_state);
    _mav_put_uint8_t(buf, 185, health_status);
    _mav_put_char_array(buf, 132, mission_name, 32);
    _mav_put_char_array(buf, 164, mission_state, 16);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN);
#else
    mavlink_overview_data_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.depth = depth;
    packet.altitude = altitude;
    packet.speed = speed;
    packet.roll_angle = roll_angle;
    packet.pitch_angle = pitch_angle;
    packet.yaw_angle = yaw_angle;
    packet.sog = sog;
    packet.cog = cog;
    packet.vel_e = vel_e;
    packet.vel_n = vel_n;
    packet.runtime_sec = runtime_sec;
    packet.safety_radius_m = safety_radius_m;
    packet.dist_covered = dist_covered;
    packet.dist_travelled = dist_travelled;
    packet.battery_voltage = battery_voltage;
    packet.battery_temp_c = battery_temp_c;
    packet.rem_cap_kwh = rem_cap_kwh;
    packet.full_cap_kwh = full_cap_kwh;
    packet.water_temp = water_temp;
    packet.salinity = salinity;
    packet.sound_velocity = sound_velocity;
    packet.water_density = water_density;
    packet.current_speed = current_speed;
    packet.current_direction = current_direction;
    packet.control_mode = control_mode;
    packet.current_waypoint = current_waypoint;
    packet.total_waypoints = total_waypoints;
    packet.completed_waypoints = completed_waypoints;
    packet.current_leg = current_leg;
    packet.leg_time_sec = leg_time_sec;
    packet.endurance_total_min = endurance_total_min;
    packet.endurance_elapsed_min = endurance_elapsed_min;
    packet.battery_current = battery_current;
    packet.battery_rem_capacity = battery_rem_capacity;
    packet.autonomy_status = autonomy_status;
    packet.mission_progress_pct = mission_progress_pct;
    packet.battery_charge = battery_charge;
    packet.battery_soh = battery_soh;
    packet.charging_state = charging_state;
    packet.health_status = health_status;
    mav_array_memcpy(packet.mission_name, mission_name, sizeof(char)*32);
    mav_array_memcpy(packet.mission_state, mission_state, sizeof(char)*16);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_OVERVIEW_DATA;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
}

/**
 * @brief Pack a overview_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param control_mode  Guidance / control state
 * @param latitude [deg] Vehicle latitude
 * @param longitude [deg] Vehicle longitude
 * @param depth [m] Depth (diving / Dak)
 * @param altitude [m] Altitude above seabed (Dbk)
 * @param speed [m/s] Vehicle speed
 * @param roll_angle [deg] Roll
 * @param pitch_angle [deg] Pitch
 * @param yaw_angle [deg] Yaw / heading
 * @param sog [m/s] Speed over ground
 * @param cog [deg] Course over ground
 * @param vel_e [m/s] East velocity
 * @param vel_n [m/s] North velocity
 * @param mission_name  Mission name
 * @param mission_state  Mission phase / state
 * @param autonomy_status  Autonomy status
 * @param runtime_sec [s] Mission runtime
 * @param current_waypoint  Current waypoint index
 * @param total_waypoints  Total waypoints
 * @param completed_waypoints  Completed waypoints
 * @param current_leg  Current leg number
 * @param leg_time_sec [s] Current leg elapsed time
 * @param safety_radius_m [m] Safety radius
 * @param endurance_total_min  Total endurance
 * @param endurance_elapsed_min  Elapsed endurance
 * @param mission_progress_pct [%] Mission progress
 * @param dist_covered [m] Covered distance along plan
 * @param dist_travelled [m] Total distance travelled
 * @param battery_voltage [mV] Battery voltage
 * @param battery_current [cA] Battery current
 * @param battery_rem_capacity [Ah] Remaining capacity
 * @param battery_charge [%] SOC
 * @param battery_soh [%] SOH
 * @param battery_temp_c [degC] Battery temperature
 * @param rem_cap_kwh  Remaining energy
 * @param full_cap_kwh  Full energy capacity
 * @param charging_state  Charging state
 * @param health_status  Battery / energy health
 * @param water_temp [degC] Water temperature
 * @param salinity [%] Water salinity
 * @param sound_velocity [m/s] Sound velocity
 * @param water_density  Water density
 * @param current_speed [m/s] Water current speed
 * @param current_direction [deg] Water current direction
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_overview_data_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint16_t control_mode, double latitude, double longitude, float depth, float altitude, float speed, float roll_angle, float pitch_angle, float yaw_angle, float sog, float cog, float vel_e, float vel_n, const char *mission_name, const char *mission_state, uint8_t autonomy_status, uint32_t runtime_sec, uint16_t current_waypoint, uint16_t total_waypoints, uint16_t completed_waypoints, uint16_t current_leg, uint16_t leg_time_sec, float safety_radius_m, uint16_t endurance_total_min, uint16_t endurance_elapsed_min, uint8_t mission_progress_pct, float dist_covered, float dist_travelled, float battery_voltage, uint16_t battery_current, uint16_t battery_rem_capacity, uint8_t battery_charge, uint8_t battery_soh, float battery_temp_c, float rem_cap_kwh, float full_cap_kwh, uint8_t charging_state, uint8_t health_status, float water_temp, float salinity, float sound_velocity, float water_density, float current_speed, float current_direction)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OVERVIEW_DATA_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_float(buf, 16, depth);
    _mav_put_float(buf, 20, altitude);
    _mav_put_float(buf, 24, speed);
    _mav_put_float(buf, 28, roll_angle);
    _mav_put_float(buf, 32, pitch_angle);
    _mav_put_float(buf, 36, yaw_angle);
    _mav_put_float(buf, 40, sog);
    _mav_put_float(buf, 44, cog);
    _mav_put_float(buf, 48, vel_e);
    _mav_put_float(buf, 52, vel_n);
    _mav_put_uint32_t(buf, 56, runtime_sec);
    _mav_put_float(buf, 60, safety_radius_m);
    _mav_put_float(buf, 64, dist_covered);
    _mav_put_float(buf, 68, dist_travelled);
    _mav_put_float(buf, 72, battery_voltage);
    _mav_put_float(buf, 76, battery_temp_c);
    _mav_put_float(buf, 80, rem_cap_kwh);
    _mav_put_float(buf, 84, full_cap_kwh);
    _mav_put_float(buf, 88, water_temp);
    _mav_put_float(buf, 92, salinity);
    _mav_put_float(buf, 96, sound_velocity);
    _mav_put_float(buf, 100, water_density);
    _mav_put_float(buf, 104, current_speed);
    _mav_put_float(buf, 108, current_direction);
    _mav_put_uint16_t(buf, 112, control_mode);
    _mav_put_uint16_t(buf, 114, current_waypoint);
    _mav_put_uint16_t(buf, 116, total_waypoints);
    _mav_put_uint16_t(buf, 118, completed_waypoints);
    _mav_put_uint16_t(buf, 120, current_leg);
    _mav_put_uint16_t(buf, 122, leg_time_sec);
    _mav_put_uint16_t(buf, 124, endurance_total_min);
    _mav_put_uint16_t(buf, 126, endurance_elapsed_min);
    _mav_put_uint16_t(buf, 128, battery_current);
    _mav_put_uint16_t(buf, 130, battery_rem_capacity);
    _mav_put_uint8_t(buf, 180, autonomy_status);
    _mav_put_uint8_t(buf, 181, mission_progress_pct);
    _mav_put_uint8_t(buf, 182, battery_charge);
    _mav_put_uint8_t(buf, 183, battery_soh);
    _mav_put_uint8_t(buf, 184, charging_state);
    _mav_put_uint8_t(buf, 185, health_status);
    _mav_put_char_array(buf, 132, mission_name, 32);
    _mav_put_char_array(buf, 164, mission_state, 16);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN);
#else
    mavlink_overview_data_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.depth = depth;
    packet.altitude = altitude;
    packet.speed = speed;
    packet.roll_angle = roll_angle;
    packet.pitch_angle = pitch_angle;
    packet.yaw_angle = yaw_angle;
    packet.sog = sog;
    packet.cog = cog;
    packet.vel_e = vel_e;
    packet.vel_n = vel_n;
    packet.runtime_sec = runtime_sec;
    packet.safety_radius_m = safety_radius_m;
    packet.dist_covered = dist_covered;
    packet.dist_travelled = dist_travelled;
    packet.battery_voltage = battery_voltage;
    packet.battery_temp_c = battery_temp_c;
    packet.rem_cap_kwh = rem_cap_kwh;
    packet.full_cap_kwh = full_cap_kwh;
    packet.water_temp = water_temp;
    packet.salinity = salinity;
    packet.sound_velocity = sound_velocity;
    packet.water_density = water_density;
    packet.current_speed = current_speed;
    packet.current_direction = current_direction;
    packet.control_mode = control_mode;
    packet.current_waypoint = current_waypoint;
    packet.total_waypoints = total_waypoints;
    packet.completed_waypoints = completed_waypoints;
    packet.current_leg = current_leg;
    packet.leg_time_sec = leg_time_sec;
    packet.endurance_total_min = endurance_total_min;
    packet.endurance_elapsed_min = endurance_elapsed_min;
    packet.battery_current = battery_current;
    packet.battery_rem_capacity = battery_rem_capacity;
    packet.autonomy_status = autonomy_status;
    packet.mission_progress_pct = mission_progress_pct;
    packet.battery_charge = battery_charge;
    packet.battery_soh = battery_soh;
    packet.charging_state = charging_state;
    packet.health_status = health_status;
    mav_array_memcpy(packet.mission_name, mission_name, sizeof(char)*32);
    mav_array_memcpy(packet.mission_state, mission_state, sizeof(char)*16);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_OVERVIEW_DATA;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, 0);
#endif
}

/**
 * @brief Pack a overview_data message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param control_mode  Guidance / control state
 * @param latitude [deg] Vehicle latitude
 * @param longitude [deg] Vehicle longitude
 * @param depth [m] Depth (diving / Dak)
 * @param altitude [m] Altitude above seabed (Dbk)
 * @param speed [m/s] Vehicle speed
 * @param roll_angle [deg] Roll
 * @param pitch_angle [deg] Pitch
 * @param yaw_angle [deg] Yaw / heading
 * @param sog [m/s] Speed over ground
 * @param cog [deg] Course over ground
 * @param vel_e [m/s] East velocity
 * @param vel_n [m/s] North velocity
 * @param mission_name  Mission name
 * @param mission_state  Mission phase / state
 * @param autonomy_status  Autonomy status
 * @param runtime_sec [s] Mission runtime
 * @param current_waypoint  Current waypoint index
 * @param total_waypoints  Total waypoints
 * @param completed_waypoints  Completed waypoints
 * @param current_leg  Current leg number
 * @param leg_time_sec [s] Current leg elapsed time
 * @param safety_radius_m [m] Safety radius
 * @param endurance_total_min  Total endurance
 * @param endurance_elapsed_min  Elapsed endurance
 * @param mission_progress_pct [%] Mission progress
 * @param dist_covered [m] Covered distance along plan
 * @param dist_travelled [m] Total distance travelled
 * @param battery_voltage [mV] Battery voltage
 * @param battery_current [cA] Battery current
 * @param battery_rem_capacity [Ah] Remaining capacity
 * @param battery_charge [%] SOC
 * @param battery_soh [%] SOH
 * @param battery_temp_c [degC] Battery temperature
 * @param rem_cap_kwh  Remaining energy
 * @param full_cap_kwh  Full energy capacity
 * @param charging_state  Charging state
 * @param health_status  Battery / energy health
 * @param water_temp [degC] Water temperature
 * @param salinity [%] Water salinity
 * @param sound_velocity [m/s] Sound velocity
 * @param water_density  Water density
 * @param current_speed [m/s] Water current speed
 * @param current_direction [deg] Water current direction
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_overview_data_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint16_t control_mode,double latitude,double longitude,float depth,float altitude,float speed,float roll_angle,float pitch_angle,float yaw_angle,float sog,float cog,float vel_e,float vel_n,const char *mission_name,const char *mission_state,uint8_t autonomy_status,uint32_t runtime_sec,uint16_t current_waypoint,uint16_t total_waypoints,uint16_t completed_waypoints,uint16_t current_leg,uint16_t leg_time_sec,float safety_radius_m,uint16_t endurance_total_min,uint16_t endurance_elapsed_min,uint8_t mission_progress_pct,float dist_covered,float dist_travelled,float battery_voltage,uint16_t battery_current,uint16_t battery_rem_capacity,uint8_t battery_charge,uint8_t battery_soh,float battery_temp_c,float rem_cap_kwh,float full_cap_kwh,uint8_t charging_state,uint8_t health_status,float water_temp,float salinity,float sound_velocity,float water_density,float current_speed,float current_direction)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OVERVIEW_DATA_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_float(buf, 16, depth);
    _mav_put_float(buf, 20, altitude);
    _mav_put_float(buf, 24, speed);
    _mav_put_float(buf, 28, roll_angle);
    _mav_put_float(buf, 32, pitch_angle);
    _mav_put_float(buf, 36, yaw_angle);
    _mav_put_float(buf, 40, sog);
    _mav_put_float(buf, 44, cog);
    _mav_put_float(buf, 48, vel_e);
    _mav_put_float(buf, 52, vel_n);
    _mav_put_uint32_t(buf, 56, runtime_sec);
    _mav_put_float(buf, 60, safety_radius_m);
    _mav_put_float(buf, 64, dist_covered);
    _mav_put_float(buf, 68, dist_travelled);
    _mav_put_float(buf, 72, battery_voltage);
    _mav_put_float(buf, 76, battery_temp_c);
    _mav_put_float(buf, 80, rem_cap_kwh);
    _mav_put_float(buf, 84, full_cap_kwh);
    _mav_put_float(buf, 88, water_temp);
    _mav_put_float(buf, 92, salinity);
    _mav_put_float(buf, 96, sound_velocity);
    _mav_put_float(buf, 100, water_density);
    _mav_put_float(buf, 104, current_speed);
    _mav_put_float(buf, 108, current_direction);
    _mav_put_uint16_t(buf, 112, control_mode);
    _mav_put_uint16_t(buf, 114, current_waypoint);
    _mav_put_uint16_t(buf, 116, total_waypoints);
    _mav_put_uint16_t(buf, 118, completed_waypoints);
    _mav_put_uint16_t(buf, 120, current_leg);
    _mav_put_uint16_t(buf, 122, leg_time_sec);
    _mav_put_uint16_t(buf, 124, endurance_total_min);
    _mav_put_uint16_t(buf, 126, endurance_elapsed_min);
    _mav_put_uint16_t(buf, 128, battery_current);
    _mav_put_uint16_t(buf, 130, battery_rem_capacity);
    _mav_put_uint8_t(buf, 180, autonomy_status);
    _mav_put_uint8_t(buf, 181, mission_progress_pct);
    _mav_put_uint8_t(buf, 182, battery_charge);
    _mav_put_uint8_t(buf, 183, battery_soh);
    _mav_put_uint8_t(buf, 184, charging_state);
    _mav_put_uint8_t(buf, 185, health_status);
    _mav_put_char_array(buf, 132, mission_name, 32);
    _mav_put_char_array(buf, 164, mission_state, 16);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN);
#else
    mavlink_overview_data_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.depth = depth;
    packet.altitude = altitude;
    packet.speed = speed;
    packet.roll_angle = roll_angle;
    packet.pitch_angle = pitch_angle;
    packet.yaw_angle = yaw_angle;
    packet.sog = sog;
    packet.cog = cog;
    packet.vel_e = vel_e;
    packet.vel_n = vel_n;
    packet.runtime_sec = runtime_sec;
    packet.safety_radius_m = safety_radius_m;
    packet.dist_covered = dist_covered;
    packet.dist_travelled = dist_travelled;
    packet.battery_voltage = battery_voltage;
    packet.battery_temp_c = battery_temp_c;
    packet.rem_cap_kwh = rem_cap_kwh;
    packet.full_cap_kwh = full_cap_kwh;
    packet.water_temp = water_temp;
    packet.salinity = salinity;
    packet.sound_velocity = sound_velocity;
    packet.water_density = water_density;
    packet.current_speed = current_speed;
    packet.current_direction = current_direction;
    packet.control_mode = control_mode;
    packet.current_waypoint = current_waypoint;
    packet.total_waypoints = total_waypoints;
    packet.completed_waypoints = completed_waypoints;
    packet.current_leg = current_leg;
    packet.leg_time_sec = leg_time_sec;
    packet.endurance_total_min = endurance_total_min;
    packet.endurance_elapsed_min = endurance_elapsed_min;
    packet.battery_current = battery_current;
    packet.battery_rem_capacity = battery_rem_capacity;
    packet.autonomy_status = autonomy_status;
    packet.mission_progress_pct = mission_progress_pct;
    packet.battery_charge = battery_charge;
    packet.battery_soh = battery_soh;
    packet.charging_state = charging_state;
    packet.health_status = health_status;
    mav_array_memcpy(packet.mission_name, mission_name, sizeof(char)*32);
    mav_array_memcpy(packet.mission_state, mission_state, sizeof(char)*16);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_OVERVIEW_DATA;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
}

/**
 * @brief Encode a overview_data struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param overview_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_overview_data_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_overview_data_t* overview_data)
{
    return mavlink_msg_overview_data_pack(system_id, component_id, msg, overview_data->control_mode, overview_data->latitude, overview_data->longitude, overview_data->depth, overview_data->altitude, overview_data->speed, overview_data->roll_angle, overview_data->pitch_angle, overview_data->yaw_angle, overview_data->sog, overview_data->cog, overview_data->vel_e, overview_data->vel_n, overview_data->mission_name, overview_data->mission_state, overview_data->autonomy_status, overview_data->runtime_sec, overview_data->current_waypoint, overview_data->total_waypoints, overview_data->completed_waypoints, overview_data->current_leg, overview_data->leg_time_sec, overview_data->safety_radius_m, overview_data->endurance_total_min, overview_data->endurance_elapsed_min, overview_data->mission_progress_pct, overview_data->dist_covered, overview_data->dist_travelled, overview_data->battery_voltage, overview_data->battery_current, overview_data->battery_rem_capacity, overview_data->battery_charge, overview_data->battery_soh, overview_data->battery_temp_c, overview_data->rem_cap_kwh, overview_data->full_cap_kwh, overview_data->charging_state, overview_data->health_status, overview_data->water_temp, overview_data->salinity, overview_data->sound_velocity, overview_data->water_density, overview_data->current_speed, overview_data->current_direction);
}

/**
 * @brief Encode a overview_data struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param overview_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_overview_data_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_overview_data_t* overview_data)
{
    return mavlink_msg_overview_data_pack_chan(system_id, component_id, chan, msg, overview_data->control_mode, overview_data->latitude, overview_data->longitude, overview_data->depth, overview_data->altitude, overview_data->speed, overview_data->roll_angle, overview_data->pitch_angle, overview_data->yaw_angle, overview_data->sog, overview_data->cog, overview_data->vel_e, overview_data->vel_n, overview_data->mission_name, overview_data->mission_state, overview_data->autonomy_status, overview_data->runtime_sec, overview_data->current_waypoint, overview_data->total_waypoints, overview_data->completed_waypoints, overview_data->current_leg, overview_data->leg_time_sec, overview_data->safety_radius_m, overview_data->endurance_total_min, overview_data->endurance_elapsed_min, overview_data->mission_progress_pct, overview_data->dist_covered, overview_data->dist_travelled, overview_data->battery_voltage, overview_data->battery_current, overview_data->battery_rem_capacity, overview_data->battery_charge, overview_data->battery_soh, overview_data->battery_temp_c, overview_data->rem_cap_kwh, overview_data->full_cap_kwh, overview_data->charging_state, overview_data->health_status, overview_data->water_temp, overview_data->salinity, overview_data->sound_velocity, overview_data->water_density, overview_data->current_speed, overview_data->current_direction);
}

/**
 * @brief Encode a overview_data struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param overview_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_overview_data_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_overview_data_t* overview_data)
{
    return mavlink_msg_overview_data_pack_status(system_id, component_id, _status, msg,  overview_data->control_mode, overview_data->latitude, overview_data->longitude, overview_data->depth, overview_data->altitude, overview_data->speed, overview_data->roll_angle, overview_data->pitch_angle, overview_data->yaw_angle, overview_data->sog, overview_data->cog, overview_data->vel_e, overview_data->vel_n, overview_data->mission_name, overview_data->mission_state, overview_data->autonomy_status, overview_data->runtime_sec, overview_data->current_waypoint, overview_data->total_waypoints, overview_data->completed_waypoints, overview_data->current_leg, overview_data->leg_time_sec, overview_data->safety_radius_m, overview_data->endurance_total_min, overview_data->endurance_elapsed_min, overview_data->mission_progress_pct, overview_data->dist_covered, overview_data->dist_travelled, overview_data->battery_voltage, overview_data->battery_current, overview_data->battery_rem_capacity, overview_data->battery_charge, overview_data->battery_soh, overview_data->battery_temp_c, overview_data->rem_cap_kwh, overview_data->full_cap_kwh, overview_data->charging_state, overview_data->health_status, overview_data->water_temp, overview_data->salinity, overview_data->sound_velocity, overview_data->water_density, overview_data->current_speed, overview_data->current_direction);
}

/**
 * @brief Send a overview_data message
 * @param chan MAVLink channel to send the message
 *
 * @param control_mode  Guidance / control state
 * @param latitude [deg] Vehicle latitude
 * @param longitude [deg] Vehicle longitude
 * @param depth [m] Depth (diving / Dak)
 * @param altitude [m] Altitude above seabed (Dbk)
 * @param speed [m/s] Vehicle speed
 * @param roll_angle [deg] Roll
 * @param pitch_angle [deg] Pitch
 * @param yaw_angle [deg] Yaw / heading
 * @param sog [m/s] Speed over ground
 * @param cog [deg] Course over ground
 * @param vel_e [m/s] East velocity
 * @param vel_n [m/s] North velocity
 * @param mission_name  Mission name
 * @param mission_state  Mission phase / state
 * @param autonomy_status  Autonomy status
 * @param runtime_sec [s] Mission runtime
 * @param current_waypoint  Current waypoint index
 * @param total_waypoints  Total waypoints
 * @param completed_waypoints  Completed waypoints
 * @param current_leg  Current leg number
 * @param leg_time_sec [s] Current leg elapsed time
 * @param safety_radius_m [m] Safety radius
 * @param endurance_total_min  Total endurance
 * @param endurance_elapsed_min  Elapsed endurance
 * @param mission_progress_pct [%] Mission progress
 * @param dist_covered [m] Covered distance along plan
 * @param dist_travelled [m] Total distance travelled
 * @param battery_voltage [mV] Battery voltage
 * @param battery_current [cA] Battery current
 * @param battery_rem_capacity [Ah] Remaining capacity
 * @param battery_charge [%] SOC
 * @param battery_soh [%] SOH
 * @param battery_temp_c [degC] Battery temperature
 * @param rem_cap_kwh  Remaining energy
 * @param full_cap_kwh  Full energy capacity
 * @param charging_state  Charging state
 * @param health_status  Battery / energy health
 * @param water_temp [degC] Water temperature
 * @param salinity [%] Water salinity
 * @param sound_velocity [m/s] Sound velocity
 * @param water_density  Water density
 * @param current_speed [m/s] Water current speed
 * @param current_direction [deg] Water current direction
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_overview_data_send(mavlink_channel_t chan, uint16_t control_mode, double latitude, double longitude, float depth, float altitude, float speed, float roll_angle, float pitch_angle, float yaw_angle, float sog, float cog, float vel_e, float vel_n, const char *mission_name, const char *mission_state, uint8_t autonomy_status, uint32_t runtime_sec, uint16_t current_waypoint, uint16_t total_waypoints, uint16_t completed_waypoints, uint16_t current_leg, uint16_t leg_time_sec, float safety_radius_m, uint16_t endurance_total_min, uint16_t endurance_elapsed_min, uint8_t mission_progress_pct, float dist_covered, float dist_travelled, float battery_voltage, uint16_t battery_current, uint16_t battery_rem_capacity, uint8_t battery_charge, uint8_t battery_soh, float battery_temp_c, float rem_cap_kwh, float full_cap_kwh, uint8_t charging_state, uint8_t health_status, float water_temp, float salinity, float sound_velocity, float water_density, float current_speed, float current_direction)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OVERVIEW_DATA_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_float(buf, 16, depth);
    _mav_put_float(buf, 20, altitude);
    _mav_put_float(buf, 24, speed);
    _mav_put_float(buf, 28, roll_angle);
    _mav_put_float(buf, 32, pitch_angle);
    _mav_put_float(buf, 36, yaw_angle);
    _mav_put_float(buf, 40, sog);
    _mav_put_float(buf, 44, cog);
    _mav_put_float(buf, 48, vel_e);
    _mav_put_float(buf, 52, vel_n);
    _mav_put_uint32_t(buf, 56, runtime_sec);
    _mav_put_float(buf, 60, safety_radius_m);
    _mav_put_float(buf, 64, dist_covered);
    _mav_put_float(buf, 68, dist_travelled);
    _mav_put_float(buf, 72, battery_voltage);
    _mav_put_float(buf, 76, battery_temp_c);
    _mav_put_float(buf, 80, rem_cap_kwh);
    _mav_put_float(buf, 84, full_cap_kwh);
    _mav_put_float(buf, 88, water_temp);
    _mav_put_float(buf, 92, salinity);
    _mav_put_float(buf, 96, sound_velocity);
    _mav_put_float(buf, 100, water_density);
    _mav_put_float(buf, 104, current_speed);
    _mav_put_float(buf, 108, current_direction);
    _mav_put_uint16_t(buf, 112, control_mode);
    _mav_put_uint16_t(buf, 114, current_waypoint);
    _mav_put_uint16_t(buf, 116, total_waypoints);
    _mav_put_uint16_t(buf, 118, completed_waypoints);
    _mav_put_uint16_t(buf, 120, current_leg);
    _mav_put_uint16_t(buf, 122, leg_time_sec);
    _mav_put_uint16_t(buf, 124, endurance_total_min);
    _mav_put_uint16_t(buf, 126, endurance_elapsed_min);
    _mav_put_uint16_t(buf, 128, battery_current);
    _mav_put_uint16_t(buf, 130, battery_rem_capacity);
    _mav_put_uint8_t(buf, 180, autonomy_status);
    _mav_put_uint8_t(buf, 181, mission_progress_pct);
    _mav_put_uint8_t(buf, 182, battery_charge);
    _mav_put_uint8_t(buf, 183, battery_soh);
    _mav_put_uint8_t(buf, 184, charging_state);
    _mav_put_uint8_t(buf, 185, health_status);
    _mav_put_char_array(buf, 132, mission_name, 32);
    _mav_put_char_array(buf, 164, mission_state, 16);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OVERVIEW_DATA, buf, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
#else
    mavlink_overview_data_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.depth = depth;
    packet.altitude = altitude;
    packet.speed = speed;
    packet.roll_angle = roll_angle;
    packet.pitch_angle = pitch_angle;
    packet.yaw_angle = yaw_angle;
    packet.sog = sog;
    packet.cog = cog;
    packet.vel_e = vel_e;
    packet.vel_n = vel_n;
    packet.runtime_sec = runtime_sec;
    packet.safety_radius_m = safety_radius_m;
    packet.dist_covered = dist_covered;
    packet.dist_travelled = dist_travelled;
    packet.battery_voltage = battery_voltage;
    packet.battery_temp_c = battery_temp_c;
    packet.rem_cap_kwh = rem_cap_kwh;
    packet.full_cap_kwh = full_cap_kwh;
    packet.water_temp = water_temp;
    packet.salinity = salinity;
    packet.sound_velocity = sound_velocity;
    packet.water_density = water_density;
    packet.current_speed = current_speed;
    packet.current_direction = current_direction;
    packet.control_mode = control_mode;
    packet.current_waypoint = current_waypoint;
    packet.total_waypoints = total_waypoints;
    packet.completed_waypoints = completed_waypoints;
    packet.current_leg = current_leg;
    packet.leg_time_sec = leg_time_sec;
    packet.endurance_total_min = endurance_total_min;
    packet.endurance_elapsed_min = endurance_elapsed_min;
    packet.battery_current = battery_current;
    packet.battery_rem_capacity = battery_rem_capacity;
    packet.autonomy_status = autonomy_status;
    packet.mission_progress_pct = mission_progress_pct;
    packet.battery_charge = battery_charge;
    packet.battery_soh = battery_soh;
    packet.charging_state = charging_state;
    packet.health_status = health_status;
    mav_array_memcpy(packet.mission_name, mission_name, sizeof(char)*32);
    mav_array_memcpy(packet.mission_state, mission_state, sizeof(char)*16);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OVERVIEW_DATA, (const char *)&packet, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
#endif
}

/**
 * @brief Send a overview_data message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_overview_data_send_struct(mavlink_channel_t chan, const mavlink_overview_data_t* overview_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_overview_data_send(chan, overview_data->control_mode, overview_data->latitude, overview_data->longitude, overview_data->depth, overview_data->altitude, overview_data->speed, overview_data->roll_angle, overview_data->pitch_angle, overview_data->yaw_angle, overview_data->sog, overview_data->cog, overview_data->vel_e, overview_data->vel_n, overview_data->mission_name, overview_data->mission_state, overview_data->autonomy_status, overview_data->runtime_sec, overview_data->current_waypoint, overview_data->total_waypoints, overview_data->completed_waypoints, overview_data->current_leg, overview_data->leg_time_sec, overview_data->safety_radius_m, overview_data->endurance_total_min, overview_data->endurance_elapsed_min, overview_data->mission_progress_pct, overview_data->dist_covered, overview_data->dist_travelled, overview_data->battery_voltage, overview_data->battery_current, overview_data->battery_rem_capacity, overview_data->battery_charge, overview_data->battery_soh, overview_data->battery_temp_c, overview_data->rem_cap_kwh, overview_data->full_cap_kwh, overview_data->charging_state, overview_data->health_status, overview_data->water_temp, overview_data->salinity, overview_data->sound_velocity, overview_data->water_density, overview_data->current_speed, overview_data->current_direction);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OVERVIEW_DATA, (const char *)overview_data, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
#endif
}

#if MAVLINK_MSG_ID_OVERVIEW_DATA_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_overview_data_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint16_t control_mode, double latitude, double longitude, float depth, float altitude, float speed, float roll_angle, float pitch_angle, float yaw_angle, float sog, float cog, float vel_e, float vel_n, const char *mission_name, const char *mission_state, uint8_t autonomy_status, uint32_t runtime_sec, uint16_t current_waypoint, uint16_t total_waypoints, uint16_t completed_waypoints, uint16_t current_leg, uint16_t leg_time_sec, float safety_radius_m, uint16_t endurance_total_min, uint16_t endurance_elapsed_min, uint8_t mission_progress_pct, float dist_covered, float dist_travelled, float battery_voltage, uint16_t battery_current, uint16_t battery_rem_capacity, uint8_t battery_charge, uint8_t battery_soh, float battery_temp_c, float rem_cap_kwh, float full_cap_kwh, uint8_t charging_state, uint8_t health_status, float water_temp, float salinity, float sound_velocity, float water_density, float current_speed, float current_direction)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_float(buf, 16, depth);
    _mav_put_float(buf, 20, altitude);
    _mav_put_float(buf, 24, speed);
    _mav_put_float(buf, 28, roll_angle);
    _mav_put_float(buf, 32, pitch_angle);
    _mav_put_float(buf, 36, yaw_angle);
    _mav_put_float(buf, 40, sog);
    _mav_put_float(buf, 44, cog);
    _mav_put_float(buf, 48, vel_e);
    _mav_put_float(buf, 52, vel_n);
    _mav_put_uint32_t(buf, 56, runtime_sec);
    _mav_put_float(buf, 60, safety_radius_m);
    _mav_put_float(buf, 64, dist_covered);
    _mav_put_float(buf, 68, dist_travelled);
    _mav_put_float(buf, 72, battery_voltage);
    _mav_put_float(buf, 76, battery_temp_c);
    _mav_put_float(buf, 80, rem_cap_kwh);
    _mav_put_float(buf, 84, full_cap_kwh);
    _mav_put_float(buf, 88, water_temp);
    _mav_put_float(buf, 92, salinity);
    _mav_put_float(buf, 96, sound_velocity);
    _mav_put_float(buf, 100, water_density);
    _mav_put_float(buf, 104, current_speed);
    _mav_put_float(buf, 108, current_direction);
    _mav_put_uint16_t(buf, 112, control_mode);
    _mav_put_uint16_t(buf, 114, current_waypoint);
    _mav_put_uint16_t(buf, 116, total_waypoints);
    _mav_put_uint16_t(buf, 118, completed_waypoints);
    _mav_put_uint16_t(buf, 120, current_leg);
    _mav_put_uint16_t(buf, 122, leg_time_sec);
    _mav_put_uint16_t(buf, 124, endurance_total_min);
    _mav_put_uint16_t(buf, 126, endurance_elapsed_min);
    _mav_put_uint16_t(buf, 128, battery_current);
    _mav_put_uint16_t(buf, 130, battery_rem_capacity);
    _mav_put_uint8_t(buf, 180, autonomy_status);
    _mav_put_uint8_t(buf, 181, mission_progress_pct);
    _mav_put_uint8_t(buf, 182, battery_charge);
    _mav_put_uint8_t(buf, 183, battery_soh);
    _mav_put_uint8_t(buf, 184, charging_state);
    _mav_put_uint8_t(buf, 185, health_status);
    _mav_put_char_array(buf, 132, mission_name, 32);
    _mav_put_char_array(buf, 164, mission_state, 16);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OVERVIEW_DATA, buf, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
#else
    mavlink_overview_data_t *packet = (mavlink_overview_data_t *)msgbuf;
    packet->latitude = latitude;
    packet->longitude = longitude;
    packet->depth = depth;
    packet->altitude = altitude;
    packet->speed = speed;
    packet->roll_angle = roll_angle;
    packet->pitch_angle = pitch_angle;
    packet->yaw_angle = yaw_angle;
    packet->sog = sog;
    packet->cog = cog;
    packet->vel_e = vel_e;
    packet->vel_n = vel_n;
    packet->runtime_sec = runtime_sec;
    packet->safety_radius_m = safety_radius_m;
    packet->dist_covered = dist_covered;
    packet->dist_travelled = dist_travelled;
    packet->battery_voltage = battery_voltage;
    packet->battery_temp_c = battery_temp_c;
    packet->rem_cap_kwh = rem_cap_kwh;
    packet->full_cap_kwh = full_cap_kwh;
    packet->water_temp = water_temp;
    packet->salinity = salinity;
    packet->sound_velocity = sound_velocity;
    packet->water_density = water_density;
    packet->current_speed = current_speed;
    packet->current_direction = current_direction;
    packet->control_mode = control_mode;
    packet->current_waypoint = current_waypoint;
    packet->total_waypoints = total_waypoints;
    packet->completed_waypoints = completed_waypoints;
    packet->current_leg = current_leg;
    packet->leg_time_sec = leg_time_sec;
    packet->endurance_total_min = endurance_total_min;
    packet->endurance_elapsed_min = endurance_elapsed_min;
    packet->battery_current = battery_current;
    packet->battery_rem_capacity = battery_rem_capacity;
    packet->autonomy_status = autonomy_status;
    packet->mission_progress_pct = mission_progress_pct;
    packet->battery_charge = battery_charge;
    packet->battery_soh = battery_soh;
    packet->charging_state = charging_state;
    packet->health_status = health_status;
    mav_array_memcpy(packet->mission_name, mission_name, sizeof(char)*32);
    mav_array_memcpy(packet->mission_state, mission_state, sizeof(char)*16);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OVERVIEW_DATA, (const char *)packet, MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN, MAVLINK_MSG_ID_OVERVIEW_DATA_CRC);
#endif
}
#endif

#endif

// MESSAGE OVERVIEW_DATA UNPACKING


/**
 * @brief Get field control_mode from overview_data message
 *
 * @return  Guidance / control state
 */
static inline uint16_t mavlink_msg_overview_data_get_control_mode(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  112);
}

/**
 * @brief Get field latitude from overview_data message
 *
 * @return [deg] Vehicle latitude
 */
static inline double mavlink_msg_overview_data_get_latitude(const mavlink_message_t* msg)
{
    return _MAV_RETURN_double(msg,  0);
}

/**
 * @brief Get field longitude from overview_data message
 *
 * @return [deg] Vehicle longitude
 */
static inline double mavlink_msg_overview_data_get_longitude(const mavlink_message_t* msg)
{
    return _MAV_RETURN_double(msg,  8);
}

/**
 * @brief Get field depth from overview_data message
 *
 * @return [m] Depth (diving / Dak)
 */
static inline float mavlink_msg_overview_data_get_depth(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  16);
}

/**
 * @brief Get field altitude from overview_data message
 *
 * @return [m] Altitude above seabed (Dbk)
 */
static inline float mavlink_msg_overview_data_get_altitude(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  20);
}

/**
 * @brief Get field speed from overview_data message
 *
 * @return [m/s] Vehicle speed
 */
static inline float mavlink_msg_overview_data_get_speed(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  24);
}

/**
 * @brief Get field roll_angle from overview_data message
 *
 * @return [deg] Roll
 */
static inline float mavlink_msg_overview_data_get_roll_angle(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  28);
}

/**
 * @brief Get field pitch_angle from overview_data message
 *
 * @return [deg] Pitch
 */
static inline float mavlink_msg_overview_data_get_pitch_angle(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  32);
}

/**
 * @brief Get field yaw_angle from overview_data message
 *
 * @return [deg] Yaw / heading
 */
static inline float mavlink_msg_overview_data_get_yaw_angle(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  36);
}

/**
 * @brief Get field sog from overview_data message
 *
 * @return [m/s] Speed over ground
 */
static inline float mavlink_msg_overview_data_get_sog(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  40);
}

/**
 * @brief Get field cog from overview_data message
 *
 * @return [deg] Course over ground
 */
static inline float mavlink_msg_overview_data_get_cog(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  44);
}

/**
 * @brief Get field vel_e from overview_data message
 *
 * @return [m/s] East velocity
 */
static inline float mavlink_msg_overview_data_get_vel_e(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  48);
}

/**
 * @brief Get field vel_n from overview_data message
 *
 * @return [m/s] North velocity
 */
static inline float mavlink_msg_overview_data_get_vel_n(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  52);
}

/**
 * @brief Get field mission_name from overview_data message
 *
 * @return  Mission name
 */
static inline uint16_t mavlink_msg_overview_data_get_mission_name(const mavlink_message_t* msg, char *mission_name)
{
    return _MAV_RETURN_char_array(msg, mission_name, 32,  132);
}

/**
 * @brief Get field mission_state from overview_data message
 *
 * @return  Mission phase / state
 */
static inline uint16_t mavlink_msg_overview_data_get_mission_state(const mavlink_message_t* msg, char *mission_state)
{
    return _MAV_RETURN_char_array(msg, mission_state, 16,  164);
}

/**
 * @brief Get field autonomy_status from overview_data message
 *
 * @return  Autonomy status
 */
static inline uint8_t mavlink_msg_overview_data_get_autonomy_status(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  180);
}

/**
 * @brief Get field runtime_sec from overview_data message
 *
 * @return [s] Mission runtime
 */
static inline uint32_t mavlink_msg_overview_data_get_runtime_sec(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  56);
}

/**
 * @brief Get field current_waypoint from overview_data message
 *
 * @return  Current waypoint index
 */
static inline uint16_t mavlink_msg_overview_data_get_current_waypoint(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  114);
}

/**
 * @brief Get field total_waypoints from overview_data message
 *
 * @return  Total waypoints
 */
static inline uint16_t mavlink_msg_overview_data_get_total_waypoints(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  116);
}

/**
 * @brief Get field completed_waypoints from overview_data message
 *
 * @return  Completed waypoints
 */
static inline uint16_t mavlink_msg_overview_data_get_completed_waypoints(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  118);
}

/**
 * @brief Get field current_leg from overview_data message
 *
 * @return  Current leg number
 */
static inline uint16_t mavlink_msg_overview_data_get_current_leg(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  120);
}

/**
 * @brief Get field leg_time_sec from overview_data message
 *
 * @return [s] Current leg elapsed time
 */
static inline uint16_t mavlink_msg_overview_data_get_leg_time_sec(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  122);
}

/**
 * @brief Get field safety_radius_m from overview_data message
 *
 * @return [m] Safety radius
 */
static inline float mavlink_msg_overview_data_get_safety_radius_m(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  60);
}

/**
 * @brief Get field endurance_total_min from overview_data message
 *
 * @return  Total endurance
 */
static inline uint16_t mavlink_msg_overview_data_get_endurance_total_min(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  124);
}

/**
 * @brief Get field endurance_elapsed_min from overview_data message
 *
 * @return  Elapsed endurance
 */
static inline uint16_t mavlink_msg_overview_data_get_endurance_elapsed_min(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  126);
}

/**
 * @brief Get field mission_progress_pct from overview_data message
 *
 * @return [%] Mission progress
 */
static inline uint8_t mavlink_msg_overview_data_get_mission_progress_pct(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  181);
}

/**
 * @brief Get field dist_covered from overview_data message
 *
 * @return [m] Covered distance along plan
 */
static inline float mavlink_msg_overview_data_get_dist_covered(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  64);
}

/**
 * @brief Get field dist_travelled from overview_data message
 *
 * @return [m] Total distance travelled
 */
static inline float mavlink_msg_overview_data_get_dist_travelled(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  68);
}

/**
 * @brief Get field battery_voltage from overview_data message
 *
 * @return [mV] Battery voltage
 */
static inline float mavlink_msg_overview_data_get_battery_voltage(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  72);
}

/**
 * @brief Get field battery_current from overview_data message
 *
 * @return [cA] Battery current
 */
static inline uint16_t mavlink_msg_overview_data_get_battery_current(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  128);
}

/**
 * @brief Get field battery_rem_capacity from overview_data message
 *
 * @return [Ah] Remaining capacity
 */
static inline uint16_t mavlink_msg_overview_data_get_battery_rem_capacity(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  130);
}

/**
 * @brief Get field battery_charge from overview_data message
 *
 * @return [%] SOC
 */
static inline uint8_t mavlink_msg_overview_data_get_battery_charge(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  182);
}

/**
 * @brief Get field battery_soh from overview_data message
 *
 * @return [%] SOH
 */
static inline uint8_t mavlink_msg_overview_data_get_battery_soh(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  183);
}

/**
 * @brief Get field battery_temp_c from overview_data message
 *
 * @return [degC] Battery temperature
 */
static inline float mavlink_msg_overview_data_get_battery_temp_c(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  76);
}

/**
 * @brief Get field rem_cap_kwh from overview_data message
 *
 * @return  Remaining energy
 */
static inline float mavlink_msg_overview_data_get_rem_cap_kwh(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  80);
}

/**
 * @brief Get field full_cap_kwh from overview_data message
 *
 * @return  Full energy capacity
 */
static inline float mavlink_msg_overview_data_get_full_cap_kwh(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  84);
}

/**
 * @brief Get field charging_state from overview_data message
 *
 * @return  Charging state
 */
static inline uint8_t mavlink_msg_overview_data_get_charging_state(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  184);
}

/**
 * @brief Get field health_status from overview_data message
 *
 * @return  Battery / energy health
 */
static inline uint8_t mavlink_msg_overview_data_get_health_status(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  185);
}

/**
 * @brief Get field water_temp from overview_data message
 *
 * @return [degC] Water temperature
 */
static inline float mavlink_msg_overview_data_get_water_temp(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  88);
}

/**
 * @brief Get field salinity from overview_data message
 *
 * @return [%] Water salinity
 */
static inline float mavlink_msg_overview_data_get_salinity(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  92);
}

/**
 * @brief Get field sound_velocity from overview_data message
 *
 * @return [m/s] Sound velocity
 */
static inline float mavlink_msg_overview_data_get_sound_velocity(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  96);
}

/**
 * @brief Get field water_density from overview_data message
 *
 * @return  Water density
 */
static inline float mavlink_msg_overview_data_get_water_density(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  100);
}

/**
 * @brief Get field current_speed from overview_data message
 *
 * @return [m/s] Water current speed
 */
static inline float mavlink_msg_overview_data_get_current_speed(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  104);
}

/**
 * @brief Get field current_direction from overview_data message
 *
 * @return [deg] Water current direction
 */
static inline float mavlink_msg_overview_data_get_current_direction(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  108);
}

/**
 * @brief Decode a overview_data message into a struct
 *
 * @param msg The message to decode
 * @param overview_data C-struct to decode the message contents into
 */
static inline void mavlink_msg_overview_data_decode(const mavlink_message_t* msg, mavlink_overview_data_t* overview_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    overview_data->latitude = mavlink_msg_overview_data_get_latitude(msg);
    overview_data->longitude = mavlink_msg_overview_data_get_longitude(msg);
    overview_data->depth = mavlink_msg_overview_data_get_depth(msg);
    overview_data->altitude = mavlink_msg_overview_data_get_altitude(msg);
    overview_data->speed = mavlink_msg_overview_data_get_speed(msg);
    overview_data->roll_angle = mavlink_msg_overview_data_get_roll_angle(msg);
    overview_data->pitch_angle = mavlink_msg_overview_data_get_pitch_angle(msg);
    overview_data->yaw_angle = mavlink_msg_overview_data_get_yaw_angle(msg);
    overview_data->sog = mavlink_msg_overview_data_get_sog(msg);
    overview_data->cog = mavlink_msg_overview_data_get_cog(msg);
    overview_data->vel_e = mavlink_msg_overview_data_get_vel_e(msg);
    overview_data->vel_n = mavlink_msg_overview_data_get_vel_n(msg);
    overview_data->runtime_sec = mavlink_msg_overview_data_get_runtime_sec(msg);
    overview_data->safety_radius_m = mavlink_msg_overview_data_get_safety_radius_m(msg);
    overview_data->dist_covered = mavlink_msg_overview_data_get_dist_covered(msg);
    overview_data->dist_travelled = mavlink_msg_overview_data_get_dist_travelled(msg);
    overview_data->battery_voltage = mavlink_msg_overview_data_get_battery_voltage(msg);
    overview_data->battery_temp_c = mavlink_msg_overview_data_get_battery_temp_c(msg);
    overview_data->rem_cap_kwh = mavlink_msg_overview_data_get_rem_cap_kwh(msg);
    overview_data->full_cap_kwh = mavlink_msg_overview_data_get_full_cap_kwh(msg);
    overview_data->water_temp = mavlink_msg_overview_data_get_water_temp(msg);
    overview_data->salinity = mavlink_msg_overview_data_get_salinity(msg);
    overview_data->sound_velocity = mavlink_msg_overview_data_get_sound_velocity(msg);
    overview_data->water_density = mavlink_msg_overview_data_get_water_density(msg);
    overview_data->current_speed = mavlink_msg_overview_data_get_current_speed(msg);
    overview_data->current_direction = mavlink_msg_overview_data_get_current_direction(msg);
    overview_data->control_mode = mavlink_msg_overview_data_get_control_mode(msg);
    overview_data->current_waypoint = mavlink_msg_overview_data_get_current_waypoint(msg);
    overview_data->total_waypoints = mavlink_msg_overview_data_get_total_waypoints(msg);
    overview_data->completed_waypoints = mavlink_msg_overview_data_get_completed_waypoints(msg);
    overview_data->current_leg = mavlink_msg_overview_data_get_current_leg(msg);
    overview_data->leg_time_sec = mavlink_msg_overview_data_get_leg_time_sec(msg);
    overview_data->endurance_total_min = mavlink_msg_overview_data_get_endurance_total_min(msg);
    overview_data->endurance_elapsed_min = mavlink_msg_overview_data_get_endurance_elapsed_min(msg);
    overview_data->battery_current = mavlink_msg_overview_data_get_battery_current(msg);
    overview_data->battery_rem_capacity = mavlink_msg_overview_data_get_battery_rem_capacity(msg);
    mavlink_msg_overview_data_get_mission_name(msg, overview_data->mission_name);
    mavlink_msg_overview_data_get_mission_state(msg, overview_data->mission_state);
    overview_data->autonomy_status = mavlink_msg_overview_data_get_autonomy_status(msg);
    overview_data->mission_progress_pct = mavlink_msg_overview_data_get_mission_progress_pct(msg);
    overview_data->battery_charge = mavlink_msg_overview_data_get_battery_charge(msg);
    overview_data->battery_soh = mavlink_msg_overview_data_get_battery_soh(msg);
    overview_data->charging_state = mavlink_msg_overview_data_get_charging_state(msg);
    overview_data->health_status = mavlink_msg_overview_data_get_health_status(msg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_OVERVIEW_DATA_LEN ? msg->len : MAVLINK_MSG_ID_OVERVIEW_DATA_LEN;
    memset(overview_data, 0, MAVLINK_MSG_ID_OVERVIEW_DATA_LEN);
    memcpy(overview_data, _MAV_PAYLOAD(msg), len);
#endif
}
