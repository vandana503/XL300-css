#pragma once
// MESSAGE SCALED_IMU PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_SCALED_IMU 50026


typedef struct __mavlink_scaled_imu_t {
 double latitude; /*< [degE7] Latitude.*/
 double longitude; /*< [degE7] Longitude.*/
 double height; /*< [m] Height.*/
 uint32_t time_boot_ms; /*< [ms] Timestamp (time since system boot).*/
 float velocity_north; /*< [m/s] velocity north*/
 float velocity_east; /*< [m/s] velocity east*/
 float velocity_down; /*< [m/s] velocity down*/
 float xacc; /*< [m/s/s] body acceleration around X axis*/
 float yacc; /*< [m/s/s] body acceleration around Y axis*/
 float zacc; /*< [m/s/s] body acceleration around Z axis*/
 float roll; /*< [rad] Roll angle.*/
 float pitch; /*< [rad] Pitch angle.*/
 float yaw; /*< [rad] Yaw angle.*/
 float xang; /*< [rad/s] Angular velocity around X axis*/
 float yang; /*< [rad/s] Angular velocity around Y axis*/
 float zang; /*< [rad/s] Angular velocity around Z axis*/
 float lat_dev; /*< [m] latitude standard deviation*/
 float lng_dev; /*< [m] longitude standard deviation*/
 float height_dev; /*< [m] height standard deviation*/
 uint16_t system_status; /*<  bitwise flags*/
 uint16_t filter_status; /*<  bitwise flags*/
 int16_t gps_fix; /*<  gps fixed, 0: no fix. 1: gsp fix.*/
 uint8_t imu_type; /*<  IMU type used in vehicle*/
} mavlink_scaled_imu_t;

#define MAVLINK_MSG_ID_SCALED_IMU_LEN 95
#define MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN 95
#define MAVLINK_MSG_ID_50026_LEN 95
#define MAVLINK_MSG_ID_50026_MIN_LEN 95

