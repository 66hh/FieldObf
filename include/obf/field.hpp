#pragma once

#include <type_traits>
#include <cstdint>
#include <cstddef>
#include <limits>

#if defined(_MSC_VER)
    #define OBF_DETAIL_FORCEINLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
    #define OBF_DETAIL_FORCEINLINE __attribute__((always_inline)) inline
#else
    #define OBF_DETAIL_FORCEINLINE inline
#endif

// Auto-detect bit_cast support for float/double
#if __has_include(<bit>)
    #include <bit>
    #ifdef __cpp_lib_bit_cast
        #define OBF_DETAIL_HAS_BIT_CAST 1
        #define OBF_DETAIL_BIT_CAST(To, From) std::bit_cast<To>(From)
    #endif
#endif

#ifndef OBF_DETAIL_HAS_BIT_CAST
    #if defined(__clang__)
        #if __has_builtin(__builtin_bit_cast)
            #define OBF_DETAIL_HAS_BIT_CAST 1
            #define OBF_DETAIL_BIT_CAST(To, From) __builtin_bit_cast(To, From)
        #endif
    #elif defined(__GNUC__) && (__GNUC__ >= 11)
        #define OBF_DETAIL_HAS_BIT_CAST 1
        #define OBF_DETAIL_BIT_CAST(To, From) __builtin_bit_cast(To, From)
    #endif
#endif

namespace obf {

namespace detail {

// Map any trivially-copyable type to an equal-width unsigned integer.
// Pointers map to uintptr_t.
template<typename T, typename = void>
struct uint_equivalent {
    static_assert(std::is_integral_v<T>, "unsupported type for obf::Field");
    using type = std::make_unsigned_t<T>;
};

template<typename T>
struct uint_equivalent<T*, void> {
    using type = uintptr_t;
};

template<>
struct uint_equivalent<bool, void> {
    using type = uint8_t;
};

#ifdef OBF_DETAIL_HAS_BIT_CAST
template<>
struct uint_equivalent<float, void> {
    using type = uint32_t;
};

template<>
struct uint_equivalent<double, void> {
    using type = uint64_t;
};
#endif

template<typename T>
using uint_equivalent_t = typename uint_equivalent<T>::type;

// Modular multiplicative inverse modulo 2^N using Newton-Raphson iteration.
// Computed in a wider unsigned type to avoid signed integer promotion overflow.
template<typename T>
constexpr T mul_mod_inverse(T a) {
    using CalcT = std::conditional_t<sizeof(T) <= sizeof(uint32_t), uint32_t, uint64_t>;
    CalcT x = 1;
    CalcT ua = static_cast<CalcT>(a);
    for (int i = 0; i < std::numeric_limits<T>::digits; ++i) {
        x = x * (static_cast<CalcT>(2) - ua * x);
    }
    return static_cast<T>(x);
}

// Pre-compute modular inverse at compile-time for a given key.
template<typename T, auto K>
struct mul_inv {
    static constexpr T value = mul_mod_inverse(static_cast<T>(K));
};

// Terminator for the operation chain.
struct End {
    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T encrypt(T value) { return value; }

    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T decrypt(T value) { return value; }
};

} // namespace detail

// ==================== Operations ====================
// Nested syntax: Xor<KEY, InnerOp>
// Encryption order: inner op first, then outer Xor.
// Decryption order: outer Xor inverse first, then inner op inverse.

template<auto Key, typename Next = detail::End>
struct Xor {
    static constexpr auto key = Key;

    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T encrypt(T value) {
        return Next::template encrypt<T>(value) ^ static_cast<T>(key);
    }

    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T decrypt(T value) {
        return Next::template decrypt<T>(value ^ static_cast<T>(key));
    }
};

template<auto Key, typename Next = detail::End>
struct Add {
    static constexpr auto key = Key;

    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T encrypt(T value) {
        return Next::template encrypt<T>(value) + static_cast<T>(key);
    }

    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T decrypt(T value) {
        return Next::template decrypt<T>(value - static_cast<T>(key));
    }
};

// Mul: if the key is even, bump it by 1 to make it odd.
// This guarantees a multiplicative inverse modulo 2^N exists.
template<auto Key, typename Next = detail::End>
struct Mul {
    static constexpr auto key = (Key % 2 == 0) ? (Key + 1) : Key;

    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T encrypt(T value) {
        return Next::template encrypt<T>(value) * static_cast<T>(key);
    }

