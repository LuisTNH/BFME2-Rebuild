// The Apt online sign-in panel. The shell allocates 0xE0 bytes and
// the native constructor builds the shared screen base and account preferences.
#pragma once

#include "Common/GameSpyLoginPreferences.h"
#include "GameClient/AptOnlineScreen.h"

#include "GameClient/AptOnline.h"

class AptOnline::Login : public AptOnlineScreen
{
public:
	void OfficialSite(const char *);
	void GameSpy(const char *);
	void ServiceTerms(const char *);
	void CancelLogin(const char *);
	void AcceptLocale(const char *);
};

// The panel itself; the ledger files its Apt callbacks under AptOnline::Login.
class AptOnlineLogin : public AptOnline::Login
{
public:
	explicit AptOnlineLogin(AptOnline *screen);
	virtual ~AptOnlineLogin();

	virtual void InitGadgets() {}
	virtual void Update();
	virtual int rva005A6582(int window, int message, unsigned char key, int flags);
	virtual int GameWindowSystem(GameWindow *window, unsigned int message, unsigned int data1, unsigned int data2);
	virtual void slot6();
	virtual bool slot7() { return false; }

	void InitGadgets(const char *name, void *data, GameWindow *window);
	void CheckLogin();
	void OnAccountDeleted(bool success);
	void StartRequest(bool deleteNickname);
	void DeleteNickname();
	void rva0056FEA8();
	void rva00572632(const char *);
	void rva00572768(const char *);
	UnicodeString rva0056EB15();	// 0x0056EB15: the e-mail address
	bool rva0056F495(const UnicodeString &nickname);	// 0x0056F495: sets the nickname box unless it has that text
	void rva005709D1(AsciiString &email, AsciiString &nickname);	// 0x005709D1

private:
	friend class AptOnline::Login;	// AcceptLocale reads the country list and stores the locale

	UnicodeString GetNickname();
	bool SetEmail(const UnicodeString &email);
	UnicodeString GetPassword();
	bool SetPassword(const UnicodeString &password, bool remember);
	bool IsRegistered();
	bool UpdateButtons();
	void *getScreenLevel() const { return m_screen->m_callbackOwner; }
	void rva0056DCBF(bool);
	void RestoreLastLogin();

	GameSpyLoginPreferences m_preferences;
	GameWindow *m_emailCombo;
	GameWindow *m_nicknameCombo;
	GameWindow *m_passwordEntry;
	GameWindow *m_rememberInfo;
	unsigned int m_unk0xB4;
	GameWindow *m_countryList;
	int m_state;
	unsigned int m_boundGadgets;
	bool m_unk0xC4;
	bool m_unk0xC5;
	int m_unk0xC8;
	bool m_unk0xCC;
	bool m_unk0xCD;
	bool m_unk0xCE;
	bool m_unk0xCF;
	bool m_unk0xD0[2];
	bool m_unk0xD2;
	unsigned int m_unk0xD4;
	AsciiString m_unk0xD8;
	bool m_unk0xDC;
};

typedef char AptOnlineLoginSizeCheck[sizeof(AptOnlineLogin) == 0xE0 ? 1 : -1];