#define MAVLINK_MSG_ID_SCALED_IMU_CRC 83
#define MAVLINK_MSG_ID_50026_CRC 83



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_SCALED_IMU { \
    50026, \
    "SCALED_IMU", \
    23, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 24, offsetof(mavlink_scaled_imu_t, time_boot_ms) }, \
         { "imu_type", NULL, MAVLINK_TYPE_UINT8_T, 0, 94, offsetof(mavlink_scaled_imu_t, imu_type) }, \
         { "system_status", NULL, MAVLINK_TYPE_UINT16_T, 0, 88, offsetof(mavlink_scaled_imu_t, system_status) }, \
         { "filter_status", NULL, MAVLINK_TYPE_UINT16_T, 0, 90, offsetof(mavlink_scaled_imu_t, filter_status) }, \
         { "latitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 0, offsetof(mavlink_scaled_imu_t, latitude) }, \
         { "longitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 8, offsetof(mavlink_scaled_imu_t, longitude) }, \
         { "height", NULL, MAVLINK_TYPE_DOUBLE, 0, 16, offsetof(mavlink_scaled_imu_t, height) }, \
         { "velocity_north", NULL, MAVLINK_TYPE_FLOAT, 0, 28, offsetof(mavlink_scaled_imu_t, velocity_north) }, \
         { "velocity_east", NULL, MAVLINK_TYPE_FLOAT, 0, 32, offsetof(mavlink_scaled_imu_t, velocity_east) }, \
         { "velocity_down", NULL, MAVLINK_TYPE_FLOAT, 0, 36, offsetof(mavlink_scaled_imu_t, velocity_down) }, \
         { "xacc", NULL, MAVLINK_TYPE_FLOAT, 0, 40, offsetof(mavlink_scaled_imu_t, xacc) }, \
         { "yacc", NULL, MAVLINK_TYPE_FLOAT, 0, 44, offsetof(mavlink_scaled_imu_t, yacc) }, \
         { "zacc", NULL, MAVLINK_TYPE_FLOAT, 0, 48, offsetof(mavlink_scaled_imu_t, zacc) }, \
         { "roll", NULL, MAVLINK_TYPE_FLOAT, 0, 52, offsetof(mavlink_scaled_imu_t, roll) }, \
         { "pitch", NULL, MAVLINK_TYPE_FLOAT, 0, 56, offsetof(mavlink_scaled_imu_t, pitch) }, \
         { "yaw", NULL, MAVLINK_TYPE_FLOAT, 0, 60, offsetof(mavlink_scaled_imu_t, yaw) }, \
         { "xang", NULL, MAVLINK_TYPE_FLOAT, 0, 64, offsetof(mavlink_scaled_imu_t, xang) }, \
         { "yang", NULL, MAVLINK_TYPE_FLOAT, 0, 68, offsetof(mavlink_scaled_imu_t, yang) }, \
         { "zang", NULL, MAVLINK_TYPE_FLOAT, 0, 72, offsetof(mavlink_scaled_imu_t, zang) }, \
         { "lat_dev", NULL, MAVLINK_TYPE_FLOAT, 0, 76, offsetof(mavlink_scaled_imu_t, lat_dev) }, \
         { "lng_dev", NULL, MAVLINK_TYPE_FLOAT, 0, 80, offsetof(mavlink_scaled_imu_t, lng_dev) }, \
         { "height_dev", NULL, MAVLINK_TYPE_FLOAT, 0, 84, offsetof(mavlink_scaled_imu_t, height_dev) }, \
         { "gps_fix", NULL, MAVLINK_TYPE_INT16_T, 0, 92, offsetof(mavlink_scaled_imu_t, gps_fix) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_SCALED_IMU { \
    "SCALED_IMU", \
    23, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 24, offsetof(mavlink_scaled_imu_t, time_boot_ms) }, \
         { "imu_type", NULL, MAVLINK_TYPE_UINT8_T, 0, 94, offsetof(mavlink_scaled_imu_t, imu_type) }, \
         { "system_status", NULL, MAVLINK_TYPE_UINT16_T, 0, 88, offsetof(mavlink_scaled_imu_t, system_status) }, \
         { "filter_status", NULL, MAVLINK_TYPE_UINT16_T, 0, 90, offsetof(mavlink_scaled_imu_t, filter_status) }, \
         { "latitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 0, offsetof(mavlink_scaled_imu_t, latitude) }, \
         { "longitude", NULL, MAVLINK_TYPE_DOUBLE, 0, 8, offsetof(mavlink_scaled_imu_t, longitude) }, \
         { "height", NULL, MAVLINK_TYPE_DOUBLE, 0, 16, offsetof(mavlink_scaled_imu_t, height) }, \
         { "velocity_north", NULL, MAVLINK_TYPE_FLOAT, 0, 28, offsetof(mavlink_scaled_imu_t, velocity_north) }, \
         { "velocity_east", NULL, MAVLINK_TYPE_FLOAT, 0, 32, offsetof(mavlink_scaled_imu_t, velocity_east) }, \
         { "velocity_down", NULL, MAVLINK_TYPE_FLOAT, 0, 36, offsetof(mavlink_scaled_imu_t, velocity_down) }, \
         { "xacc", NULL, MAVLINK_TYPE_FLOAT, 0, 40, offsetof(mavlink_scaled_imu_t, xacc) }, \
         { "yacc", NULL, MAVLINK_TYPE_FLOAT, 0, 44, offsetof(mavlink_scaled_imu_t, yacc) }, \
         { "zacc", NULL, MAVLINK_TYPE_FLOAT, 0, 48, offsetof(mavlink_scaled_imu_t, zacc) }, \
         { "roll", NULL, MAVLINK_TYPE_FLOAT, 0, 52, offsetof(mavlink_scaled_imu_t, roll) }, \
         { "pitch", NULL, MAVLINK_TYPE_FLOAT, 0, 56, offsetof(mavlink_scaled_imu_t, pitch) }, \
         { "yaw", NULL, MAVLINK_TYPE_FLOAT, 0, 60, offsetof(mavlink_scaled_imu_t, yaw) }, \
         { "xang", NULL, MAVLINK_TYPE_FLOAT, 0, 64, offsetof(mavlink_scaled_imu_t, xang) }, \
         { "yang", NULL, MAVLINK_TYPE_FLOAT, 0, 68, offsetof(mavlink_scaled_imu_t, yang) }, \
         { "zang", NULL, MAVLINK_TYPE_FLOAT, 0, 72, offsetof(mavlink_scaled_imu_t, zang) }, \
         { "lat_dev", NULL, MAVLINK_TYPE_FLOAT, 0, 76, offsetof(mavlink_scaled_imu_t, lat_dev) }, \
         { "lng_dev", NULL, MAVLINK_TYPE_FLOAT, 0, 80, offsetof(mavlink_scaled_imu_t, lng_dev) }, \
         { "height_dev", NULL, MAVLINK_TYPE_FLOAT, 0, 84, offsetof(mavlink_scaled_imu_t, height_dev) }, \
         { "gps_fix", NULL, MAVLINK_TYPE_INT16_T, 0, 92, offsetof(mavlink_scaled_imu_t, gps_fix) }, \
         } \
}
#endif

/**
 * @brief Pack a scaled_imu message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Timestamp (time since system boot).
 * @param imu_type  IMU type used in vehicle
 * @param system_status  bitwise flags
 * @param filter_status  bitwise flags
 * @param latitude [degE7] Latitude.
 * @param longitude [degE7] Longitude.
 * @param height [m] Height.
 * @param velocity_north [m/s] velocity north
 * @param velocity_east [m/s] velocity east
 * @param velocity_down [m/s] velocity down
 * @param xacc [m/s/s] body acceleration around X axis
 * @param yacc [m/s/s] body acceleration around Y axis
 * @param zacc [m/s/s] body acceleration around Z axis
 * @param roll [rad] Roll angle.
 * @param pitch [rad] Pitch angle.
 * @param yaw [rad] Yaw angle.
 * @param xang [rad/s] Angular velocity around X axis
 * @param yang [rad/s] Angular velocity around Y axis
 * @param zang [rad/s] Angular velocity around Z axis
 * @param lat_dev [m] latitude standard deviation
 * @param lng_dev [m] longitude standard deviation
 * @param height_dev [m] height standard deviation
 * @param gps_fix  gps fixed, 0: no fix. 1: gsp fix.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_scaled_imu_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint8_t imu_type, uint16_t system_status, uint16_t filter_status, double latitude, double longitude, double height, float velocity_north, float velocity_east, float velocity_down, float xacc, float yacc, float zacc, float roll, float pitch, float yaw, float xang, float yang, float zang, float lat_dev, float lng_dev, float height_dev, int16_t gps_fix)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SCALED_IMU_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_double(buf, 16, height);
    _mav_put_uint32_t(buf, 24, time_boot_ms);
    _mav_put_float(buf, 28, velocity_north);
    _mav_put_float(buf, 32, velocity_east);
    _mav_put_float(buf, 36, velocity_down);
    _mav_put_float(buf, 40, xacc);
    _mav_put_float(buf, 44, yacc);
    _mav_put_float(buf, 48, zacc);
    _mav_put_float(buf, 52, roll);
    _mav_put_float(buf, 56, pitch);
    _mav_put_float(buf, 60, yaw);
    _mav_put_float(buf, 64, xang);
    _mav_put_float(buf, 68, yang);
    _mav_put_float(buf, 72, zang);
    _mav_put_float(buf, 76, lat_dev);
    _mav_put_float(buf, 80, lng_dev);
    _mav_put_float(buf, 84, height_dev);
    _mav_put_uint16_t(buf, 88, system_status);
    _mav_put_uint16_t(buf, 90, filter_status);
    _mav_put_int16_t(buf, 92, gps_fix);
    _mav_put_uint8_t(buf, 94, imu_type);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SCALED_IMU_LEN);
#else
    mavlink_scaled_imu_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.height = height;
    packet.time_boot_ms = time_boot_ms;
    packet.velocity_north = velocity_north;
    packet.velocity_east = velocity_east;
    packet.velocity_down = velocity_down;
    packet.xacc = xacc;
    packet.yacc = yacc;
    packet.zacc = zacc;
    packet.roll = roll;
    packet.pitch = pitch;
    packet.yaw = yaw;
    packet.xang = xang;
    packet.yang = yang;
    packet.zang = zang;
    packet.lat_dev = lat_dev;
    packet.lng_dev = lng_dev;
    packet.height_dev = height_dev;
    packet.system_status = system_status;
    packet.filter_status = filter_status;
    packet.gps_fix = gps_fix;
    packet.imu_type = imu_type;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SCALED_IMU_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SCALED_IMU;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
}

/**
 * @brief Pack a scaled_imu message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Timestamp (time since system boot).
 * @param imu_type  IMU type used in vehicle
 * @param system_status  bitwise flags
 * @param filter_status  bitwise flags
 * @param latitude [degE7] Latitude.
 * @param longitude [degE7] Longitude.
 * @param height [m] Height.
 * @param velocity_north [m/s] velocity north
 * @param velocity_east [m/s] velocity east
 * @param velocity_down [m/s] velocity down
 * @param xacc [m/s/s] body acceleration around X axis
 * @param yacc [m/s/s] body acceleration around Y axis
 * @param zacc [m/s/s] body acceleration around Z axis
 * @param roll [rad] Roll angle.
 * @param pitch [rad] Pitch angle.
 * @param yaw [rad] Yaw angle.
 * @param xang [rad/s] Angular velocity around X axis
 * @param yang [rad/s] Angular velocity around Y axis
 * @param zang [rad/s] Angular velocity around Z axis
 * @param lat_dev [m] latitude standard deviation
 * @param lng_dev [m] longitude standard deviation
 * @param height_dev [m] height standard deviation
 * @param gps_fix  gps fixed, 0: no fix. 1: gsp fix.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_scaled_imu_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint8_t imu_type, uint16_t system_status, uint16_t filter_status, double latitude, double longitude, double height, float velocity_north, float velocity_east, float velocity_down, float xacc, float yacc, float zacc, float roll, float pitch, float yaw, float xang, float yang, float zang, float lat_dev, float lng_dev, float height_dev, int16_t gps_fix)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SCALED_IMU_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_double(buf, 16, height);
    _mav_put_uint32_t(buf, 24, time_boot_ms);
    _mav_put_float(buf, 28, velocity_north);
    _mav_put_float(buf, 32, velocity_east);
    _mav_put_float(buf, 36, velocity_down);
    _mav_put_float(buf, 40, xacc);
    _mav_put_float(buf, 44, yacc);
    _mav_put_float(buf, 48, zacc);
    _mav_put_float(buf, 52, roll);
    _mav_put_float(buf, 56, pitch);
    _mav_put_float(buf, 60, yaw);
    _mav_put_float(buf, 64, xang);
    _mav_put_float(buf, 68, yang);
    _mav_put_float(buf, 72, zang);
    _mav_put_float(buf, 76, lat_dev);
    _mav_put_float(buf, 80, lng_dev);
    _mav_put_float(buf, 84, height_dev);
    _mav_put_uint16_t(buf, 88, system_status);
    _mav_put_uint16_t(buf, 90, filter_status);
    _mav_put_int16_t(buf, 92, gps_fix);
    _mav_put_uint8_t(buf, 94, imu_type);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SCALED_IMU_LEN);
#else
    mavlink_scaled_imu_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.height = height;
    packet.time_boot_ms = time_boot_ms;
    packet.velocity_north = velocity_north;
    packet.velocity_east = velocity_east;
    packet.velocity_down = velocity_down;
    packet.xacc = xacc;
    packet.yacc = yacc;
    packet.zacc = zacc;
    packet.roll = roll;
    packet.pitch = pitch;
    packet.yaw = yaw;
    packet.xang = xang;
    packet.yang = yang;
    packet.zang = zang;
    packet.lat_dev = lat_dev;
    packet.lng_dev = lng_dev;
    packet.height_dev = height_dev;
    packet.system_status = system_status;
    packet.filter_status = filter_status;
    packet.gps_fix = gps_fix;
    packet.imu_type = imu_type;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SCALED_IMU_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SCALED_IMU;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, 0);
#endif
}

/**
 * @brief Pack a scaled_imu message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param time_boot_ms [ms] Timestamp (time since system boot).
 * @param imu_type  IMU type used in vehicle
 * @param system_status  bitwise flags
 * @param filter_status  bitwise flags
 * @param latitude [degE7] Latitude.
 * @param longitude [degE7] Longitude.
 * @param height [m] Height.
 * @param velocity_north [m/s] velocity north
 * @param velocity_east [m/s] velocity east
 * @param velocity_down [m/s] velocity down
 * @param xacc [m/s/s] body acceleration around X axis
 * @param yacc [m/s/s] body acceleration around Y axis
 * @param zacc [m/s/s] body acceleration around Z axis
 * @param roll [rad] Roll angle.
 * @param pitch [rad] Pitch angle.
 * @param yaw [rad] Yaw angle.
 * @param xang [rad/s] Angular velocity around X axis
 * @param yang [rad/s] Angular velocity around Y axis
 * @param zang [rad/s] Angular velocity around Z axis
 * @param lat_dev [m] latitude standard deviation
 * @param lng_dev [m] longitude standard deviation
 * @param height_dev [m] height standard deviation
 * @param gps_fix  gps fixed, 0: no fix. 1: gsp fix.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_scaled_imu_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint32_t time_boot_ms,uint8_t imu_type,uint16_t system_status,uint16_t filter_status,double latitude,double longitude,double height,float velocity_north,float velocity_east,float velocity_down,float xacc,float yacc,float zacc,float roll,float pitch,float yaw,float xang,float yang,float zang,float lat_dev,float lng_dev,float height_dev,int16_t gps_fix)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SCALED_IMU_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_double(buf, 16, height);
    _mav_put_uint32_t(buf, 24, time_boot_ms);
    _mav_put_float(buf, 28, velocity_north);
    _mav_put_float(buf, 32, velocity_east);
    _mav_put_float(buf, 36, velocity_down);
    _mav_put_float(buf, 40, xacc);
    _mav_put_float(buf, 44, yacc);
    _mav_put_float(buf, 48, zacc);
    _mav_put_float(buf, 52, roll);
    _mav_put_float(buf, 56, pitch);
    _mav_put_float(buf, 60, yaw);
    _mav_put_float(buf, 64, xang);
    _mav_put_float(buf, 68, yang);
    _mav_put_float(buf, 72, zang);
    _mav_put_float(buf, 76, lat_dev);
    _mav_put_float(buf, 80, lng_dev);
    _mav_put_float(buf, 84, height_dev);
    _mav_put_uint16_t(buf, 88, system_status);
    _mav_put_uint16_t(buf, 90, filter_status);
    _mav_put_int16_t(buf, 92, gps_fix);
    _mav_put_uint8_t(buf, 94, imu_type);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SCALED_IMU_LEN);
#else
    mavlink_scaled_imu_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.height = height;
    packet.time_boot_ms = time_boot_ms;
    packet.velocity_north = velocity_north;
    packet.velocity_east = velocity_east;
    packet.velocity_down = velocity_down;
    packet.xacc = xacc;
    packet.yacc = yacc;
    packet.zacc = zacc;
    packet.roll = roll;
    packet.pitch = pitch;
    packet.yaw = yaw;
    packet.xang = xang;
    packet.yang = yang;
    packet.zang = zang;
    packet.lat_dev = lat_dev;
    packet.lng_dev = lng_dev;
    packet.height_dev = height_dev;
    packet.system_status = system_status;
    packet.filter_status = filter_status;
    packet.gps_fix = gps_fix;
    packet.imu_type = imu_type;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SCALED_IMU_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SCALED_IMU;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
}

/**
 * @brief Encode a scaled_imu struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param scaled_imu C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_scaled_imu_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_scaled_imu_t* scaled_imu)
{
    return mavlink_msg_scaled_imu_pack(system_id, component_id, msg, scaled_imu->time_boot_ms, scaled_imu->imu_type, scaled_imu->system_status, scaled_imu->filter_status, scaled_imu->latitude, scaled_imu->longitude, scaled_imu->height, scaled_imu->velocity_north, scaled_imu->velocity_east, scaled_imu->velocity_down, scaled_imu->xacc, scaled_imu->yacc, scaled_imu->zacc, scaled_imu->roll, scaled_imu->pitch, scaled_imu->yaw, scaled_imu->xang, scaled_imu->yang, scaled_imu->zang, scaled_imu->lat_dev, scaled_imu->lng_dev, scaled_imu->height_dev, scaled_imu->gps_fix);
}

/**
 * @brief Encode a scaled_imu struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param scaled_imu C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_scaled_imu_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_scaled_imu_t* scaled_imu)
{
    return mavlink_msg_scaled_imu_pack_chan(system_id, component_id, chan, msg, scaled_imu->time_boot_ms, scaled_imu->imu_type, scaled_imu->system_status, scaled_imu->filter_status, scaled_imu->latitude, scaled_imu->longitude, scaled_imu->height, scaled_imu->velocity_north, scaled_imu->velocity_east, scaled_imu->velocity_down, scaled_imu->xacc, scaled_imu->yacc, scaled_imu->zacc, scaled_imu->roll, scaled_imu->pitch, scaled_imu->yaw, scaled_imu->xang, scaled_imu->yang, scaled_imu->zang, scaled_imu->lat_dev, scaled_imu->lng_dev, scaled_imu->height_dev, scaled_imu->gps_fix);
}

/**
 * @brief Encode a scaled_imu struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param scaled_imu C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_scaled_imu_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_scaled_imu_t* scaled_imu)
{
    return mavlink_msg_scaled_imu_pack_status(system_id, component_id, _status, msg,  scaled_imu->time_boot_ms, scaled_imu->imu_type, scaled_imu->system_status, scaled_imu->filter_status, scaled_imu->latitude, scaled_imu->longitude, scaled_imu->height, scaled_imu->velocity_north, scaled_imu->velocity_east, scaled_imu->velocity_down, scaled_imu->xacc, scaled_imu->yacc, scaled_imu->zacc, scaled_imu->roll, scaled_imu->pitch, scaled_imu->yaw, scaled_imu->xang, scaled_imu->yang, scaled_imu->zang, scaled_imu->lat_dev, scaled_imu->lng_dev, scaled_imu->height_dev, scaled_imu->gps_fix);
}

/**
 * @brief Send a scaled_imu message
 * @param chan MAVLink channel to send the message
 *
 * @param time_boot_ms [ms] Timestamp (time since system boot).
 * @param imu_type  IMU type used in vehicle
 * @param system_status  bitwise flags
 * @param filter_status  bitwise flags
 * @param latitude [degE7] Latitude.
 * @param longitude [degE7] Longitude.
 * @param height [m] Height.
 * @param velocity_north [m/s] velocity north
 * @param velocity_east [m/s] velocity east
 * @param velocity_down [m/s] velocity down
 * @param xacc [m/s/s] body acceleration around X axis
 * @param yacc [m/s/s] body acceleration around Y axis
 * @param zacc [m/s/s] body acceleration around Z axis
 * @param roll [rad] Roll angle.
 * @param pitch [rad] Pitch angle.
 * @param yaw [rad] Yaw angle.
 * @param xang [rad/s] Angular velocity around X axis
 * @param yang [rad/s] Angular velocity around Y axis
 * @param zang [rad/s] Angular velocity around Z axis
 * @param lat_dev [m] latitude standard deviation
 * @param lng_dev [m] longitude standard deviation
 * @param height_dev [m] height standard deviation
 * @param gps_fix  gps fixed, 0: no fix. 1: gsp fix.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_scaled_imu_send(mavlink_channel_t chan, uint32_t time_boot_ms, uint8_t imu_type, uint16_t system_status, uint16_t filter_status, double latitude, double longitude, double height, float velocity_north, float velocity_east, float velocity_down, float xacc, float yacc, float zacc, float roll, float pitch, float yaw, float xang, float yang, float zang, float lat_dev, float lng_dev, float height_dev, int16_t gps_fix)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SCALED_IMU_LEN];
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_double(buf, 16, height);
    _mav_put_uint32_t(buf, 24, time_boot_ms);
    _mav_put_float(buf, 28, velocity_north);
    _mav_put_float(buf, 32, velocity_east);
    _mav_put_float(buf, 36, velocity_down);
    _mav_put_float(buf, 40, xacc);
    _mav_put_float(buf, 44, yacc);
    _mav_put_float(buf, 48, zacc);
    _mav_put_float(buf, 52, roll);
    _mav_put_float(buf, 56, pitch);
    _mav_put_float(buf, 60, yaw);
    _mav_put_float(buf, 64, xang);
    _mav_put_float(buf, 68, yang);
    _mav_put_float(buf, 72, zang);
    _mav_put_float(buf, 76, lat_dev);
    _mav_put_float(buf, 80, lng_dev);
    _mav_put_float(buf, 84, height_dev);
    _mav_put_uint16_t(buf, 88, system_status);
    _mav_put_uint16_t(buf, 90, filter_status);
    _mav_put_int16_t(buf, 92, gps_fix);
    _mav_put_uint8_t(buf, 94, imu_type);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SCALED_IMU, buf, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
#else
    mavlink_scaled_imu_t packet;
    packet.latitude = latitude;
    packet.longitude = longitude;
    packet.height = height;
    packet.time_boot_ms = time_boot_ms;
    packet.velocity_north = velocity_north;
    packet.velocity_east = velocity_east;
    packet.velocity_down = velocity_down;
    packet.xacc = xacc;
    packet.yacc = yacc;
    packet.zacc = zacc;
    packet.roll = roll;
    packet.pitch = pitch;
    packet.yaw = yaw;
    packet.xang = xang;
    packet.yang = yang;
    packet.zang = zang;
    packet.lat_dev = lat_dev;
    packet.lng_dev = lng_dev;
    packet.height_dev = height_dev;
    packet.system_status = system_status;
    packet.filter_status = filter_status;
    packet.gps_fix = gps_fix;
    packet.imu_type = imu_type;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SCALED_IMU, (const char *)&packet, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
#endif
}

/**
 * @brief Send a scaled_imu message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_scaled_imu_send_struct(mavlink_channel_t chan, const mavlink_scaled_imu_t* scaled_imu)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_scaled_imu_send(chan, scaled_imu->time_boot_ms, scaled_imu->imu_type, scaled_imu->system_status, scaled_imu->filter_status, scaled_imu->latitude, scaled_imu->longitude, scaled_imu->height, scaled_imu->velocity_north, scaled_imu->velocity_east, scaled_imu->velocity_down, scaled_imu->xacc, scaled_imu->yacc, scaled_imu->zacc, scaled_imu->roll, scaled_imu->pitch, scaled_imu->yaw, scaled_imu->xang, scaled_imu->yang, scaled_imu->zang, scaled_imu->lat_dev, scaled_imu->lng_dev, scaled_imu->height_dev, scaled_imu->gps_fix);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SCALED_IMU, (const char *)scaled_imu, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
#endif
}

#if MAVLINK_MSG_ID_SCALED_IMU_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_scaled_imu_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint32_t time_boot_ms, uint8_t imu_type, uint16_t system_status, uint16_t filter_status, double latitude, double longitude, double height, float velocity_north, float velocity_east, float velocity_down, float xacc, float yacc, float zacc, float roll, float pitch, float yaw, float xang, float yang, float zang, float lat_dev, float lng_dev, float height_dev, int16_t gps_fix)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_double(buf, 0, latitude);
    _mav_put_double(buf, 8, longitude);
    _mav_put_double(buf, 16, height);
    _mav_put_uint32_t(buf, 24, time_boot_ms);
    _mav_put_float(buf, 28, velocity_north);
    _mav_put_float(buf, 32, velocity_east);
    _mav_put_float(buf, 36, velocity_down);
    _mav_put_float(buf, 40, xacc);
    _mav_put_float(buf, 44, yacc);
    _mav_put_float(buf, 48, zacc);
    _mav_put_float(buf, 52, roll);
    _mav_put_float(buf, 56, pitch);
    _mav_put_float(buf, 60, yaw);
    _mav_put_float(buf, 64, xang);
    _mav_put_float(buf, 68, yang);
    _mav_put_float(buf, 72, zang);
    _mav_put_float(buf, 76, lat_dev);
    _mav_put_float(buf, 80, lng_dev);
    _mav_put_float(buf, 84, height_dev);
    _mav_put_uint16_t(buf, 88, system_status);
    _mav_put_uint16_t(buf, 90, filter_status);
    _mav_put_int16_t(buf, 92, gps_fix);
    _mav_put_uint8_t(buf, 94, imu_type);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SCALED_IMU, buf, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
#else
    mavlink_scaled_imu_t *packet = (mavlink_scaled_imu_t *)msgbuf;
    packet->latitude = latitude;
    packet->longitude = longitude;
    packet->height = height;
    packet->time_boot_ms = time_boot_ms;
    packet->velocity_north = velocity_north;
    packet->velocity_east = velocity_east;
    packet->velocity_down = velocity_down;
    packet->xacc = xacc;
    packet->yacc = yacc;
    packet->zacc = zacc;
    packet->roll = roll;
    packet->pitch = pitch;
    packet->yaw = yaw;
    packet->xang = xang;
    packet->yang = yang;
    packet->zang = zang;
    packet->lat_dev = lat_dev;
    packet->lng_dev = lng_dev;
    packet->height_dev = height_dev;
    packet->system_status = system_status;
    packet->filter_status = filter_status;
    packet->gps_fix = gps_fix;
    packet->imu_type = imu_type;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SCALED_IMU, (const char *)packet, MAVLINK_MSG_ID_SCALED_IMU_MIN_LEN, MAVLINK_MSG_ID_SCALED_IMU_LEN, MAVLINK_MSG_ID_SCALED_IMU_CRC);
#endif
}
#endif

#endif

// MESSAGE SCALED_IMU UNPACKING


/**
 * @brief Get field time_boot_ms from scaled_imu message
 *
 * @return [ms] Timestamp (time since system boot).
 */
static inline uint32_t mavlink_msg_scaled_imu_get_time_boot_ms(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  24);
}

/**
 * @brief Get field imu_type from scaled_imu message
 *
 * @return  IMU type used in vehicle
 */
static inline uint8_t mavlink_msg_scaled_imu_get_imu_type(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  94);
}