    template<typename T>
    OBF_DETAIL_FORCEINLINE static constexpr T decrypt(T value) {
        return Next::template decrypt<T>(value * static_cast<T>(detail::mul_inv<T, key>::value));
    }
};

// ==================== Field (value types) ====================

template<typename T, typename OpChain = detail::End>
class Field {
    using UT = detail::uint_equivalent_t<T>;
    static_assert(sizeof(UT) == sizeof(T),
        "uint_equivalent size must match original type size");

    UT storage_;

    // Encrypt: T -> UT (unsigned) -> op-chain -> store
    OBF_DETAIL_FORCEINLINE static constexpr UT encrypt(T value) {
        if constexpr (std::is_integral_v<T>) {
            return OpChain::template encrypt<UT>(static_cast<UT>(value));
        } else {
#ifdef OBF_DETAIL_HAS_BIT_CAST
            UT u = OBF_DETAIL_BIT_CAST(UT, value);
            return OpChain::template encrypt<UT>(u);
#else
            static_assert(std::is_integral_v<T>,
                "obf::Field float/double requires std::bit_cast support (GCC 11+, Clang 12+, MSVC 2022+)");
            return {};
#endif
        }
    }

    // Decrypt: store -> op-chain -> UT -> T
    OBF_DETAIL_FORCEINLINE static constexpr T decrypt(UT value) {
        if constexpr (std::is_integral_v<T>) {
            return static_cast<T>(OpChain::template decrypt<UT>(value));
        } else {
#ifdef OBF_DETAIL_HAS_BIT_CAST
            UT du = OpChain::template decrypt<UT>(value);
            return OBF_DETAIL_BIT_CAST(T, du);
#else
            static_assert(std::is_integral_v<T>,
                "obf::Field float/double requires std::bit_cast support (GCC 11+, Clang 12+, MSVC 2022+)");
            return {};
#endif
        }
    }

public:
    constexpr Field() = default;

    constexpr Field(T value)
        : storage_(encrypt(value)) {}

    // Read: automatic decrypt/unpack
    OBF_DETAIL_FORCEINLINE constexpr operator T() const {
        return decrypt(storage_);
    }

    // Write: automatic encrypt
    OBF_DETAIL_FORCEINLINE constexpr Field& operator=(T value) {
        storage_ = encrypt(value);
        return *this;
    }

    // Compound assignment operators (decrypt, operate, encrypt)
    OBF_DETAIL_FORCEINLINE constexpr Field& operator+=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) + value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator-=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) - value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator*=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) * value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator/=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) / value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator%=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) % value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator&=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) & value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator|=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) | value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator^=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) ^ value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator<<=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) << value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator>>=(T value) {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) >> value));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator++() {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) + 1));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr T operator++(int) {
        T old = decrypt(storage_);
        storage_ = encrypt(static_cast<T>(old + 1));
        return old;
    }

    OBF_DETAIL_FORCEINLINE constexpr Field& operator--() {
        storage_ = encrypt(static_cast<T>(decrypt(storage_) - 1));
        return *this;
    }

    OBF_DETAIL_FORCEINLINE constexpr T operator--(int) {
        T old = decrypt(storage_);
        storage_ = encrypt(static_cast<T>(old - 1));
        return old;
    }
};

// ==================== Field (pointer specialization) ====================

template<typename T, typename OpChain>
class Field<T*, OpChain> {
    using UT = uintptr_t;
    UT storage_;

    static UT encrypt(T* value) {
        UT u = reinterpret_cast<UT>(value);
        return OpChain::template encrypt<UT>(u);
    }

    static T* decrypt(UT value) {
        UT du = OpChain::template decrypt<UT>(value);
        return reinterpret_cast<T*>(du);
    }

public:
    Field() = default;

    Field(T* value)
        : storage_(encrypt(value)) {}

    OBF_DETAIL_FORCEINLINE operator T*() const {
        return decrypt(storage_);
    }

    OBF_DETAIL_FORCEINLINE Field& operator=(T* value) {
        storage_ = encrypt(value);
        return *this;
    }

    OBF_DETAIL_FORCEINLINE T& operator*() const {
        return *decrypt(storage_);
    }

    OBF_DETAIL_FORCEINLINE T* operator->() const {
        return decrypt(storage_);
    }

    OBF_DETAIL_FORCEINLINE T& operator[](std::ptrdiff_t idx) const {
        return decrypt(storage_)[idx];
    }
};

} // namespace obf

#undef OBF_DETAIL_FORCEINLINE
