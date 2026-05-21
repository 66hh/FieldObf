#include <obf/field.hpp>
#include <iostream>
#include <cstdint>
#include <cstdlib>

using namespace obf;

// Global counter to make each test output unique and prevent batching.
static volatile int g_test_counter = 0;

// Opaque seed: compiler cannot constant-propagate this value.
static volatile int g_seed = 12345;

// ============================================================================
// Test 1: Basic int with nested Xor->Add->Mul
// ============================================================================
struct TestIntBasic {
    Field<int, Xor<0x12345678, Add<42, Mul<3>>>> f;
    int input = 0;
};

__declspec(noinline) void run_test_int_basic(TestIntBasic* t) {
    t->f = t->input;
    int out = t->f;
    std::cout << "[T1] int_basic input=" << t->input << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T1\n"; std::abort(); }
    volatile int sink = out; (void)sink;
}

// ============================================================================
// Test 2: int8_t
// ============================================================================
struct TestI8 {
    Field<int8_t, Xor<0x55, Add<1>>> f;
    int8_t input = 0;
};

__declspec(noinline) void run_test_i8(TestI8* t) {
    t->f = t->input;
    int8_t out = t->f;
    std::cout << "[T2] i8 input=" << (int)t->input << " output=" << (int)out << "\n";
    if (out != t->input) { std::cerr << "FAIL T2\n"; std::abort(); }
    volatile int sink = out; (void)sink;
}

// ============================================================================
// Test 3: int16_t with Mul->Xor
// ============================================================================
struct TestI16 {
    Field<int16_t, Mul<7, Xor<0xABCD>>> f;
    int16_t input = 0;
};

__declspec(noinline) void run_test_i16(TestI16* t) {
    t->f = t->input;
    int16_t out = t->f;
    std::cout << "[T3] i16 input=" << t->input << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T3\n"; std::abort(); }
    volatile int sink = out; (void)sink;
}

// ============================================================================
// Test 4: int64_t deep nesting
// ============================================================================
struct TestI64 {
    Field<int64_t, Add<0x1234, Xor<0xDEADBEEF, Mul<11>>>> f;
    int64_t input = 0;
};

__declspec(noinline) void run_test_i64(TestI64* t) {
    t->f = t->input;
    int64_t out = t->f;
    std::cout << "[T4] i64 input=" << t->input << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T4\n"; std::abort(); }
    volatile int64_t sink = out; (void)sink;
}

// ============================================================================
// Test 5: uint32_t
// ============================================================================
struct TestU32 {
    Field<uint32_t, Xor<0xABCDEF01, Mul<5>>> f;
    uint32_t input = 0;
};

__declspec(noinline) void run_test_u32(TestU32* t) {
    t->f = t->input;
    uint32_t out = t->f;
    std::cout << "[T5] u32 input=" << t->input << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T5\n"; std::abort(); }
    volatile uint32_t sink = out; (void)sink;
}

// ============================================================================
// Test 6: uint64_t
// ============================================================================
struct TestU64 {
    Field<uint64_t, Xor<0x123456789ABCDEF0ULL, Add<0x1111111111111111ULL>>> f;
    uint64_t input = 0;
};

__declspec(noinline) void run_test_u64(TestU64* t) {
    t->f = t->input;
    uint64_t out = t->f;
    std::cout << "[T6] u64 input=" << t->input << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T6\n"; std::abort(); }
    volatile uint64_t sink = out; (void)sink;
}

// ============================================================================
// Test 7: Compound assignment operators
// ============================================================================
struct TestCompound {
    Field<int, Xor<1, Add<2>>> f;
    int base = 0;
};

__declspec(noinline) void run_test_compound(TestCompound* t) {
    t->f = t->base;
    t->f += 5;
    t->f -= 3;
    t->f *= 2;
    t->f /= 4;
    int out1 = t->f;
    int expected1 = (t->base + 5 - 3) * 2 / 4;
    std::cout << "[T7a] compound after +-*/ input=" << t->base 
              << " output=" << out1 << " expected=" << expected1 << "\n";
    if (out1 != expected1) { std::cerr << "FAIL T7a\n"; std::abort(); }

    t->f ^= 3;
    int out2 = t->f;
    int expected2 = expected1 ^ 3;
    std::cout << "[T7b] compound ^=3 output=" << out2 
              << " expected=" << expected2 << "\n";
    if (out2 != expected2) { std::cerr << "FAIL T7b\n"; std::abort(); }

    t->f |= 8;
    int out3 = t->f;
    int expected3 = expected2 | 8;
    std::cout << "[T7c] compound |=8 output=" << out3 
              << " expected=" << expected3 << "\n";
    if (out3 != expected3) { std::cerr << "FAIL T7c\n"; std::abort(); }

    t->f &= 7;
    int out4 = t->f;
    int expected4 = expected3 & 7;
    std::cout << "[T7d] compound &=7 output=" << out4 
              << " expected=" << expected4 << "\n";
    if (out4 != expected4) { std::cerr << "FAIL T7d\n"; std::abort(); }

    t->f <<= 2;
    int out5 = t->f;
    int expected5 = expected4 << 2;
    std::cout << "[T7e] compound <<=2 output=" << out5 
              << " expected=" << expected5 << "\n";
    if (out5 != expected5) { std::cerr << "FAIL T7e\n"; std::abort(); }

    t->f >>= 1;
    int out6 = t->f;
    int expected6 = expected5 >> 1;
    std::cout << "[T7f] compound >>=1 output=" << out6 
              << " expected=" << expected6 << "\n";
    if (out6 != expected6) { std::cerr << "FAIL T7f\n"; std::abort(); }

    volatile int sink = out6; (void)sink;
}