/**
 * @brief Get field system_status from scaled_imu message
 *
 * @return  bitwise flags
 */
static inline uint16_t mavlink_msg_scaled_imu_get_system_status(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  88);
}

/**
 * @brief Get field filter_status from scaled_imu message
 *
 * @return  bitwise flags
 */
static inline uint16_t mavlink_msg_scaled_imu_get_filter_status(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  90);
}

/**
 * @brief Get field latitude from scaled_imu message
 *
 * @return [degE7] Latitude.
 */
static inline double mavlink_msg_scaled_imu_get_latitude(const mavlink_message_t* msg)
{
    return _MAV_RETURN_double(msg,  0);
}

/**
 * @brief Get field longitude from scaled_imu message
 *
 * @return [degE7] Longitude.
 */
static inline double mavlink_msg_scaled_imu_get_longitude(const mavlink_message_t* msg)
{
    return _MAV_RETURN_double(msg,  8);
}

/**
 * @brief Get field height from scaled_imu message
 *
 * @return [m] Height.
 */
static inline double mavlink_msg_scaled_imu_get_height(const mavlink_message_t* msg)
{
    return _MAV_RETURN_double(msg,  16);
}

/**
 * @brief Get field velocity_north from scaled_imu message
 *
 * @return [m/s] velocity north
 */
