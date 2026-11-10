#pragma once
// MESSAGE HEALTH_STATUS_DATA PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_HEALTH_STATUS_DATA 50152


typedef struct __mavlink_health_status_data_t {
 uint8_t health_ins; /*<  INS*/
 uint8_t health_ctd; /*<  CTD*/
 uint8_t health_svp; /*<  SVP*/
 uint8_t health_current_meter; /*<  Current meter*/
 uint8_t health_oas; /*<  OAS*/
 uint8_t health_fls; /*<  FLS*/
 uint8_t health_masss; /*<  MASSS*/
 uint8_t health_cameras; /*<  Cameras*/
 uint8_t health_eoir; /*<  EO/IR*/
 uint8_t health_esm; /*<  ESM*/
 uint8_t health_tas; /*<  TAS*/
 uint8_t health_fas; /*<  FAS*/
} mavlink_health_status_data_t;

#define MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN 12
#define MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN 12
#define MAVLINK_MSG_ID_50152_LEN 12
#define MAVLINK_MSG_ID_50152_MIN_LEN 12

#define MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC 172
#define MAVLINK_MSG_ID_50152_CRC 172



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_HEALTH_STATUS_DATA { \
    50152, \
    "HEALTH_STATUS_DATA", \
    12, \
    {  { "health_ins", NULL, MAVLINK_TYPE_UINT8_T, 0, 0, offsetof(mavlink_health_status_data_t, health_ins) }, \
         { "health_ctd", NULL, MAVLINK_TYPE_UINT8_T, 0, 1, offsetof(mavlink_health_status_data_t, health_ctd) }, \
         { "health_svp", NULL, MAVLINK_TYPE_UINT8_T, 0, 2, offsetof(mavlink_health_status_data_t, health_svp) }, \
         { "health_current_meter", NULL, MAVLINK_TYPE_UINT8_T, 0, 3, offsetof(mavlink_health_status_data_t, health_current_meter) }, \
         { "health_oas", NULL, MAVLINK_TYPE_UINT8_T, 0, 4, offsetof(mavlink_health_status_data_t, health_oas) }, \
         { "health_fls", NULL, MAVLINK_TYPE_UINT8_T, 0, 5, offsetof(mavlink_health_status_data_t, health_fls) }, \
         { "health_masss", NULL, MAVLINK_TYPE_UINT8_T, 0, 6, offsetof(mavlink_health_status_data_t, health_masss) }, \
         { "health_cameras", NULL, MAVLINK_TYPE_UINT8_T, 0, 7, offsetof(mavlink_health_status_data_t, health_cameras) }, \
         { "health_eoir", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_health_status_data_t, health_eoir) }, \
         { "health_esm", NULL, MAVLINK_TYPE_UINT8_T, 0, 9, offsetof(mavlink_health_status_data_t, health_esm) }, \
         { "health_tas", NULL, MAVLINK_TYPE_UINT8_T, 0, 10, offsetof(mavlink_health_status_data_t, health_tas) }, \
         { "health_fas", NULL, MAVLINK_TYPE_UINT8_T, 0, 11, offsetof(mavlink_health_status_data_t, health_fas) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_HEALTH_STATUS_DATA { \
    "HEALTH_STATUS_DATA", \
    12, \
    {  { "health_ins", NULL, MAVLINK_TYPE_UINT8_T, 0, 0, offsetof(mavlink_health_status_data_t, health_ins) }, \
         { "health_ctd", NULL, MAVLINK_TYPE_UINT8_T, 0, 1, offsetof(mavlink_health_status_data_t, health_ctd) }, \
         { "health_svp", NULL, MAVLINK_TYPE_UINT8_T, 0, 2, offsetof(mavlink_health_status_data_t, health_svp) }, \
         { "health_current_meter", NULL, MAVLINK_TYPE_UINT8_T, 0, 3, offsetof(mavlink_health_status_data_t, health_current_meter) }, \
         { "health_oas", NULL, MAVLINK_TYPE_UINT8_T, 0, 4, offsetof(mavlink_health_status_data_t, health_oas) }, \
         { "health_fls", NULL, MAVLINK_TYPE_UINT8_T, 0, 5, offsetof(mavlink_health_status_data_t, health_fls) }, \
         { "health_masss", NULL, MAVLINK_TYPE_UINT8_T, 0, 6, offsetof(mavlink_health_status_data_t, health_masss) }, \
         { "health_cameras", NULL, MAVLINK_TYPE_UINT8_T, 0, 7, offsetof(mavlink_health_status_data_t, health_cameras) }, \
         { "health_eoir", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_health_status_data_t, health_eoir) }, \
         { "health_esm", NULL, MAVLINK_TYPE_UINT8_T, 0, 9, offsetof(mavlink_health_status_data_t, health_esm) }, \
         { "health_tas", NULL, MAVLINK_TYPE_UINT8_T, 0, 10, offsetof(mavlink_health_status_data_t, health_tas) }, \
         { "health_fas", NULL, MAVLINK_TYPE_UINT8_T, 0, 11, offsetof(mavlink_health_status_data_t, health_fas) }, \
         } \
}
#endif

/**
 * @brief Pack a health_status_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param health_ins  INS
 * @param health_ctd  CTD
 * @param health_svp  SVP
 * @param health_current_meter  Current meter
 * @param health_oas  OAS
 * @param health_fls  FLS
 * @param health_masss  MASSS
 * @param health_cameras  Cameras
 * @param health_eoir  EO/IR
 * @param health_esm  ESM
 * @param health_tas  TAS
 * @param health_fas  FAS
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_health_status_data_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint8_t health_ins, uint8_t health_ctd, uint8_t health_svp, uint8_t health_current_meter, uint8_t health_oas, uint8_t health_fls, uint8_t health_masss, uint8_t health_cameras, uint8_t health_eoir, uint8_t health_esm, uint8_t health_tas, uint8_t health_fas)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN];
    _mav_put_uint8_t(buf, 0, health_ins);
    _mav_put_uint8_t(buf, 1, health_ctd);
    _mav_put_uint8_t(buf, 2, health_svp);
    _mav_put_uint8_t(buf, 3, health_current_meter);
    _mav_put_uint8_t(buf, 4, health_oas);
    _mav_put_uint8_t(buf, 5, health_fls);
    _mav_put_uint8_t(buf, 6, health_masss);
    _mav_put_uint8_t(buf, 7, health_cameras);
    _mav_put_uint8_t(buf, 8, health_eoir);
    _mav_put_uint8_t(buf, 9, health_esm);
    _mav_put_uint8_t(buf, 10, health_tas);
    _mav_put_uint8_t(buf, 11, health_fas);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN);
#else
    mavlink_health_status_data_t packet;
    packet.health_ins = health_ins;
    packet.health_ctd = health_ctd;
    packet.health_svp = health_svp;
    packet.health_current_meter = health_current_meter;
    packet.health_oas = health_oas;
    packet.health_fls = health_fls;
    packet.health_masss = health_masss;
    packet.health_cameras = health_cameras;
    packet.health_eoir = health_eoir;
    packet.health_esm = health_esm;
    packet.health_tas = health_tas;
    packet.health_fas = health_fas;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_HEALTH_STATUS_DATA;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
}

/**
 * @brief Pack a health_status_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param health_ins  INS
 * @param health_ctd  CTD
 * @param health_svp  SVP
 * @param health_current_meter  Current meter
 * @param health_oas  OAS
 * @param health_fls  FLS
 * @param health_masss  MASSS
 * @param health_cameras  Cameras
 * @param health_eoir  EO/IR
 * @param health_esm  ESM
 * @param health_tas  TAS
 * @param health_fas  FAS
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_health_status_data_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint8_t health_ins, uint8_t health_ctd, uint8_t health_svp, uint8_t health_current_meter, uint8_t health_oas, uint8_t health_fls, uint8_t health_masss, uint8_t health_cameras, uint8_t health_eoir, uint8_t health_esm, uint8_t health_tas, uint8_t health_fas)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN];
    _mav_put_uint8_t(buf, 0, health_ins);
    _mav_put_uint8_t(buf, 1, health_ctd);
    _mav_put_uint8_t(buf, 2, health_svp);
    _mav_put_uint8_t(buf, 3, health_current_meter);
    _mav_put_uint8_t(buf, 4, health_oas);
    _mav_put_uint8_t(buf, 5, health_fls);
    _mav_put_uint8_t(buf, 6, health_masss);
    _mav_put_uint8_t(buf, 7, health_cameras);
    _mav_put_uint8_t(buf, 8, health_eoir);
    _mav_put_uint8_t(buf, 9, health_esm);
    _mav_put_uint8_t(buf, 10, health_tas);
    _mav_put_uint8_t(buf, 11, health_fas);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN);
#else
    mavlink_health_status_data_t packet;
    packet.health_ins = health_ins;
    packet.health_ctd = health_ctd;
    packet.health_svp = health_svp;
    packet.health_current_meter = health_current_meter;
    packet.health_oas = health_oas;
    packet.health_fls = health_fls;
    packet.health_masss = health_masss;
    packet.health_cameras = health_cameras;
    packet.health_eoir = health_eoir;
    packet.health_esm = health_esm;
    packet.health_tas = health_tas;
    packet.health_fas = health_fas;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_HEALTH_STATUS_DATA;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, 0);
#endif
}

/**
 * @brief Pack a health_status_data message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param health_ins  INS
 * @param health_ctd  CTD
 * @param health_svp  SVP
 * @param health_current_meter  Current meter
 * @param health_oas  OAS
 * @param health_fls  FLS
 * @param health_masss  MASSS
 * @param health_cameras  Cameras
 * @param health_eoir  EO/IR
 * @param health_esm  ESM
 * @param health_tas  TAS
 * @param health_fas  FAS
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_health_status_data_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint8_t health_ins,uint8_t health_ctd,uint8_t health_svp,uint8_t health_current_meter,uint8_t health_oas,uint8_t health_fls,uint8_t health_masss,uint8_t health_cameras,uint8_t health_eoir,uint8_t health_esm,uint8_t health_tas,uint8_t health_fas)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN];
    _mav_put_uint8_t(buf, 0, health_ins);
    _mav_put_uint8_t(buf, 1, health_ctd);
    _mav_put_uint8_t(buf, 2, health_svp);
    _mav_put_uint8_t(buf, 3, health_current_meter);
    _mav_put_uint8_t(buf, 4, health_oas);
    _mav_put_uint8_t(buf, 5, health_fls);
    _mav_put_uint8_t(buf, 6, health_masss);
    _mav_put_uint8_t(buf, 7, health_cameras);
    _mav_put_uint8_t(buf, 8, health_eoir);
    _mav_put_uint8_t(buf, 9, health_esm);
    _mav_put_uint8_t(buf, 10, health_tas);
    _mav_put_uint8_t(buf, 11, health_fas);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN);
#else
    mavlink_health_status_data_t packet;
    packet.health_ins = health_ins;
    packet.health_ctd = health_ctd;
    packet.health_svp = health_svp;
    packet.health_current_meter = health_current_meter;
    packet.health_oas = health_oas;
    packet.health_fls = health_fls;
    packet.health_masss = health_masss;
    packet.health_cameras = health_cameras;
    packet.health_eoir = health_eoir;
    packet.health_esm = health_esm;
    packet.health_tas = health_tas;
    packet.health_fas = health_fas;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_HEALTH_STATUS_DATA;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
}

/**
 * @brief Encode a health_status_data struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param health_status_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_health_status_data_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_health_status_data_t* health_status_data)
{
    return mavlink_msg_health_status_data_pack(system_id, component_id, msg, health_status_data->health_ins, health_status_data->health_ctd, health_status_data->health_svp, health_status_data->health_current_meter, health_status_data->health_oas, health_status_data->health_fls, health_status_data->health_masss, health_status_data->health_cameras, health_status_data->health_eoir, health_status_data->health_esm, health_status_data->health_tas, health_status_data->health_fas);
}

/**
 * @brief Encode a health_status_data struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param health_status_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_health_status_data_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_health_status_data_t* health_status_data)
{
    return mavlink_msg_health_status_data_pack_chan(system_id, component_id, chan, msg, health_status_data->health_ins, health_status_data->health_ctd, health_status_data->health_svp, health_status_data->health_current_meter, health_status_data->health_oas, health_status_data->health_fls, health_status_data->health_masss, health_status_data->health_cameras, health_status_data->health_eoir, health_status_data->health_esm, health_status_data->health_tas, health_status_data->health_fas);
}

/**
 * @brief Encode a health_status_data struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param health_status_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_health_status_data_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_health_status_data_t* health_status_data)
{
    return mavlink_msg_health_status_data_pack_status(system_id, component_id, _status, msg,  health_status_data->health_ins, health_status_data->health_ctd, health_status_data->health_svp, health_status_data->health_current_meter, health_status_data->health_oas, health_status_data->health_fls, health_status_data->health_masss, health_status_data->health_cameras, health_status_data->health_eoir, health_status_data->health_esm, health_status_data->health_tas, health_status_data->health_fas);
}

/**
 * @brief Send a health_status_data message
 * @param chan MAVLink channel to send the message
 *
 * @param health_ins  INS
 * @param health_ctd  CTD
 * @param health_svp  SVP
 * @param health_current_meter  Current meter
 * @param health_oas  OAS
 * @param health_fls  FLS
 * @param health_masss  MASSS
 * @param health_cameras  Cameras
 * @param health_eoir  EO/IR
 * @param health_esm  ESM
 * @param health_tas  TAS
 * @param health_fas  FAS
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_health_status_data_send(mavlink_channel_t chan, uint8_t health_ins, uint8_t health_ctd, uint8_t health_svp, uint8_t health_current_meter, uint8_t health_oas, uint8_t health_fls, uint8_t health_masss, uint8_t health_cameras, uint8_t health_eoir, uint8_t health_esm, uint8_t health_tas, uint8_t health_fas)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN];
    _mav_put_uint8_t(buf, 0, health_ins);
    _mav_put_uint8_t(buf, 1, health_ctd);
    _mav_put_uint8_t(buf, 2, health_svp);
    _mav_put_uint8_t(buf, 3, health_current_meter);
    _mav_put_uint8_t(buf, 4, health_oas);
    _mav_put_uint8_t(buf, 5, health_fls);
    _mav_put_uint8_t(buf, 6, health_masss);
    _mav_put_uint8_t(buf, 7, health_cameras);
    _mav_put_uint8_t(buf, 8, health_eoir);
    _mav_put_uint8_t(buf, 9, health_esm);
    _mav_put_uint8_t(buf, 10, health_tas);
    _mav_put_uint8_t(buf, 11, health_fas);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HEALTH_STATUS_DATA, buf, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
#else
    mavlink_health_status_data_t packet;
    packet.health_ins = health_ins;
    packet.health_ctd = health_ctd;
    packet.health_svp = health_svp;
    packet.health_current_meter = health_current_meter;
    packet.health_oas = health_oas;
    packet.health_fls = health_fls;
    packet.health_masss = health_masss;
    packet.health_cameras = health_cameras;
    packet.health_eoir = health_eoir;
    packet.health_esm = health_esm;
    packet.health_tas = health_tas;
    packet.health_fas = health_fas;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HEALTH_STATUS_DATA, (const char *)&packet, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
#endif
}

/**
 * @brief Send a health_status_data message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_health_status_data_send_struct(mavlink_channel_t chan, const mavlink_health_status_data_t* health_status_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_health_status_data_send(chan, health_status_data->health_ins, health_status_data->health_ctd, health_status_data->health_svp, health_status_data->health_current_meter, health_status_data->health_oas, health_status_data->health_fls, health_status_data->health_masss, health_status_data->health_cameras, health_status_data->health_eoir, health_status_data->health_esm, health_status_data->health_tas, health_status_data->health_fas);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HEALTH_STATUS_DATA, (const char *)health_status_data, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
#endif
}

#if MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_health_status_data_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint8_t health_ins, uint8_t health_ctd, uint8_t health_svp, uint8_t health_current_meter, uint8_t health_oas, uint8_t health_fls, uint8_t health_masss, uint8_t health_cameras, uint8_t health_eoir, uint8_t health_esm, uint8_t health_tas, uint8_t health_fas)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint8_t(buf, 0, health_ins);
    _mav_put_uint8_t(buf, 1, health_ctd);
    _mav_put_uint8_t(buf, 2, health_svp);
    _mav_put_uint8_t(buf, 3, health_current_meter);
    _mav_put_uint8_t(buf, 4, health_oas);
    _mav_put_uint8_t(buf, 5, health_fls);
    _mav_put_uint8_t(buf, 6, health_masss);
    _mav_put_uint8_t(buf, 7, health_cameras);
    _mav_put_uint8_t(buf, 8, health_eoir);
    _mav_put_uint8_t(buf, 9, health_esm);
    _mav_put_uint8_t(buf, 10, health_tas);
    _mav_put_uint8_t(buf, 11, health_fas);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HEALTH_STATUS_DATA, buf, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
#else
    mavlink_health_status_data_t *packet = (mavlink_health_status_data_t *)msgbuf;
    packet->health_ins = health_ins;
    packet->health_ctd = health_ctd;
    packet->health_svp = health_svp;
    packet->health_current_meter = health_current_meter;
    packet->health_oas = health_oas;
    packet->health_fls = health_fls;
    packet->health_masss = health_masss;
    packet->health_cameras = health_cameras;
    packet->health_eoir = health_eoir;
    packet->health_esm = health_esm;
    packet->health_tas = health_tas;
    packet->health_fas = health_fas;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_HEALTH_STATUS_DATA, (const char *)packet, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_CRC);
#endif
}
#endif

#endif

// MESSAGE HEALTH_STATUS_DATA UNPACKING


/**
 * @brief Get field health_ins from health_status_data message
 *
 * @return  INS
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_ins(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  0);
}

/**
 * @brief Get field health_ctd from health_status_data message
 *
 * @return  CTD
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_ctd(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  1);
}

/**
 * @brief Get field health_svp from health_status_data message
 *
 * @return  SVP
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_svp(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  2);
}

/**
 * @brief Get field health_current_meter from health_status_data message
 *
 * @return  Current meter
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_current_meter(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  3);
}

/**
 * @brief Get field health_oas from health_status_data message
 *
 * @return  OAS
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_oas(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  4);
}

/**
 * @brief Get field health_fls from health_status_data message
 *
 * @return  FLS
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_fls(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  5);
}

/**
 * @brief Get field health_masss from health_status_data message
 *
 * @return  MASSS
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_masss(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  6);
}

/**
 * @brief Get field health_cameras from health_status_data message
 *
 * @return  Cameras
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_cameras(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  7);
}

/**
 * @brief Get field health_eoir from health_status_data message
 *
 * @return  EO/IR
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_eoir(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  8);
}

/**
 * @brief Get field health_esm from health_status_data message
 *
 * @return  ESM
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_esm(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  9);
}

/**
 * @brief Get field health_tas from health_status_data message
 *
 * @return  TAS
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_tas(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  10);
}

/**
 * @brief Get field health_fas from health_status_data message
 *
 * @return  FAS
 */
static inline uint8_t mavlink_msg_health_status_data_get_health_fas(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  11);
}

