// MESSAGE HEALTH_STATUS_DATA support class

#pragma once

namespace mavlink {
namespace XL300 {
namespace msg {

/**
 * @brief HEALTH_STATUS_DATA message
 *
 * 
        Sensor and payload health for Overview Sensors / Payload panels.
      
 */
struct HEALTH_STATUS_DATA : mavlink::Message {
    static constexpr msgid_t MSG_ID{50152};
    static constexpr uint8_t LENGTH{12};
    static constexpr uint8_t MIN_LENGTH{12};
    static constexpr uint8_t CRC_EXTRA{172};
    static constexpr auto NAME = "HEALTH_STATUS_DATA";


    uint8_t health_ins; /*<  INS */
    uint8_t health_ctd; /*<  CTD */
    uint8_t health_svp; /*<  SVP */
    uint8_t health_current_meter; /*<  Current meter */
    uint8_t health_oas; /*<  OAS */
    uint8_t health_fls; /*<  FLS */
    uint8_t health_masss; /*<  MASSS */
    uint8_t health_cameras; /*<  Cameras */
    uint8_t health_eoir; /*<  EO/IR */
    uint8_t health_esm; /*<  ESM */
    uint8_t health_tas; /*<  TAS */
    uint8_t health_fas; /*<  FAS */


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
        ss << "  health_ins: " << +health_ins << std::endl;
        ss << "  health_ctd: " << +health_ctd << std::endl;
        ss << "  health_svp: " << +health_svp << std::endl;
        ss << "  health_current_meter: " << +health_current_meter << std::endl;
        ss << "  health_oas: " << +health_oas << std::endl;
        ss << "  health_fls: " << +health_fls << std::endl;
        ss << "  health_masss: " << +health_masss << std::endl;
        ss << "  health_cameras: " << +health_cameras << std::endl;
        ss << "  health_eoir: " << +health_eoir << std::endl;
        ss << "  health_esm: " << +health_esm << std::endl;
        ss << "  health_tas: " << +health_tas << std::endl;
        ss << "  health_fas: " << +health_fas << std::endl;

        return ss.str();
    }


    inline void serialize(mavlink::MsgMap &map) const override
    {
        map.reset(MSG_ID, LENGTH);

        map << health_ins;                    // offset: 0
        map << health_ctd;                    // offset: 1
        map << health_svp;                    // offset: 2
        map << health_current_meter;          // offset: 3
        map << health_oas;                    // offset: 4
        map << health_fls;                    // offset: 5
        map << health_masss;                  // offset: 6
        map << health_cameras;                // offset: 7
        map << health_eoir;                   // offset: 8
        map << health_esm;                    // offset: 9
        map << health_tas;                    // offset: 10
        map << health_fas;                    // offset: 11
    }

    inline void deserialize(mavlink::MsgMap &map) override
    {
        map >> health_ins;                    // offset: 0
        map >> health_ctd;                    // offset: 1
        map >> health_svp;                    // offset: 2
        map >> health_current_meter;          // offset: 3
        map >> health_oas;                    // offset: 4
        map >> health_fls;                    // offset: 5
        map >> health_masss;                  // offset: 6
        map >> health_cameras;                // offset: 7
        map >> health_eoir;                   // offset: 8
        map >> health_esm;                    // offset: 9
        map >> health_tas;                    // offset: 10
        map >> health_fas;                    // offset: 11
    }
};

} // namespace msg
} // namespace XL300
} // namespace mavlink
