#pragma once
// MESSAGE TBSS_DATA PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_TBSS_DATA 181


typedef struct __mavlink_tbss_data_t {
 float draft; /*< [m] Draft*/
 float freeboard; /*< [m] Freeboard*/
 uint8_t mbt_vent_status[4]; /*<  MBT Vent open:1/close:0 status */
 uint8_t vbt_valve_status[4]; /*<  VBT Vent open:1/close:0 status */
 uint8_t MBT_capacity[8]; /*<  Capacity of each MBT (0-134)*/
 uint8_t VBT_capacity[2]; /*<  Capacity of each MBT (0-134)*/
 uint8_t system_status[4]; /*<  
        Index 0: Tank sensing status (0 = Not OK, 1 = OK)
        Index 1: Valve feedback status (0 = Not OK, 1 = OK)
        Index 2: Pump availability (0 = Not Available, 1 = Available)
        Index 3: HPA supply status (0 = Not Available, 1 = Available)
    */
} mavlink_tbss_data_t;

#define MAVLINK_MSG_ID_TBSS_DATA_LEN 30
#define MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN 30
#define MAVLINK_MSG_ID_181_LEN 30
#define MAVLINK_MSG_ID_181_MIN_LEN 30

#define MAVLINK_MSG_ID_TBSS_DATA_CRC 157
#define MAVLINK_MSG_ID_181_CRC 157

#define MAVLINK_MSG_TBSS_DATA_FIELD_MBT_VENT_STATUS_LEN 4
#define MAVLINK_MSG_TBSS_DATA_FIELD_VBT_VALVE_STATUS_LEN 4
#define MAVLINK_MSG_TBSS_DATA_FIELD_MBT_CAPACITY_LEN 8
#define MAVLINK_MSG_TBSS_DATA_FIELD_VBT_CAPACITY_LEN 2
#define MAVLINK_MSG_TBSS_DATA_FIELD_SYSTEM_STATUS_LEN 4

