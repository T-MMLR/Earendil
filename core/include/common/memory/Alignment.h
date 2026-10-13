#pragma once

#ifndef EARENDIL_CORE_COMMON_MEMORY_ALIGNMENT_H
#define EARENDIL_CORE_COMMON_MEMORY_ALIGNMENT_H

#include <common/Asserts.h> // ASSERT_RUNTIME

#include <cstddef> // std::size_t
#include <cstdint> // std::uintptr_t
#include <concepts> // std::integral
#include <bit> // std::has_single_bit
#include <type_traits> // std::make_unsigned_t, std::type_identity_t, std::is_void_v
#include <memory> // std::align

#include <limits> // std::numeric_limits
#include <bit> // std::bit_cast

namespace Earendil
{
    /**
     * @brief Aligns a pointer as integer (std::uintptr_t) or a memory size (parameter type T) to a specified power of two alignment.
     * This is faster than the more generic AlignUp_Integral_Arbitrary because it exploits the constraint that the alignment is power of two.
     * 
     * std::type_identity is needed here for the second parameter to make it not participate in context deduction.
     * Since the function takes two parameters, this forces/fixes the second one to be the same, and to be based on the first parameter's deduction.
     * @tparam T 
     * @param SizeOrPtr A size (integer) or a pointer as an integer (std::uintptr_t).
     * @param Alignment A power of two integer alignment, in bytes.
     * @return 
     */
    template<std::integral T>
	[[nodiscard]] constexpr std::size_t AlignUp_Integral_PowerOfTwo(T SizeOrPtr, std::type_identity_t<T> AlignmentPowerOfTwo) noexcept
	{
        ASSERT_RUNTIME(AlignmentPowerOfTwo > 0);
        ASSERT_RUNTIME(SizeOrPtr > 0);
        // Power of two
        ASSERT_RUNTIME(std::has_single_bit(static_cast<std::make_unsigned_t<T>>(AlignmentPowerOfTwo)));
        
        // The input value (SizeOrPtr) can be a data size (obtained with sizeof(...)), that must be turned into a multiple of AlignmentPowerOfTwo.
        // Or a pointer, passed as an integer (ex : uintptr_t)

        // Casting to unsigned integers guarantees safe bitwise arithmetic and non-UB on signed overflow
        using UnsignedT = std::make_unsigned_t<T>;
        const UnsignedT size{ static_cast<UnsignedT>(SizeOrPtr) };
        const UnsignedT align{ static_cast<UnsignedT>(AlignmentPowerOfTwo) };
        

        // This is a trick that only works if AlignmentPowerOfTwo is a power of two and > 0
        return static_cast<T>((size + align - 1) & ~(align - 1));
	}

    template<std::integral T>
    [[nodiscard]] constexpr T AlignUp_Integral_Arbitrary(T SizeOrPtr, std::type_identity_t<T> Alignment) noexcept
    {
        ASSERT_RUNTIME(Alignment > 0);
        ASSERT_RUNTIME(SizeOrPtr > 0);

        // Casting to unsigned integers guarantees safe bitwise arithmetic and non-UB on signed overflow
        using UnsignedT = std::make_unsigned_t<T>;
        const UnsignedT size{ static_cast<UnsignedT>(SizeOrPtr) };
        const UnsignedT align{ static_cast<UnsignedT>(Alignment) };

        UnsignedT remainder{ size % align };
        if (remainder == 0)
        {
            // Already aligned
            return SizeOrPtr;
        }

        // Bump up to next multiple of Alignment
        return static_cast<T>(size + (align - remainder));
    }

    template<std::integral T>
    [[nodiscard]] constexpr std::size_t AlignUp_Integral(T SizeOrPtr, std::type_identity_t<T> Alignment) noexcept
    {
        // If only one bit is set, then the Alignment is power of two
        if (std::has_single_bit(static_cast<std::make_unsigned_t<T>>(Alignment)))
        {
            return AlignUp_Integral_PowerOfTwo(SizeOrPtr, Alignment);
        }
        else
        {
            return AlignUp_Integral_Arbitrary(SizeOrPtr, Alignment);
        }
    }

    template<typename T>
    [[nodiscard]] constexpr T* AlignUp_Pointer(T *UnalignedPtr, std::size_t Alignment) noexcept
    {
        ASSERT_RUNTIME(Alignment > 0);
        // Power of two, needed by std::align (source cppreference : "The behavior is undefined if alignment is not a power of two.")
        ASSERT_RUNTIME(std::has_single_bit(Alignment));

        // We don't use C++23 std::start_lifetime_as because we run placement new afterwards (usually)

        // Source : Source : https://en.cppreference.com/cpp/memory/align

        // Current, unaligned pointer
        // This will be modified if std::align succeeds, and should advance it to make it point to the aligned memory address where the data can safely be written
        void *raw_ptr{ static_cast<void*>(UnalignedPtr) };

        // std::align takes in the currently available/remaining space. We pass a maximum space to align up without checks failing
        std::size_t MAX_SPACE{ std::numeric_limits<std::size_t>::max() };

        // If it succeeds, the return value should be the exact same as the modified raw_ptr : the aligned memory address
        // If it fails, it returns nullptr
        return static_cast<T*>(std::align(Alignment, std::is_void_v<T> ? 1 : sizeof(T), /* ref out */ raw_ptr, MAX_SPACE));
    }

    constexpr bool IsAligned(const void *Pointer, const std::size_t Alignment)
    {
        ASSERT_RUNTIME(Alignment > 0);

        std::uintptr_t ptr{ std::bit_cast<std::uintptr_t>(Pointer) };

        // If Alignment is power of two, use fast path
        if (std::has_single_bit(Alignment))
        {
            return (ptr & (Alignment - 1)) == 0;
        }
        // Slow path : modulo operator is slower

        // C++26 introduces std::is_sufficiently_aligned, but the alignment is a Non Type Template Parameter
        return ptr % Alignment == 0;
    }
}

#endif // EARENDIL_CORE_COMMON_MEMORY_ALIGNMENT_H