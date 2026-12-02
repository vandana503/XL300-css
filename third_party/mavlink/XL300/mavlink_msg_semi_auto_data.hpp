// MESSAGE SEMI_AUTO_DATA support class

#pragma once

namespace mavlink {
namespace XL300 {
namespace msg {

/**
 * @brief SEMI_AUTO_DATA message
 *
 * 
        Sending Heading, Speed, Depth, Time.
      
 */
struct SEMI_AUTO_DATA : mavlink::Message {
    static constexpr msgid_t MSG_ID{50153};
    static constexpr uint8_t LENGTH{14};
    static constexpr uint8_t MIN_LENGTH{14};
    static constexpr uint8_t CRC_EXTRA{165};
    static constexpr auto NAME = "SEMI_AUTO_DATA";


    float yaw_angle; /*< [deg] Yaw / heading */
    float depth; /*< [m] Depth (diving / Dak) */
    float speed; /*< [m/s] Vehicle speed */
    uint16_t leg_time_sec; /*< [s] Current leg elapsed time */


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
        ss << "  yaw_angle: " << yaw_angle << std::endl;
        ss << "  depth: " << depth << std::endl;
        ss << "  speed: " << speed << std::endl;
        ss << "  leg_time_sec: " << leg_time_sec << std::endl;

        return ss.str();
    }


    inline void serialize(mavlink::MsgMap &map) const override
    {
        map.reset(MSG_ID, LENGTH);

        map << yaw_angle;                     // offset: 0
        map << depth;                         // offset: 4
        map << speed;                         // offset: 8
        map << leg_time_sec;                  // offset: 12
    }

    inline void deserialize(mavlink::MsgMap &map) override
    {
        map >> yaw_angle;                     // offset: 0
        map >> depth;                         // offset: 4
        map >> speed;                         // offset: 8
        map >> leg_time_sec;                  // offset: 12
    }
};

} // namespace msg
} // namespace XL300
} // namespace mavlink
