// MESSAGE OVERVIEW_DATA support class

#pragma once

namespace mavlink {
namespace XL300 {
namespace msg {

/**
 * @brief OVERVIEW_DATA message
 *
 * 
        Periodic Overview packet: Navigation, Mission, Battery/Energy, Ocean.
        Sensor/Payload health is in HEALTH_STATUS_DATA (50152).
      
 */
struct OVERVIEW_DATA : mavlink::Message {
    static constexpr msgid_t MSG_ID{50151};
    static constexpr uint8_t LENGTH{186};
    static constexpr uint8_t MIN_LENGTH{186};
    static constexpr uint8_t CRC_EXTRA{218};
    static constexpr auto NAME = "OVERVIEW_DATA";


    uint16_t control_mode; /*<  Guidance / control state */
    double latitude; /*< [deg] Vehicle latitude */
    double longitude; /*< [deg] Vehicle longitude */
    float depth; /*< [m] Depth (diving / Dak) */
    float altitude; /*< [m] Altitude above seabed (Dbk) */
    float speed; /*< [m/s] Vehicle speed */
    float roll_angle; /*< [deg] Roll */
    float pitch_angle; /*< [deg] Pitch */
    float yaw_angle; /*< [deg] Yaw / heading */
    float sog; /*< [m/s] Speed over ground */
    float cog; /*< [deg] Course over ground */
    float vel_e; /*< [m/s] East velocity */
    float vel_n; /*< [m/s] North velocity */
    std::array<char, 32> mission_name; /*<  Mission name */
    std::array<char, 16> mission_state; /*<  Mission phase / state */
    uint8_t autonomy_status; /*<  Autonomy status */
    uint32_t runtime_sec; /*< [s] Mission runtime */
    uint16_t current_waypoint; /*<  Current waypoint index */
    uint16_t total_waypoints; /*<  Total waypoints */
    uint16_t completed_waypoints; /*<  Completed waypoints */
    uint16_t current_leg; /*<  Current leg number */
    uint16_t leg_time_sec; /*< [s] Current leg elapsed time */
    float safety_radius_m; /*< [m] Safety radius */
    uint16_t endurance_total_min; /*<  Total endurance */
    uint16_t endurance_elapsed_min; /*<  Elapsed endurance */
    uint8_t mission_progress_pct; /*< [%] Mission progress */
    float dist_covered; /*< [m] Covered distance along plan */
    float dist_travelled; /*< [m] Total distance travelled */
    float battery_voltage; /*< [mV] Battery voltage */
    uint16_t battery_current; /*< [cA] Battery current */
    uint16_t battery_rem_capacity; /*< [Ah] Remaining capacity */
    uint8_t battery_charge; /*< [%] SOC */
    uint8_t battery_soh; /*< [%] SOH */
    float battery_temp_c; /*< [degC] Battery temperature */
    float rem_cap_kwh; /*<  Remaining energy */
    float full_cap_kwh; /*<  Full energy capacity */
    uint8_t charging_state; /*<  Charging state */
    uint8_t health_status; /*<  Battery / energy health */
    float water_temp; /*< [degC] Water temperature */
    float salinity; /*< [%] Water salinity */
    float sound_velocity; /*< [m/s] Sound velocity */
    float water_density; /*<  Water density */
    float current_speed; /*< [m/s] Water current speed */
    float current_direction; /*< [deg] Water current direction */


    inline std::string get_name(void) const override
    {
            return NAME;
    }

    inline Info get_message_info(void) const override
    {
            return { MSG_ID, LENGTH, MIN_LENGTH, CRC_EXTRA };
    }

    inline std::string to_yaml(void) const override
    {
        std::stringstream ss;

        ss << NAME << ":" << std::endl;
        ss << "  control_mode: " << control_mode << std::endl;
        ss << "  latitude: " << latitude << std::endl;
        ss << "  longitude: " << longitude << std::endl;
        ss << "  depth: " << depth << std::endl;
        ss << "  altitude: " << altitude << std::endl;
        ss << "  speed: " << speed << std::endl;
        ss << "  roll_angle: " << roll_angle << std::endl;
        ss << "  pitch_angle: " << pitch_angle << std::endl;
        ss << "  yaw_angle: " << yaw_angle << std::endl;
        ss << "  sog: " << sog << std::endl;
        ss << "  cog: " << cog << std::endl;
        ss << "  vel_e: " << vel_e << std::endl;
        ss << "  vel_n: " << vel_n << std::endl;
        ss << "  mission_name: \"" << to_string(mission_name) << "\"" << std::endl;
        ss << "  mission_state: \"" << to_string(mission_state) << "\"" << std::endl;
        ss << "  autonomy_status: " << +autonomy_status << std::endl;
        ss << "  runtime_sec: " << runtime_sec << std::endl;
        ss << "  current_waypoint: " << current_waypoint << std::endl;
        ss << "  total_waypoints: " << total_waypoints << std::endl;
        ss << "  completed_waypoints: " << completed_waypoints << std::endl;
        ss << "  current_leg: " << current_leg << std::endl;
        ss << "  leg_time_sec: " << leg_time_sec << std::endl;
        ss << "  safety_radius_m: " << safety_radius_m << std::endl;
        ss << "  endurance_total_min: " << endurance_total_min << std::endl;
        ss << "  endurance_elapsed_min: " << endurance_elapsed_min << std::endl;
        ss << "  mission_progress_pct: " << +mission_progress_pct << std::endl;
        ss << "  dist_covered: " << dist_covered << std::endl;
        ss << "  dist_travelled: " << dist_travelled << std::endl;
        ss << "  battery_voltage: " << battery_voltage << std::endl;
        ss << "  battery_current: " << battery_current << std::endl;
        ss << "  battery_rem_capacity: " << battery_rem_capacity << std::endl;
        ss << "  battery_charge: " << +battery_charge << std::endl;
        ss << "  battery_soh: " << +battery_soh << std::endl;
        ss << "  battery_temp_c: " << battery_temp_c << std::endl;
        ss << "  rem_cap_kwh: " << rem_cap_kwh << std::endl;
        ss << "  full_cap_kwh: " << full_cap_kwh << std::endl;
        ss << "  charging_state: " << +charging_state << std::endl;
        ss << "  health_status: " << +health_status << std::endl;
        ss << "  water_temp: " << water_temp << std::endl;
        ss << "  salinity: " << salinity << std::endl;
        ss << "  sound_velocity: " << sound_velocity << std::endl;
        ss << "  water_density: " << water_density << std::endl;
        ss << "  current_speed: " << current_speed << std::endl;
        ss << "  current_direction: " << current_direction << std::endl;

        return ss.str();
    }


