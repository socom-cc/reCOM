#ifndef ZUTIL_LANGUAGE_H
#define ZUTIL_LANGUAGE_H
/* SOCOM 2: the language, one byte; the order is that of the folder names (0x50b690 (s2)). guess:
 * this header and the enumerators' spelling */
enum LOCALE_LANGUAGE
{
	LANGUAGE_STATES,
	LANGUAGE_UK,
	LANGUAGE_FRANCE,
	LANGUAGE_GERMANY,
	LANGUAGE_SPAIN,
	LANGUAGE_ITALY,
	LANGUAGE_JAPAN,
	LANGUAGE_KOREA,
	LANGUAGE_TEST,
	LANGUAGE_COUNT,
	LANGUAGE_UNSET = 'c' /* CLocale::Init compares with it */
};
#endif
