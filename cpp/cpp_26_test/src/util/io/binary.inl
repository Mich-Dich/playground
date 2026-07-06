#pragma once

#include <fstream>

#include "util/util.h"


// FORWARD DECLARATIONS ================================================================================================

namespace GLT::serializer {

    // CONSTANTS =======================================================================================================

    // MACROS ==========================================================================================================

    // TYPES ===========================================================================================================

    // STATIC VARIABLES ================================================================================================

    // INTERNAL FUNCTION DECLARATION ===================================================================================

    // INTERNAL FUNCTION IMPLEMENTATION ================================================================================

    // Helper: write a length-prefixed string
    inline std::error_code write_string(std::ostream& out, const std::string& s) {

        std::size_t len = s.size();
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (out.fail())
            return std::make_error_code(std::errc::io_error);

        out.write(s.data(), len);
        if (out.fail())
            return std::make_error_code(std::errc::io_error);

        return {};
    }


    inline std::error_code read_string(std::istream& in, std::string& result) {

        std::size_t len = 0;
        in.read(reinterpret_cast<char*>(&len), sizeof(len));
        if (in.fail())
            return std::make_error_code(std::errc::io_error);

        std::string s(len, '\0');
        in.read(s.data(), len);
        if (in.fail())
            return std::make_error_code(std::errc::io_error);

        result = std::move(s);
        return {};
    }


    template <typename T>
    std::error_code write_header(std::ostream& out, std::uint32_t member_count) {

        // Magic + version
        constexpr std::uint32_t MAGIC   = 0x5A4C5253;
        constexpr std::uint32_t VERSION = 1;

        out.write(reinterpret_cast<const char*>(&MAGIC), sizeof(MAGIC));
        out.write(reinterpret_cast<const char*>(&VERSION), sizeof(VERSION));
        if (out.fail())
            return std::make_error_code(std::errc::io_error);

        // Timestamp
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::int64_t timestamp = static_cast<std::int64_t>(now);
        out.write(reinterpret_cast<const char*>(&timestamp), sizeof(timestamp));
        if (out.fail())
            return std::make_error_code(std::errc::io_error);

        // Type name
        if (auto ec = write_string(out, util::demangle(typeid(T).name())))
            return ec;

        // Member count
        out.write(reinterpret_cast<const char*>(&member_count), sizeof(member_count));
        if (out.fail())
            return std::make_error_code(std::errc::io_error);

        return {};
    }
    
    // TEMPLATE IMPLEMENTATION =========================================================================================

    // read and validate header
    template <typename T>
    std::error_code read_header(std::istream& in, std::uint32_t expected_member_count) {
        constexpr std::uint32_t MAGIC   = 0x5A4C5253;
        constexpr std::uint32_t VERSION = 1;

        std::uint32_t magic = 0, version = 0;
        in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        in.read(reinterpret_cast<char*>(&version), sizeof(version));

        if (in.fail())                                  return std::make_error_code(std::errc::io_error);
        if (magic != MAGIC)                             return std::make_error_code(std::errc::protocol_error);
        if (version != VERSION)                         return std::make_error_code(std::errc::not_supported);

        // Skip timestamp
        std::int64_t timestamp = 0;
        in.read(reinterpret_cast<char*>(&timestamp), sizeof(timestamp));

        if (in.fail())                                  return std::make_error_code(std::errc::io_error);

        // Type name (only warn on mismatch)
        std::string stored_type;
        if (auto ec = read_string(in, stored_type))     return ec;

        std::string current_type = util::demangle(typeid(T).name());
        if (stored_type != current_type)
            std::fprintf(stderr, "[WARNING] Loading '%s' into '%s' - possible schema mismatch\n", stored_type.c_str(), current_type.c_str());

        std::uint32_t stored_count = 0;
        in.read(reinterpret_cast<char*>(&stored_count), sizeof(stored_count));

        if (in.fail())                                  return std::make_error_code(std::errc::io_error);
        if (stored_count != expected_member_count)      return std::make_error_code(std::errc::bad_message);
        return {};
    }

    
    template <typename T>
    std::error_code binary(const std::filesystem::path& path, T& obj, option opt) {

        constexpr auto members = serialized_members<T>::value;
        constexpr std::size_t N = std::tuple_size_v<decltype(members)>;

        if constexpr (N == 0) {
            std::fprintf(stderr, "[WARNING] No serializable members defined - Use SERIALIZE to define serializable members.\n");
            return {};   // not an error, just nothing to do
        }

        if (opt == option::save) {

            std::fprintf(stdout, "[DEBUG] saving %s - members: %zu\n", util::demangle(typeid(T).name()).c_str(), N);

            std::ofstream out(path, std::ios::binary);
            if (!out)                                       return std::make_error_code(std::errc::io_error);
            if (auto ec = write_header<T>(out, static_cast<std::uint32_t>(N)))  return ec;

            // Write member data
            return std::apply([&](auto... ptrs) {

                std::error_code ec;   // returned after the fold
                auto write = [&](auto ptr) -> std::error_code {
                    using MemberType = std::remove_cvref_t<decltype(obj.*ptr)>;
                    const auto& val = obj.*ptr;

                    if constexpr (std::same_as<MemberType, std::string>) {

                        return write_string(out, val);

                    } else if constexpr (std::is_arithmetic_v<MemberType>) {

                        out.write(reinterpret_cast<const char*>(&val), sizeof(val));
                        if (out.fail())                     return std::make_error_code(std::errc::io_error);

                    } else {

                        static_assert(sizeof(T) == 0, "Unsupported member type for binary serialization");
                    }
                    return {};
                };

                // Fold expression with short‑circuit on error
                ((ec = write(ptrs), ec) || ...);
                return ec;
            }, members);

        } else { // option::load

            std::fprintf(stdout, "[DEBUG] loading %s - members: %zu\n", util::demangle(typeid(T).name()).c_str(), N);
            std::ifstream in(path, std::ios::binary);
            if (!in)                                        return std::make_error_code(std::errc::io_error);
            if (auto ec = read_header<T>(in, static_cast<std::uint32_t>(N)))    return ec;

            // Read member data
            return std::apply([&](auto... ptrs) {

                std::error_code ec;
                auto read = [&](auto ptr) -> std::error_code {
                    using MemberType = std::remove_cvref_t<decltype(obj.*ptr)>;

                    if constexpr (std::same_as<MemberType, std::string>) {

                        std::string s;
                        if (auto e = read_string(in, s))    return e;
                        obj.*ptr = std::move(s);

                    } else if constexpr (std::is_arithmetic_v<MemberType>) {

                        in.read(reinterpret_cast<char*>(&(obj.*ptr)), sizeof(MemberType));
                        if (in.fail())                      return std::make_error_code(std::errc::io_error);

                    } else {

                        static_assert(sizeof(T) == 0, "Unsupported member type for binary deserialization");

                    }
                    return {};
                };

                ((ec = read(ptrs), ec) || ...);
                return ec;
            }, members);
        }
    }

    // TEMPLATE CLASS IMPLEMENTATION ===================================================================================

    // TEMPLATE CLASS PUBLIC ===========================================================================================

    // TEMPLATE CLASS PROTECTED ========================================================================================

    // TEMPLATE CLASS PRIVATE ==========================================================================================

}