static inline float mavlink_msg_scaled_imu_get_velocity_north(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  28);
}

/**
 * @brief Get field velocity_east from scaled_imu message
 *
 * @return [m/s] velocity east
 */
static inline float mavlink_msg_scaled_imu_get_velocity_east(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  32);
}

/**
 * @brief Get field velocity_down from scaled_imu message
 *
 * @return [m/s] velocity down
 */
static inline float mavlink_msg_scaled_imu_get_velocity_down(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  36);
}

/**
 * @brief Get field xacc from scaled_imu message
 *
 * @return [m/s/s] body acceleration around X axis
 */
static inline float mavlink_msg_scaled_imu_get_xacc(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  40);
}

/**
 * @brief Get field yacc from scaled_imu message
 *
 * @return [m/s/s] body acceleration around Y axis
 */
static inline float mavlink_msg_scaled_imu_get_yacc(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  44);
}

/**
 * @brief Get field zacc from scaled_imu message
 *
 * @return [m/s/s] body acceleration around Z axis
 */
static inline float mavlink_msg_scaled_imu_get_zacc(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  48);
}

/**
 * @brief Get field roll from scaled_imu message
 *
 * @return [rad] Roll angle.
 */
static inline float mavlink_msg_scaled_imu_get_roll(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  52);
}

