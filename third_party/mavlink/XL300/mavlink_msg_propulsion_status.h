#pragma once
// MESSAGE PROPULSION_STATUS PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_PROPULSION_STATUS 50154


typedef struct __mavlink_propulsion_status_t {
 uint8_t health_Thruster1; /*<  Thruster1*/
 uint8_t health_Thruster2; /*<  Thruster2*/
 uint8_t health_fin1; /*<  fin1*/
 uint8_t health_fin2; /*<  fin2*/
 uint8_t health_fin3; /*<  fin3*/
 uint8_t health_fin4; /*<  fin4*/
 uint8_t health_fin5; /*<  fin5*/
 uint8_t health_fin6; /*<  fin6*/
 uint8_t propeller; /*<  propeller*/
} mavlink_propulsion_status_t;

#define MAVLINK_MSG_ID_PROPULSION_STATUS_LEN 9
#define MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN 9
#define MAVLINK_MSG_ID_50154_LEN 9
#define MAVLINK_MSG_ID_50154_MIN_LEN 9

#define MAVLINK_MSG_ID_PROPULSION_STATUS_CRC 246
#define MAVLINK_MSG_ID_50154_CRC 246



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_PROPULSION_STATUS { \
    50154, \
    "PROPULSION_STATUS", \
    9, \
    {  { "health_Thruster1", NULL, MAVLINK_TYPE_UINT8_T, 0, 0, offsetof(mavlink_propulsion_status_t, health_Thruster1) }, \
         { "health_Thruster2", NULL, MAVLINK_TYPE_UINT8_T, 0, 1, offsetof(mavlink_propulsion_status_t, health_Thruster2) }, \
         { "health_fin1", NULL, MAVLINK_TYPE_UINT8_T, 0, 2, offsetof(mavlink_propulsion_status_t, health_fin1) }, \
         { "health_fin2", NULL, MAVLINK_TYPE_UINT8_T, 0, 3, offsetof(mavlink_propulsion_status_t, health_fin2) }, \
         { "health_fin3", NULL, MAVLINK_TYPE_UINT8_T, 0, 4, offsetof(mavlink_propulsion_status_t, health_fin3) }, \
         { "health_fin4", NULL, MAVLINK_TYPE_UINT8_T, 0, 5, offsetof(mavlink_propulsion_status_t, health_fin4) }, \
         { "health_fin5", NULL, MAVLINK_TYPE_UINT8_T, 0, 6, offsetof(mavlink_propulsion_status_t, health_fin5) }, \
         { "health_fin6", NULL, MAVLINK_TYPE_UINT8_T, 0, 7, offsetof(mavlink_propulsion_status_t, health_fin6) }, \
         { "propeller", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_propulsion_status_t, propeller) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_PROPULSION_STATUS { \
    "PROPULSION_STATUS", \
    9, \
    {  { "health_Thruster1", NULL, MAVLINK_TYPE_UINT8_T, 0, 0, offsetof(mavlink_propulsion_status_t, health_Thruster1) }, \
         { "health_Thruster2", NULL, MAVLINK_TYPE_UINT8_T, 0, 1, offsetof(mavlink_propulsion_status_t, health_Thruster2) }, \
         { "health_fin1", NULL, MAVLINK_TYPE_UINT8_T, 0, 2, offsetof(mavlink_propulsion_status_t, health_fin1) }, \
         { "health_fin2", NULL, MAVLINK_TYPE_UINT8_T, 0, 3, offsetof(mavlink_propulsion_status_t, health_fin2) }, \
         { "health_fin3", NULL, MAVLINK_TYPE_UINT8_T, 0, 4, offsetof(mavlink_propulsion_status_t, health_fin3) }, \
         { "health_fin4", NULL, MAVLINK_TYPE_UINT8_T, 0, 5, offsetof(mavlink_propulsion_status_t, health_fin4) }, \
         { "health_fin5", NULL, MAVLINK_TYPE_UINT8_T, 0, 6, offsetof(mavlink_propulsion_status_t, health_fin5) }, \
         { "health_fin6", NULL, MAVLINK_TYPE_UINT8_T, 0, 7, offsetof(mavlink_propulsion_status_t, health_fin6) }, \
         { "propeller", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_propulsion_status_t, propeller) }, \
         } \
}
#endif

/**
 * @brief Pack a propulsion_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param health_Thruster1  Thruster1
 * @param health_Thruster2  Thruster2
 * @param health_fin1  fin1
 * @param health_fin2  fin2
 * @param health_fin3  fin3
 * @param health_fin4  fin4
 * @param health_fin5  fin5
 * @param health_fin6  fin6
 * @param propeller  propeller
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_propulsion_status_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint8_t health_Thruster1, uint8_t health_Thruster2, uint8_t health_fin1, uint8_t health_fin2, uint8_t health_fin3, uint8_t health_fin4, uint8_t health_fin5, uint8_t health_fin6, uint8_t propeller)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_PROPULSION_STATUS_LEN];
    _mav_put_uint8_t(buf, 0, health_Thruster1);
    _mav_put_uint8_t(buf, 1, health_Thruster2);
    _mav_put_uint8_t(buf, 2, health_fin1);
    _mav_put_uint8_t(buf, 3, health_fin2);
    _mav_put_uint8_t(buf, 4, health_fin3);
    _mav_put_uint8_t(buf, 5, health_fin4);
    _mav_put_uint8_t(buf, 6, health_fin5);
    _mav_put_uint8_t(buf, 7, health_fin6);
    _mav_put_uint8_t(buf, 8, propeller);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN);
#else
    mavlink_propulsion_status_t packet;
    packet.health_Thruster1 = health_Thruster1;
    packet.health_Thruster2 = health_Thruster2;
    packet.health_fin1 = health_fin1;
    packet.health_fin2 = health_fin2;
    packet.health_fin3 = health_fin3;
    packet.health_fin4 = health_fin4;
    packet.health_fin5 = health_fin5;
    packet.health_fin6 = health_fin6;
    packet.propeller = propeller;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_PROPULSION_STATUS;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
}

/**
 * @brief Pack a propulsion_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param health_Thruster1  Thruster1
 * @param health_Thruster2  Thruster2
 * @param health_fin1  fin1
 * @param health_fin2  fin2
 * @param health_fin3  fin3
 * @param health_fin4  fin4
 * @param health_fin5  fin5
 * @param health_fin6  fin6
 * @param propeller  propeller
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_propulsion_status_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint8_t health_Thruster1, uint8_t health_Thruster2, uint8_t health_fin1, uint8_t health_fin2, uint8_t health_fin3, uint8_t health_fin4, uint8_t health_fin5, uint8_t health_fin6, uint8_t propeller)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_PROPULSION_STATUS_LEN];
    _mav_put_uint8_t(buf, 0, health_Thruster1);
    _mav_put_uint8_t(buf, 1, health_Thruster2);
    _mav_put_uint8_t(buf, 2, health_fin1);
    _mav_put_uint8_t(buf, 3, health_fin2);
    _mav_put_uint8_t(buf, 4, health_fin3);
    _mav_put_uint8_t(buf, 5, health_fin4);
    _mav_put_uint8_t(buf, 6, health_fin5);
    _mav_put_uint8_t(buf, 7, health_fin6);
    _mav_put_uint8_t(buf, 8, propeller);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN);
#else
    mavlink_propulsion_status_t packet;
    packet.health_Thruster1 = health_Thruster1;
    packet.health_Thruster2 = health_Thruster2;
    packet.health_fin1 = health_fin1;
    packet.health_fin2 = health_fin2;
    packet.health_fin3 = health_fin3;
    packet.health_fin4 = health_fin4;
    packet.health_fin5 = health_fin5;
    packet.health_fin6 = health_fin6;
    packet.propeller = propeller;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_PROPULSION_STATUS;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, 0);
#endif
}

/**
 * @brief Pack a propulsion_status message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param health_Thruster1  Thruster1
 * @param health_Thruster2  Thruster2
 * @param health_fin1  fin1
 * @param health_fin2  fin2
 * @param health_fin3  fin3
 * @param health_fin4  fin4
 * @param health_fin5  fin5
 * @param health_fin6  fin6
 * @param propeller  propeller
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_propulsion_status_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint8_t health_Thruster1,uint8_t health_Thruster2,uint8_t health_fin1,uint8_t health_fin2,uint8_t health_fin3,uint8_t health_fin4,uint8_t health_fin5,uint8_t health_fin6,uint8_t propeller)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_PROPULSION_STATUS_LEN];
    _mav_put_uint8_t(buf, 0, health_Thruster1);
    _mav_put_uint8_t(buf, 1, health_Thruster2);
    _mav_put_uint8_t(buf, 2, health_fin1);
    _mav_put_uint8_t(buf, 3, health_fin2);
    _mav_put_uint8_t(buf, 4, health_fin3);
    _mav_put_uint8_t(buf, 5, health_fin4);
    _mav_put_uint8_t(buf, 6, health_fin5);
    _mav_put_uint8_t(buf, 7, health_fin6);
    _mav_put_uint8_t(buf, 8, propeller);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN);
#else
    mavlink_propulsion_status_t packet;
    packet.health_Thruster1 = health_Thruster1;
    packet.health_Thruster2 = health_Thruster2;
    packet.health_fin1 = health_fin1;
    packet.health_fin2 = health_fin2;
    packet.health_fin3 = health_fin3;
    packet.health_fin4 = health_fin4;
    packet.health_fin5 = health_fin5;
    packet.health_fin6 = health_fin6;
    packet.propeller = propeller;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_PROPULSION_STATUS;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
}

/**
 * @brief Encode a propulsion_status struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param propulsion_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_propulsion_status_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_propulsion_status_t* propulsion_status)
{
    return mavlink_msg_propulsion_status_pack(system_id, component_id, msg, propulsion_status->health_Thruster1, propulsion_status->health_Thruster2, propulsion_status->health_fin1, propulsion_status->health_fin2, propulsion_status->health_fin3, propulsion_status->health_fin4, propulsion_status->health_fin5, propulsion_status->health_fin6, propulsion_status->propeller);
}

/**
 * @brief Encode a propulsion_status struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param propulsion_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_propulsion_status_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_propulsion_status_t* propulsion_status)
{
    return mavlink_msg_propulsion_status_pack_chan(system_id, component_id, chan, msg, propulsion_status->health_Thruster1, propulsion_status->health_Thruster2, propulsion_status->health_fin1, propulsion_status->health_fin2, propulsion_status->health_fin3, propulsion_status->health_fin4, propulsion_status->health_fin5, propulsion_status->health_fin6, propulsion_status->propeller);
}

/**
 * @brief Encode a propulsion_status struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param propulsion_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_propulsion_status_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_propulsion_status_t* propulsion_status)
{
    return mavlink_msg_propulsion_status_pack_status(system_id, component_id, _status, msg,  propulsion_status->health_Thruster1, propulsion_status->health_Thruster2, propulsion_status->health_fin1, propulsion_status->health_fin2, propulsion_status->health_fin3, propulsion_status->health_fin4, propulsion_status->health_fin5, propulsion_status->health_fin6, propulsion_status->propeller);
}

/**
 * @brief Send a propulsion_status message
 * @param chan MAVLink channel to send the message
 *
 * @param health_Thruster1  Thruster1
 * @param health_Thruster2  Thruster2
 * @param health_fin1  fin1
 * @param health_fin2  fin2
 * @param health_fin3  fin3
 * @param health_fin4  fin4
 * @param health_fin5  fin5
 * @param health_fin6  fin6
 * @param propeller  propeller
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_propulsion_status_send(mavlink_channel_t chan, uint8_t health_Thruster1, uint8_t health_Thruster2, uint8_t health_fin1, uint8_t health_fin2, uint8_t health_fin3, uint8_t health_fin4, uint8_t health_fin5, uint8_t health_fin6, uint8_t propeller)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_PROPULSION_STATUS_LEN];
    _mav_put_uint8_t(buf, 0, health_Thruster1);
    _mav_put_uint8_t(buf, 1, health_Thruster2);
    _mav_put_uint8_t(buf, 2, health_fin1);
    _mav_put_uint8_t(buf, 3, health_fin2);
    _mav_put_uint8_t(buf, 4, health_fin3);
    _mav_put_uint8_t(buf, 5, health_fin4);
    _mav_put_uint8_t(buf, 6, health_fin5);
    _mav_put_uint8_t(buf, 7, health_fin6);
    _mav_put_uint8_t(buf, 8, propeller);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_PROPULSION_STATUS, buf, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
#else
    mavlink_propulsion_status_t packet;
    packet.health_Thruster1 = health_Thruster1;
    packet.health_Thruster2 = health_Thruster2;
    packet.health_fin1 = health_fin1;
    packet.health_fin2 = health_fin2;
    packet.health_fin3 = health_fin3;
    packet.health_fin4 = health_fin4;
    packet.health_fin5 = health_fin5;
    packet.health_fin6 = health_fin6;
    packet.propeller = propeller;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_PROPULSION_STATUS, (const char *)&packet, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
#endif
}

/**
 * @brief Send a propulsion_status message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_propulsion_status_send_struct(mavlink_channel_t chan, const mavlink_propulsion_status_t* propulsion_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_propulsion_status_send(chan, propulsion_status->health_Thruster1, propulsion_status->health_Thruster2, propulsion_status->health_fin1, propulsion_status->health_fin2, propulsion_status->health_fin3, propulsion_status->health_fin4, propulsion_status->health_fin5, propulsion_status->health_fin6, propulsion_status->propeller);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_PROPULSION_STATUS, (const char *)propulsion_status, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
#endif
}

#if MAVLINK_MSG_ID_PROPULSION_STATUS_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_propulsion_status_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint8_t health_Thruster1, uint8_t health_Thruster2, uint8_t health_fin1, uint8_t health_fin2, uint8_t health_fin3, uint8_t health_fin4, uint8_t health_fin5, uint8_t health_fin6, uint8_t propeller)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint8_t(buf, 0, health_Thruster1);
    _mav_put_uint8_t(buf, 1, health_Thruster2);
    _mav_put_uint8_t(buf, 2, health_fin1);
    _mav_put_uint8_t(buf, 3, health_fin2);
    _mav_put_uint8_t(buf, 4, health_fin3);
    _mav_put_uint8_t(buf, 5, health_fin4);
    _mav_put_uint8_t(buf, 6, health_fin5);
    _mav_put_uint8_t(buf, 7, health_fin6);
    _mav_put_uint8_t(buf, 8, propeller);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_PROPULSION_STATUS, buf, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
#else
    mavlink_propulsion_status_t *packet = (mavlink_propulsion_status_t *)msgbuf;
    packet->health_Thruster1 = health_Thruster1;
    packet->health_Thruster2 = health_Thruster2;
    packet->health_fin1 = health_fin1;
    packet->health_fin2 = health_fin2;
    packet->health_fin3 = health_fin3;
    packet->health_fin4 = health_fin4;
    packet->health_fin5 = health_fin5;
    packet->health_fin6 = health_fin6;
    packet->propeller = propeller;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_PROPULSION_STATUS, (const char *)packet, MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN, MAVLINK_MSG_ID_PROPULSION_STATUS_CRC);
#endif
}
#endif

#endif

// MESSAGE PROPULSION_STATUS UNPACKING


/**
 * @brief Get field health_Thruster1 from propulsion_status message
 *
 * @return  Thruster1
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_Thruster1(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  0);
}

/**
 * @brief Get field health_Thruster2 from propulsion_status message
 *
 * @return  Thruster2
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_Thruster2(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  1);
}

/**
 * @brief Get field health_fin1 from propulsion_status message
 *
 * @return  fin1
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_fin1(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  2);
}

/**
 * @brief Get field health_fin2 from propulsion_status message
 *
 * @return  fin2
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_fin2(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  3);
}

/**
 * @brief Get field health_fin3 from propulsion_status message
 *
 * @return  fin3
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_fin3(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  4);
}

/**
 * @brief Get field health_fin4 from propulsion_status message
 *
 * @return  fin4
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_fin4(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  5);
}

/**
 * @brief Get field health_fin5 from propulsion_status message
 *
 * @return  fin5
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_fin5(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  6);
}

/**
 * @brief Get field health_fin6 from propulsion_status message
 *
 * @return  fin6
 */
static inline uint8_t mavlink_msg_propulsion_status_get_health_fin6(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  7);
}

