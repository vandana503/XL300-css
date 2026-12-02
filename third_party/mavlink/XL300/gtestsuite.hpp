/** @file
 *  @brief MAVLink comm testsuite protocol generated from XL300.xml
 *  @see http://mavlink.org
 */

#pragma once

#include <gtest/gtest.h>
#include "XL300.hpp"

#ifdef TEST_INTEROP
using namespace mavlink;
#undef MAVLINK_HELPER
#include "mavlink.h"
#endif


TEST(XL300, TBSS_DATA)
{
    mavlink::mavlink_message_t msg;
    mavlink::MsgMap map1(msg);
    mavlink::MsgMap map2(msg);

    mavlink::XL300::msg::TBSS_DATA packet_in{};
    packet_in.mbt_vent_status = {{ 29, 30, 31, 32 }};
    packet_in.vbt_valve_status = {{ 41, 42, 43, 44 }};
    packet_in.MBT_capacity = {{ 53, 54, 55, 56, 57, 58, 59, 60 }};
    packet_in.VBT_capacity = {{ 77, 78 }};
    packet_in.system_status = {{ 211, 212, 213, 214 }};
    packet_in.draft = 17.0;
    packet_in.freeboard = 45.0;

    mavlink::XL300::msg::TBSS_DATA packet1{};
    mavlink::XL300::msg::TBSS_DATA packet2{};

    packet1 = packet_in;

    //std::cout << packet1.to_yaml() << std::endl;

    packet1.serialize(map1);

    mavlink::mavlink_finalize_message(&msg, 1, 1, packet1.MIN_LENGTH, packet1.LENGTH, packet1.CRC_EXTRA);

    packet2.deserialize(map2);

    EXPECT_EQ(packet1.mbt_vent_status, packet2.mbt_vent_status);
    EXPECT_EQ(packet1.vbt_valve_status, packet2.vbt_valve_status);
    EXPECT_EQ(packet1.MBT_capacity, packet2.MBT_capacity);
    EXPECT_EQ(packet1.VBT_capacity, packet2.VBT_capacity);
    EXPECT_EQ(packet1.system_status, packet2.system_status);
    EXPECT_EQ(packet1.draft, packet2.draft);
    EXPECT_EQ(packet1.freeboard, packet2.freeboard);
}

#ifdef TEST_INTEROP
TEST(XL300_interop, TBSS_DATA)
{
    mavlink_message_t msg;

    // to get nice print
    memset(&msg, 0, sizeof(msg));

    mavlink_tbss_data_t packet_c {
         17.0, 45.0, { 29, 30, 31, 32 }, { 41, 42, 43, 44 }, { 53, 54, 55, 56, 57, 58, 59, 60 }, { 77, 78 }, { 211, 212, 213, 214 }
    };

    mavlink::XL300::msg::TBSS_DATA packet_in{};
    packet_in.mbt_vent_status = {{ 29, 30, 31, 32 }};
    packet_in.vbt_valve_status = {{ 41, 42, 43, 44 }};
    packet_in.MBT_capacity = {{ 53, 54, 55, 56, 57, 58, 59, 60 }};
    packet_in.VBT_capacity = {{ 77, 78 }};
    packet_in.system_status = {{ 211, 212, 213, 214 }};
    packet_in.draft = 17.0;
    packet_in.freeboard = 45.0;

    mavlink::XL300::msg::TBSS_DATA packet2{};

    mavlink_msg_tbss_data_encode(1, 1, &msg, &packet_c);

    // simulate message-handling callback
    [&packet2](const mavlink_message_t *cmsg) {
        MsgMap map2(cmsg);

        packet2.deserialize(map2);
    } (&msg);

    EXPECT_EQ(packet_in.mbt_vent_status, packet2.mbt_vent_status);
    EXPECT_EQ(packet_in.vbt_valve_status, packet2.vbt_valve_status);
    EXPECT_EQ(packet_in.MBT_capacity, packet2.MBT_capacity);
    EXPECT_EQ(packet_in.VBT_capacity, packet2.VBT_capacity);
    EXPECT_EQ(packet_in.system_status, packet2.system_status);
    EXPECT_EQ(packet_in.draft, packet2.draft);
    EXPECT_EQ(packet_in.freeboard, packet2.freeboard);

#ifdef PRINT_MSG
    PRINT_MSG(msg);
#endif
}
#endif