/**
 * @brief Get field pitch from scaled_imu message
 *
 * @return [rad] Pitch angle.
 */
static inline float mavlink_msg_scaled_imu_get_pitch(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  56);
}

/**
 * @brief Get field yaw from scaled_imu message
 *
 * @return [rad] Yaw angle.
 */
static inline float mavlink_msg_scaled_imu_get_yaw(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  60);
}

/**
 * @brief Get field xang from scaled_imu message
 *
 * @return [rad/s] Angular velocity around X axis
 */
static inline float mavlink_msg_scaled_imu_get_xang(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  64);
}

/**
 * @brief Get field yang from scaled_imu message
 *
 * @return [rad/s] Angular velocity around Y axis
 */
static inline float mavlink_msg_scaled_imu_get_yang(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  68);
}

/**
 * @brief Get field zang from scaled_imu message
 *
 * @return [rad/s] Angular velocity around Z axis
 */
static inline float mavlink_msg_scaled_imu_get_zang(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  72);
}

/**
 * @brief Get field lat_dev from scaled_imu message
 *
 * @return [m] latitude standard deviation
 */
static inline float mavlink_msg_scaled_imu_get_lat_dev(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  76);
}

/**
 * @brief Get field lng_dev from scaled_imu message
 *
 * @return [m] longitude standard deviation
 */
