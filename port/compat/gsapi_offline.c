/* Functional port lane: offline voice-recognition provider (the gsapi speech library the game
 * links is not available). Not provider code; nothing here is evidence for the matching lane.
 *
 * The callers are src/Apps/FTS/game/reco_ver2.cpp (SOCOM 2's; reco.cpp in SOCOM 1). The stand-ins
 * answer as a library whose engine cannot start, through the game's own failure paths:
 *   - recoInit2 (CHUD::Init) returns 0 at once: without the language file, which SOCOM 1's disc has
 *     under another path, or when gsapi_Init fails (-1);
 *   - every other call answers -1 (an error printed by its caller, nothing set) or, for
 *     gsapi_GetResultString, an empty result (its callers reach it only with results, which an
 *     engine that never started does not have);
 *   - gsapi_ExecServer answers 0: there is no server. */
#include <gsapi.h>

int gsapi_Init(void *resultCallback, int flags) { (void)resultCallback; (void)flags; return -1; }
int gsapi_Close(void) { return -1; }

int gsapi_ExecServer(void *ctx)
{
    (void)ctx;
    return 0;
}

int gsapi_GetResultString(void *engine, unsigned int id, char **text)
{
    (void)engine; (void)id;
    if (text) *text = 0;
    return -1;
}

const char *gsapi_ErrorGetString(int error)
{
    (void)error;
    return "gsapi: voice recognition is offline in the port";
}

int gsapi_EngineEnableWords(void *engine, struct GSAPI_WORD_LIST words) { (void)engine; (void)words; return -1; }
int gsapi_EngineDisableAllWords(void *engine) { (void)engine; return -1; }
int gsapi_EngineStop(void *engine) { (void)engine; return -1; }
int gsapi_EngineStart(void *engine) { (void)engine; return -1; }
int gsapi_EngineClose(void *engine) { (void)engine; return -1; }
int gsapi_EngineSetParam(void *engine, int param, int value) { (void)engine; (void)param; (void)value; return -1; }
int gsapi_EngineSetImmediateContext(void *engine, void *context, void *grammar, void *words)
{
    (void)engine; (void)context; (void)grammar; (void)words;
    return -1;
}
int gsapi_LanguageLoadBuffer(void *data, int flags) { (void)data; (void)flags; return -1; }
int gsapi_LanguageUnLoad(void) { return -1; }
int gsapi_EngineOpen(int flags, void **engine) { (void)flags; if (engine) *engine = 0; return -1; }
int gsapi_ContextUnLoad(void *context) { (void)context; return -1; }
int gsapi_ContextDeActivate(void *engine) { (void)engine; return -1; }
int gsapi_NotifySetCallback(void *callback) { (void)callback; return -1; }
int gsapi_EngineSetMode(void *engine, int mode) { (void)engine; (void)mode; return -1; }
