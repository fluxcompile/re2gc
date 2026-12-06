#include <dolphin.h>
#include <dolphin/os.h>
#include <macros.h>

#ifndef ROUND
#define ROUND(n, a) (((u32)(n) + (a) - 1) & ~((a) - 1))
#endif

static void* __OSArenaHi;
static void* __OSArenaLo = (void*)-1;

void* OSGetArenaHi()
{
	ASSERTMSGLINE(0x37, (u32)__OSArenaLo != -1,
	              "OSGetArenaHi(): OSInit() must be called in advance.");
	ASSERTMSGLINE(0x39, (u32)__OSArenaLo <= (u32)__OSArenaHi,
	              "OSGetArenaHi(): invalid arena (hi < lo).");
	return __OSArenaHi;
}

void* OSGetArenaLo()
{
	ASSERTMSGLINE(0x49, (u32)__OSArenaLo != -1,
	              "OSGetArenaLo(): OSInit() must be called in advance.");
	ASSERTMSGLINE(0x4B, (u32)__OSArenaLo <= (u32)__OSArenaHi,
	              "OSGetArenaLo(): invalid arena (hi < lo).");
	return __OSArenaLo;
}

void OSSetArenaHi(void* newHi) { __OSArenaHi = newHi; }

void OSSetArenaLo(void* newLo) { __OSArenaLo = newLo; }

void* OSAllocFromArenaLo(u32 size, u32 align)
{
	void* ptr;
	u8* arenaLo;

	ptr     = OSGetArenaLo();
	arenaLo = ptr = (void*)ROUND(ptr, align);
	arenaLo += size;
	arenaLo = (u8*)ROUND(arenaLo, align);
	OSSetArenaLo(arenaLo);
	return ptr;
}