static inline float mavlink_msg_scaled_imu_get_lng_dev(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  80);
}

/**
 * @brief Get field height_dev from scaled_imu message
 *
 * @return [m] height standard deviation
 */
static inline float mavlink_msg_scaled_imu_get_height_dev(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  84);
}

/**
 * @brief Get field gps_fix from scaled_imu message
 *
 * @return  gps fixed, 0: no fix. 1: gsp fix.
 */
static inline int16_t mavlink_msg_scaled_imu_get_gps_fix(const mavlink_message_t* msg)
{
    return _MAV_RETURN_int16_t(msg,  92);
}

/**
 * @brief Decode a scaled_imu message into a struct
 *
 * @param msg The message to decode
 * @param scaled_imu C-struct to decode the message contents into
 */
static inline void mavlink_msg_scaled_imu_decode(const mavlink_message_t* msg, mavlink_scaled_imu_t* scaled_imu)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    scaled_imu->latitude = mavlink_msg_scaled_imu_get_latitude(msg);
    scaled_imu->longitude = mavlink_msg_scaled_imu_get_longitude(msg);
    scaled_imu->height = mavlink_msg_scaled_imu_get_height(msg);
    scaled_imu->time_boot_ms = mavlink_msg_scaled_imu_get_time_boot_ms(msg);
    scaled_imu->velocity_north = mavlink_msg_scaled_imu_get_velocity_north(msg);
    scaled_imu->velocity_east = mavlink_msg_scaled_imu_get_velocity_east(msg);
    scaled_imu->velocity_down = mavlink_msg_scaled_imu_get_velocity_down(msg);
    scaled_imu->xacc = mavlink_msg_scaled_imu_get_xacc(msg);
    scaled_imu->yacc = mavlink_msg_scaled_imu_get_yacc(msg);
    scaled_imu->zacc = mavlink_msg_scaled_imu_get_zacc(msg);
    scaled_imu->roll = mavlink_msg_scaled_imu_get_roll(msg);
    scaled_imu->pitch = mavlink_msg_scaled_imu_get_pitch(msg);
    scaled_imu->yaw = mavlink_msg_scaled_imu_get_yaw(msg);
    scaled_imu->xang = mavlink_msg_scaled_imu_get_xang(msg);
    scaled_imu->yang = mavlink_msg_scaled_imu_get_yang(msg);
    scaled_imu->zang = mavlink_msg_scaled_imu_get_zang(msg);
    scaled_imu->lat_dev = mavlink_msg_scaled_imu_get_lat_dev(msg);
    scaled_imu->lng_dev = mavlink_msg_scaled_imu_get_lng_dev(msg);
    scaled_imu->height_dev = mavlink_msg_scaled_imu_get_height_dev(msg);
    scaled_imu->system_status = mavlink_msg_scaled_imu_get_system_status(msg);
    scaled_imu->filter_status = mavlink_msg_scaled_imu_get_filter_status(msg);
    scaled_imu->gps_fix = mavlink_msg_scaled_imu_get_gps_fix(msg);
    scaled_imu->imu_type = mavlink_msg_scaled_imu_get_imu_type(msg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_SCALED_IMU_LEN ? msg->len : MAVLINK_MSG_ID_SCALED_IMU_LEN;
    memset(scaled_imu, 0, MAVLINK_MSG_ID_SCALED_IMU_LEN);
    memcpy(scaled_imu, _MAV_PAYLOAD(msg), len);
#endif
}