TEST(XL300, OVERVIEW_DATA)
{
    mavlink::mavlink_message_t msg;
    mavlink::MsgMap map1(msg);
    mavlink::MsgMap map2(msg);

    mavlink::XL300::msg::OVERVIEW_DATA packet_in{};
    packet_in.control_mode = 23059;
    packet_in.latitude = 123.0;
    packet_in.longitude = 179.0;
    packet_in.depth = 129.0;
    packet_in.altitude = 157.0;
    packet_in.speed = 185.0;
    packet_in.roll_angle = 213.0;
    packet_in.pitch_angle = 241.0;
    packet_in.yaw_angle = 269.0;
    packet_in.sog = 297.0;
    packet_in.cog = 325.0;
    packet_in.vel_e = 353.0;
    packet_in.vel_n = 381.0;
    packet_in.mission_name = to_char_array("CDEFGHIJKLMNOPQRSTUVWXYZABCDEFG");
    packet_in.mission_state = to_char_array("IJKLMNOPQRSTUVW");
    packet_in.autonomy_status = 33;
    packet_in.runtime_sec = 963500376;
    packet_in.current_waypoint = 23163;
    packet_in.total_waypoints = 23267;
    packet_in.completed_waypoints = 23371;
    packet_in.current_leg = 23475;
    packet_in.leg_time_sec = 23579;
    packet_in.safety_radius_m = 437.0;
    packet_in.endurance_total_min = 23683;
    packet_in.endurance_elapsed_min = 23787;
    packet_in.mission_progress_pct = 100;
    packet_in.dist_covered = 465.0;
    packet_in.dist_travelled = 493.0;
    packet_in.battery_voltage = 521.0;
    packet_in.battery_current = 23891;
    packet_in.battery_rem_capacity = 23995;
    packet_in.battery_charge = 167;
    packet_in.battery_soh = 234;
    packet_in.battery_temp_c = 549.0;
    packet_in.rem_cap_kwh = 577.0;
    packet_in.full_cap_kwh = 605.0;
    packet_in.charging_state = 45;
    packet_in.health_status = 112;
    packet_in.water_temp = 633.0;
    packet_in.salinity = 661.0;
    packet_in.sound_velocity = 689.0;
    packet_in.water_density = 717.0;
    packet_in.current_speed = 745.0;
    packet_in.current_direction = 773.0;

    mavlink::XL300::msg::OVERVIEW_DATA packet1{};
    mavlink::XL300::msg::OVERVIEW_DATA packet2{};

    packet1 = packet_in;

    //std::cout << packet1.to_yaml() << std::endl;

    packet1.serialize(map1);

    mavlink::mavlink_finalize_message(&msg, 1, 1, packet1.MIN_LENGTH, packet1.LENGTH, packet1.CRC_EXTRA);

    packet2.deserialize(map2);

    EXPECT_EQ(packet1.control_mode, packet2.control_mode);
    EXPECT_EQ(packet1.latitude, packet2.latitude);
    EXPECT_EQ(packet1.longitude, packet2.longitude);
    EXPECT_EQ(packet1.depth, packet2.depth);
    EXPECT_EQ(packet1.altitude, packet2.altitude);
    EXPECT_EQ(packet1.speed, packet2.speed);
    EXPECT_EQ(packet1.roll_angle, packet2.roll_angle);
    EXPECT_EQ(packet1.pitch_angle, packet2.pitch_angle);
    EXPECT_EQ(packet1.yaw_angle, packet2.yaw_angle);
    EXPECT_EQ(packet1.sog, packet2.sog);
    EXPECT_EQ(packet1.cog, packet2.cog);
    EXPECT_EQ(packet1.vel_e, packet2.vel_e);
    EXPECT_EQ(packet1.vel_n, packet2.vel_n);
    EXPECT_EQ(packet1.mission_name, packet2.mission_name);
    EXPECT_EQ(packet1.mission_state, packet2.mission_state);
    EXPECT_EQ(packet1.autonomy_status, packet2.autonomy_status);
    EXPECT_EQ(packet1.runtime_sec, packet2.runtime_sec);
    EXPECT_EQ(packet1.current_waypoint, packet2.current_waypoint);
    EXPECT_EQ(packet1.total_waypoints, packet2.total_waypoints);
    EXPECT_EQ(packet1.completed_waypoints, packet2.completed_waypoints);
    EXPECT_EQ(packet1.current_leg, packet2.current_leg);
    EXPECT_EQ(packet1.leg_time_sec, packet2.leg_time_sec);
    EXPECT_EQ(packet1.safety_radius_m, packet2.safety_radius_m);
    EXPECT_EQ(packet1.endurance_total_min, packet2.endurance_total_min);
    EXPECT_EQ(packet1.endurance_elapsed_min, packet2.endurance_elapsed_min);
    EXPECT_EQ(packet1.mission_progress_pct, packet2.mission_progress_pct);
    EXPECT_EQ(packet1.dist_covered, packet2.dist_covered);
    EXPECT_EQ(packet1.dist_travelled, packet2.dist_travelled);
    EXPECT_EQ(packet1.battery_voltage, packet2.battery_voltage);
    EXPECT_EQ(packet1.battery_current, packet2.battery_current);
    EXPECT_EQ(packet1.battery_rem_capacity, packet2.battery_rem_capacity);
    EXPECT_EQ(packet1.battery_charge, packet2.battery_charge);
    EXPECT_EQ(packet1.battery_soh, packet2.battery_soh);
    EXPECT_EQ(packet1.battery_temp_c, packet2.battery_temp_c);
    EXPECT_EQ(packet1.rem_cap_kwh, packet2.rem_cap_kwh);
    EXPECT_EQ(packet1.full_cap_kwh, packet2.full_cap_kwh);
    EXPECT_EQ(packet1.charging_state, packet2.charging_state);
    EXPECT_EQ(packet1.health_status, packet2.health_status);
    EXPECT_EQ(packet1.water_temp, packet2.water_temp);
    EXPECT_EQ(packet1.salinity, packet2.salinity);
    EXPECT_EQ(packet1.sound_velocity, packet2.sound_velocity);
    EXPECT_EQ(packet1.water_density, packet2.water_density);
    EXPECT_EQ(packet1.current_speed, packet2.current_speed);
    EXPECT_EQ(packet1.current_direction, packet2.current_direction);
}

