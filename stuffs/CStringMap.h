#pragma once

struct CSimplePair {
	CString key;
	CString val;
};

typedef CSimpleArrayEx<CSimplePair, CSimplePair&> pairvec;

class CStringMap
{
private:
	pairvec m_data;

	int index(CString key);
public:
	void add(CString key, CString val);
	CString get(CString key);
	void remove(CString key);
	int size();
	void clear();
	strvec keys();
};

