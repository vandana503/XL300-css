// MESSAGE HYDRAULIC_STATUS support class

#pragma once

namespace mavlink {
namespace XL300 {
namespace msg {

/**
 * @brief HYDRAULIC_STATUS message
 *
 * XL300 hydraulic status for the HSS screen: sump, water ingress, HPU, mast and valve state
 */
struct HYDRAULIC_STATUS : mavlink::Message {
    static constexpr msgid_t MSG_ID{50156};
    static constexpr uint8_t LENGTH{10};
    static constexpr uint8_t MIN_LENGTH{10};
    static constexpr uint8_t CRC_EXTRA{98};
    static constexpr auto NAME = "HYDRAULIC_STATUS";


    uint16_t vp2_valve_open; /*<  VP-2 valve open bitmask, bit n = valve n+1 open (12 valves) */
    uint8_t vp1_valve_open; /*<  VP-1 valve open bitmask, bit n = valve n+1 open (8 valves) */
    std::array<uint8_t, 2> hpu_state; /*<  HPU state: 0 unknown, 1 online, 2 standby, 3 fault. Index 0 = HPU-1, 1 = HPU-2 */
    std::array<uint8_t, 3> mast_state; /*<  Mast state: 0 unknown, 1 lowered, 2 raised, 3 fault. Index 0 = mast 1, 1 = mast 2, 2 = mast 3 */
    uint8_t sump_level_pct; /*< [%] Sump level, 0 to 100 */
    uint8_t water_ingress; /*<  Water ingress: 0 unknown, 1 clear, 2 detected */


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
        ss << "  vp2_valve_open: " << vp2_valve_open << std::endl;
        ss << "  vp1_valve_open: " << +vp1_valve_open << std::endl;
        ss << "  hpu_state: [" << to_string(hpu_state) << "]" << std::endl;
        ss << "  mast_state: [" << to_string(mast_state) << "]" << std::endl;
        ss << "  sump_level_pct: " << +sump_level_pct << std::endl;
        ss << "  water_ingress: " << +water_ingress << std::endl;

        return ss.str();
    }


    inline void serialize(mavlink::MsgMap &map) const override
    {
        map.reset(MSG_ID, LENGTH);

        map << vp2_valve_open;                // offset: 0
        map << vp1_valve_open;                // offset: 2
        map << hpu_state;                     // offset: 3
        map << mast_state;                    // offset: 5
        map << sump_level_pct;                // offset: 8
        map << water_ingress;                 // offset: 9
    }

    inline void deserialize(mavlink::MsgMap &map) override
    {
        map >> vp2_valve_open;                // offset: 0
        map >> vp1_valve_open;                // offset: 2
        map >> hpu_state;                     // offset: 3
        map >> mast_state;                    // offset: 5
        map >> sump_level_pct;                // offset: 8
        map >> water_ingress;                 // offset: 9
    }
};

} // namespace msg
} // namespace XL300
} // namespace mavlink
