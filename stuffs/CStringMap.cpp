#include "stdafx.h"
#include "CStringMap.h"

int CStringMap::index(CString key)
{
	for (int i(0); i < m_data.GetSize(); i++) {
		auto pair = m_data[i];
		if (pair.key == key) {
			return i;
		}
	}

	return -1;
}

void CStringMap::add(CString key, CString val)
{
	remove(key);

	auto pair = CSimplePair();
	pair.key = key;
	pair.val = val;
	m_data.Add(pair);
}

CString CStringMap::get(CString key)
{
	auto i = index(key);
	if (i != -1) {
		return m_data[i].val;
	}
	return "";
}

void CStringMap::remove(CString key)
{
	auto i = index(key);
	if (i != -1) {
		m_data.RemoveAt(i);
	}
}

int CStringMap::size()
{
	return m_data.GetSize();
}

void CStringMap::clear()
{
	m_data.RemoveAll();
}

strvec CStringMap::keys()
{
	strvec keys;

	for (int i(0); i < m_data.GetSize(); i++) {
		auto pair = m_data[i];
		keys.Add(pair.key);
	}

	return keys;
}