/**
 * @brief Get field propeller from propulsion_status message
 *
 * @return  propeller
 */
static inline uint8_t mavlink_msg_propulsion_status_get_propeller(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  8);
}

/**
 * @brief Decode a propulsion_status message into a struct
 *
 * @param msg The message to decode
 * @param propulsion_status C-struct to decode the message contents into
 */
static inline void mavlink_msg_propulsion_status_decode(const mavlink_message_t* msg, mavlink_propulsion_status_t* propulsion_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    propulsion_status->health_Thruster1 = mavlink_msg_propulsion_status_get_health_Thruster1(msg);
    propulsion_status->health_Thruster2 = mavlink_msg_propulsion_status_get_health_Thruster2(msg);
    propulsion_status->health_fin1 = mavlink_msg_propulsion_status_get_health_fin1(msg);
    propulsion_status->health_fin2 = mavlink_msg_propulsion_status_get_health_fin2(msg);
    propulsion_status->health_fin3 = mavlink_msg_propulsion_status_get_health_fin3(msg);
    propulsion_status->health_fin4 = mavlink_msg_propulsion_status_get_health_fin4(msg);
    propulsion_status->health_fin5 = mavlink_msg_propulsion_status_get_health_fin5(msg);
    propulsion_status->health_fin6 = mavlink_msg_propulsion_status_get_health_fin6(msg);
    propulsion_status->propeller = mavlink_msg_propulsion_status_get_propeller(msg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_PROPULSION_STATUS_LEN ? msg->len : MAVLINK_MSG_ID_PROPULSION_STATUS_LEN;
    memset(propulsion_status, 0, MAVLINK_MSG_ID_PROPULSION_STATUS_LEN);
    memcpy(propulsion_status, _MAV_PAYLOAD(msg), len);
#endif
}