// ============================================================================
// Test 8: Pre/post increment and decrement
// ============================================================================
struct TestIncDec {
    Field<int, Xor<0xFF, Add<1>>> f;
    int base = 0;
};

__declspec(noinline) void run_test_incdec(TestIncDec* t) {
    t->f = t->base;
    ++t->f;
    int out1 = t->f;
    std::cout << "[T8a] ++f output=" << out1 << " expected=" << (t->base + 1) << "\n";
    if (out1 != t->base + 1) { std::cerr << "FAIL T8a\n"; std::abort(); }

    int tmp = t->f++;
    int out2 = t->f;
    std::cout << "[T8b] f++ tmp=" << tmp << " f=" << out2 
              << " expected_f=" << (t->base + 2) << "\n";
    if (tmp != t->base + 1) { std::cerr << "FAIL T8b tmp\n"; std::abort(); }
    if (out2 != t->base + 2) { std::cerr << "FAIL T8b f\n"; std::abort(); }

    --t->f;
    int out3 = t->f;
    std::cout << "[T8c] --f output=" << out3 << " expected=" << (t->base + 1) << "\n";
    if (out3 != t->base + 1) { std::cerr << "FAIL T8c\n"; std::abort(); }

    int tmp2 = t->f--;
    int out4 = t->f;
    std::cout << "[T8d] f-- tmp=" << tmp2 << " f=" << out4 
              << " expected_f=" << t->base << "\n";
    if (tmp2 != t->base + 1) { std::cerr << "FAIL T8d tmp\n"; std::abort(); }
    if (out4 != t->base) { std::cerr << "FAIL T8d f\n"; std::abort(); }

    volatile int sink = out4; (void)sink;
}

// ============================================================================
// Test 9: Pointer encryption
// ============================================================================
struct TestPtr {
    Field<int*, Xor<0x12345678, Add<8>>> f;
    int* input = nullptr;
    int expected_deref = 0;
};

__declspec(noinline) void run_test_ptr(TestPtr* t) {
    t->f = t->input;
    int out = *t->f;
    std::cout << "[T9a] ptr_deref output=" << out 
              << " expected=" << t->expected_deref << "\n";
    if (out != t->expected_deref) { std::cerr << "FAIL T9a\n"; std::abort(); }

    *t->f = 100;
    int out2 = *t->f;
    std::cout << "[T9b] ptr_write output=" << out2 << " expected=100\n";
    if (out2 != 100) { std::cerr << "FAIL T9b\n"; std::abort(); }

    volatile int sink = out2; (void)sink;
}

// ============================================================================
// Test 10: Mul even-key auto-bump to odd
// ============================================================================
struct TestMulEven {
    Field<int, Mul<4>> f;
    int input = 0;
};

__declspec(noinline) void run_test_mul_even(TestMulEven* t) {
    t->f = t->input;
    int out = t->f;
    std::cout << "[T10] mul_even input=" << t->input 
              << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T10\n"; std::abort(); }
    volatile int sink = out; (void)sink;
}

// ============================================================================
// Test 11: bool
// ============================================================================
struct TestBool {
    Field<bool, Xor<1>> f;
    bool input = false;
};

__declspec(noinline) void run_test_bool(TestBool* t) {
    t->f = t->input;
    bool out = t->f;
    std::cout << "[T11] bool input=" << (t->input ? "true" : "false")
              << " output=" << (out ? "true" : "false") << "\n";
    if (out != t->input) { std::cerr << "FAIL T11\n"; std::abort(); }
    volatile bool sink = out; (void)sink;
}

// ============================================================================
// Test 12: Extreme values (wrap-around)
// ============================================================================
struct TestExtreme {
    Field<uint32_t, Add<1>> f_u32;
    Field<int32_t, Xor<0xFFFFFFFF>> f_s32;
};