#ifdef TEST_INTEROP
TEST(XL300_interop, OVERVIEW_DATA)
{
    mavlink_message_t msg;

    // to get nice print
    memset(&msg, 0, sizeof(msg));

    mavlink_overview_data_t packet_c {
         123.0, 179.0, 129.0, 157.0, 185.0, 213.0, 241.0, 269.0, 297.0, 325.0, 353.0, 381.0, 963500376, 437.0, 465.0, 493.0, 521.0, 549.0, 577.0, 605.0, 633.0, 661.0, 689.0, 717.0, 745.0, 773.0, 23059, 23163, 23267, 23371, 23475, 23579, 23683, 23787, 23891, 23995, "CDEFGHIJKLMNOPQRSTUVWXYZABCDEFG", "IJKLMNOPQRSTUVW", 33, 100, 167, 234, 45, 112
    };

    mavlink::XL300::msg::OVERVIEW_DATA packet_in{};
    packet_in.control_mode = 23059;
    packet_in.latitude = 123.0;
    packet_in.longitude = 179.0;
    packet_in.depth = 129.0;
    packet_in.altitude = 157.0;
    packet_in.speed = 185.0;
    packet_in.roll_angle = 213.0;
    packet_in.pitch_angle = 241.0;
    packet_in.yaw_angle = 269.0;
    packet_in.sog = 297.0;
    packet_in.cog = 325.0;
    packet_in.vel_e = 353.0;
    packet_in.vel_n = 381.0;
    packet_in.mission_name = to_char_array("CDEFGHIJKLMNOPQRSTUVWXYZABCDEFG");
    packet_in.mission_state = to_char_array("IJKLMNOPQRSTUVW");
    packet_in.autonomy_status = 33;
    packet_in.runtime_sec = 963500376;
    packet_in.current_waypoint = 23163;
    packet_in.total_waypoints = 23267;
    packet_in.completed_waypoints = 23371;
    packet_in.current_leg = 23475;
    packet_in.leg_time_sec = 23579;
    packet_in.safety_radius_m = 437.0;
    packet_in.endurance_total_min = 23683;
    packet_in.endurance_elapsed_min = 23787;
    packet_in.mission_progress_pct = 100;
    packet_in.dist_covered = 465.0;
    packet_in.dist_travelled = 493.0;
    packet_in.battery_voltage = 521.0;
    packet_in.battery_current = 23891;
    packet_in.battery_rem_capacity = 23995;
    packet_in.battery_charge = 167;
    packet_in.battery_soh = 234;
    packet_in.battery_temp_c = 549.0;
    packet_in.rem_cap_kwh = 577.0;
    packet_in.full_cap_kwh = 605.0;
    packet_in.charging_state = 45;
    packet_in.health_status = 112;
    packet_in.water_temp = 633.0;
    packet_in.salinity = 661.0;
    packet_in.sound_velocity = 689.0;
    packet_in.water_density = 717.0;
    packet_in.current_speed = 745.0;
    packet_in.current_direction = 773.0;

    mavlink::XL300::msg::OVERVIEW_DATA packet2{};

    mavlink_msg_overview_data_encode(1, 1, &msg, &packet_c);

    // simulate message-handling callback
    [&packet2](const mavlink_message_t *cmsg) {
        MsgMap map2(cmsg);

        packet2.deserialize(map2);
    } (&msg);

    EXPECT_EQ(packet_in.control_mode, packet2.control_mode);
    EXPECT_EQ(packet_in.latitude, packet2.latitude);
    EXPECT_EQ(packet_in.longitude, packet2.longitude);
    EXPECT_EQ(packet_in.depth, packet2.depth);
    EXPECT_EQ(packet_in.altitude, packet2.altitude);
    EXPECT_EQ(packet_in.speed, packet2.speed);
    EXPECT_EQ(packet_in.roll_angle, packet2.roll_angle);
    EXPECT_EQ(packet_in.pitch_angle, packet2.pitch_angle);
    EXPECT_EQ(packet_in.yaw_angle, packet2.yaw_angle);
    EXPECT_EQ(packet_in.sog, packet2.sog);
    EXPECT_EQ(packet_in.cog, packet2.cog);
    EXPECT_EQ(packet_in.vel_e, packet2.vel_e);
    EXPECT_EQ(packet_in.vel_n, packet2.vel_n);
    EXPECT_EQ(packet_in.mission_name, packet2.mission_name);
    EXPECT_EQ(packet_in.mission_state, packet2.mission_state);
    EXPECT_EQ(packet_in.autonomy_status, packet2.autonomy_status);
    EXPECT_EQ(packet_in.runtime_sec, packet2.runtime_sec);
    EXPECT_EQ(packet_in.current_waypoint, packet2.current_waypoint);
    EXPECT_EQ(packet_in.total_waypoints, packet2.total_waypoints);
    EXPECT_EQ(packet_in.completed_waypoints, packet2.completed_waypoints);
    EXPECT_EQ(packet_in.current_leg, packet2.current_leg);
    EXPECT_EQ(packet_in.leg_time_sec, packet2.leg_time_sec);
    EXPECT_EQ(packet_in.safety_radius_m, packet2.safety_radius_m);
    EXPECT_EQ(packet_in.endurance_total_min, packet2.endurance_total_min);
    EXPECT_EQ(packet_in.endurance_elapsed_min, packet2.endurance_elapsed_min);
    EXPECT_EQ(packet_in.mission_progress_pct, packet2.mission_progress_pct);
    EXPECT_EQ(packet_in.dist_covered, packet2.dist_covered);
    EXPECT_EQ(packet_in.dist_travelled, packet2.dist_travelled);
    EXPECT_EQ(packet_in.battery_voltage, packet2.battery_voltage);
    EXPECT_EQ(packet_in.battery_current, packet2.battery_current);
    EXPECT_EQ(packet_in.battery_rem_capacity, packet2.battery_rem_capacity);
    EXPECT_EQ(packet_in.battery_charge, packet2.battery_charge);
    EXPECT_EQ(packet_in.battery_soh, packet2.battery_soh);
    EXPECT_EQ(packet_in.battery_temp_c, packet2.battery_temp_c);
    EXPECT_EQ(packet_in.rem_cap_kwh, packet2.rem_cap_kwh);
    EXPECT_EQ(packet_in.full_cap_kwh, packet2.full_cap_kwh);
    EXPECT_EQ(packet_in.charging_state, packet2.charging_state);
    EXPECT_EQ(packet_in.health_status, packet2.health_status);
    EXPECT_EQ(packet_in.water_temp, packet2.water_temp);
    EXPECT_EQ(packet_in.salinity, packet2.salinity);
    EXPECT_EQ(packet_in.sound_velocity, packet2.sound_velocity);
    EXPECT_EQ(packet_in.water_density, packet2.water_density);
    EXPECT_EQ(packet_in.current_speed, packet2.current_speed);
    EXPECT_EQ(packet_in.current_direction, packet2.current_direction);

#ifdef PRINT_MSG
    PRINT_MSG(msg);
#endif
}
#endif

