
#include <meta>
#include <string>
#include <iostream>
#include <utility>   // for index_sequence

template <typename E>
requires std::is_enum_v<E>
consteval std::string_view enum_to_string(E value) {
    
    // compiler doesn't allow for constexpr std::vector -> use vector as temp
    constexpr std::size_t N = std::meta::enumerators_of(^^E).size();
    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        std::string_view result = "<unnamed>";
        ((value == [:std::meta::enumerators_of(^^E)[Is]:]
            ? (result = std::meta::identifier_of(std::meta::enumerators_of(^^E)[Is]), true)
            : false) || ...);
        return result;
    }(std::make_index_sequence<N>{});
}

enum class Color {
    Red = 0,
    Green,
    Blue
};

int main() {

    std::cout << enum_to_string(Color::Red) << '\n';
    std::cout << enum_to_string(Color::Blue) << '\n';
    std::cout << enum_to_string(Color::Green) << '\n';
}
