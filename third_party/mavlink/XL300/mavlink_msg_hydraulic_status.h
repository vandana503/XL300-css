#pragma once
// MESSAGE HYDRAULIC_STATUS PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_HYDRAULIC_STATUS 50156


typedef struct __mavlink_hydraulic_status_t {
 uint16_t vp2_valve_open; /*<  VP-2 valve open bitmask, bit n = valve n+1 open (12 valves)*/
 uint8_t vp1_valve_open; /*<  VP-1 valve open bitmask, bit n = valve n+1 open (8 valves)*/
 uint8_t hpu_state[2]; /*<  HPU state: 0 unknown, 1 online, 2 standby, 3 fault. Index 0 = HPU-1, 1 = HPU-2*/
 uint8_t mast_state[3]; /*<  Mast state: 0 unknown, 1 lowered, 2 raised, 3 fault. Index 0 = mast 1, 1 = mast 2, 2 = mast 3*/
 uint8_t sump_level_pct; /*< [%] Sump level, 0 to 100*/
 uint8_t water_ingress; /*<  Water ingress: 0 unknown, 1 clear, 2 detected*/
} mavlink_hydraulic_status_t;

#define MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN 10
#define MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN 10
#define MAVLINK_MSG_ID_50156_LEN 10
#define MAVLINK_MSG_ID_50156_MIN_LEN 10

#define MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC 98
#define MAVLINK_MSG_ID_50156_CRC 98

#define MAVLINK_MSG_HYDRAULIC_STATUS_FIELD_HPU_STATE_LEN 2
#define MAVLINK_MSG_HYDRAULIC_STATUS_FIELD_MAST_STATE_LEN 3

#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_HYDRAULIC_STATUS { \
    50156, \
    "HYDRAULIC_STATUS", \
    6, \
    {  { "vp2_valve_open", NULL, MAVLINK_TYPE_UINT16_T, 0, 0, offsetof(mavlink_hydraulic_status_t, vp2_valve_open) }, \
         { "vp1_valve_open", NULL, MAVLINK_TYPE_UINT8_T, 0, 2, offsetof(mavlink_hydraulic_status_t, vp1_valve_open) }, \
         { "hpu_state", NULL, MAVLINK_TYPE_UINT8_T, 2, 3, offsetof(mavlink_hydraulic_status_t, hpu_state) }, \
         { "mast_state", NULL, MAVLINK_TYPE_UINT8_T, 3, 5, offsetof(mavlink_hydraulic_status_t, mast_state) }, \
         { "sump_level_pct", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_hydraulic_status_t, sump_level_pct) }, \
         { "water_ingress", NULL, MAVLINK_TYPE_UINT8_T, 0, 9, offsetof(mavlink_hydraulic_status_t, water_ingress) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_HYDRAULIC_STATUS { \
    "HYDRAULIC_STATUS", \
    6, \
    {  { "vp2_valve_open", NULL, MAVLINK_TYPE_UINT16_T, 0, 0, offsetof(mavlink_hydraulic_status_t, vp2_valve_open) }, \
         { "vp1_valve_open", NULL, MAVLINK_TYPE_UINT8_T, 0, 2, offsetof(mavlink_hydraulic_status_t, vp1_valve_open) }, \
         { "hpu_state", NULL, MAVLINK_TYPE_UINT8_T, 2, 3, offsetof(mavlink_hydraulic_status_t, hpu_state) }, \
         { "mast_state", NULL, MAVLINK_TYPE_UINT8_T, 3, 5, offsetof(mavlink_hydraulic_status_t, mast_state) }, \
         { "sump_level_pct", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_hydraulic_status_t, sump_level_pct) }, \
         { "water_ingress", NULL, MAVLINK_TYPE_UINT8_T, 0, 9, offsetof(mavlink_hydraulic_status_t, water_ingress) }, \
         } \
}
#endif

