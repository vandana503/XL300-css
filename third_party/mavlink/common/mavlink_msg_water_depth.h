#pragma once
// MESSAGE WATER_DEPTH PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_WATER_DEPTH 50194


typedef struct __mavlink_water_depth_t {
 uint32_t time_boot_ms; /*< [ms] Timestamp (time since system boot)*/
 float distance; /*< [m] sea bed Distance*/
 uint8_t confidence; /*< [%] confidence level of Water depth detection*/
} mavlink_water_depth_t;

#define MAVLINK_MSG_ID_WATER_DEPTH_LEN 9
#define MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN 9
#define MAVLINK_MSG_ID_50194_LEN 9
#define MAVLINK_MSG_ID_50194_MIN_LEN 9

#define MAVLINK_MSG_ID_WATER_DEPTH_CRC 121
#define MAVLINK_MSG_ID_50194_CRC 121



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_WATER_DEPTH { \
    50194, \
    "WATER_DEPTH", \
    3, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_water_depth_t, time_boot_ms) }, \
         { "distance", NULL, MAVLINK_TYPE_FLOAT, 0, 4, offsetof(mavlink_water_depth_t, distance) }, \
         { "confidence", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_water_depth_t, confidence) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_WATER_DEPTH { \
    "WATER_DEPTH", \
    3, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_water_depth_t, time_boot_ms) }, \
         { "distance", NULL, MAVLINK_TYPE_FLOAT, 0, 4, offsetof(mavlink_water_depth_t, distance) }, \
         { "confidence", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_water_depth_t, confidence) }, \
         } \
}
#endif

/**
 * @brief Pack a water_depth message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Timestamp (time since system boot)
 * @param distance [m] sea bed Distance
 * @param confidence [%] confidence level of Water depth detection
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_water_depth_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint32_t time_boot_ms, float distance, uint8_t confidence)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_WATER_DEPTH_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_float(buf, 4, distance);
    _mav_put_uint8_t(buf, 8, confidence);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_WATER_DEPTH_LEN);
#else
    mavlink_water_depth_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.distance = distance;
    packet.confidence = confidence;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_WATER_DEPTH_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_WATER_DEPTH;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
}

/**
 * @brief Pack a water_depth message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Timestamp (time since system boot)
 * @param distance [m] sea bed Distance
 * @param confidence [%] confidence level of Water depth detection
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_water_depth_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint32_t time_boot_ms, float distance, uint8_t confidence)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_WATER_DEPTH_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_float(buf, 4, distance);
    _mav_put_uint8_t(buf, 8, confidence);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_WATER_DEPTH_LEN);
#else
    mavlink_water_depth_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.distance = distance;
    packet.confidence = confidence;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_WATER_DEPTH_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_WATER_DEPTH;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, 0);
#endif
}

/**
 * @brief Pack a water_depth message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param time_boot_ms [ms] Timestamp (time since system boot)
 * @param distance [m] sea bed Distance
 * @param confidence [%] confidence level of Water depth detection
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_water_depth_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint32_t time_boot_ms,float distance,uint8_t confidence)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_WATER_DEPTH_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_float(buf, 4, distance);
    _mav_put_uint8_t(buf, 8, confidence);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_WATER_DEPTH_LEN);
#else
    mavlink_water_depth_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.distance = distance;
    packet.confidence = confidence;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_WATER_DEPTH_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_WATER_DEPTH;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
}

/**
 * @brief Encode a water_depth struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param water_depth C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_water_depth_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_water_depth_t* water_depth)
{
    return mavlink_msg_water_depth_pack(system_id, component_id, msg, water_depth->time_boot_ms, water_depth->distance, water_depth->confidence);
}

/**
 * @brief Encode a water_depth struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param water_depth C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_water_depth_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_water_depth_t* water_depth)
{
    return mavlink_msg_water_depth_pack_chan(system_id, component_id, chan, msg, water_depth->time_boot_ms, water_depth->distance, water_depth->confidence);
}

/**
 * @brief Encode a water_depth struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param water_depth C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_water_depth_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_water_depth_t* water_depth)
{
    return mavlink_msg_water_depth_pack_status(system_id, component_id, _status, msg,  water_depth->time_boot_ms, water_depth->distance, water_depth->confidence);
}

/**
 * @brief Send a water_depth message
 * @param chan MAVLink channel to send the message
 *
 * @param time_boot_ms [ms] Timestamp (time since system boot)
 * @param distance [m] sea bed Distance
 * @param confidence [%] confidence level of Water depth detection
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_water_depth_send(mavlink_channel_t chan, uint32_t time_boot_ms, float distance, uint8_t confidence)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_WATER_DEPTH_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_float(buf, 4, distance);
    _mav_put_uint8_t(buf, 8, confidence);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_WATER_DEPTH, buf, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
#else
    mavlink_water_depth_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.distance = distance;
    packet.confidence = confidence;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_WATER_DEPTH, (const char *)&packet, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
#endif
}

/**
 * @brief Send a water_depth message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_water_depth_send_struct(mavlink_channel_t chan, const mavlink_water_depth_t* water_depth)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_water_depth_send(chan, water_depth->time_boot_ms, water_depth->distance, water_depth->confidence);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_WATER_DEPTH, (const char *)water_depth, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
#endif
}

#if MAVLINK_MSG_ID_WATER_DEPTH_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_water_depth_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint32_t time_boot_ms, float distance, uint8_t confidence)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_float(buf, 4, distance);
    _mav_put_uint8_t(buf, 8, confidence);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_WATER_DEPTH, buf, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
#else
    mavlink_water_depth_t *packet = (mavlink_water_depth_t *)msgbuf;
    packet->time_boot_ms = time_boot_ms;
    packet->distance = distance;
    packet->confidence = confidence;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_WATER_DEPTH, (const char *)packet, MAVLINK_MSG_ID_WATER_DEPTH_MIN_LEN, MAVLINK_MSG_ID_WATER_DEPTH_LEN, MAVLINK_MSG_ID_WATER_DEPTH_CRC);
#endif
}
#endif

#endif

// MESSAGE WATER_DEPTH UNPACKING


/**
 * @brief Get field time_boot_ms from water_depth message
 *
 * @return [ms] Timestamp (time since system boot)
 */
static inline uint32_t mavlink_msg_water_depth_get_time_boot_ms(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  0);
}

/**
 * @brief Get field distance from water_depth message
 *
 * @return [m] sea bed Distance
 */
static inline float mavlink_msg_water_depth_get_distance(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  4);
}

/**
 * @brief Get field confidence from water_depth message
 *
 * @return [%] confidence level of Water depth detection
 */
static inline uint8_t mavlink_msg_water_depth_get_confidence(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  8);
}

/**
 * @brief Decode a water_depth message into a struct
 *
 * @param msg The message to decode
 * @param water_depth C-struct to decode the message contents into
 */
static inline void mavlink_msg_water_depth_decode(const mavlink_message_t* msg, mavlink_water_depth_t* water_depth)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    water_depth->time_boot_ms = mavlink_msg_water_depth_get_time_boot_ms(msg);
    water_depth->distance = mavlink_msg_water_depth_get_distance(msg);
    water_depth->confidence = mavlink_msg_water_depth_get_confidence(msg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_WATER_DEPTH_LEN ? msg->len : MAVLINK_MSG_ID_WATER_DEPTH_LEN;
    memset(water_depth, 0, MAVLINK_MSG_ID_WATER_DEPTH_LEN);
    memcpy(water_depth, _MAV_PAYLOAD(msg), len);
#endif
}
