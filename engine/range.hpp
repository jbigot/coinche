#pragma once

template <class T = int>
class Range
{
  public:
	class Iterator
	{
		T m_value;

	  public:
		constexpr Iterator(T value): m_value(value)
		{}

		constexpr bool operator!=(const Iterator& o)
		{
			return m_value != o.m_value;
		}

		constexpr Iterator& operator++()
		{
			++m_value;
			return *this;
		}

		constexpr const T& operator*()
		{
			return m_value;
		}
	};

  private:
	T m_begin;

	T m_end;

  public:
	constexpr Range(T begin, T end): m_begin(begin), m_end(end)
	{}

	constexpr Iterator begin() const
	{
		return m_begin;
	}

	constexpr Iterator end() const
	{
		return m_end;
	}
};

namespace view {

template <class T = int>
inline constexpr Range<T> iota(T begin, T end)
{
	return Range(begin, end);
}

} // namespace view