/**
 * @brief Pack a hydraulic_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param vp2_valve_open  VP-2 valve open bitmask, bit n = valve n+1 open (12 valves)
 * @param vp1_valve_open  VP-1 valve open bitmask, bit n = valve n+1 open (8 valves)
 * @param hpu_state  HPU state: 0 unknown, 1 online, 2 standby, 3 fault. Index 0 = HPU-1, 1 = HPU-2
 * @param mast_state  Mast state: 0 unknown, 1 lowered, 2 raised, 3 fault. Index 0 = mast 1, 1 = mast 2, 2 = mast 3
 * @param sump_level_pct [%] Sump level, 0 to 100
 * @param water_ingress  Water ingress: 0 unknown, 1 clear, 2 detected
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_hydraulic_status_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint16_t vp2_valve_open, uint8_t vp1_valve_open, const uint8_t *hpu_state, const uint8_t *mast_state, uint8_t sump_level_pct, uint8_t water_ingress)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN];
    _mav_put_uint16_t(buf, 0, vp2_valve_open);
    _mav_put_uint8_t(buf, 2, vp1_valve_open);
    _mav_put_uint8_t(buf, 8, sump_level_pct);
    _mav_put_uint8_t(buf, 9, water_ingress);
    _mav_put_uint8_t_array(buf, 3, hpu_state, 2);
    _mav_put_uint8_t_array(buf, 5, mast_state, 3);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN);
#else
    mavlink_hydraulic_status_t packet;
    packet.vp2_valve_open = vp2_valve_open;
    packet.vp1_valve_open = vp1_valve_open;
    packet.sump_level_pct = sump_level_pct;
    packet.water_ingress = water_ingress;
    mav_array_memcpy(packet.hpu_state, hpu_state, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.mast_state, mast_state, sizeof(uint8_t)*3);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_HYDRAULIC_STATUS;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
}

/**
 * @brief Pack a hydraulic_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param vp2_valve_open  VP-2 valve open bitmask, bit n = valve n+1 open (12 valves)
 * @param vp1_valve_open  VP-1 valve open bitmask, bit n = valve n+1 open (8 valves)
 * @param hpu_state  HPU state: 0 unknown, 1 online, 2 standby, 3 fault. Index 0 = HPU-1, 1 = HPU-2
 * @param mast_state  Mast state: 0 unknown, 1 lowered, 2 raised, 3 fault. Index 0 = mast 1, 1 = mast 2, 2 = mast 3
 * @param sump_level_pct [%] Sump level, 0 to 100
 * @param water_ingress  Water ingress: 0 unknown, 1 clear, 2 detected
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_hydraulic_status_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint16_t vp2_valve_open, uint8_t vp1_valve_open, const uint8_t *hpu_state, const uint8_t *mast_state, uint8_t sump_level_pct, uint8_t water_ingress)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN];
    _mav_put_uint16_t(buf, 0, vp2_valve_open);
    _mav_put_uint8_t(buf, 2, vp1_valve_open);
    _mav_put_uint8_t(buf, 8, sump_level_pct);
    _mav_put_uint8_t(buf, 9, water_ingress);
    _mav_put_uint8_t_array(buf, 3, hpu_state, 2);
    _mav_put_uint8_t_array(buf, 5, mast_state, 3);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN);
#else
    mavlink_hydraulic_status_t packet;
    packet.vp2_valve_open = vp2_valve_open;
    packet.vp1_valve_open = vp1_valve_open;
    packet.sump_level_pct = sump_level_pct;
    packet.water_ingress = water_ingress;
    mav_array_memcpy(packet.hpu_state, hpu_state, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.mast_state, mast_state, sizeof(uint8_t)*3);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_HYDRAULIC_STATUS;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, 0);
#endif
}

/**
 * @brief Pack a hydraulic_status message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param vp2_valve_open  VP-2 valve open bitmask, bit n = valve n+1 open (12 valves)
 * @param vp1_valve_open  VP-1 valve open bitmask, bit n = valve n+1 open (8 valves)
 * @param hpu_state  HPU state: 0 unknown, 1 online, 2 standby, 3 fault. Index 0 = HPU-1, 1 = HPU-2
 * @param mast_state  Mast state: 0 unknown, 1 lowered, 2 raised, 3 fault. Index 0 = mast 1, 1 = mast 2, 2 = mast 3
 * @param sump_level_pct [%] Sump level, 0 to 100
 * @param water_ingress  Water ingress: 0 unknown, 1 clear, 2 detected
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_hydraulic_status_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint16_t vp2_valve_open,uint8_t vp1_valve_open,const uint8_t *hpu_state,const uint8_t *mast_state,uint8_t sump_level_pct,uint8_t water_ingress)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN];
    _mav_put_uint16_t(buf, 0, vp2_valve_open);
    _mav_put_uint8_t(buf, 2, vp1_valve_open);
    _mav_put_uint8_t(buf, 8, sump_level_pct);
    _mav_put_uint8_t(buf, 9, water_ingress);
    _mav_put_uint8_t_array(buf, 3, hpu_state, 2);
    _mav_put_uint8_t_array(buf, 5, mast_state, 3);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN);
#else
    mavlink_hydraulic_status_t packet;
    packet.vp2_valve_open = vp2_valve_open;
    packet.vp1_valve_open = vp1_valve_open;
    packet.sump_level_pct = sump_level_pct;
    packet.water_ingress = water_ingress;
    mav_array_memcpy(packet.hpu_state, hpu_state, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.mast_state, mast_state, sizeof(uint8_t)*3);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_HYDRAULIC_STATUS;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
}

/**
 * @brief Encode a hydraulic_status struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param hydraulic_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_hydraulic_status_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_hydraulic_status_t* hydraulic_status)
{
    return mavlink_msg_hydraulic_status_pack(system_id, component_id, msg, hydraulic_status->vp2_valve_open, hydraulic_status->vp1_valve_open, hydraulic_status->hpu_state, hydraulic_status->mast_state, hydraulic_status->sump_level_pct, hydraulic_status->water_ingress);
}

/**
 * @brief Encode a hydraulic_status struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param hydraulic_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_hydraulic_status_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_hydraulic_status_t* hydraulic_status)
{
    return mavlink_msg_hydraulic_status_pack_chan(system_id, component_id, chan, msg, hydraulic_status->vp2_valve_open, hydraulic_status->vp1_valve_open, hydraulic_status->hpu_state, hydraulic_status->mast_state, hydraulic_status->sump_level_pct, hydraulic_status->water_ingress);
}

/**
 * @brief Encode a hydraulic_status struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param hydraulic_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_hydraulic_status_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_hydraulic_status_t* hydraulic_status)
{
    return mavlink_msg_hydraulic_status_pack_status(system_id, component_id, _status, msg,  hydraulic_status->vp2_valve_open, hydraulic_status->vp1_valve_open, hydraulic_status->hpu_state, hydraulic_status->mast_state, hydraulic_status->sump_level_pct, hydraulic_status->water_ingress);
}

/**
 * @brief Send a hydraulic_status message
 * @param chan MAVLink channel to send the message
 *
 * @param vp2_valve_open  VP-2 valve open bitmask, bit n = valve n+1 open (12 valves)
 * @param vp1_valve_open  VP-1 valve open bitmask, bit n = valve n+1 open (8 valves)
 * @param hpu_state  HPU state: 0 unknown, 1 online, 2 standby, 3 fault. Index 0 = HPU-1, 1 = HPU-2
 * @param mast_state  Mast state: 0 unknown, 1 lowered, 2 raised, 3 fault. Index 0 = mast 1, 1 = mast 2, 2 = mast 3
 * @param sump_level_pct [%] Sump level, 0 to 100
 * @param water_ingress  Water ingress: 0 unknown, 1 clear, 2 detected
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_hydraulic_status_send(mavlink_channel_t chan, uint16_t vp2_valve_open, uint8_t vp1_valve_open, const uint8_t *hpu_state, const uint8_t *mast_state, uint8_t sump_level_pct, uint8_t water_ingress)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN];
    _mav_put_uint16_t(buf, 0, vp2_valve_open);
    _mav_put_uint8_t(buf, 2, vp1_valve_open);
    _mav_put_uint8_t(buf, 8, sump_level_pct);
    _mav_put_uint8_t(buf, 9, water_ingress);
    _mav_put_uint8_t_array(buf, 3, hpu_state, 2);
    _mav_put_uint8_t_array(buf, 5, mast_state, 3);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HYDRAULIC_STATUS, buf, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
#else
    mavlink_hydraulic_status_t packet;
    packet.vp2_valve_open = vp2_valve_open;
    packet.vp1_valve_open = vp1_valve_open;
    packet.sump_level_pct = sump_level_pct;
    packet.water_ingress = water_ingress;
    mav_array_memcpy(packet.hpu_state, hpu_state, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.mast_state, mast_state, sizeof(uint8_t)*3);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HYDRAULIC_STATUS, (const char *)&packet, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
#endif
}

/**
 * @brief Send a hydraulic_status message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_hydraulic_status_send_struct(mavlink_channel_t chan, const mavlink_hydraulic_status_t* hydraulic_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_hydraulic_status_send(chan, hydraulic_status->vp2_valve_open, hydraulic_status->vp1_valve_open, hydraulic_status->hpu_state, hydraulic_status->mast_state, hydraulic_status->sump_level_pct, hydraulic_status->water_ingress);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HYDRAULIC_STATUS, (const char *)hydraulic_status, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
#endif
}

#if MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_hydraulic_status_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint16_t vp2_valve_open, uint8_t vp1_valve_open, const uint8_t *hpu_state, const uint8_t *mast_state, uint8_t sump_level_pct, uint8_t water_ingress)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint16_t(buf, 0, vp2_valve_open);
    _mav_put_uint8_t(buf, 2, vp1_valve_open);
    _mav_put_uint8_t(buf, 8, sump_level_pct);
    _mav_put_uint8_t(buf, 9, water_ingress);
    _mav_put_uint8_t_array(buf, 3, hpu_state, 2);
    _mav_put_uint8_t_array(buf, 5, mast_state, 3);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HYDRAULIC_STATUS, buf, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
#else
    mavlink_hydraulic_status_t *packet = (mavlink_hydraulic_status_t *)msgbuf;
    packet->vp2_valve_open = vp2_valve_open;
    packet->vp1_valve_open = vp1_valve_open;
    packet->sump_level_pct = sump_level_pct;
    packet->water_ingress = water_ingress;
    mav_array_memcpy(packet->hpu_state, hpu_state, sizeof(uint8_t)*2);
    mav_array_memcpy(packet->mast_state, mast_state, sizeof(uint8_t)*3);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HYDRAULIC_STATUS, (const char *)packet, MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN, MAVLINK_MSG_ID_HYDRAULIC_STATUS_CRC);
#endif
}
#endif

#endif

// MESSAGE HYDRAULIC_STATUS UNPACKING


/**
 * @brief Get field vp2_valve_open from hydraulic_status message
 *
 * @return  VP-2 valve open bitmask, bit n = valve n+1 open (12 valves)
 */
