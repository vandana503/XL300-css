// MESSAGE TBSS_DATA support class

#pragma once

namespace mavlink {
namespace XL300 {
namespace msg {

/**
 * @brief TBSS_DATA message
 *
 * 
       Ballast Tanks Information
      
 */
struct TBSS_DATA : mavlink::Message {
    static constexpr msgid_t MSG_ID{181};
    static constexpr uint8_t LENGTH{30};
    static constexpr uint8_t MIN_LENGTH{30};
    static constexpr uint8_t CRC_EXTRA{157};
    static constexpr auto NAME = "TBSS_DATA";


    std::array<uint8_t, 4> mbt_vent_status; /*<  MBT Vent open:1/close:0 status  */
    std::array<uint8_t, 4> vbt_valve_status; /*<  VBT Vent open:1/close:0 status  */
    std::array<uint8_t, 8> MBT_capacity; /*<  Capacity of each MBT (0-134) */
    std::array<uint8_t, 2> VBT_capacity; /*<  Capacity of each MBT (0-134) */
    std::array<uint8_t, 4> system_status; /*<  
        Index 0: Tank sensing status (0 = Not OK, 1 = OK)
        Index 1: Valve feedback status (0 = Not OK, 1 = OK)
        Index 2: Pump availability (0 = Not Available, 1 = Available)
        Index 3: HPA supply status (0 = Not Available, 1 = Available)
     */
    float draft; /*< [m] Draft */
    float freeboard; /*< [m] Freeboard */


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
        ss << "  mbt_vent_status: [" << to_string(mbt_vent_status) << "]" << std::endl;
        ss << "  vbt_valve_status: [" << to_string(vbt_valve_status) << "]" << std::endl;
        ss << "  MBT_capacity: [" << to_string(MBT_capacity) << "]" << std::endl;
        ss << "  VBT_capacity: [" << to_string(VBT_capacity) << "]" << std::endl;
        ss << "  system_status: [" << to_string(system_status) << "]" << std::endl;
        ss << "  draft: " << draft << std::endl;
        ss << "  freeboard: " << freeboard << std::endl;

        return ss.str();
    }


    inline void serialize(mavlink::MsgMap &map) const override
    {
        map.reset(MSG_ID, LENGTH);

        map << draft;                         // offset: 0
        map << freeboard;                     // offset: 4
        map << mbt_vent_status;               // offset: 8
        map << vbt_valve_status;              // offset: 12
        map << MBT_capacity;                  // offset: 16
        map << VBT_capacity;                  // offset: 24
        map << system_status;                 // offset: 26
    }

    inline void deserialize(mavlink::MsgMap &map) override
    {
        map >> draft;                         // offset: 0
        map >> freeboard;                     // offset: 4
        map >> mbt_vent_status;               // offset: 8
        map >> vbt_valve_status;              // offset: 12
        map >> MBT_capacity;                  // offset: 16
        map >> VBT_capacity;                  // offset: 24
        map >> system_status;                 // offset: 26
    }
};

} // namespace msg
} // namespace XL300
} // namespace mavlink
