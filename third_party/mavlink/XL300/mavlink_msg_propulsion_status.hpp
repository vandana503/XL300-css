// MESSAGE PROPULSION_STATUS support class

#pragma once

namespace mavlink {
namespace XL300 {
namespace msg {

/**
 * @brief PROPULSION_STATUS message
 *
 * 
        Sending Thruster and fins status.
      
 */
struct PROPULSION_STATUS : mavlink::Message {
    static constexpr msgid_t MSG_ID{50154};
    static constexpr uint8_t LENGTH{9};
    static constexpr uint8_t MIN_LENGTH{9};
    static constexpr uint8_t CRC_EXTRA{246};
    static constexpr auto NAME = "PROPULSION_STATUS";


    uint8_t health_Thruster1; /*<  Thruster1 */
    uint8_t health_Thruster2; /*<  Thruster2 */
    uint8_t health_fin1; /*<  fin1 */
    uint8_t health_fin2; /*<  fin2 */
    uint8_t health_fin3; /*<  fin3 */
    uint8_t health_fin4; /*<  fin4 */
    uint8_t health_fin5; /*<  fin5 */
    uint8_t health_fin6; /*<  fin6 */
    uint8_t propeller; /*<  propeller */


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
        ss << "  health_Thruster1: " << +health_Thruster1 << std::endl;
        ss << "  health_Thruster2: " << +health_Thruster2 << std::endl;
        ss << "  health_fin1: " << +health_fin1 << std::endl;
        ss << "  health_fin2: " << +health_fin2 << std::endl;
        ss << "  health_fin3: " << +health_fin3 << std::endl;
        ss << "  health_fin4: " << +health_fin4 << std::endl;
        ss << "  health_fin5: " << +health_fin5 << std::endl;
        ss << "  health_fin6: " << +health_fin6 << std::endl;
        ss << "  propeller: " << +propeller << std::endl;

        return ss.str();
    }


    inline void serialize(mavlink::MsgMap &map) const override
    {
        map.reset(MSG_ID, LENGTH);

        map << health_Thruster1;              // offset: 0
        map << health_Thruster2;              // offset: 1
        map << health_fin1;                   // offset: 2
        map << health_fin2;                   // offset: 3
        map << health_fin3;                   // offset: 4
        map << health_fin4;                   // offset: 5
        map << health_fin5;                   // offset: 6
        map << health_fin6;                   // offset: 7
        map << propeller;                     // offset: 8
    }

    inline void deserialize(mavlink::MsgMap &map) override
    {
        map >> health_Thruster1;              // offset: 0
        map >> health_Thruster2;              // offset: 1
        map >> health_fin1;                   // offset: 2
        map >> health_fin2;                   // offset: 3
        map >> health_fin3;                   // offset: 4
        map >> health_fin4;                   // offset: 5
        map >> health_fin5;                   // offset: 6
        map >> health_fin6;                   // offset: 7
        map >> propeller;                     // offset: 8
    }
};

} // namespace msg
} // namespace XL300
} // namespace mavlink