#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_TBSS_DATA { \
    181, \
    "TBSS_DATA", \
    7, \
    {  { "mbt_vent_status", NULL, MAVLINK_TYPE_UINT8_T, 4, 8, offsetof(mavlink_tbss_data_t, mbt_vent_status) }, \
         { "vbt_valve_status", NULL, MAVLINK_TYPE_UINT8_T, 4, 12, offsetof(mavlink_tbss_data_t, vbt_valve_status) }, \
         { "MBT_capacity", NULL, MAVLINK_TYPE_UINT8_T, 8, 16, offsetof(mavlink_tbss_data_t, MBT_capacity) }, \
         { "VBT_capacity", NULL, MAVLINK_TYPE_UINT8_T, 2, 24, offsetof(mavlink_tbss_data_t, VBT_capacity) }, \
         { "system_status", NULL, MAVLINK_TYPE_UINT8_T, 4, 26, offsetof(mavlink_tbss_data_t, system_status) }, \
         { "draft", NULL, MAVLINK_TYPE_FLOAT, 0, 0, offsetof(mavlink_tbss_data_t, draft) }, \
         { "freeboard", NULL, MAVLINK_TYPE_FLOAT, 0, 4, offsetof(mavlink_tbss_data_t, freeboard) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_TBSS_DATA { \
    "TBSS_DATA", \
    7, \
    {  { "mbt_vent_status", NULL, MAVLINK_TYPE_UINT8_T, 4, 8, offsetof(mavlink_tbss_data_t, mbt_vent_status) }, \
         { "vbt_valve_status", NULL, MAVLINK_TYPE_UINT8_T, 4, 12, offsetof(mavlink_tbss_data_t, vbt_valve_status) }, \
         { "MBT_capacity", NULL, MAVLINK_TYPE_UINT8_T, 8, 16, offsetof(mavlink_tbss_data_t, MBT_capacity) }, \
         { "VBT_capacity", NULL, MAVLINK_TYPE_UINT8_T, 2, 24, offsetof(mavlink_tbss_data_t, VBT_capacity) }, \
         { "system_status", NULL, MAVLINK_TYPE_UINT8_T, 4, 26, offsetof(mavlink_tbss_data_t, system_status) }, \
         { "draft", NULL, MAVLINK_TYPE_FLOAT, 0, 0, offsetof(mavlink_tbss_data_t, draft) }, \
         { "freeboard", NULL, MAVLINK_TYPE_FLOAT, 0, 4, offsetof(mavlink_tbss_data_t, freeboard) }, \
         } \
}
#endif

/**
 * @brief Pack a tbss_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param mbt_vent_status  MBT Vent open:1/close:0 status 
 * @param vbt_valve_status  VBT Vent open:1/close:0 status 
 * @param MBT_capacity  Capacity of each MBT (0-134)
 * @param VBT_capacity  Capacity of each MBT (0-134)
 * @param system_status  
        Index 0: Tank sensing status (0 = Not OK, 1 = OK)
        Index 1: Valve feedback status (0 = Not OK, 1 = OK)
        Index 2: Pump availability (0 = Not Available, 1 = Available)
        Index 3: HPA supply status (0 = Not Available, 1 = Available)
    
 * @param draft [m] Draft
 * @param freeboard [m] Freeboard
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_tbss_data_pack(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               const uint8_t *mbt_vent_status, const uint8_t *vbt_valve_status, const uint8_t *MBT_capacity, const uint8_t *VBT_capacity, const uint8_t *system_status, float draft, float freeboard)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_TBSS_DATA_LEN];
    _mav_put_float(buf, 0, draft);
    _mav_put_float(buf, 4, freeboard);
    _mav_put_uint8_t_array(buf, 8, mbt_vent_status, 4);
    _mav_put_uint8_t_array(buf, 12, vbt_valve_status, 4);
    _mav_put_uint8_t_array(buf, 16, MBT_capacity, 8);
    _mav_put_uint8_t_array(buf, 24, VBT_capacity, 2);
    _mav_put_uint8_t_array(buf, 26, system_status, 4);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_TBSS_DATA_LEN);
#else
    mavlink_tbss_data_t packet;
    packet.draft = draft;
    packet.freeboard = freeboard;
    mav_array_memcpy(packet.mbt_vent_status, mbt_vent_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.vbt_valve_status, vbt_valve_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.MBT_capacity, MBT_capacity, sizeof(uint8_t)*8);
    mav_array_memcpy(packet.VBT_capacity, VBT_capacity, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.system_status, system_status, sizeof(uint8_t)*4);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_TBSS_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_TBSS_DATA;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
}

/**
 * @brief Pack a tbss_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param mbt_vent_status  MBT Vent open:1/close:0 status 
 * @param vbt_valve_status  VBT Vent open:1/close:0 status 
 * @param MBT_capacity  Capacity of each MBT (0-134)
 * @param VBT_capacity  Capacity of each MBT (0-134)
 * @param system_status  
        Index 0: Tank sensing status (0 = Not OK, 1 = OK)
        Index 1: Valve feedback status (0 = Not OK, 1 = OK)
        Index 2: Pump availability (0 = Not Available, 1 = Available)
        Index 3: HPA supply status (0 = Not Available, 1 = Available)
    
 * @param draft [m] Draft
 * @param freeboard [m] Freeboard
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_tbss_data_pack_status(uint32_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               const uint8_t *mbt_vent_status, const uint8_t *vbt_valve_status, const uint8_t *MBT_capacity, const uint8_t *VBT_capacity, const uint8_t *system_status, float draft, float freeboard)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_TBSS_DATA_LEN];
    _mav_put_float(buf, 0, draft);
    _mav_put_float(buf, 4, freeboard);
    _mav_put_uint8_t_array(buf, 8, mbt_vent_status, 4);
    _mav_put_uint8_t_array(buf, 12, vbt_valve_status, 4);
    _mav_put_uint8_t_array(buf, 16, MBT_capacity, 8);
    _mav_put_uint8_t_array(buf, 24, VBT_capacity, 2);
    _mav_put_uint8_t_array(buf, 26, system_status, 4);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_TBSS_DATA_LEN);
#else
    mavlink_tbss_data_t packet;
    packet.draft = draft;
    packet.freeboard = freeboard;
    mav_array_memcpy(packet.mbt_vent_status, mbt_vent_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.vbt_valve_status, vbt_valve_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.MBT_capacity, MBT_capacity, sizeof(uint8_t)*8);
    mav_array_memcpy(packet.VBT_capacity, VBT_capacity, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.system_status, system_status, sizeof(uint8_t)*4);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_TBSS_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_TBSS_DATA;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, 0);
#endif
}

/**
 * @brief Pack a tbss_data message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param mbt_vent_status  MBT Vent open:1/close:0 status 
 * @param vbt_valve_status  VBT Vent open:1/close:0 status 
 * @param MBT_capacity  Capacity of each MBT (0-134)
 * @param VBT_capacity  Capacity of each MBT (0-134)
 * @param system_status  
        Index 0: Tank sensing status (0 = Not OK, 1 = OK)
        Index 1: Valve feedback status (0 = Not OK, 1 = OK)
        Index 2: Pump availability (0 = Not Available, 1 = Available)
        Index 3: HPA supply status (0 = Not Available, 1 = Available)
    
 * @param draft [m] Draft
 * @param freeboard [m] Freeboard
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_tbss_data_pack_chan(uint32_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   const uint8_t *mbt_vent_status,const uint8_t *vbt_valve_status,const uint8_t *MBT_capacity,const uint8_t *VBT_capacity,const uint8_t *system_status,float draft,float freeboard)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_TBSS_DATA_LEN];
    _mav_put_float(buf, 0, draft);
    _mav_put_float(buf, 4, freeboard);
    _mav_put_uint8_t_array(buf, 8, mbt_vent_status, 4);
    _mav_put_uint8_t_array(buf, 12, vbt_valve_status, 4);
    _mav_put_uint8_t_array(buf, 16, MBT_capacity, 8);
    _mav_put_uint8_t_array(buf, 24, VBT_capacity, 2);
    _mav_put_uint8_t_array(buf, 26, system_status, 4);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_TBSS_DATA_LEN);
#else
    mavlink_tbss_data_t packet;
    packet.draft = draft;
    packet.freeboard = freeboard;
    mav_array_memcpy(packet.mbt_vent_status, mbt_vent_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.vbt_valve_status, vbt_valve_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.MBT_capacity, MBT_capacity, sizeof(uint8_t)*8);
    mav_array_memcpy(packet.VBT_capacity, VBT_capacity, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.system_status, system_status, sizeof(uint8_t)*4);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_TBSS_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_TBSS_DATA;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
}

/**
 * @brief Encode a tbss_data struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param tbss_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_tbss_data_encode(uint32_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_tbss_data_t* tbss_data)
{
    return mavlink_msg_tbss_data_pack(system_id, component_id, msg, tbss_data->mbt_vent_status, tbss_data->vbt_valve_status, tbss_data->MBT_capacity, tbss_data->VBT_capacity, tbss_data->system_status, tbss_data->draft, tbss_data->freeboard);
}

/**
 * @brief Encode a tbss_data struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param tbss_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_tbss_data_encode_chan(uint32_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_tbss_data_t* tbss_data)
{
    return mavlink_msg_tbss_data_pack_chan(system_id, component_id, chan, msg, tbss_data->mbt_vent_status, tbss_data->vbt_valve_status, tbss_data->MBT_capacity, tbss_data->VBT_capacity, tbss_data->system_status, tbss_data->draft, tbss_data->freeboard);
}

/**
 * @brief Encode a tbss_data struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param tbss_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_tbss_data_encode_status(uint32_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_tbss_data_t* tbss_data)
{
    return mavlink_msg_tbss_data_pack_status(system_id, component_id, _status, msg,  tbss_data->mbt_vent_status, tbss_data->vbt_valve_status, tbss_data->MBT_capacity, tbss_data->VBT_capacity, tbss_data->system_status, tbss_data->draft, tbss_data->freeboard);
}

/**
 * @brief Send a tbss_data message
 * @param chan MAVLink channel to send the message
 *
 * @param mbt_vent_status  MBT Vent open:1/close:0 status 
 * @param vbt_valve_status  VBT Vent open:1/close:0 status 
 * @param MBT_capacity  Capacity of each MBT (0-134)
 * @param VBT_capacity  Capacity of each MBT (0-134)
 * @param system_status  
        Index 0: Tank sensing status (0 = Not OK, 1 = OK)
        Index 1: Valve feedback status (0 = Not OK, 1 = OK)
        Index 2: Pump availability (0 = Not Available, 1 = Available)
        Index 3: HPA supply status (0 = Not Available, 1 = Available)
    
 * @param draft [m] Draft
 * @param freeboard [m] Freeboard
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_tbss_data_send(mavlink_channel_t chan, const uint8_t *mbt_vent_status, const uint8_t *vbt_valve_status, const uint8_t *MBT_capacity, const uint8_t *VBT_capacity, const uint8_t *system_status, float draft, float freeboard)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_TBSS_DATA_LEN];
    _mav_put_float(buf, 0, draft);
    _mav_put_float(buf, 4, freeboard);
    _mav_put_uint8_t_array(buf, 8, mbt_vent_status, 4);
    _mav_put_uint8_t_array(buf, 12, vbt_valve_status, 4);
    _mav_put_uint8_t_array(buf, 16, MBT_capacity, 8);
    _mav_put_uint8_t_array(buf, 24, VBT_capacity, 2);
    _mav_put_uint8_t_array(buf, 26, system_status, 4);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_TBSS_DATA, buf, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
#else
    mavlink_tbss_data_t packet;
    packet.draft = draft;
    packet.freeboard = freeboard;
    mav_array_memcpy(packet.mbt_vent_status, mbt_vent_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.vbt_valve_status, vbt_valve_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet.MBT_capacity, MBT_capacity, sizeof(uint8_t)*8);
    mav_array_memcpy(packet.VBT_capacity, VBT_capacity, sizeof(uint8_t)*2);
    mav_array_memcpy(packet.system_status, system_status, sizeof(uint8_t)*4);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_TBSS_DATA, (const char *)&packet, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
#endif
}

/**
 * @brief Send a tbss_data message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_tbss_data_send_struct(mavlink_channel_t chan, const mavlink_tbss_data_t* tbss_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_tbss_data_send(chan, tbss_data->mbt_vent_status, tbss_data->vbt_valve_status, tbss_data->MBT_capacity, tbss_data->VBT_capacity, tbss_data->system_status, tbss_data->draft, tbss_data->freeboard);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_TBSS_DATA, (const char *)tbss_data, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
#endif
}

#if MAVLINK_MSG_ID_TBSS_DATA_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_tbss_data_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  const uint8_t *mbt_vent_status, const uint8_t *vbt_valve_status, const uint8_t *MBT_capacity, const uint8_t *VBT_capacity, const uint8_t *system_status, float draft, float freeboard)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_float(buf, 0, draft);
    _mav_put_float(buf, 4, freeboard);
    _mav_put_uint8_t_array(buf, 8, mbt_vent_status, 4);
    _mav_put_uint8_t_array(buf, 12, vbt_valve_status, 4);
    _mav_put_uint8_t_array(buf, 16, MBT_capacity, 8);
    _mav_put_uint8_t_array(buf, 24, VBT_capacity, 2);
    _mav_put_uint8_t_array(buf, 26, system_status, 4);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_TBSS_DATA, buf, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
#else
    mavlink_tbss_data_t *packet = (mavlink_tbss_data_t *)msgbuf;
    packet->draft = draft;
    packet->freeboard = freeboard;
    mav_array_memcpy(packet->mbt_vent_status, mbt_vent_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet->vbt_valve_status, vbt_valve_status, sizeof(uint8_t)*4);
    mav_array_memcpy(packet->MBT_capacity, MBT_capacity, sizeof(uint8_t)*8);
    mav_array_memcpy(packet->VBT_capacity, VBT_capacity, sizeof(uint8_t)*2);
    mav_array_memcpy(packet->system_status, system_status, sizeof(uint8_t)*4);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_TBSS_DATA, (const char *)packet, MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN, MAVLINK_MSG_ID_TBSS_DATA_LEN, MAVLINK_MSG_ID_TBSS_DATA_CRC);
#endif
}
#endif

#endif

// MESSAGE TBSS_DATA UNPACKING


/**
 * @brief Get field mbt_vent_status from tbss_data message
 *
 * @return  MBT Vent open:1/close:0 status 
 */
static inline uint16_t mavlink_msg_tbss_data_get_mbt_vent_status(const mavlink_message_t* msg, uint8_t *mbt_vent_status)
{
    return _MAV_RETURN_uint8_t_array(msg, mbt_vent_status, 4,  8);
}

/**
 * @brief Get field vbt_valve_status from tbss_data message
 *
 * @return  VBT Vent open:1/close:0 status 
 */
static inline uint16_t mavlink_msg_tbss_data_get_vbt_valve_status(const mavlink_message_t* msg, uint8_t *vbt_valve_status)
{
    return _MAV_RETURN_uint8_t_array(msg, vbt_valve_status, 4,  12);
}

/**
 * @brief Get field MBT_capacity from tbss_data message
 *
 * @return  Capacity of each MBT (0-134)
 */
static inline uint16_t mavlink_msg_tbss_data_get_MBT_capacity(const mavlink_message_t* msg, uint8_t *MBT_capacity)
{
    return _MAV_RETURN_uint8_t_array(msg, MBT_capacity, 8,  16);
}

/**
 * @brief Get field VBT_capacity from tbss_data message
 *
 * @return  Capacity of each MBT (0-134)
 */
static inline uint16_t mavlink_msg_tbss_data_get_VBT_capacity(const mavlink_message_t* msg, uint8_t *VBT_capacity)
{
    return _MAV_RETURN_uint8_t_array(msg, VBT_capacity, 2,  24);
}

/**
 * @brief Get field system_status from tbss_data message
 *
 * @return  
        Index 0: Tank sensing status (0 = Not OK, 1 = OK)
        Index 1: Valve feedback status (0 = Not OK, 1 = OK)
        Index 2: Pump availability (0 = Not Available, 1 = Available)
        Index 3: HPA supply status (0 = Not Available, 1 = Available)
    
 */
static inline uint16_t mavlink_msg_tbss_data_get_system_status(const mavlink_message_t* msg, uint8_t *system_status)
{
    return _MAV_RETURN_uint8_t_array(msg, system_status, 4,  26);
}

/**
 * @brief Get field draft from tbss_data message
 *
 * @return [m] Draft
 */
static inline float mavlink_msg_tbss_data_get_draft(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  0);
}

/**
 * @brief Get field freeboard from tbss_data message
 *
 * @return [m] Freeboard
 */
static inline float mavlink_msg_tbss_data_get_freeboard(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  4);
}

