/** @file
 *    @brief MAVLink comm protocol testsuite generated from XL300.xml
 *    @see https://mavlink.io/en/
 */
#pragma once
#ifndef XL300_TESTSUITE_H
#define XL300_TESTSUITE_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MAVLINK_TEST_ALL
#define MAVLINK_TEST_ALL
static void mavlink_test_minimal(uint8_t, uint8_t, mavlink_message_t *last_msg);
static void mavlink_test_XL300(uint8_t, uint8_t, mavlink_message_t *last_msg);

static void mavlink_test_all(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
    mavlink_test_minimal(system_id, component_id, last_msg);
    mavlink_test_XL300(system_id, component_id, last_msg);
}
#endif

#include "../minimal/testsuite.h"


static void mavlink_test_tbss_data(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_TBSS_DATA >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_tbss_data_t packet_in = {
        17.0,45.0,{ 29, 30, 31, 32 },{ 41, 42, 43, 44 },{ 53, 54, 55, 56, 57, 58, 59, 60 },{ 77, 78 },{ 211, 212, 213, 214 }
    };
    mavlink_tbss_data_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.draft = packet_in.draft;
        packet1.freeboard = packet_in.freeboard;
        
        mav_array_memcpy(packet1.mbt_vent_status, packet_in.mbt_vent_status, sizeof(uint8_t)*4);
        mav_array_memcpy(packet1.vbt_valve_status, packet_in.vbt_valve_status, sizeof(uint8_t)*4);
        mav_array_memcpy(packet1.MBT_capacity, packet_in.MBT_capacity, sizeof(uint8_t)*8);
        mav_array_memcpy(packet1.VBT_capacity, packet_in.VBT_capacity, sizeof(uint8_t)*2);
        mav_array_memcpy(packet1.system_status, packet_in.system_status, sizeof(uint8_t)*4);
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_TBSS_DATA_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_tbss_data_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_tbss_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_tbss_data_pack(system_id, component_id, &msg , packet1.mbt_vent_status , packet1.vbt_valve_status , packet1.MBT_capacity , packet1.VBT_capacity , packet1.system_status , packet1.draft , packet1.freeboard );
    mavlink_msg_tbss_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_tbss_data_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.mbt_vent_status , packet1.vbt_valve_status , packet1.MBT_capacity , packet1.VBT_capacity , packet1.system_status , packet1.draft , packet1.freeboard );
    mavlink_msg_tbss_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_tbss_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_tbss_data_send(MAVLINK_COMM_1 , packet1.mbt_vent_status , packet1.vbt_valve_status , packet1.MBT_capacity , packet1.VBT_capacity , packet1.system_status , packet1.draft , packet1.freeboard );
    mavlink_msg_tbss_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("TBSS_DATA") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_TBSS_DATA) != NULL);
#endif
}

