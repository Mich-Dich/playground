
#pragma once

#include <tuple>


// FORWARD DECLARATIONS ================================================================================================

namespace GLT::serializer {

    // CONSTANTS =======================================================================================================

    // File header constants
    inline constexpr uint32_t MAGIC   = 0x5A4C5253;             // "SRLZ" in little-endian

    inline constexpr uint32_t VERSION = 1;

    // MACROS ==========================================================================================================

    #define SERIALIZE(...)      static constexpr auto __serialized_members = std::make_tuple(__VA_ARGS__);

    // TYPES ===========================================================================================================

    enum class option {
        save = 0,
        load
    };


    // Primary template: if no __serialized_members, serialize nothing (empty tuple)
    template <typename T, typename = void>
    struct serialized_members {

        static constexpr std::tuple<> value{};
    };


    // Specialization: if T has __serialized_members, use it
    template <typename T>
    struct serialized_members<T, std::void_t<decltype(T::__serialized_members)>> {

        static constexpr auto value = T::__serialized_members;
    };

    // STATIC VARIABLES ================================================================================================

    // FUNCTION DECLARATION ============================================================================================

    template <typename T>
    std::error_code read_header(std::istream& in, std::uint32_t expected_member_count);


    template <typename T>
    std::error_code binary(const std::filesystem::path& path, T& obj, option opt);

    // TEMPLATE DECLARATION ============================================================================================

    // CLASS DECLARATION ===============================================================================================

}

#include "binary.inl"