__declspec(noinline) void run_test_extreme(TestExtreme* t) {
    t->f_u32 = 0xFFFFFFFF;
    uint32_t out_u32 = t->f_u32;
    std::cout << "[T12a] u32_max output=" << out_u32 << " expected=" << 0xFFFFFFFF << "\n";
    if (out_u32 != 0xFFFFFFFFU) { std::cerr << "FAIL T12a\n"; std::abort(); }

    t->f_s32 = static_cast<int32_t>(0x80000000);
    int32_t out_s32 = t->f_s32;
    std::cout << "[T12b] s32_min output=" << out_s32 
              << " expected=" << static_cast<int32_t>(0x80000000) << "\n";
    if (out_s32 != static_cast<int32_t>(0x80000000)) { std::cerr << "FAIL T12b\n"; std::abort(); }

    volatile uint32_t sink1 = out_u32; (void)sink1;
    volatile int32_t  sink2 = out_s32; (void)sink2;
}

// ============================================================================
// Test 13: constexpr compile-time verification (C++20)
// ============================================================================
void test_constexpr() {
    constexpr Field<int, Xor<1, Add<2>>> cx = 42;
    static_assert(static_cast<int>(cx) == 42, "constexpr decrypt failed");

    constexpr Field<int, Mul<3, Xor<0x12345678>>> cy = -7;
    static_assert(static_cast<int>(cy) == -7, "constexpr decrypt with Mul failed");

    constexpr Field<uint16_t, Xor<0xABCD, Add<0x1234>>> cz = 0x5678;
    static_assert(static_cast<uint16_t>(cz) == 0x5678, "constexpr uint16_t failed");

    std::cout << "[T13] constexpr ok\n";
}

// ============================================================================
// Test 14: Float / Double (only if bit_cast is available)
// ============================================================================
#ifdef OBF_DETAIL_HAS_BIT_CAST
struct TestFloat {
    Field<float, Xor<0x12345678, Add<1>>> f;
    float input = 0.0f;
};

__declspec(noinline) void run_test_float(TestFloat* t) {
    t->f = t->input;
    float out = t->f;
    std::cout << "[T14a] float input=" << t->input << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T14a\n"; std::abort(); }
    volatile float sink = out; (void)sink;
}

struct TestDouble {
    Field<double, Xor<0x123456789ABCDEF0ULL, Mul<3>>> f;
    double input = 0.0;
};

__declspec(noinline) void run_test_double(TestDouble* t) {
    t->f = t->input;
    double out = t->f;
    std::cout << "[T14b] double input=" << t->input << " output=" << out << "\n";
    if (out != t->input) { std::cerr << "FAIL T14b\n"; std::abort(); }
    volatile double sink = out; (void)sink;
}
#endif

// ============================================================================
// Main: dispatch all tests through noinline functions
// ============================================================================
int main() {
    std::ios::sync_with_stdio(false);

    int seed = g_seed;

    // T1
    TestIntBasic t1; t1.input = seed;
    run_test_int_basic(&t1);

    // T2
    TestI8 t2a; t2a.input = static_cast<int8_t>(seed);
    run_test_i8(&t2a);
    TestI8 t2b; t2b.input = -5;
    run_test_i8(&t2b);

    // T3
    TestI16 t3; t3.input = static_cast<int16_t>(seed);
    run_test_i16(&t3);

    // T4
    TestI64 t4; t4.input = static_cast<int64_t>(seed) * 987654321LL;
    run_test_i64(&t4);

    // T5
    TestU32 t5; t5.input = static_cast<uint32_t>(seed) * 0xABCDEF01U;
    run_test_u32(&t5);

    // T6
    TestU64 t6; t6.input = 0xFEDCBA9876543210ULL + static_cast<uint64_t>(seed);
    run_test_u64(&t6);

    // T7
    TestCompound t7; t7.base = seed;
    run_test_compound(&t7);

    // T8
    TestIncDec t8; t8.base = seed;
    run_test_incdec(&t8);

    // T9
    int ptr_val = seed;
    TestPtr t9; t9.input = &ptr_val; t9.expected_deref = seed;
    run_test_ptr(&t9);

    // T10
    TestMulEven t10; t10.input = seed;
    run_test_mul_even(&t10);

    // T11
    TestBool t11; t11.input = (seed & 1) != 0;
    run_test_bool(&t11);

    // T12
    TestExtreme t12;
    run_test_extreme(&t12);

    // T13
    test_constexpr();

    // T14
#ifdef OBF_DETAIL_HAS_BIT_CAST
    TestFloat t14; t14.input = static_cast<float>(seed) / 100.0f;
    run_test_float(&t14);

    TestDouble t15; t15.input = static_cast<double>(seed) / 1000.0;
    run_test_double(&t15);
#endif

    std::cout << "All tests passed!" << std::endl;
    return 0;
}