    inline void serialize(mavlink::MsgMap &map) const override
    {
        map.reset(MSG_ID, LENGTH);

        map << latitude;                      // offset: 0
        map << longitude;                     // offset: 8
        map << depth;                         // offset: 16
        map << altitude;                      // offset: 20
        map << speed;                         // offset: 24
        map << roll_angle;                    // offset: 28
        map << pitch_angle;                   // offset: 32
        map << yaw_angle;                     // offset: 36
        map << sog;                           // offset: 40
        map << cog;                           // offset: 44
        map << vel_e;                         // offset: 48
        map << vel_n;                         // offset: 52
        map << runtime_sec;                   // offset: 56
        map << safety_radius_m;               // offset: 60
        map << dist_covered;                  // offset: 64
        map << dist_travelled;                // offset: 68
        map << battery_voltage;               // offset: 72
        map << battery_temp_c;                // offset: 76
        map << rem_cap_kwh;                   // offset: 80
        map << full_cap_kwh;                  // offset: 84
        map << water_temp;                    // offset: 88
        map << salinity;                      // offset: 92
        map << sound_velocity;                // offset: 96
        map << water_density;                 // offset: 100
        map << current_speed;                 // offset: 104
        map << current_direction;             // offset: 108
        map << control_mode;                  // offset: 112
        map << current_waypoint;              // offset: 114
        map << total_waypoints;               // offset: 116
        map << completed_waypoints;           // offset: 118
        map << current_leg;                   // offset: 120
        map << leg_time_sec;                  // offset: 122
        map << endurance_total_min;           // offset: 124
        map << endurance_elapsed_min;         // offset: 126
        map << battery_current;               // offset: 128
        map << battery_rem_capacity;          // offset: 130
        map << mission_name;                  // offset: 132
        map << mission_state;                 // offset: 164
        map << autonomy_status;               // offset: 180
        map << mission_progress_pct;          // offset: 181
        map << battery_charge;                // offset: 182
        map << battery_soh;                   // offset: 183
        map << charging_state;                // offset: 184
        map << health_status;                 // offset: 185
    }

    inline void deserialize(mavlink::MsgMap &map) override
    {
        map >> latitude;                      // offset: 0
        map >> longitude;                     // offset: 8
        map >> depth;                         // offset: 16
        map >> altitude;                      // offset: 20
        map >> speed;                         // offset: 24
        map >> roll_angle;                    // offset: 28
        map >> pitch_angle;                   // offset: 32
        map >> yaw_angle;                     // offset: 36
        map >> sog;                           // offset: 40
        map >> cog;                           // offset: 44
        map >> vel_e;                         // offset: 48
        map >> vel_n;                         // offset: 52
        map >> runtime_sec;                   // offset: 56
        map >> safety_radius_m;               // offset: 60
        map >> dist_covered;                  // offset: 64
        map >> dist_travelled;                // offset: 68
        map >> battery_voltage;               // offset: 72
        map >> battery_temp_c;                // offset: 76
        map >> rem_cap_kwh;                   // offset: 80
        map >> full_cap_kwh;                  // offset: 84
        map >> water_temp;                    // offset: 88
        map >> salinity;                      // offset: 92
        map >> sound_velocity;                // offset: 96
        map >> water_density;                 // offset: 100
        map >> current_speed;                 // offset: 104
        map >> current_direction;             // offset: 108
        map >> control_mode;                  // offset: 112
        map >> current_waypoint;              // offset: 114
        map >> total_waypoints;               // offset: 116
        map >> completed_waypoints;           // offset: 118
        map >> current_leg;                   // offset: 120
        map >> leg_time_sec;                  // offset: 122
        map >> endurance_total_min;           // offset: 124
        map >> endurance_elapsed_min;         // offset: 126
        map >> battery_current;               // offset: 128
        map >> battery_rem_capacity;          // offset: 130
        map >> mission_name;                  // offset: 132
        map >> mission_state;                 // offset: 164
        map >> autonomy_status;               // offset: 180
        map >> mission_progress_pct;          // offset: 181
        map >> battery_charge;                // offset: 182
        map >> battery_soh;                   // offset: 183
        map >> charging_state;                // offset: 184
        map >> health_status;                 // offset: 185
    }
};

} // namespace msg
} // namespace XL300
} // namespace mavlink
