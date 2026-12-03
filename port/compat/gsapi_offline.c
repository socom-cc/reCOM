/* Functional port lane: offline voice-recognition provider (the gsapi speech library the game
 * links is not available). Not provider code; nothing here is evidence for the matching lane.
 *
 * The callers are src/Apps/FTS/game/reco.cpp. In the release recoInit sets recoShouldInit
 * whenever there is a headset (always), so the OrdersMenu constructor's recoInit2 runs the
 * set-up: recoInited = 1 first, then gsapi_Init. The stand-ins answer as a library whose engine
 * cannot start, through the release's own failure paths:
 *   - gsapi_Init fails (-1): recoInit2 prints the error and returns -1 (0x35349c (release));
 *     recoInited stays 1, no language, engine or context is set up, recoNumWords stay 0;
 *   - gsapi_EngineStart fails (-1): recoStartRecognizing sets recoRecognizing anyway (the
 *     release does the same with any failing start), so the orders menu "listens" until
 *     recoStopRecognizing (the menu's close) clears it; no result callback ever comes;
 *   - every other call answers -1 (an error printed by its caller, nothing set) or, for
 *     gsapi_GetResultString, an empty result (its callers reach it only with word counts or
 *     results, which an engine that never started does not have);
 *   - gsapi_ExecServer (recoTick, each frame once recoInited) answers 0: there is no server. */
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
int gsapi_NotifySetCallback(void *callback) { (void)callback; return -1; }
int gsapi_EngineSetMode(void *engine, int mode) { (void)engine; (void)mode; return -1; }
