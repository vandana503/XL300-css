// MESSAGE FIN_ANGLE support class

#pragma once

namespace mavlink {
namespace XL300 {
namespace msg {

/**
 * @brief FIN_ANGLE message
 *
 * XL300 fin angles in hundredths of a degree, commanded and feedback, for the HSS screen
 */
struct FIN_ANGLE : mavlink::Message {
    static constexpr msgid_t MSG_ID{50155};
    static constexpr uint8_t LENGTH{24};
    static constexpr uint8_t MIN_LENGTH{24};
    static constexpr uint8_t CRC_EXTRA{28};
    static constexpr auto NAME = "FIN_ANGLE";


    std::array<int16_t, 6> fin_commanded_cdeg; /*< [cdeg] Commanded fin angle. Order: bow port, bow stbd, aft stbd top, aft stbd bottom, aft port top, aft port bottom */
    std::array<int16_t, 6> fin_feedback_cdeg; /*< [cdeg] Fin feedback angle, same order as fin_commanded_cdeg */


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
        ss << "  fin_commanded_cdeg: [" << to_string(fin_commanded_cdeg) << "]" << std::endl;
        ss << "  fin_feedback_cdeg: [" << to_string(fin_feedback_cdeg) << "]" << std::endl;

        return ss.str();
    }


    inline void serialize(mavlink::MsgMap &map) const override
    {
        map.reset(MSG_ID, LENGTH);

        map << fin_commanded_cdeg;            // offset: 0
        map << fin_feedback_cdeg;             // offset: 12
    }

    inline void deserialize(mavlink::MsgMap &map) override
    {
        map >> fin_commanded_cdeg;            // offset: 0
        map >> fin_feedback_cdeg;             // offset: 12
    }
};

} // namespace msg
} // namespace XL300
} // namespace mavlink
