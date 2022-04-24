#pragma once

#ifdef __cpp_lib_ranges_iota

#include <numerics>

namespace view {

using iota = std::views::iota;

}

namespace views {

using iota = std::views::iota;

}

#else // __cpp_lib_ranges_iota

template <class T = int>
class Range
{
public:
	class Iterator
	{
		T m_value;

	public:
		constexpr Iterator(T value): m_value(value) {}

		constexpr bool operator!=(const Iterator& o) { return m_value != o.m_value; }

		constexpr Iterator& operator++()
		{
			++m_value;
			return *this;
		}

		constexpr const T& operator*() { return m_value; }
	};

private:
	T m_begin;

	T m_end;

public:
	constexpr Range(T begin, T end): m_begin(begin), m_end(end) {}

	constexpr Iterator begin() const { return m_begin; }

	constexpr Iterator end() const { return m_end; }
};

namespace views {

template <class T = int>
inline constexpr Range<T> iota(T begin, T end)
{
	return Range(begin, end);
}

} // namespace views

namespace view {

using namespace ::views;

} // namespace views

#endif