TEST(XL300, HEALTH_STATUS_DATA)
{
    mavlink::mavlink_message_t msg;
    mavlink::MsgMap map1(msg);
    mavlink::MsgMap map2(msg);

    mavlink::XL300::msg::HEALTH_STATUS_DATA packet_in{};
    packet_in.health_ins = 5;
    packet_in.health_ctd = 72;
    packet_in.health_svp = 139;
    packet_in.health_current_meter = 206;
    packet_in.health_oas = 17;
    packet_in.health_fls = 84;
    packet_in.health_masss = 151;
    packet_in.health_cameras = 218;
    packet_in.health_eoir = 29;
    packet_in.health_esm = 96;
    packet_in.health_tas = 163;
    packet_in.health_fas = 230;

    mavlink::XL300::msg::HEALTH_STATUS_DATA packet1{};
    mavlink::XL300::msg::HEALTH_STATUS_DATA packet2{};

    packet1 = packet_in;

    //std::cout << packet1.to_yaml() << std::endl;

    packet1.serialize(map1);

    mavlink::mavlink_finalize_message(&msg, 1, 1, packet1.MIN_LENGTH, packet1.LENGTH, packet1.CRC_EXTRA);

    packet2.deserialize(map2);

    EXPECT_EQ(packet1.health_ins, packet2.health_ins);
    EXPECT_EQ(packet1.health_ctd, packet2.health_ctd);
    EXPECT_EQ(packet1.health_svp, packet2.health_svp);
    EXPECT_EQ(packet1.health_current_meter, packet2.health_current_meter);
    EXPECT_EQ(packet1.health_oas, packet2.health_oas);
    EXPECT_EQ(packet1.health_fls, packet2.health_fls);
    EXPECT_EQ(packet1.health_masss, packet2.health_masss);
    EXPECT_EQ(packet1.health_cameras, packet2.health_cameras);
    EXPECT_EQ(packet1.health_eoir, packet2.health_eoir);
    EXPECT_EQ(packet1.health_esm, packet2.health_esm);
    EXPECT_EQ(packet1.health_tas, packet2.health_tas);
    EXPECT_EQ(packet1.health_fas, packet2.health_fas);
}

