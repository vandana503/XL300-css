#pragma once
// MESSAGE FIN_ANGLE PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_FIN_ANGLE 50155


typedef struct __mavlink_fin_angle_t {
 int16_t fin_commanded_cdeg[6]; /*< [cdeg] Commanded fin angle. Order: bow port, bow stbd, aft stbd top, aft stbd bottom, aft port top, aft port bottom*/
 int16_t fin_feedback_cdeg[6]; /*< [cdeg] Fin feedback angle, same order as fin_commanded_cdeg*/
} mavlink_fin_angle_t;

#define MAVLINK_MSG_ID_FIN_ANGLE_LEN 24
#define MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN 24
#define MAVLINK_MSG_ID_50155_LEN 24
#define MAVLINK_MSG_ID_50155_MIN_LEN 24

#define MAVLINK_MSG_ID_FIN_ANGLE_CRC 28
#define MAVLINK_MSG_ID_50155_CRC 28

#define MAVLINK_MSG_FIN_ANGLE_FIELD_FIN_COMMANDED_CDEG_LEN 6
#define MAVLINK_MSG_FIN_ANGLE_FIELD_FIN_FEEDBACK_CDEG_LEN 6

#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_FIN_ANGLE { \
    50155, \
    "FIN_ANGLE", \
    2, \
    {  { "fin_commanded_cdeg", NULL, MAVLINK_TYPE_INT16_T, 6, 0, offsetof(mavlink_fin_angle_t, fin_commanded_cdeg) }, \
         { "fin_feedback_cdeg", NULL, MAVLINK_TYPE_INT16_T, 6, 12, offsetof(mavlink_fin_angle_t, fin_feedback_cdeg) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_FIN_ANGLE { \
    "FIN_ANGLE", \
    2, \
    {  { "fin_commanded_cdeg", NULL, MAVLINK_TYPE_INT16_T, 6, 0, offsetof(mavlink_fin_angle_t, fin_commanded_cdeg) }, \
         { "fin_feedback_cdeg", NULL, MAVLINK_TYPE_INT16_T, 6, 12, offsetof(mavlink_fin_angle_t, fin_feedback_cdeg) }, \
         } \
}
#endif

/**
 * @brief Pack a fin_angle message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param fin_commanded_cdeg [cdeg] Commanded fin angle. Order: bow port, bow stbd, aft stbd top, aft stbd bottom, aft port top, aft port bottom
 * @param fin_feedback_cdeg [cdeg] Fin feedback angle, same order as fin_commanded_cdeg
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_fin_angle_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               const int16_t *fin_commanded_cdeg, const int16_t *fin_feedback_cdeg)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_FIN_ANGLE_LEN];

    _mav_put_int16_t_array(buf, 0, fin_commanded_cdeg, 6);
    _mav_put_int16_t_array(buf, 12, fin_feedback_cdeg, 6);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_FIN_ANGLE_LEN);
#else
    mavlink_fin_angle_t packet;

    mav_array_memcpy(packet.fin_commanded_cdeg, fin_commanded_cdeg, sizeof(int16_t)*6);
    mav_array_memcpy(packet.fin_feedback_cdeg, fin_feedback_cdeg, sizeof(int16_t)*6);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_FIN_ANGLE_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_FIN_ANGLE;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
}

/**
 * @brief Pack a fin_angle message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param fin_commanded_cdeg [cdeg] Commanded fin angle. Order: bow port, bow stbd, aft stbd top, aft stbd bottom, aft port top, aft port bottom
 * @param fin_feedback_cdeg [cdeg] Fin feedback angle, same order as fin_commanded_cdeg
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_fin_angle_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               const int16_t *fin_commanded_cdeg, const int16_t *fin_feedback_cdeg)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_FIN_ANGLE_LEN];

    _mav_put_int16_t_array(buf, 0, fin_commanded_cdeg, 6);
    _mav_put_int16_t_array(buf, 12, fin_feedback_cdeg, 6);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_FIN_ANGLE_LEN);
#else
    mavlink_fin_angle_t packet;

    mav_array_memcpy(packet.fin_commanded_cdeg, fin_commanded_cdeg, sizeof(int16_t)*6);
    mav_array_memcpy(packet.fin_feedback_cdeg, fin_feedback_cdeg, sizeof(int16_t)*6);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_FIN_ANGLE_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_FIN_ANGLE;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, 0);
#endif
}

/**
 * @brief Pack a fin_angle message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param fin_commanded_cdeg [cdeg] Commanded fin angle. Order: bow port, bow stbd, aft stbd top, aft stbd bottom, aft port top, aft port bottom
 * @param fin_feedback_cdeg [cdeg] Fin feedback angle, same order as fin_commanded_cdeg
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_fin_angle_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   const int16_t *fin_commanded_cdeg,const int16_t *fin_feedback_cdeg)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_FIN_ANGLE_LEN];

    _mav_put_int16_t_array(buf, 0, fin_commanded_cdeg, 6);
    _mav_put_int16_t_array(buf, 12, fin_feedback_cdeg, 6);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_FIN_ANGLE_LEN);
#else
    mavlink_fin_angle_t packet;

    mav_array_memcpy(packet.fin_commanded_cdeg, fin_commanded_cdeg, sizeof(int16_t)*6);
    mav_array_memcpy(packet.fin_feedback_cdeg, fin_feedback_cdeg, sizeof(int16_t)*6);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_FIN_ANGLE_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_FIN_ANGLE;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
}

/**
 * @brief Encode a fin_angle struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param fin_angle C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_fin_angle_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_fin_angle_t* fin_angle)
{
    return mavlink_msg_fin_angle_pack(system_id, component_id, msg, fin_angle->fin_commanded_cdeg, fin_angle->fin_feedback_cdeg);
}

/**
 * @brief Encode a fin_angle struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param fin_angle C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_fin_angle_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_fin_angle_t* fin_angle)
{
    return mavlink_msg_fin_angle_pack_chan(system_id, component_id, chan, msg, fin_angle->fin_commanded_cdeg, fin_angle->fin_feedback_cdeg);
}

/**
 * @brief Encode a fin_angle struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param fin_angle C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_fin_angle_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_fin_angle_t* fin_angle)
{
    return mavlink_msg_fin_angle_pack_status(system_id, component_id, _status, msg,  fin_angle->fin_commanded_cdeg, fin_angle->fin_feedback_cdeg);
}

/**
 * @brief Send a fin_angle message
 * @param chan MAVLink channel to send the message
 *
 * @param fin_commanded_cdeg [cdeg] Commanded fin angle. Order: bow port, bow stbd, aft stbd top, aft stbd bottom, aft port top, aft port bottom
 * @param fin_feedback_cdeg [cdeg] Fin feedback angle, same order as fin_commanded_cdeg
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_fin_angle_send(mavlink_channel_t chan, const int16_t *fin_commanded_cdeg, const int16_t *fin_feedback_cdeg)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_FIN_ANGLE_LEN];

    _mav_put_int16_t_array(buf, 0, fin_commanded_cdeg, 6);
    _mav_put_int16_t_array(buf, 12, fin_feedback_cdeg, 6);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_FIN_ANGLE, buf, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
#else
    mavlink_fin_angle_t packet;

    mav_array_memcpy(packet.fin_commanded_cdeg, fin_commanded_cdeg, sizeof(int16_t)*6);
    mav_array_memcpy(packet.fin_feedback_cdeg, fin_feedback_cdeg, sizeof(int16_t)*6);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_FIN_ANGLE, (const char *)&packet, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
#endif
}

/**
 * @brief Send a fin_angle message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_fin_angle_send_struct(mavlink_channel_t chan, const mavlink_fin_angle_t* fin_angle)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_fin_angle_send(chan, fin_angle->fin_commanded_cdeg, fin_angle->fin_feedback_cdeg);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_FIN_ANGLE, (const char *)fin_angle, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
#endif
}

#if MAVLINK_MSG_ID_FIN_ANGLE_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_fin_angle_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  const int16_t *fin_commanded_cdeg, const int16_t *fin_feedback_cdeg)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;

    _mav_put_int16_t_array(buf, 0, fin_commanded_cdeg, 6);
    _mav_put_int16_t_array(buf, 12, fin_feedback_cdeg, 6);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_FIN_ANGLE, buf, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
#else
    mavlink_fin_angle_t *packet = (mavlink_fin_angle_t *)msgbuf;

    mav_array_memcpy(packet->fin_commanded_cdeg, fin_commanded_cdeg, sizeof(int16_t)*6);
    mav_array_memcpy(packet->fin_feedback_cdeg, fin_feedback_cdeg, sizeof(int16_t)*6);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_FIN_ANGLE, (const char *)packet, MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN, MAVLINK_MSG_ID_FIN_ANGLE_LEN, MAVLINK_MSG_ID_FIN_ANGLE_CRC);
#endif
}
#endif

#endif

// MESSAGE FIN_ANGLE UNPACKING


/**
 * @brief Get field fin_commanded_cdeg from fin_angle message
 *
 * @return [cdeg] Commanded fin angle. Order: bow port, bow stbd, aft stbd top, aft stbd bottom, aft port top, aft port bottom
 */
static inline uint16_t mavlink_msg_fin_angle_get_fin_commanded_cdeg(const mavlink_message_t* msg, int16_t *fin_commanded_cdeg)
{
    return _MAV_RETURN_int16_t_array(msg, fin_commanded_cdeg, 6,  0);
}

/**
 * @brief Get field fin_feedback_cdeg from fin_angle message
 *
 * @return [cdeg] Fin feedback angle, same order as fin_commanded_cdeg
 */
static inline uint16_t mavlink_msg_fin_angle_get_fin_feedback_cdeg(const mavlink_message_t* msg, int16_t *fin_feedback_cdeg)
{
    return _MAV_RETURN_int16_t_array(msg, fin_feedback_cdeg, 6,  12);
}

/**
 * @brief Decode a fin_angle message into a struct
 *
 * @param msg The message to decode
 * @param fin_angle C-struct to decode the message contents into
 */
static inline void mavlink_msg_fin_angle_decode(const mavlink_message_t* msg, mavlink_fin_angle_t* fin_angle)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_fin_angle_get_fin_commanded_cdeg(msg, fin_angle->fin_commanded_cdeg);
    mavlink_msg_fin_angle_get_fin_feedback_cdeg(msg, fin_angle->fin_feedback_cdeg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_FIN_ANGLE_LEN ? msg->len : MAVLINK_MSG_ID_FIN_ANGLE_LEN;
    memset(fin_angle, 0, MAVLINK_MSG_ID_FIN_ANGLE_LEN);
    memcpy(fin_angle, _MAV_PAYLOAD(msg), len);
#endif
}
