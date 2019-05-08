#pragma once

#include <vector>

template<typename T>
class View
{
public:
	typedef typename T::value_type value_type;
	
	typedef typename T::size_type size_type;
	
	typedef typename T::difference_type difference_type;
	
	typedef value_type& reference;
	
	typedef const value_type& const_reference;
	
	typedef typename T::iterator iterator;
	
	typedef typename T::const_iterator const_iterator;
	
	typedef typename T::reverse_iterator reverse_iterator;
	
	typedef typename T::const_reverse_iterator const_reverse_iterator;
	
	typename T::iterator begin();
	
public:
	iterator end();
	
	const_iterator begin() const;
	
	const_iterator end() const;
	
	const_iterator cbegin() const;
	
	const_iterator cend() const;
	
	reference at( size_type pos );
	
	const_reference at( size_type pos ) const;
	
	reference operator[]( size_type pos );
	
	const_reference operator[]( size_type pos ) const;
	
	reference front();
	
	const_reference front() const;
	
	reference back();
	
	const_reference back() const;
	
};