#ifdef TEST_INTEROP
TEST(XL300_interop, HEALTH_STATUS_DATA)
{
    mavlink_message_t msg;

    // to get nice print
    memset(&msg, 0, sizeof(msg));

    mavlink_health_status_data_t packet_c {
         5, 72, 139, 206, 17, 84, 151, 218, 29, 96, 163, 230
    };

    mavlink::XL300::msg::HEALTH_STATUS_DATA packet_in{};
    packet_in.health_ins = 5;
    packet_in.health_ctd = 72;
    packet_in.health_svp = 139;
    packet_in.health_current_meter = 206;
    packet_in.health_oas = 17;
    packet_in.health_fls = 84;
    packet_in.health_masss = 151;
    packet_in.health_cameras = 218;
    packet_in.health_eoir = 29;
    packet_in.health_esm = 96;
    packet_in.health_tas = 163;
    packet_in.health_fas = 230;

    mavlink::XL300::msg::HEALTH_STATUS_DATA packet2{};

    mavlink_msg_health_status_data_encode(1, 1, &msg, &packet_c);

    // simulate message-handling callback
    [&packet2](const mavlink_message_t *cmsg) {
        MsgMap map2(cmsg);

        packet2.deserialize(map2);
    } (&msg);

    EXPECT_EQ(packet_in.health_ins, packet2.health_ins);
    EXPECT_EQ(packet_in.health_ctd, packet2.health_ctd);
    EXPECT_EQ(packet_in.health_svp, packet2.health_svp);
    EXPECT_EQ(packet_in.health_current_meter, packet2.health_current_meter);
    EXPECT_EQ(packet_in.health_oas, packet2.health_oas);
    EXPECT_EQ(packet_in.health_fls, packet2.health_fls);
    EXPECT_EQ(packet_in.health_masss, packet2.health_masss);
    EXPECT_EQ(packet_in.health_cameras, packet2.health_cameras);
    EXPECT_EQ(packet_in.health_eoir, packet2.health_eoir);
    EXPECT_EQ(packet_in.health_esm, packet2.health_esm);
    EXPECT_EQ(packet_in.health_tas, packet2.health_tas);
    EXPECT_EQ(packet_in.health_fas, packet2.health_fas);

#ifdef PRINT_MSG
    PRINT_MSG(msg);
#endif
}
#endif

