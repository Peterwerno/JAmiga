/*
 * File:    src/language.c
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * The language and the country of the user, for the system properties
 * user.language and user.region: from the environment variable "Language"
 * (SetEnv Language deutsch) or from the Locale preferences.
 */

#include "config.h"
#include "language.h"
#include <string.h>
#ifndef LANGUAGE_TEST
#include <exec/types.h>
#include <libraries/locale.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/locale.h>
#endif

/*
 * The names as locale.library has them (the drawers of the catalogs). Only
 * their beginnings, and '?' for characters outside ASCII: in which character
 * set they are depends on the system. The first one that fits counts.
 */
static const struct {
	const char *name, *language, *country;
} languages[] = {
	{ "english-br", "en", "GB" }, { "english-aus", "en", "AU" }, { "english-can", "en", "CA" }, { "english", "en", "US" },
	{ "deutsch", "de", "DE" }, { "german", "de", "DE" }, { "fran?ais-c", "fr", "CA" }, { "fran", "fr", "FR" }, { "french", "fr", "FR" },
	{ "italian", "it", "IT" }, { "espa", "es", "ES" }, { "spanish", "es", "ES" }, { "nederlands", "nl", "NL" }, { "dutch", "nl", "NL" },
	{ "dansk", "da", "DK" }, { "danish", "da", "DK" }, { "svensk", "sv", "SE" }, { "swedish", "sv", "SE" },
	{ "nynorsk", "nn", "NO" }, { "norsk", "no", "NO" }, { "norwegian", "no", "NO" }, { "suomi", "fi", "FI" }, { "finnish", "fi", "FI" },
	{ "pols", "pl", "PL" }, { "polish", "pl", "PL" }, { "portugu?s-br", "pt", "BR" }, { "portugu??s-br", "pt", "BR" }, { "portuguese-br", "pt", "BR" },
	{ "brasil", "pt", "BR" }, { "portugu", "pt", "PT" }, { "czech", "cs", "CZ" }, { "?e?tina", "cs", "CZ" }, { "??e??tina", "cs", "CZ" }, { "cesky", "cs", "CZ" }, { "cestina", "cs", "CZ" },
	{ "slovak", "sk", "SK" }, { "sloven?ina", "sk", "SK" }, { "slovencina", "sk", "SK" }, { "sloven", "sl", "SI" },
	{ "magyar", "hu", "HU" }, { "hungarian", "hu", "HU" }, { "greek", "el", "GR" }, { "ellinika", "el", "GR" },
	{ "russian", "ru", "RU" }, { "russkij", "ru", "RU" }, { "t?rk", "tr", "TR" }, { "t??rk", "tr", "TR" }, { "turk", "tr", "TR" },
	{ "hrvatski", "hr", "HR" }, { "croatian", "hr", "HR" }, { "srpski", "sr", "RS" }, { "serbian", "sr", "RS" }, { "bosanski", "bs", "BA" }, { "bosnian", "bs", "BA" },
	{ "catal", "ca", "ES" }, { "euskara", "eu", "ES" }, { "basque", "eu", "ES" }, { "galego", "gl", "ES" }, { "galician", "gl", "ES" },
	{ "?slenska", "is", "IS" }, { "??slenska", "is", "IS" }, { "islenska", "is", "IS" }, { "icelandic", "is", "IS" }, { "gaeilge", "ga", "IE" }, { "irish", "ga", "IE" },
	{ "rom", "ro", "RO" }, { "bulgarian", "bg", "BG" }, { "ukrain", "uk", "UA" }, { "belarus", "be", "BY" },
	{ "lietuv", "lt", "LT" }, { "lithuanian", "lt", "LT" }, { "latvie", "lv", "LV" }, { "latvian", "lv", "LV" }, { "eesti", "et", "EE" }, { "estonian", "et", "EE" },
	{ "shqip", "sq", "AL" }, { "albanian", "sq", "AL" }, { "macedonian", "mk", "MK" }, { "hebrew", "iw", "IL" }, { "ivrit", "iw", "IL" },
	{ "japanese", "ja", "JP" }, { "nihongo", "ja", "JP" }, { "korean", "ko", "KR" }, { "chinese", "zh", "CN" }, { "arabic", "ar", "EG" }, { NULL, NULL, NULL }
};

