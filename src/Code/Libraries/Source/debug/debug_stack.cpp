// cl: /O2 /Oy- /G6
// Portions derived from Command & Conquer Generals and Command & Conquer Generals Zero Hour, (c) Electronic Arts Inc., GPL-3.0-or-later; see LICENSE and NOTICE.
// platformsdk
// The module handle is a plain pointer (GetDbghelpHandle returns it as void *).
#define NO_STRICT
#include <windows.h>
#include <dbghelp.h>
#include <string.h>
#include "debug/Debug.h"
#include "debug/DebugStackwalk.h"
// Tier A; object=O0003B9E0 evidence=W flags=align=A
// Extent is a hypothesis; only Object VERIFIED establishes recovery.
// Edges: left=unknown-rows right=unknown-rows
// The stack walker: dbghelp.dll is loaded and its entry points resolved once by
// InitDbghelp (0x0003B850); everything here goes through those.
// The two leaves at 0x0003BC60/0x0003BC70 forward into the Debug manager's
// pointer getters (+0xA0, +0xA4).

// Zero Hour's debug_stack.inl: the dbghelp.dll entry points, in the order of retail's name table (0x009B35A8).
#define DBGHELP_FUNCTIONS \
	DBGHELP(SymInitialize, BOOL, (HANDLE hProcess, PCSTR UserSearchPath, BOOL fInvadeProcess)) \
	DBGHELP(SymGetOptions, DWORD, (void)) \
	DBGHELP(SymSetOptions, DWORD, (DWORD SymOptions)) \
	DBGHELP(StackWalk, BOOL, (DWORD MachineType, HANDLE hProcess, HANDLE hThread, LPSTACKFRAME StackFrame, \
		LPVOID ContextRecord, PREAD_PROCESS_MEMORY_ROUTINE ReadMemoryRoutine, \
		PFUNCTION_TABLE_ACCESS_ROUTINE FunctionTableAccessRoutine, PGET_MODULE_BASE_ROUTINE GetModuleBaseRoutine, \
		PTRANSLATE_ADDRESS_ROUTINE TranslateAddress)) \
	DBGHELP(SymFunctionTableAccess, LPVOID, (HANDLE hProcess, DWORD AddrBase)) \
	DBGHELP(SymGetModuleBase, DWORD, (HANDLE hProcess, DWORD dwAddr)) \
	DBGHELP(SymGetSymFromAddr, BOOL, (HANDLE hProcess, DWORD Address, LPDWORD Displacement, PIMAGEHLP_SYMBOL Symbol)) \
	DBGHELP(SymGetLineFromAddr, BOOL, (HANDLE hProcess, DWORD dwAddr, PDWORD pdwDisplacement, PIMAGEHLP_LINE Line)) \
	DBGHELP(SymCleanup, BOOL, (HANDLE hProcess))

#define DBGHELP(name, ret, par) typedef ret (WINAPI *name##Type) par;
DBGHELP_FUNCTIONS
#undef DBGHELP

// .bss 0x009E08A8, 0x009E08AC and 0x009E08B0 in retail
bool g_oldDbghelp;
HMODULE g_dbghelp;

#define DBGHELP(name, ret, par) name##Type _##name;
static union
{
	struct
	{
		DBGHELP_FUNCTIONS
	};
	unsigned funcPtr[1];
} gDbg;
#undef DBGHELP

#define DBGHELP(name, ret, par) #name,
static const char *DebughelpFunctionNames[] =
{
	DBGHELP_FUNCTIONS
	NULL
};
#undef DBGHELP

