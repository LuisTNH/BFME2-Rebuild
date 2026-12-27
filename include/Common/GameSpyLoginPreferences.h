// The GameSpy login profile. Native construction delegates to UserPreferences
// and adds the four account maps, followed by loading GameSpyLogin.ini.
#pragma once

#include <stdio.h>
#include <list>
#include "Common/UserPreferences.h"

class GameSpyLoginPreferences : public UserPreferences
{
public:
	GameSpyLoginPreferences();
	virtual ~GameSpyLoginPreferences();
	virtual bool write();
	virtual bool load(AsciiString filename);

	AsciiString getPasswordForEmail(AsciiString email);
	AsciiString getDateForEmail(AsciiString email, AsciiString &month, AsciiString &date, AsciiString &year);	// 0x005CA58E
	void addLogin(AsciiString email, AsciiString nick, AsciiString password, AsciiString date);	// 0x005CACDE
	AsciiString rva005C9FC4();	// 0x005C9FC4: the last e-mail address, or the registry's MemberName
	_STL::list<AsciiString> rva005CA07D();	// 0x005CA07D: every e-mail address with a nickname list
	void setLastEmail(const AsciiString &email);
	void deleteEmail(AsciiString email);
	void deleteNick(const AsciiString &email, const AsciiString &nickname);
	bool addClan(const AsciiString &email, const AsciiString &clan);
	void deleteClan(const AsciiString &email, const AsciiString &clan);
	const _STL::list<AsciiString> &rva005CA211(const AsciiString &email);

	typedef _STL::map<AsciiString, _STL::list<AsciiString> > AccountListMap;
	void ReadEmailList_Rva005CAEA3(AccountListMap &accounts, const char *prefix, PreferenceMap::iterator &entry);	// 0x005CAEA3
	const _STL::list<AsciiString> &rva005CA1A0(const AsciiString &email, AccountListMap &accounts);	// 0x005CA1A0
	const _STL::list<AsciiString> &rva005CA201(const AsciiString &email);	// 0x005CA201: the nicknames

private:
	void writeAccountList(AccountListMap &accounts, const char *prefix, FILE *fp);

	PreferenceMap m_passwordsByEmail;  // +0x14
	PreferenceMap m_unk0x20;
	AccountListMap m_nicknamesByEmail;  // +0x2C
	AccountListMap m_clansByEmail;      // +0x38
};

typedef char GameSpyLoginPreferencesSizeCheck[sizeof(GameSpyLoginPreferences) == 0x44 ? 1 : -1];