TEST(XL300, SEMI_AUTO_DATA)
{
    mavlink::mavlink_message_t msg;
    mavlink::MsgMap map1(msg);
    mavlink::MsgMap map2(msg);

    mavlink::XL300::msg::SEMI_AUTO_DATA packet_in{};
    packet_in.yaw_angle = 17.0;
    packet_in.depth = 45.0;
    packet_in.speed = 73.0;
    packet_in.leg_time_sec = 17859;

    mavlink::XL300::msg::SEMI_AUTO_DATA packet1{};
    mavlink::XL300::msg::SEMI_AUTO_DATA packet2{};

    packet1 = packet_in;

    //std::cout << packet1.to_yaml() << std::endl;

    packet1.serialize(map1);

    mavlink::mavlink_finalize_message(&msg, 1, 1, packet1.MIN_LENGTH, packet1.LENGTH, packet1.CRC_EXTRA);

    packet2.deserialize(map2);

    EXPECT_EQ(packet1.yaw_angle, packet2.yaw_angle);
    EXPECT_EQ(packet1.depth, packet2.depth);
    EXPECT_EQ(packet1.speed, packet2.speed);
    EXPECT_EQ(packet1.leg_time_sec, packet2.leg_time_sec);
}

#ifdef TEST_INTEROP
TEST(XL300_interop, SEMI_AUTO_DATA)
{
    mavlink_message_t msg;

    // to get nice print
    memset(&msg, 0, sizeof(msg));

    mavlink_semi_auto_data_t packet_c {
         17.0, 45.0, 73.0, 17859
    };

    mavlink::XL300::msg::SEMI_AUTO_DATA packet_in{};
    packet_in.yaw_angle = 17.0;
    packet_in.depth = 45.0;
    packet_in.speed = 73.0;
    packet_in.leg_time_sec = 17859;

    mavlink::XL300::msg::SEMI_AUTO_DATA packet2{};

    mavlink_msg_semi_auto_data_encode(1, 1, &msg, &packet_c);

    // simulate message-handling callback
    [&packet2](const mavlink_message_t *cmsg) {
        MsgMap map2(cmsg);

        packet2.deserialize(map2);
    } (&msg);

    EXPECT_EQ(packet_in.yaw_angle, packet2.yaw_angle);
    EXPECT_EQ(packet_in.depth, packet2.depth);
    EXPECT_EQ(packet_in.speed, packet2.speed);
    EXPECT_EQ(packet_in.leg_time_sec, packet2.leg_time_sec);

#ifdef PRINT_MSG
    PRINT_MSG(msg);
#endif
}
#endif

TEST(XL300, PROPULSION_STATUS)
{
    mavlink::mavlink_message_t msg;
    mavlink::MsgMap map1(msg);
    mavlink::MsgMap map2(msg);

    mavlink::XL300::msg::PROPULSION_STATUS packet_in{};
    packet_in.health_Thruster1 = 5;
    packet_in.health_Thruster2 = 72;
    packet_in.health_fin1 = 139;
    packet_in.health_fin2 = 206;
    packet_in.health_fin3 = 17;
    packet_in.health_fin4 = 84;
    packet_in.health_fin5 = 151;
    packet_in.health_fin6 = 218;
    packet_in.propeller = 29;

    mavlink::XL300::msg::PROPULSION_STATUS packet1{};
    mavlink::XL300::msg::PROPULSION_STATUS packet2{};

    packet1 = packet_in;

    //std::cout << packet1.to_yaml() << std::endl;

    packet1.serialize(map1);

    mavlink::mavlink_finalize_message(&msg, 1, 1, packet1.MIN_LENGTH, packet1.LENGTH, packet1.CRC_EXTRA);

    packet2.deserialize(map2);

    EXPECT_EQ(packet1.health_Thruster1, packet2.health_Thruster1);
    EXPECT_EQ(packet1.health_Thruster2, packet2.health_Thruster2);
    EXPECT_EQ(packet1.health_fin1, packet2.health_fin1);
    EXPECT_EQ(packet1.health_fin2, packet2.health_fin2);
    EXPECT_EQ(packet1.health_fin3, packet2.health_fin3);
    EXPECT_EQ(packet1.health_fin4, packet2.health_fin4);
    EXPECT_EQ(packet1.health_fin5, packet2.health_fin5);
    EXPECT_EQ(packet1.health_fin6, packet2.health_fin6);
    EXPECT_EQ(packet1.propeller, packet2.propeller);
}

