#pragma once

#include <functional>
#include <list>

using namespace std;

class MainLoop
{
	list<function<void()>> m_callbacks;
	
public:
	void call(function<void()> f) { m_callbacks.push_back(f); }
	
	void start() { while ( !m_callbacks.empty() ) { m_callbacks.front()(); m_callbacks.pop_front(); } }
	
};
