/* Port compatibility header: the gsapi speech-recognition library (provider code in both ELFs,
 * C symbols gsapi_Init 0x3390b8 .. ; release 0x355818 .. ). Prototypes from the calls of
 * src/Apps/FTS/game/reco_ver2.cpp (reco.cpp in SOCOM 1) (argument registers at each call); the header name is a port guess.
 * Offline stand-ins: port/compat/gsapi_offline.c. Errors are negative (the library's own codes
 * are 0x80ccXXXX, e.g. 0x80cc0083 from gsapi_Init without a callback). */
#ifndef SOCOM_COMPAT_GSAPI_H
#define SOCOM_COMPAT_GSAPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* a word list, passed by value in one register pair (recoEnableWord 0x3362e8) */
struct GSAPI_WORD_LIST
{
    int count;
    int *ids;
};

int gsapi_Init(void *resultCallback, int flags);                 /* recoInit2 0x336c50 */
int gsapi_Close(void);                                           /* recoUnInit 0x336eac */
int gsapi_ExecServer(void *ctx);                                 /* recoTick, recoInit2 (NULL) */
const char *gsapi_ErrorGetString(int error);
int gsapi_LanguageLoadBuffer(void *data, int flags);
int gsapi_LanguageUnLoad(void);                                  /* recoUnInit 0x336e94 */
int gsapi_EngineOpen(int flags, void **engine);
int gsapi_EngineClose(void *engine);                             /* recoUnInit 0x336e7c */
int gsapi_EngineSetMode(void *engine, int mode);
int gsapi_EngineSetParam(void *engine, int param, int value);    /* recoInit2, recoThresholdUp / Down */
int gsapi_EngineSetImmediateContext(void *engine, void *context, void *grammar, void *words); /* recoSetContextByCol */
int gsapi_EngineStart(void *engine);
int gsapi_EngineStop(void *engine);
int gsapi_EngineEnableWords(void *engine, struct GSAPI_WORD_LIST words);
int gsapi_EngineDisableAllWords(void *engine);
int gsapi_ContextUnLoad(void *context);                          /* recoUnInit 0x336e3c */
int gsapi_ContextDeActivate(void *engine);                       /* recoUnInit 0x4f8674 (SOCOM 2 prototype) */
int gsapi_NotifySetCallback(void *callback);
int gsapi_GetResultString(void *engine, unsigned int id, char **text);

#ifdef __cplusplus
}
#endif

#endif