static inline uint16_t mavlink_msg_hydraulic_status_get_vp2_valve_open(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  0);
}

/**
 * @brief Get field vp1_valve_open from hydraulic_status message
 *
 * @return  VP-1 valve open bitmask, bit n = valve n+1 open (8 valves)
 */
static inline uint8_t mavlink_msg_hydraulic_status_get_vp1_valve_open(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  2);
}

/**
 * @brief Get field hpu_state from hydraulic_status message
 *
 * @return  HPU state: 0 unknown, 1 online, 2 standby, 3 fault. Index 0 = HPU-1, 1 = HPU-2
 */
static inline uint16_t mavlink_msg_hydraulic_status_get_hpu_state(const mavlink_message_t* msg, uint8_t *hpu_state)
{
    return _MAV_RETURN_uint8_t_array(msg, hpu_state, 2,  3);
}

/**
 * @brief Get field mast_state from hydraulic_status message
 *
 * @return  Mast state: 0 unknown, 1 lowered, 2 raised, 3 fault. Index 0 = mast 1, 1 = mast 2, 2 = mast 3
 */
static inline uint16_t mavlink_msg_hydraulic_status_get_mast_state(const mavlink_message_t* msg, uint8_t *mast_state)
{
    return _MAV_RETURN_uint8_t_array(msg, mast_state, 3,  5);
}