/* The country that belongs to the prefix of its telephone numbers */
static const struct {
	unsigned short code;
	char country[3];
} countries[] = {
	{ 1, "US" }, { 7, "RU" }, { 20, "EG" }, { 27, "ZA" }, { 30, "GR" }, { 31, "NL" }, { 32, "BE" }, { 33, "FR" }, { 34, "ES" }, { 36, "HU" },
	{ 39, "IT" }, { 40, "RO" }, { 41, "CH" }, { 42, "CZ" }, { 43, "AT" }, { 44, "GB" }, { 45, "DK" }, { 46, "SE" }, { 47, "NO" }, { 48, "PL" },
	{ 49, "DE" }, { 51, "PE" }, { 52, "MX" }, { 54, "AR" }, { 55, "BR" }, { 56, "CL" }, { 57, "CO" }, { 58, "VE" }, { 61, "AU" }, { 64, "NZ" },
	{ 81, "JP" }, { 82, "KR" }, { 86, "CN" }, { 90, "TR" }, { 91, "IN" }, { 351, "PT" }, { 352, "LU" }, { 353, "IE" }, { 354, "IS" }, { 355, "AL" },
	{ 358, "FI" }, { 359, "BG" }, { 370, "LT" }, { 371, "LV" }, { 372, "EE" }, { 375, "BY" }, { 380, "UA" }, { 381, "RS" }, { 385, "HR" },
	{ 386, "SI" }, { 387, "BA" }, { 389, "MK" }, { 420, "CZ" }, { 421, "SK" }, { 423, "LI" }, { 886, "TW" }, { 972, "IL" }, { 0, "" }
};

static char lower(char c) {
	return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/* Tells if a name begins with one of the list; '?' is a character outside ASCII */
static int fits(const char *name, const char *begin) {
	for(; *begin; name++, begin++) {
		if(*begin == '?' ? !(*name & 0x80) : lower(*name) != *begin) return 0;
	}
	return 1;
}

/**
 * Finds the codes for the name of a language, or for "de" and "de_CH".
 *
 * @param name (const char *) the name
 * @param language (char *) three bytes for the code of the language
 * @param country (char *) three bytes for the code of its main country
 * @return (int) 0 if the name is not known
 */
int FindLanguage(const char *name, char *language, char *country) {
	int i, len = 0;
	while(name[len] && name[len] != '\n') len++;
	for(i = 0; languages[i].name; i++) {
		if(len == 2 || (len == 5 && (name[2] == '_' || name[2] == '-'))
			? lower(name[0]) == languages[i].language[0] && lower(name[1]) == languages[i].language[1]
			: fits(name, languages[i].name)) {
			strcpy(language, languages[i].language);
			strcpy(country, languages[i].country);
			if(!strcmp(language, "en") && len == 2) strcpy(country, "US");
			if(len == 5 && (name[2] == '_' || name[2] == '-')) {
				country[0] = lower(name[3]) - 32;
				country[1] = lower(name[4]) - 32;
			}
			return 1;
		}
	}
	return 0;
}

/**
 * The country for a telephone code
 *
 * @param code (unsigned long)
 * @return (const char *) NULL if it is not known
 */
const char *FindCountry(unsigned long code) {
	int i;
	for(i = 0; countries[i].code; i++) {
		if(countries[i].code == code) return countries[i].country;
	}
	return NULL;
}

#ifndef LANGUAGE_TEST

#ifdef __amigaos4__
struct Library *LocaleBase = NULL;
#else
struct LocaleBase *LocaleBase = NULL;
#endif

/**
 * Finds the language and the country of the user.
 *
 * @param language (char *) three bytes, "en" if there is nothing to be found
 * @param country (char *) three bytes, "" if there is nothing to be found
 */
void UserLanguage(char *language, char *country) {
	char name[64], main[3];
	const char *found;
	strcpy(language, "en");
	*country = 0;
	LocaleBase = (void *)OpenLibrary((STRPTR)"locale.library", 38);
	if(LocaleBase) {
		struct Locale *locale = OpenLocale(NULL);
		if(locale) {
			const char *first = (const char *)locale->loc_PrefLanguages[0];
			if(!first || !*first) first = (const char *)locale->loc_LanguageName;
			if(first) FindLanguage(first, language, country);
			// "english-british" says more than the country
			found = FindCountry(locale->loc_TelephoneCode);
			if(found && !(!strcmp(language, "en") && strcmp(country, "US") && !strcmp(found, "US"))) strcpy(country, found);
			CloseLocale(locale);
		}
		CloseLibrary((struct Library *)LocaleBase);
		LocaleBase = NULL;
	}
	// The country remains if it is the same language: "deutsch" in Austria
	if(GetVar((STRPTR)"Language", (STRPTR)name, sizeof(name), 0) > 0) {
		char other[3];
		if(FindLanguage(name, other, main) && (strcmp(other, language) || !*country || name[2] == '_' || name[2] == '-')) {
			strcpy(language, other);
			strcpy(country, main);
		}
	}
}

#endif
