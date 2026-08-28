#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "trans.h"

#define WORD_BUF 512
#define MAX_LEET_POS WORD_BUF
#define NSPECIALS 14

static const char specials[NSPECIALS] = {
	'!', '@', '#', '$', '%', '^', '&', '*', '-', '_', '+', '=', '~', ' '
};

static const char *leet_map[256];

static void emit_form(const char *word);
static void emit_trailings(const char *word);
static void emit_leet(const char *word);
static void str_lower(char *s);
static void str_upper(char *s);
static void str_first_upper(char *s);
static void str_reverse(char *s);
static void leet_choose(char *buf, const char *word, const int *pos, int npos,
			int *chosen, int k, int start, int got);
static void leet_fill(char *buf, const char *word, const int *pos,
		      const int *chosen, int k, int idx);

void trans_init(void)
{
	leet_map['a'] = leet_map['A'] = "4@";
	leet_map['b'] = leet_map['B'] = "8";
	leet_map['e'] = leet_map['E'] = "3";
	leet_map['g'] = leet_map['G'] = "69";
	leet_map['i'] = leet_map['I'] = "1!";
	leet_map['l'] = leet_map['L'] = "1";
	leet_map['o'] = leet_map['O'] = "0";
	leet_map['s'] = leet_map['S'] = "5$";
	leet_map['t'] = leet_map['T'] = "7";
}

void trans_permute(const char *word, unsigned steps)
{
	char buf[WORD_BUF];
	size_t len;

	if (word == NULL)
		return;

	len = strlen(word);
	if (len == 0 || len + 6 > WORD_BUF)
		return;

	if (steps & (1u << 1)) {
		memcpy(buf, word, len + 1);
		str_lower(buf);
		emit_form(buf);
	}

	if (steps & (1u << 2)) {
		memcpy(buf, word, len + 1);
		str_upper(buf);
		emit_form(buf);
	}

	if (steps & (1u << 3)) {
		memcpy(buf, word, len + 1);
		str_first_upper(buf);
		emit_form(buf);
	}

	if (steps & (1u << 4)) {
		memcpy(buf, word, len + 1);
		str_lower(buf);
		str_reverse(buf);
		emit_form(buf);
	}

	if (steps & (1u << 5)) {
		memcpy(buf, word, len + 1);
		str_upper(buf);
		str_reverse(buf);
		emit_form(buf);
	}

	if (steps & (1u << 6)) {
		memcpy(buf, word, len + 1);
		str_lower(buf);
		emit_leet(buf);
	}

	if (steps & (1u << 7)) {
		memcpy(buf, word, len + 1);
		str_upper(buf);
		emit_leet(buf);
	}
}

static void emit_form(const char *word)
{
	printf("%s\n", word);
	emit_trailings(word);
}

static void emit_trailings(const char *word)
{
	int i, a, b;

	for (i = 0; i <= 9; ++i)
		printf("%s%d\n", word, i);

	for (i = 0; i <= 99; ++i)
		printf("%s%02d\n", word, i);

	for (i = 0; i <= 999; ++i)
		printf("%s%03d\n", word, i);

	for (i = 0; i <= 9999; ++i)
		printf("%s%04d\n", word, i);

	for (a = 0; a < NSPECIALS; ++a)
		printf("%s%c\n", word, specials[a]);

	for (a = 0; a < NSPECIALS; ++a) {
		for (b = 0; b < NSPECIALS; ++b)
			printf("%s%c%c\n", word, specials[a], specials[b]);
	}

	for (i = 0; i <= 9; ++i) {
		for (a = 0; a < NSPECIALS; ++a)
			printf("%s%d%c\n", word, i, specials[a]);
	}

	for (i = 0; i <= 9; ++i) {
		for (a = 0; a < NSPECIALS; ++a)
			printf("%s%c%d\n", word, specials[a], i);
	}

	for (i = 0; i <= 99; ++i) {
		for (a = 0; a < NSPECIALS; ++a)
			printf("%s%02d%c\n", word, i, specials[a]);
	}

	for (i = 0; i <= 999; ++i) {
		for (a = 0; a < NSPECIALS; ++a)
			printf("%s%03d%c\n", word, i, specials[a]);
	}

	for (i = 0; i <= 9999; ++i) {
		for (a = 0; a < NSPECIALS; ++a)
			printf("%s%04d%c\n", word, i, specials[a]);
	}
}

static void emit_leet(const char *word)
{
	char buf[WORD_BUF];
	int pos[MAX_LEET_POS];
	int chosen[MAX_LEET_POS];
	int npos = 0;
	int k;
	size_t i, len;

	len = strlen(word);
	if (len + 1 > WORD_BUF)
		return;

	for (i = 0; i < len && npos < MAX_LEET_POS; ++i) {
		if (leet_map[(unsigned char)word[i]] != NULL)
			pos[npos++] = (int)i;
	}

	if (npos == 0)
		return;

	memcpy(buf, word, len + 1);

	for (k = 1; k <= npos; ++k)
		leet_choose(buf, word, pos, npos, chosen, k, 0, 0);
}

static void leet_choose(char *buf, const char *word, const int *pos, int npos,
			int *chosen, int k, int start, int got)
{
	int i;

	if (got == k) {
		leet_fill(buf, word, pos, chosen, k, 0);
		return;
	}

	for (i = start; i <= npos - (k - got); ++i) {
		chosen[got] = i;
		leet_choose(buf, word, pos, npos, chosen, k, i + 1, got + 1);
	}
}

static void leet_fill(char *buf, const char *word, const int *pos,
		      const int *chosen, int k, int idx)
{
	int p;
	const char *sub;

	if (idx == k) {
		printf("%s\n", buf);
		return;
	}

	p = pos[chosen[idx]];
	for (sub = leet_map[(unsigned char)word[p]]; *sub != '\0'; ++sub) {
		buf[p] = *sub;
		leet_fill(buf, word, pos, chosen, k, idx + 1);
	}
	buf[p] = word[p];
}

static void str_lower(char *s)
{
	for (; *s != '\0'; ++s)
		*s = (char)tolower((unsigned char)*s);
}

static void str_upper(char *s)
{
	for (; *s != '\0'; ++s)
		*s = (char)toupper((unsigned char)*s);
}

static void str_first_upper(char *s)
{
	str_lower(s);
	if (*s != '\0')
		*s = (char)toupper((unsigned char)*s);
}

static void str_reverse(char *s)
{
	size_t i, j, n;

	n = strlen(s);
	if (n < 2)
		return;

	for (i = 0, j = n - 1; i < j; ++i, --j) {
		char tmp = s[i];
		s[i] = s[j];
		s[j] = tmp;
	}
}