/**
 * @brief Decode a tbss_data message into a struct
 *
 * @param msg The message to decode
 * @param tbss_data C-struct to decode the message contents into
 */
static inline void mavlink_msg_tbss_data_decode(const mavlink_message_t* msg, mavlink_tbss_data_t* tbss_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    tbss_data->draft = mavlink_msg_tbss_data_get_draft(msg);
    tbss_data->freeboard = mavlink_msg_tbss_data_get_freeboard(msg);
    mavlink_msg_tbss_data_get_mbt_vent_status(msg, tbss_data->mbt_vent_status);
    mavlink_msg_tbss_data_get_vbt_valve_status(msg, tbss_data->vbt_valve_status);
    mavlink_msg_tbss_data_get_MBT_capacity(msg, tbss_data->MBT_capacity);
    mavlink_msg_tbss_data_get_VBT_capacity(msg, tbss_data->VBT_capacity);
    mavlink_msg_tbss_data_get_system_status(msg, tbss_data->system_status);

#else
    uint8_t len = msg->len < MAVLINK_MSG_ID_TBSS_DATA_LEN ? msg->len : MAVLINK_MSG_ID_TBSS_DATA_LEN;
    memset(tbss_data, 0, MAVLINK_MSG_ID_TBSS_DATA_LEN);
    memcpy(tbss_data, _MAV_PAYLOAD(msg), len);
#endif
}