/**
 * @brief Decode a health_status_data message into a struct
 *
 * @param msg The message to decode
 * @param health_status_data C-struct to decode the message contents into
 */
static inline void mavlink_msg_health_status_data_decode(const mavlink_message_t* msg, mavlink_health_status_data_t* health_status_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    health_status_data->health_ins = mavlink_msg_health_status_data_get_health_ins(msg);
    health_status_data->health_ctd = mavlink_msg_health_status_data_get_health_ctd(msg);
    health_status_data->health_svp = mavlink_msg_health_status_data_get_health_svp(msg);
    health_status_data->health_current_meter = mavlink_msg_health_status_data_get_health_current_meter(msg);
    health_status_data->health_oas = mavlink_msg_health_status_data_get_health_oas(msg);
    health_status_data->health_fls = mavlink_msg_health_status_data_get_health_fls(msg);
    health_status_data->health_masss = mavlink_msg_health_status_data_get_health_masss(msg);
    health_status_data->health_cameras = mavlink_msg_health_status_data_get_health_cameras(msg);
    health_status_data->health_eoir = mavlink_msg_health_status_data_get_health_eoir(msg);
    health_status_data->health_esm = mavlink_msg_health_status_data_get_health_esm(msg);
    health_status_data->health_tas = mavlink_msg_health_status_data_get_health_tas(msg);
    health_status_data->health_fas = mavlink_msg_health_status_data_get_health_fas(msg);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN ? msg->len : MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN;
    memset(health_status_data, 0, MAVLINK_MSG_ID_HEALTH_STATUS_DATA_LEN);
    memcpy(health_status_data, _MAV_PAYLOAD(msg), len);
#endif
}