static void mavlink_test_overview_data(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_OVERVIEW_DATA >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_overview_data_t packet_in = {
        123.0,179.0,129.0,157.0,185.0,213.0,241.0,269.0,297.0,325.0,353.0,381.0,963500376,437.0,465.0,493.0,521.0,549.0,577.0,605.0,633.0,661.0,689.0,717.0,745.0,773.0,23059,23163,23267,23371,23475,23579,23683,23787,23891,23995,"CDEFGHIJKLMNOPQRSTUVWXYZABCDEFG","IJKLMNOPQRSTUVW",33,100,167,234,45,112
    };
    mavlink_overview_data_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.latitude = packet_in.latitude;
        packet1.longitude = packet_in.longitude;
        packet1.depth = packet_in.depth;
        packet1.altitude = packet_in.altitude;
        packet1.speed = packet_in.speed;
        packet1.roll_angle = packet_in.roll_angle;
        packet1.pitch_angle = packet_in.pitch_angle;
        packet1.yaw_angle = packet_in.yaw_angle;
        packet1.sog = packet_in.sog;
        packet1.cog = packet_in.cog;
        packet1.vel_e = packet_in.vel_e;
        packet1.vel_n = packet_in.vel_n;
        packet1.runtime_sec = packet_in.runtime_sec;
        packet1.safety_radius_m = packet_in.safety_radius_m;
        packet1.dist_covered = packet_in.dist_covered;
        packet1.dist_travelled = packet_in.dist_travelled;
        packet1.battery_voltage = packet_in.battery_voltage;
        packet1.battery_temp_c = packet_in.battery_temp_c;
        packet1.rem_cap_kwh = packet_in.rem_cap_kwh;
        packet1.full_cap_kwh = packet_in.full_cap_kwh;
        packet1.water_temp = packet_in.water_temp;
        packet1.salinity = packet_in.salinity;
        packet1.sound_velocity = packet_in.sound_velocity;
        packet1.water_density = packet_in.water_density;
        packet1.current_speed = packet_in.current_speed;
        packet1.current_direction = packet_in.current_direction;
        packet1.control_mode = packet_in.control_mode;
        packet1.current_waypoint = packet_in.current_waypoint;
        packet1.total_waypoints = packet_in.total_waypoints;
        packet1.completed_waypoints = packet_in.completed_waypoints;
        packet1.current_leg = packet_in.current_leg;
        packet1.leg_time_sec = packet_in.leg_time_sec;
        packet1.endurance_total_min = packet_in.endurance_total_min;
        packet1.endurance_elapsed_min = packet_in.endurance_elapsed_min;
        packet1.battery_current = packet_in.battery_current;
        packet1.battery_rem_capacity = packet_in.battery_rem_capacity;
        packet1.autonomy_status = packet_in.autonomy_status;
        packet1.mission_progress_pct = packet_in.mission_progress_pct;
        packet1.battery_charge = packet_in.battery_charge;
        packet1.battery_soh = packet_in.battery_soh;
        packet1.charging_state = packet_in.charging_state;
        packet1.health_status = packet_in.health_status;
        
        mav_array_memcpy(packet1.mission_name, packet_in.mission_name, sizeof(char)*32);
        mav_array_memcpy(packet1.mission_state, packet_in.mission_state, sizeof(char)*16);
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_OVERVIEW_DATA_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_overview_data_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_overview_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_overview_data_pack(system_id, component_id, &msg , packet1.control_mode , packet1.latitude , packet1.longitude , packet1.depth , packet1.altitude , packet1.speed , packet1.roll_angle , packet1.pitch_angle , packet1.yaw_angle , packet1.sog , packet1.cog , packet1.vel_e , packet1.vel_n , packet1.mission_name , packet1.mission_state , packet1.autonomy_status , packet1.runtime_sec , packet1.current_waypoint , packet1.total_waypoints , packet1.completed_waypoints , packet1.current_leg , packet1.leg_time_sec , packet1.safety_radius_m , packet1.endurance_total_min , packet1.endurance_elapsed_min , packet1.mission_progress_pct , packet1.dist_covered , packet1.dist_travelled , packet1.battery_voltage , packet1.battery_current , packet1.battery_rem_capacity , packet1.battery_charge , packet1.battery_soh , packet1.battery_temp_c , packet1.rem_cap_kwh , packet1.full_cap_kwh , packet1.charging_state , packet1.health_status , packet1.water_temp , packet1.salinity , packet1.sound_velocity , packet1.water_density , packet1.current_speed , packet1.current_direction );
    mavlink_msg_overview_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_overview_data_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.control_mode , packet1.latitude , packet1.longitude , packet1.depth , packet1.altitude , packet1.speed , packet1.roll_angle , packet1.pitch_angle , packet1.yaw_angle , packet1.sog , packet1.cog , packet1.vel_e , packet1.vel_n , packet1.mission_name , packet1.mission_state , packet1.autonomy_status , packet1.runtime_sec , packet1.current_waypoint , packet1.total_waypoints , packet1.completed_waypoints , packet1.current_leg , packet1.leg_time_sec , packet1.safety_radius_m , packet1.endurance_total_min , packet1.endurance_elapsed_min , packet1.mission_progress_pct , packet1.dist_covered , packet1.dist_travelled , packet1.battery_voltage , packet1.battery_current , packet1.battery_rem_capacity , packet1.battery_charge , packet1.battery_soh , packet1.battery_temp_c , packet1.rem_cap_kwh , packet1.full_cap_kwh , packet1.charging_state , packet1.health_status , packet1.water_temp , packet1.salinity , packet1.sound_velocity , packet1.water_density , packet1.current_speed , packet1.current_direction );
    mavlink_msg_overview_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_overview_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_overview_data_send(MAVLINK_COMM_1 , packet1.control_mode , packet1.latitude , packet1.longitude , packet1.depth , packet1.altitude , packet1.speed , packet1.roll_angle , packet1.pitch_angle , packet1.yaw_angle , packet1.sog , packet1.cog , packet1.vel_e , packet1.vel_n , packet1.mission_name , packet1.mission_state , packet1.autonomy_status , packet1.runtime_sec , packet1.current_waypoint , packet1.total_waypoints , packet1.completed_waypoints , packet1.current_leg , packet1.leg_time_sec , packet1.safety_radius_m , packet1.endurance_total_min , packet1.endurance_elapsed_min , packet1.mission_progress_pct , packet1.dist_covered , packet1.dist_travelled , packet1.battery_voltage , packet1.battery_current , packet1.battery_rem_capacity , packet1.battery_charge , packet1.battery_soh , packet1.battery_temp_c , packet1.rem_cap_kwh , packet1.full_cap_kwh , packet1.charging_state , packet1.health_status , packet1.water_temp , packet1.salinity , packet1.sound_velocity , packet1.water_density , packet1.current_speed , packet1.current_direction );
    mavlink_msg_overview_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("OVERVIEW_DATA") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_OVERVIEW_DATA) != NULL);