/**
 * @brief Get field sump_level_pct from hydraulic_status message
 *
 * @return [%] Sump level, 0 to 100
 */
static inline uint8_t mavlink_msg_hydraulic_status_get_sump_level_pct(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  8);
}

/**
 * @brief Get field water_ingress from hydraulic_status message
 *
 * @return  Water ingress: 0 unknown, 1 clear, 2 detected
 */
static inline uint8_t mavlink_msg_hydraulic_status_get_water_ingress(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  9);
}

/**
 * @brief Decode a hydraulic_status message into a struct
 *
 * @param msg The message to decode
 * @param hydraulic_status C-struct to decode the message contents into
 */
static inline void mavlink_msg_hydraulic_status_decode(const mavlink_message_t* msg, mavlink_hydraulic_status_t* hydraulic_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    hydraulic_status->vp2_valve_open = mavlink_msg_hydraulic_status_get_vp2_valve_open(msg);
    hydraulic_status->vp1_valve_open = mavlink_msg_hydraulic_status_get_vp1_valve_open(msg);
    mavlink_msg_hydraulic_status_get_hpu_state(msg, hydraulic_status->hpu_state);
    mavlink_msg_hydraulic_status_get_mast_state(msg, hydraulic_status->mast_state);
    hydraulic_status->sump_level_pct = mavlink_msg_hydraulic_status_get_sump_level_pct(msg);
    hydraulic_status->water_ingress = mavlink_msg_hydraulic_status_get_water_ingress(msg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN ? msg->len : MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN;
    memset(hydraulic_status, 0, MAVLINK_MSG_ID_HYDRAULIC_STATUS_LEN);
    memcpy(hydraulic_status, _MAV_PAYLOAD(msg), len);
#endif
}
