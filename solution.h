#pragma once
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <exception>
#include <iostream>
#include <ostream>
#include <span>
#include <string_view>
#include <vector>
#include <cstdint>

namespace sjtu {

using sv_t = std::string_view;

struct format_error : std::exception {
public:
    format_error(const char *msg = "invalid format") : msg(msg) {}
    auto what() const noexcept -> const char * override {
        return msg;
    }

private:
    const char *msg;
};

template <typename Tp>
struct formatter;

struct format_info {
    inline static constexpr auto npos = static_cast<std::size_t>(-1);
    std::size_t position; // where is the specifier
    std::size_t consumed; // how many characters consumed
};

template <typename... Args>
struct format_string {
public:
    // must be constructed at compile time, to ensure the format string is valid
    consteval format_string(const char *fmt);
    constexpr auto get_format() const -> std::string_view {
        return fmt_str;
    }
    constexpr auto get_index() const -> std::span<const format_info> {
        return fmt_idx;
    }

private:
    inline static constexpr auto Nm = sizeof...(Args);
    std::string_view fmt_str;            // the format string
    std::array<format_info, Nm> fmt_idx; // where are the specifiers
};

consteval auto find_specifier(sv_t &fmt) -> bool {
    do {
        if (const auto next = fmt.find('%'); next == sv_t::npos) {
            return false;
        } else if (next + 1 == fmt.size()) {
            throw format_error{"missing specifier after '%'"};
        } else if (fmt[next + 1] == '%') {
            // escape the specifier
            fmt.remove_prefix(next + 2);
        } else {
            fmt.remove_prefix(next + 1);
            return true;
        }
    } while (true);
};

// Helper function for single argument processing
template <typename T>
consteval auto process_single_arg(sv_t &fmt, std::size_t &n, std::span<format_info> idx) -> void {
    const auto last_pos = fmt.begin();
    if (!find_specifier(fmt)) {
        // no specifier found
        idx[n++] = {
            .position = format_info::npos,
            .consumed = 0,
        };
        return;
    }

    const auto position = static_cast<std::size_t>(fmt.begin() - last_pos - 1);
    const auto consumed = formatter<T>::parse(fmt);

    idx[n++] = {
        .position = position,
        .consumed = consumed,
    };

    if (consumed > 0) {
        fmt.remove_prefix(consumed);
    } else if (fmt.starts_with("_")) {
        fmt.remove_prefix(1);
    } else {
        throw format_error{"invalid specifier"};
    }
}

template <typename... Args>
consteval auto compile_time_format_check(sv_t fmt, std::span<format_info> idx) -> void {
    std::size_t n = 0;
    
    if constexpr (sizeof...(Args) == 0) {
        // No arguments, just check for extra specifiers
        if (find_specifier(fmt))
            throw format_error{"too many specifiers"};
    } else {
        // Process each argument
        (process_single_arg<Args>(fmt, n, idx), ...);
        
        // Check for extra specifiers
        if (find_specifier(fmt))
            throw format_error{"too many specifiers"};
    }
}

template <typename... Args>
consteval format_string<Args...>::format_string(const char *fmt) :
    fmt_str(fmt), fmt_idx() {
    compile_time_format_check<Args...>(fmt_str, fmt_idx);
}

// String-like types formatter
template <typename StrLike>
    requires(
        std::same_as<StrLike, std::string> ||      //
        std::same_as<StrLike, std::string_view> || //
        std::same_as<StrLike, char *> ||           //
        std::same_as<StrLike, const char *>        //
    )
struct formatter<StrLike> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        if (fmt.starts_with("s")) return 1;
        if (fmt.starts_with("_")) return 1;
        return 0;
    }
    static auto format_to(std::ostream &os, const StrLike &val, sv_t fmt = "s") -> void {
        if (fmt.starts_with("s") || fmt.starts_with("_")) {
            os << static_cast<sv_t>(val);
        } else {
            throw format_error{};
        }
    }
};

// Integer types formatter for %d (signed)
template <typename Int>
    requires(std::integral<Int> && std::is_signed_v<Int>)