// FUNCTION: BFME2 0x0003B850 size=329 name=?InitDbghelp@@YAXXZ evidence=N:ledger tier=B hypothesis:mm1-neighbour-callers+libfile
void InitDbghelp(void)
{
	if (g_dbghelp)
		return;

	// firstly check for dbghelp.dll in the EXE directory
	char dbgHelpPath[256];
	if (GetModuleFileName(NULL, dbgHelpPath, sizeof(dbgHelpPath)))
	{
		char *slash = strrchr(dbgHelpPath, '\\');
		if (slash)
		{
			strcpy(slash + 1, "DBGHELP.DLL");
			g_dbghelp = LoadLibrary(dbgHelpPath);
		}
	}
	if (!g_dbghelp)
		// load any version we can
		g_dbghelp = LoadLibrary("DBGHELP.DLL");

	if (!g_dbghelp)
		return;

	unsigned *funcptr = gDbg.funcPtr;
	unsigned k;
	for (k = 0; DebughelpFunctionNames[k]; ++k, ++funcptr)
	{
		*funcptr = (unsigned)GetProcAddress(g_dbghelp, DebughelpFunctionNames[k]);
		if (!*funcptr)
			break;
	}
	if (DebughelpFunctionNames[k])
	{
		// not all functions found -> clear them all
		while (funcptr != gDbg.funcPtr)
			*--funcptr = NULL;
	}
	else
	{
		gDbg._SymSetOptions(gDbg._SymGetOptions() | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
		gDbg._SymInitialize((HANDLE)GetCurrentProcessId(), NULL, TRUE);

		// older versions of dbghelp.dll do not export this one
		if (!GetProcAddress(g_dbghelp, "SymEnumSymbolsForAddr"))
			g_oldDbghelp = true;
	}
}

// FUNCTION: BFME2 0x0003B9A0 size=32 name=??4Signature@DebugStackwalk@@QAEAAV01@ABV01@@Z evidence=N:ledger tier=B hypothesis:mm1-neighbour-class
DebugStackwalk::Signature &DebugStackwalk::Signature::operator=(const Signature &src)
{
	if (&src != this)
	{
		m_numAddr = src.m_numAddr;
		memcpy(m_addr, src.m_addr, m_numAddr * sizeof(*m_addr));
	}
	return *this;
}

// FUNCTION: BFME2 0x0003B9C0 size=31 name=?GetAddress@Signature@DebugStackwalk@@QBEIH@Z evidence=N:ledger tier=B hypothesis:mm1-neighbour-class
unsigned DebugStackwalk::Signature::GetAddress(int n) const
{
	if (n < 0 || n >= MAX_ADDR)
		return 0;
	return m_addr[n];
}

// FUNCTION: BFME2 0x0003B9E0 size=635 name=?GetSymbol@Signature@DebugStackwalk@@SAXIPADI@Z evidence=N:ledger
void DebugStackwalk::Signature::GetSymbol(unsigned addr, char *buf, unsigned bufSize)
{
	if (!buf)
		return;
	if (bufSize < 64 || bufSize >= 0x80000000)
		return;

	InitDbghelp();

	char *bufEnd = buf + bufSize;
	*buf = 0;
	buf += wsprintf(buf, "%08x", addr);

	// determine module
	unsigned modBase = gDbg._SymGetModuleBase((HANDLE)GetCurrentProcessId(), addr);
	if (!modBase)
	{
		strcpy(buf, " (unknown module)");
		return;
	}

	// illegal code ptr?
	if (IsBadReadPtr((void *)addr, 4) || IsBadCodePtr((FARPROC)addr))
	{
		strcpy(buf, " (invalid code addr)");
		return;
	}

	char symbolBuffer[512];
	GetModuleFileName((HMODULE)modBase, symbolBuffer, sizeof(symbolBuffer));

	char *p = strrchr(symbolBuffer, '\\'); // use filename only, strip off path
	p = p ? p + 1 : symbolBuffer;
	*buf++ = ' ';
	strcpy(buf, p);
	buf += strlen(buf);
	if (bufEnd - buf < 32)
		return;
	buf += wsprintf(buf, "+0x%x", addr - modBase);

	// determine symbol
	PIMAGEHLP_SYMBOL symPtr = (PIMAGEHLP_SYMBOL)symbolBuffer;
	memset(symPtr, 0, sizeof(symbolBuffer));
	symPtr->SizeOfStruct = sizeof(IMAGEHLP_SYMBOL);
	symPtr->MaxNameLength = sizeof(symbolBuffer) - sizeof(IMAGEHLP_SYMBOL);
	DWORD displacement;
	if (!gDbg._SymGetSymFromAddr((HANDLE)GetCurrentProcessId(), addr, &displacement, symPtr))
		return;
	if (bufEnd - buf < (int)strlen(symPtr->Name) + 16)
		return;
	buf += wsprintf(buf, ", %s+0x%x", symPtr->Name, displacement);

	// and line number
	IMAGEHLP_LINE line;
	memset(&line, 0, sizeof(line));
	line.SizeOfStruct = sizeof(line);
	if (!gDbg._SymGetLineFromAddr((HANDLE)GetCurrentProcessId(), addr, &displacement, &line))
		return;

	p = strrchr(line.FileName, '\\'); // use filename only, strip off path
	p = p ? p + 1 : line.FileName;
	if (bufEnd - buf < (int)strlen(p) + 16)
		return;
	buf += wsprintf(buf, ", %s:%i+0x%x", p, line.LineNumber, displacement);
}

// FUNCTION: BFME2 0x0003BC60 size=14 name=?rva0003BC60@@YAPAXXZ evidence=?:placeholder

extern Debug *theDebug;

void *rva0003BC60()
{
	return const_cast<char *>(theDebug->GetVersion());
}

// FUNCTION: BFME2 0x0003BC70 size=14 name=?rva0003BC70@@YAPAXXZ evidence=?:placeholder

void *rva0003BC70()
{
	return const_cast<char *>(theDebug->GetInternalVersion());
}

// FUNCTION: BFME2 0x0003BC80 size=736 name=?GetSymbol@Signature@DebugStackwalk@@SAXIPADIPAI0I10I11_N@Z evidence=N:ledger
void DebugStackwalk::Signature::GetSymbol(unsigned addr,
					  char *bufMod, unsigned sizeMod, unsigned *relMod,
					  char *bufSym, unsigned sizeSym, unsigned *relSym,
					  char *bufFile, unsigned sizeFile, unsigned *linePtr, unsigned *relLine,
					  bool fullPath)
{
	InitDbghelp();

	if (bufMod) *bufMod = 0;
	if (relMod) *relMod = 0;
	if (bufSym) *bufSym = 0;
	if (relSym) *relSym = 0;
	if (bufFile) *bufFile = 0;
	if (linePtr) *linePtr = 0;
	if (relLine) *relLine = 0;

	if (bufMod && sizeMod < 16)
		return;
	if (bufSym && sizeSym < 16)
		return;
	if (bufFile && sizeFile < 16)
		return;

	// determine module
	unsigned modBase = gDbg._SymGetModuleBase((HANDLE)GetCurrentProcessId(), addr);
	if (!modBase)
	{
		if (bufMod)
			strcpy(bufMod, "(unknown mod)");
		if (bufSym)
			strcpy(bufSym, "(unknown)");
		return;
	}

	// illegal code ptr?
	if (IsBadReadPtr((void *)addr, 4) || IsBadCodePtr((FARPROC)addr))
	{
		if (bufMod)
			strcpy(bufMod, "(inv code addr)");
		if (bufSym)
			strcpy(bufSym, "(unknown)");
		return;
	}

	char symbolBuffer[512];
	if (bufMod)
	{
		GetModuleFileName((HMODULE)modBase, symbolBuffer, sizeof(symbolBuffer));

		char *p = strrchr(symbolBuffer, '\\'); // use filename only, strip off path
		p = p ? p + 1 : symbolBuffer;
		strncpy(bufMod, p, sizeMod);
		bufMod[sizeMod - 1] = 0;
	}
	if (relMod)
		*relMod = addr - modBase;

	// determine symbol
	if (bufSym)
	{
		PIMAGEHLP_SYMBOL symPtr = (PIMAGEHLP_SYMBOL)symbolBuffer;
		memset(symPtr, 0, sizeof(symbolBuffer));
		symPtr->SizeOfStruct = sizeof(IMAGEHLP_SYMBOL);
		symPtr->MaxNameLength = sizeof(symbolBuffer) - sizeof(IMAGEHLP_SYMBOL);
		DWORD displacement;
		if (gDbg._SymGetSymFromAddr((HANDLE)GetCurrentProcessId(), addr, &displacement, symPtr))
		{
			strncpy(bufSym, symPtr->Name, sizeSym);
			bufSym[sizeSym - 1] = 0;
			if (relSym)
				*relSym = displacement;
		}
		else
			strcpy(bufSym, "(unknown)");
	}

	// and line number
	if (bufFile)
	{
		IMAGEHLP_LINE line;
		memset(&line, 0, sizeof(line));
		line.SizeOfStruct = sizeof(line);
		DWORD displacement;
		if (!gDbg._SymGetLineFromAddr((HANDLE)GetCurrentProcessId(), addr, &displacement, &line))
			strcpy(bufFile, "(unknown)");
		else
		{
			char *p = strrchr(line.FileName, '\\'); // use filename only, unless the caller wants the path
			p = p && !fullPath ? p + 1 : line.FileName;
			strncpy(bufFile, p, sizeFile);
			bufFile[sizeFile - 1] = 0;
			if (linePtr)
				*linePtr = line.LineNumber;
			if (relLine)
				*relLine = displacement;
		}
	}
}

// FUNCTION: BFME2 0x0003BF60 size=369 name=??6@YAAAVDebug@@AAV0@ABVSignature@DebugStackwalk@@@Z evidence=N:ledger
Debug &operator<<(Debug &dbg, const DebugStackwalk::Signature &sig)
{
	dbg << sig.Size() << " addresses:\n";

	for (unsigned k = 0; k < sig.Size(); k++)
	{
		char bufMod[128], bufSym[256], bufFile[256];
		unsigned relMod, relSym, line, relLine;
		DebugStackwalk::Signature::GetSymbol(sig.GetAddress(k),
						     bufMod, sizeof(bufMod), &relMod,
						     bufSym, sizeof(bufSym), &relSym,
						     bufFile, sizeof(bufFile), &line, &relLine,
						     true);
		dbg << bufFile << "(" << line << "):";
		if (relLine)
			dbg << "+" << relLine;
		dbg << " " << bufMod;
		if (relMod)
			dbg << "+" << relMod;
		dbg << " " << bufSym;
		if (relSym)
			dbg << "+" << relSym;
		dbg << "\n";
	}

	return dbg;
}

// FUNCTION: BFME2 0x0003C0E0 size=12 name=??0DebugStackwalk@@AAE@XZ evidence=N:ledger

DebugStackwalk::DebugStackwalk(void)
{
	InitDbghelp();
}

// FUNCTION: BFME2 0x0003C0F0 size=6 name=?GetDbghelpHandle@DebugStackwalk@@SAPAXXZ evidence=N:ledger

void *DebugStackwalk::GetDbghelpHandle(void)
{
	return g_dbghelp;
}

// FUNCTION: BFME2 0x0003C100 size=6 name=?IsOldDbghelp@DebugStackwalk@@SA_NXZ evidence=N:ledger


bool DebugStackwalk::IsOldDbghelp(void)
{
	return g_oldDbghelp;
}

// FUNCTION: BFME2 0x0003C110 size=1054 name=?StackWalk@DebugStackwalk@@SAHAAVSignature@1@PAU_CONTEXT@@_N@Z evidence=N:ledger