#ifdef TEST_INTEROP
TEST(XL300_interop, PROPULSION_STATUS)
{
    mavlink_message_t msg;

    // to get nice print
    memset(&msg, 0, sizeof(msg));

    mavlink_propulsion_status_t packet_c {
         5, 72, 139, 206, 17, 84, 151, 218, 29
    };

    mavlink::XL300::msg::PROPULSION_STATUS packet_in{};
    packet_in.health_Thruster1 = 5;
    packet_in.health_Thruster2 = 72;
    packet_in.health_fin1 = 139;
    packet_in.health_fin2 = 206;
    packet_in.health_fin3 = 17;
    packet_in.health_fin4 = 84;
    packet_in.health_fin5 = 151;
    packet_in.health_fin6 = 218;
    packet_in.propeller = 29;

    mavlink::XL300::msg::PROPULSION_STATUS packet2{};

    mavlink_msg_propulsion_status_encode(1, 1, &msg, &packet_c);

    // simulate message-handling callback
    [&packet2](const mavlink_message_t *cmsg) {
        MsgMap map2(cmsg);

        packet2.deserialize(map2);
    } (&msg);

    EXPECT_EQ(packet_in.health_Thruster1, packet2.health_Thruster1);
    EXPECT_EQ(packet_in.health_Thruster2, packet2.health_Thruster2);
    EXPECT_EQ(packet_in.health_fin1, packet2.health_fin1);
    EXPECT_EQ(packet_in.health_fin2, packet2.health_fin2);
    EXPECT_EQ(packet_in.health_fin3, packet2.health_fin3);
    EXPECT_EQ(packet_in.health_fin4, packet2.health_fin4);
    EXPECT_EQ(packet_in.health_fin5, packet2.health_fin5);
    EXPECT_EQ(packet_in.health_fin6, packet2.health_fin6);
    EXPECT_EQ(packet_in.propeller, packet2.propeller);

#ifdef PRINT_MSG
    PRINT_MSG(msg);
#endif
}
#endif

TEST(XL300, FIN_ANGLE)
{
    mavlink::mavlink_message_t msg;
    mavlink::MsgMap map1(msg);
    mavlink::MsgMap map2(msg);

    mavlink::XL300::msg::FIN_ANGLE packet_in{};
    packet_in.fin_commanded_cdeg = {{ 17235, 17236, 17237, 17238, 17239, 17240 }};
    packet_in.fin_feedback_cdeg = {{ 17859, 17860, 17861, 17862, 17863, 17864 }};

    mavlink::XL300::msg::FIN_ANGLE packet1{};
    mavlink::XL300::msg::FIN_ANGLE packet2{};

    packet1 = packet_in;

    //std::cout << packet1.to_yaml() << std::endl;

    packet1.serialize(map1);

    mavlink::mavlink_finalize_message(&msg, 1, 1, packet1.MIN_LENGTH, packet1.LENGTH, packet1.CRC_EXTRA);

    packet2.deserialize(map2);

    EXPECT_EQ(packet1.fin_commanded_cdeg, packet2.fin_commanded_cdeg);
    EXPECT_EQ(packet1.fin_feedback_cdeg, packet2.fin_feedback_cdeg);
}