#endif
}

static void mavlink_test_health_status_data(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_HEALTH_STATUS_DATA >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_health_status_data_t packet_in = {
        5,72,139,206,17,84,151,218,29,96,163,230
    };
    mavlink_health_status_data_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.health_ins = packet_in.health_ins;
        packet1.health_ctd = packet_in.health_ctd;
        packet1.health_svp = packet_in.health_svp;
        packet1.health_current_meter = packet_in.health_current_meter;
        packet1.health_oas = packet_in.health_oas;
        packet1.health_fls = packet_in.health_fls;
        packet1.health_masss = packet_in.health_masss;
        packet1.health_cameras = packet_in.health_cameras;
        packet1.health_eoir = packet_in.health_eoir;
        packet1.health_esm = packet_in.health_esm;
        packet1.health_tas = packet_in.health_tas;
        packet1.health_fas = packet_in.health_fas;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_HEALTH_STATUS_DATA_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_health_status_data_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_health_status_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_health_status_data_pack(system_id, component_id, &msg , packet1.health_ins , packet1.health_ctd , packet1.health_svp , packet1.health_current_meter , packet1.health_oas , packet1.health_fls , packet1.health_masss , packet1.health_cameras , packet1.health_eoir , packet1.health_esm , packet1.health_tas , packet1.health_fas );
    mavlink_msg_health_status_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_health_status_data_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.health_ins , packet1.health_ctd , packet1.health_svp , packet1.health_current_meter , packet1.health_oas , packet1.health_fls , packet1.health_masss , packet1.health_cameras , packet1.health_eoir , packet1.health_esm , packet1.health_tas , packet1.health_fas );
    mavlink_msg_health_status_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_health_status_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_health_status_data_send(MAVLINK_COMM_1 , packet1.health_ins , packet1.health_ctd , packet1.health_svp , packet1.health_current_meter , packet1.health_oas , packet1.health_fls , packet1.health_masss , packet1.health_cameras , packet1.health_eoir , packet1.health_esm , packet1.health_tas , packet1.health_fas );
    mavlink_msg_health_status_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("HEALTH_STATUS_DATA") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_HEALTH_STATUS_DATA) != NULL);
#endif
}

static void mavlink_test_semi_auto_data(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_SEMI_AUTO_DATA >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_semi_auto_data_t packet_in = {
        17.0,45.0,73.0,17859
    };
    mavlink_semi_auto_data_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.yaw_angle = packet_in.yaw_angle;
        packet1.depth = packet_in.depth;
        packet1.speed = packet_in.speed;
        packet1.leg_time_sec = packet_in.leg_time_sec;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_SEMI_AUTO_DATA_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_semi_auto_data_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_semi_auto_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_semi_auto_data_pack(system_id, component_id, &msg , packet1.yaw_angle , packet1.depth , packet1.speed , packet1.leg_time_sec );
    mavlink_msg_semi_auto_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_semi_auto_data_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.yaw_angle , packet1.depth , packet1.speed , packet1.leg_time_sec );
    mavlink_msg_semi_auto_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_semi_auto_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_semi_auto_data_send(MAVLINK_COMM_1 , packet1.yaw_angle , packet1.depth , packet1.speed , packet1.leg_time_sec );
    mavlink_msg_semi_auto_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("SEMI_AUTO_DATA") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_SEMI_AUTO_DATA) != NULL);
#endif
}