struct formatter<Int> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        if (fmt.starts_with("d")) return 1;
        if (fmt.starts_with("_")) return 1;
        return 0;
    }
    static auto format_to(std::ostream &os, const Int &val, sv_t fmt = "d") -> void {
        if (fmt.starts_with("d")) {
            os << static_cast<int64_t>(val);
        } else if (fmt.starts_with("_")) {
            os << static_cast<int64_t>(val);
        } else {
            throw format_error{};
        }
    }
};

// Integer types formatter for %u (unsigned) - specialization for unsigned types
template <typename UInt>
    requires(std::integral<UInt> && std::is_unsigned_v<UInt>)
struct formatter<UInt> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        if (fmt.starts_with("u")) return 1;
        if (fmt.starts_with("_")) return 1;
        return 0;
    }
    static auto format_to(std::ostream &os, const UInt &val, sv_t fmt = "u") -> void {
        if (fmt.starts_with("u")) {
            os << static_cast<uint64_t>(val);
        } else if (fmt.starts_with("_")) {
            os << static_cast<uint64_t>(val);
        } else {
            throw format_error{};
        }
    }
};

// Vector formatter
template <typename T>
struct formatter<std::vector<T>> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        return fmt.starts_with("_") ? 1 : 0;
    }
    static auto format_to(std::ostream &os, const std::vector<T> &val, sv_t fmt = "_") -> void {
        if (fmt.starts_with("_")) {
            os << "[";
            bool first = true;
            for (const auto &item : val) {
                if (!first) os << ",";
                first = false;
                formatter<T>::format_to(os, item, "_");
            }
            os << "]";
        } else {
            throw format_error{};
        }
    }
};

// Helper to detect if T is a vector
template <typename T>
struct is_vector : std::false_type {};

template <typename T, typename Alloc>
struct is_vector<std::vector<T, Alloc>> : std::true_type {};

template <typename T>
concept vector_type = is_vector<T>::value;

// Default formatter for %_ (auto format)
template <typename T>
    requires(!(
        std::same_as<T, std::string> ||      
        std::same_as<T, std::string_view> || 
        std::same_as<T, char *> ||           
        std::same_as<T, const char *> ||
        std::integral<T> ||
        vector_type<T>
    ))
struct formatter<T> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        return fmt.starts_with("_") ? 1 : 0;
    }
    static auto format_to(std::ostream &os, const T &val, sv_t fmt = "_") -> void {
        if (fmt.starts_with("_")) {
            os << val;
        } else {
            throw format_error{};
        }
    }
};

template <typename... Args>
using format_string_t = format_string<std::decay_t<Args>...>;

namespace detail {
    template <typename... Args, std::size_t... Is>
    inline auto printf_impl(std::ostream &os, const format_string_t<Args...> &fmt, 
                           const Args &...args, std::index_sequence<Is...>) -> void {
        auto format_str = fmt.get_format();
        auto indices = fmt.get_index();
        
        std::size_t last_pos = 0;
        
        auto process_arg = [&](const auto &arg, std::size_t idx) {
            const auto &info = indices[idx];
            
            // Output text before this specifier
            if (info.position != format_info::npos) {
                os << format_str.substr(last_pos, info.position - last_pos);
                last_pos = info.position + info.consumed + 1; // +1 for %
            } else {
                // No more specifiers, output remaining text
                os << format_str.substr(last_pos);
                return;
            }
            
            // Get the format specifier
            sv_t specifier = format_str.substr(info.position + 1, info.consumed);
            
            // Format the argument
            using ArgType = std::decay_t<decltype(arg)>;
            formatter<ArgType>::format_to(os, arg, specifier);
        };
        
        ((void)process_arg(args, Is), ...);
        
        // Output any remaining text after the last specifier
        if (last_pos < format_str.size()) {
            os << format_str.substr(last_pos);
        }
    }
}

template <typename... Args>
inline auto printf(format_string_t<Args...> fmt, const Args &...args) -> void {
    if constexpr (sizeof...(Args) == 0) {
        // No arguments, just output the format string
        auto format_str = fmt.get_format();
        std::cout << format_str;
    } else {
        detail::printf_impl<Args...>(std::cout, fmt, args..., std::make_index_sequence<sizeof...(Args)>{});
    }
}

} // namespace sjtu