#ifdef TEST_INTEROP
TEST(XL300_interop, FIN_ANGLE)
{
    mavlink_message_t msg;

    // to get nice print
    memset(&msg, 0, sizeof(msg));

    mavlink_fin_angle_t packet_c {
         { 17235, 17236, 17237, 17238, 17239, 17240 }, { 17859, 17860, 17861, 17862, 17863, 17864 }
    };

    mavlink::XL300::msg::FIN_ANGLE packet_in{};
    packet_in.fin_commanded_cdeg = {{ 17235, 17236, 17237, 17238, 17239, 17240 }};
    packet_in.fin_feedback_cdeg = {{ 17859, 17860, 17861, 17862, 17863, 17864 }};

    mavlink::XL300::msg::FIN_ANGLE packet2{};

    mavlink_msg_fin_angle_encode(1, 1, &msg, &packet_c);

    // simulate message-handling callback
    [&packet2](const mavlink_message_t *cmsg) {
        MsgMap map2(cmsg);

        packet2.deserialize(map2);
    } (&msg);

    EXPECT_EQ(packet_in.fin_commanded_cdeg, packet2.fin_commanded_cdeg);
    EXPECT_EQ(packet_in.fin_feedback_cdeg, packet2.fin_feedback_cdeg);

#ifdef PRINT_MSG
    PRINT_MSG(msg);
#endif
}
#endif

TEST(XL300, HYDRAULIC_STATUS)
{
    mavlink::mavlink_message_t msg;
    mavlink::MsgMap map1(msg);
    mavlink::MsgMap map2(msg);

    mavlink::XL300::msg::HYDRAULIC_STATUS packet_in{};
    packet_in.vp2_valve_open = 17235;
    packet_in.vp1_valve_open = 139;
    packet_in.hpu_state = {{ 206, 207 }};
    packet_in.mast_state = {{ 84, 85, 86 }};
    packet_in.sump_level_pct = 29;
    packet_in.water_ingress = 96;

    mavlink::XL300::msg::HYDRAULIC_STATUS packet1{};
    mavlink::XL300::msg::HYDRAULIC_STATUS packet2{};

    packet1 = packet_in;

    //std::cout << packet1.to_yaml() << std::endl;

    packet1.serialize(map1);

    mavlink::mavlink_finalize_message(&msg, 1, 1, packet1.MIN_LENGTH, packet1.LENGTH, packet1.CRC_EXTRA);

    packet2.deserialize(map2);

    EXPECT_EQ(packet1.vp2_valve_open, packet2.vp2_valve_open);
    EXPECT_EQ(packet1.vp1_valve_open, packet2.vp1_valve_open);
    EXPECT_EQ(packet1.hpu_state, packet2.hpu_state);
    EXPECT_EQ(packet1.mast_state, packet2.mast_state);
    EXPECT_EQ(packet1.sump_level_pct, packet2.sump_level_pct);
    EXPECT_EQ(packet1.water_ingress, packet2.water_ingress);
}

#ifdef TEST_INTEROP
TEST(XL300_interop, HYDRAULIC_STATUS)
{
    mavlink_message_t msg;

    // to get nice print
    memset(&msg, 0, sizeof(msg));

    mavlink_hydraulic_status_t packet_c {
         17235, 139, { 206, 207 }, { 84, 85, 86 }, 29, 96
    };

    mavlink::XL300::msg::HYDRAULIC_STATUS packet_in{};
    packet_in.vp2_valve_open = 17235;
    packet_in.vp1_valve_open = 139;
    packet_in.hpu_state = {{ 206, 207 }};
    packet_in.mast_state = {{ 84, 85, 86 }};
    packet_in.sump_level_pct = 29;
    packet_in.water_ingress = 96;

    mavlink::XL300::msg::HYDRAULIC_STATUS packet2{};

    mavlink_msg_hydraulic_status_encode(1, 1, &msg, &packet_c);

    // simulate message-handling callback
    [&packet2](const mavlink_message_t *cmsg) {
        MsgMap map2(cmsg);

        packet2.deserialize(map2);
    } (&msg);

    EXPECT_EQ(packet_in.vp2_valve_open, packet2.vp2_valve_open);
    EXPECT_EQ(packet_in.vp1_valve_open, packet2.vp1_valve_open);
    EXPECT_EQ(packet_in.hpu_state, packet2.hpu_state);
    EXPECT_EQ(packet_in.mast_state, packet2.mast_state);
    EXPECT_EQ(packet_in.sump_level_pct, packet2.sump_level_pct);
    EXPECT_EQ(packet_in.water_ingress, packet2.water_ingress);

#ifdef PRINT_MSG
    PRINT_MSG(msg);
#endif
}
#endif
