#pragma once
// MESSAGE SEMI_AUTO_DATA PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_SEMI_AUTO_DATA 50153


typedef struct __mavlink_semi_auto_data_t {
 float yaw_angle; /*< [deg] Yaw / heading*/
 float depth; /*< [m] Depth (diving / Dak)*/
 float speed; /*< [m/s] Vehicle speed*/
 uint16_t leg_time_sec; /*< [s] Current leg elapsed time*/
} mavlink_semi_auto_data_t;

#define MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN 14
#define MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN 14
#define MAVLINK_MSG_ID_50153_LEN 14
#define MAVLINK_MSG_ID_50153_MIN_LEN 14

#define MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC 165
#define MAVLINK_MSG_ID_50153_CRC 165



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_SEMI_AUTO_DATA { \
    50153, \
    "SEMI_AUTO_DATA", \
    4, \
    {  { "yaw_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 0, offsetof(mavlink_semi_auto_data_t, yaw_angle) }, \
         { "depth", NULL, MAVLINK_TYPE_FLOAT, 0, 4, offsetof(mavlink_semi_auto_data_t, depth) }, \
         { "speed", NULL, MAVLINK_TYPE_FLOAT, 0, 8, offsetof(mavlink_semi_auto_data_t, speed) }, \
         { "leg_time_sec", NULL, MAVLINK_TYPE_UINT16_T, 0, 12, offsetof(mavlink_semi_auto_data_t, leg_time_sec) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_SEMI_AUTO_DATA { \
    "SEMI_AUTO_DATA", \
    4, \
    {  { "yaw_angle", NULL, MAVLINK_TYPE_FLOAT, 0, 0, offsetof(mavlink_semi_auto_data_t, yaw_angle) }, \
         { "depth", NULL, MAVLINK_TYPE_FLOAT, 0, 4, offsetof(mavlink_semi_auto_data_t, depth) }, \
         { "speed", NULL, MAVLINK_TYPE_FLOAT, 0, 8, offsetof(mavlink_semi_auto_data_t, speed) }, \
         { "leg_time_sec", NULL, MAVLINK_TYPE_UINT16_T, 0, 12, offsetof(mavlink_semi_auto_data_t, leg_time_sec) }, \
         } \
}
#endif

/**
 * @brief Pack a semi_auto_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param yaw_angle [deg] Yaw / heading
 * @param depth [m] Depth (diving / Dak)
 * @param speed [m/s] Vehicle speed
 * @param leg_time_sec [s] Current leg elapsed time
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_semi_auto_data_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               float yaw_angle, float depth, float speed, uint16_t leg_time_sec)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN];
    _mav_put_float(buf, 0, yaw_angle);
    _mav_put_float(buf, 4, depth);
    _mav_put_float(buf, 8, speed);
    _mav_put_uint16_t(buf, 12, leg_time_sec);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN);
#else
    mavlink_semi_auto_data_t packet;
    packet.yaw_angle = yaw_angle;
    packet.depth = depth;
    packet.speed = speed;
    packet.leg_time_sec = leg_time_sec;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SEMI_AUTO_DATA;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
}

/**
 * @brief Pack a semi_auto_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param yaw_angle [deg] Yaw / heading
 * @param depth [m] Depth (diving / Dak)
 * @param speed [m/s] Vehicle speed
 * @param leg_time_sec [s] Current leg elapsed time
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_semi_auto_data_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               float yaw_angle, float depth, float speed, uint16_t leg_time_sec)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN];
    _mav_put_float(buf, 0, yaw_angle);
    _mav_put_float(buf, 4, depth);
    _mav_put_float(buf, 8, speed);
    _mav_put_uint16_t(buf, 12, leg_time_sec);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN);
#else
    mavlink_semi_auto_data_t packet;
    packet.yaw_angle = yaw_angle;
    packet.depth = depth;
    packet.speed = speed;
    packet.leg_time_sec = leg_time_sec;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SEMI_AUTO_DATA;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, 0);
#endif
}

/**
 * @brief Pack a semi_auto_data message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param yaw_angle [deg] Yaw / heading
 * @param depth [m] Depth (diving / Dak)
 * @param speed [m/s] Vehicle speed
 * @param leg_time_sec [s] Current leg elapsed time
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_semi_auto_data_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   float yaw_angle,float depth,float speed,uint16_t leg_time_sec)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN];
    _mav_put_float(buf, 0, yaw_angle);
    _mav_put_float(buf, 4, depth);
    _mav_put_float(buf, 8, speed);
    _mav_put_uint16_t(buf, 12, leg_time_sec);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN);
#else
    mavlink_semi_auto_data_t packet;
    packet.yaw_angle = yaw_angle;
    packet.depth = depth;
    packet.speed = speed;
    packet.leg_time_sec = leg_time_sec;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SEMI_AUTO_DATA;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
}

/**
 * @brief Encode a semi_auto_data struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param semi_auto_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_semi_auto_data_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_semi_auto_data_t* semi_auto_data)
{
    return mavlink_msg_semi_auto_data_pack(system_id, component_id, msg, semi_auto_data->yaw_angle, semi_auto_data->depth, semi_auto_data->speed, semi_auto_data->leg_time_sec);
}

/**
 * @brief Encode a semi_auto_data struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param semi_auto_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_semi_auto_data_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_semi_auto_data_t* semi_auto_data)
{
    return mavlink_msg_semi_auto_data_pack_chan(system_id, component_id, chan, msg, semi_auto_data->yaw_angle, semi_auto_data->depth, semi_auto_data->speed, semi_auto_data->leg_time_sec);
}

/**
 * @brief Encode a semi_auto_data struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param semi_auto_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_semi_auto_data_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_semi_auto_data_t* semi_auto_data)
{
    return mavlink_msg_semi_auto_data_pack_status(system_id, component_id, _status, msg,  semi_auto_data->yaw_angle, semi_auto_data->depth, semi_auto_data->speed, semi_auto_data->leg_time_sec);
}

/**
 * @brief Send a semi_auto_data message
 * @param chan MAVLink channel to send the message
 *
 * @param yaw_angle [deg] Yaw / heading
 * @param depth [m] Depth (diving / Dak)
 * @param speed [m/s] Vehicle speed
 * @param leg_time_sec [s] Current leg elapsed time
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_semi_auto_data_send(mavlink_channel_t chan, float yaw_angle, float depth, float speed, uint16_t leg_time_sec)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN];
    _mav_put_float(buf, 0, yaw_angle);
    _mav_put_float(buf, 4, depth);
    _mav_put_float(buf, 8, speed);
    _mav_put_uint16_t(buf, 12, leg_time_sec);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SEMI_AUTO_DATA, buf, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
#else
    mavlink_semi_auto_data_t packet;
    packet.yaw_angle = yaw_angle;
    packet.depth = depth;
    packet.speed = speed;
    packet.leg_time_sec = leg_time_sec;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SEMI_AUTO_DATA, (const char *)&packet, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
#endif
}

/**
 * @brief Send a semi_auto_data message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_semi_auto_data_send_struct(mavlink_channel_t chan, const mavlink_semi_auto_data_t* semi_auto_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_semi_auto_data_send(chan, semi_auto_data->yaw_angle, semi_auto_data->depth, semi_auto_data->speed, semi_auto_data->leg_time_sec);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SEMI_AUTO_DATA, (const char *)semi_auto_data, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
#endif
}

#if MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_semi_auto_data_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  float yaw_angle, float depth, float speed, uint16_t leg_time_sec)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_float(buf, 0, yaw_angle);
    _mav_put_float(buf, 4, depth);
    _mav_put_float(buf, 8, speed);
    _mav_put_uint16_t(buf, 12, leg_time_sec);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SEMI_AUTO_DATA, buf, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
#else
    mavlink_semi_auto_data_t *packet = (mavlink_semi_auto_data_t *)msgbuf;
    packet->yaw_angle = yaw_angle;
    packet->depth = depth;
    packet->speed = speed;
    packet->leg_time_sec = leg_time_sec;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SEMI_AUTO_DATA, (const char *)packet, MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN, MAVLINK_MSG_ID_SEMI_AUTO_DATA_CRC);
#endif
}
#endif

#endif

// MESSAGE SEMI_AUTO_DATA UNPACKING


/**
 * @brief Get field yaw_angle from semi_auto_data message
 *
 * @return [deg] Yaw / heading
 */
static inline float mavlink_msg_semi_auto_data_get_yaw_angle(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  0);
}

/**
 * @brief Get field depth from semi_auto_data message
 *
 * @return [m] Depth (diving / Dak)
 */
static inline float mavlink_msg_semi_auto_data_get_depth(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  4);
}

/**
 * @brief Get field speed from semi_auto_data message
 *
 * @return [m/s] Vehicle speed
 */
static inline float mavlink_msg_semi_auto_data_get_speed(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  8);
}

/**
 * @brief Get field leg_time_sec from semi_auto_data message
 *
 * @return [s] Current leg elapsed time
 */
static inline uint16_t mavlink_msg_semi_auto_data_get_leg_time_sec(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  12);
}

/**
 * @brief Decode a semi_auto_data message into a struct
 *
 * @param msg The message to decode
 * @param semi_auto_data C-struct to decode the message contents into
 */
static inline void mavlink_msg_semi_auto_data_decode(const mavlink_message_t* msg, mavlink_semi_auto_data_t* semi_auto_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    semi_auto_data->yaw_angle = mavlink_msg_semi_auto_data_get_yaw_angle(msg);
    semi_auto_data->depth = mavlink_msg_semi_auto_data_get_depth(msg);
    semi_auto_data->speed = mavlink_msg_semi_auto_data_get_speed(msg);
    semi_auto_data->leg_time_sec = mavlink_msg_semi_auto_data_get_leg_time_sec(msg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN ? msg->len : MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN;
    memset(semi_auto_data, 0, MAVLINK_MSG_ID_SEMI_AUTO_DATA_LEN);
    memcpy(semi_auto_data, _MAV_PAYLOAD(msg), len);
#endif
}