static void mavlink_test_propulsion_status(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_PROPULSION_STATUS >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_propulsion_status_t packet_in = {
        5,72,139,206,17,84,151,218,29
    };
    mavlink_propulsion_status_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.health_Thruster1 = packet_in.health_Thruster1;
        packet1.health_Thruster2 = packet_in.health_Thruster2;
        packet1.health_fin1 = packet_in.health_fin1;
        packet1.health_fin2 = packet_in.health_fin2;
        packet1.health_fin3 = packet_in.health_fin3;
        packet1.health_fin4 = packet_in.health_fin4;
        packet1.health_fin5 = packet_in.health_fin5;
        packet1.health_fin6 = packet_in.health_fin6;
        packet1.propeller = packet_in.propeller;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_PROPULSION_STATUS_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_propulsion_status_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_propulsion_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_propulsion_status_pack(system_id, component_id, &msg , packet1.health_Thruster1 , packet1.health_Thruster2 , packet1.health_fin1 , packet1.health_fin2 , packet1.health_fin3 , packet1.health_fin4 , packet1.health_fin5 , packet1.health_fin6 , packet1.propeller );
    mavlink_msg_propulsion_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_propulsion_status_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.health_Thruster1 , packet1.health_Thruster2 , packet1.health_fin1 , packet1.health_fin2 , packet1.health_fin3 , packet1.health_fin4 , packet1.health_fin5 , packet1.health_fin6 , packet1.propeller );
    mavlink_msg_propulsion_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_propulsion_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_propulsion_status_send(MAVLINK_COMM_1 , packet1.health_Thruster1 , packet1.health_Thruster2 , packet1.health_fin1 , packet1.health_fin2 , packet1.health_fin3 , packet1.health_fin4 , packet1.health_fin5 , packet1.health_fin6 , packet1.propeller );
    mavlink_msg_propulsion_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("PROPULSION_STATUS") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_PROPULSION_STATUS) != NULL);
#endif
}

static void mavlink_test_fin_angle(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_FIN_ANGLE >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_fin_angle_t packet_in = {
        { 17235, 17236, 17237, 17238, 17239, 17240 },{ 17859, 17860, 17861, 17862, 17863, 17864 }
    };
    mavlink_fin_angle_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        
        mav_array_memcpy(packet1.fin_commanded_cdeg, packet_in.fin_commanded_cdeg, sizeof(int16_t)*6);
        mav_array_memcpy(packet1.fin_feedback_cdeg, packet_in.fin_feedback_cdeg, sizeof(int16_t)*6);
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_FIN_ANGLE_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_fin_angle_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_fin_angle_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_fin_angle_pack(system_id, component_id, &msg , packet1.fin_commanded_cdeg , packet1.fin_feedback_cdeg );
    mavlink_msg_fin_angle_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_fin_angle_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.fin_commanded_cdeg , packet1.fin_feedback_cdeg );
    mavlink_msg_fin_angle_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_fin_angle_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_fin_angle_send(MAVLINK_COMM_1 , packet1.fin_commanded_cdeg , packet1.fin_feedback_cdeg );
    mavlink_msg_fin_angle_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("FIN_ANGLE") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_FIN_ANGLE) != NULL);
#endif
}

static void mavlink_test_hydraulic_status(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_HYDRAULIC_STATUS >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_hydraulic_status_t packet_in = {
        17235,139,{ 206, 207 },{ 84, 85, 86 },29,96
    };
    mavlink_hydraulic_status_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.vp2_valve_open = packet_in.vp2_valve_open;
        packet1.vp1_valve_open = packet_in.vp1_valve_open;
        packet1.sump_level_pct = packet_in.sump_level_pct;
        packet1.water_ingress = packet_in.water_ingress;
        
        mav_array_memcpy(packet1.hpu_state, packet_in.hpu_state, sizeof(uint8_t)*2);
        mav_array_memcpy(packet1.mast_state, packet_in.mast_state, sizeof(uint8_t)*3);
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_HYDRAULIC_STATUS_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_hydraulic_status_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_hydraulic_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_hydraulic_status_pack(system_id, component_id, &msg , packet1.vp2_valve_open , packet1.vp1_valve_open , packet1.hpu_state , packet1.mast_state , packet1.sump_level_pct , packet1.water_ingress );
    mavlink_msg_hydraulic_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_hydraulic_status_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.vp2_valve_open , packet1.vp1_valve_open , packet1.hpu_state , packet1.mast_state , packet1.sump_level_pct , packet1.water_ingress );
    mavlink_msg_hydraulic_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_hydraulic_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_hydraulic_status_send(MAVLINK_COMM_1 , packet1.vp2_valve_open , packet1.vp1_valve_open , packet1.hpu_state , packet1.mast_state , packet1.sump_level_pct , packet1.water_ingress );
    mavlink_msg_hydraulic_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("HYDRAULIC_STATUS") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_HYDRAULIC_STATUS) != NULL);
#endif
}

static void mavlink_test_XL300(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
    mavlink_test_tbss_data(system_id, component_id, last_msg);
    mavlink_test_overview_data(system_id, component_id, last_msg);
    mavlink_test_health_status_data(system_id, component_id, last_msg);
    mavlink_test_semi_auto_data(system_id, component_id, last_msg);
    mavlink_test_propulsion_status(system_id, component_id, last_msg);
    mavlink_test_fin_angle(system_id, component_id, last_msg);
    mavlink_test_hydraulic_status(system_id, component_id, last_msg);
}

#ifdef __cplusplus
}
#endif // __cplusplus
#endif // XL300_TESTSUITE_H
