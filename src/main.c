#include <stdio.h>
#include <unistd.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>

#include "main.h"
#include "trans.h"

#define STEPS_DEFAULT ((1u << 1) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5) | (1u << 6) | (1u << 7))

void main_show_word_lists(void);
void main_shutdown(const char *);
static unsigned parse_steps(const char *spec);
static int parse_step_num(const char **pp);
static void skip_ws(const char **pp);

int main(int argc, char *argv[])
{
	int o;
	size_t n = 0;
	char *line = NULL;
	char *wordListName = DEFAULT_WORD_LIST;
	char *wordListPath = NULL;
	FILE *wordList;
	ssize_t nread;
	unsigned steps = STEPS_DEFAULT;
	int have_p = 0;
	int have_l = 0;

	trans_init();

	while ((o = getopt(argc, argv, "l:sp:")) != -1) {
		switch (o) {
		case 'l':
			wordListName = optarg;
			have_l = 1;
			break;
		case 's':
			main_show_word_lists();
			return 0;
		case 'p':
			if (!have_p) {
				steps = 0;
				have_p = 1;
			}
			steps |= parse_steps(optarg);
			break;
		case '?':
			if (isprint(optopt))
				fprintf(stderr, "Unknown option '-%c'.\n", optopt);
			else
				fprintf(stderr, "Unknown option character '\\x%x'.\n", optopt);
			main_shutdown("Invalid command option(s).");
		}
	}

	if (!have_l && !isatty(STDIN_FILENO))
		wordList = stdin;
	else {
		wordListPath = malloc(strlen(WORD_LIST_DIR) + strlen(wordListName) + 1);
		if (wordListPath == NULL)
			main_shutdown("Out of memory.");
		strcpy(wordListPath, WORD_LIST_DIR);
		strcat(wordListPath, wordListName);

		if ((wordList = fopen(wordListPath, "r")) == NULL) {
			free(wordListPath);
			main_shutdown("Word list not found.");
		}
		free(wordListPath);
	}

	while ((nread = getline(&line, &n, wordList)) > 0) {
		size_t len = (size_t)nread;

		while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
			line[--len] = '\0';

		if (len == 0)
			continue;

		trans_permute(line, steps);
	}

	free(line);
	if (wordList != stdin)
		fclose(wordList);

	return 0;
}

void main_show_word_lists(void)
{
	DIR *dp;
	struct dirent *ep;

	dp = opendir(WORD_LIST_DIR);
	if (dp != NULL) {
		while ((ep = readdir(dp))) {
			if ((ep->d_name)[0] == '.')
				continue;
			puts(ep->d_name);
		}
		closedir(dp);
	} else {
		main_shutdown("Couldn't open word list directory.");
	}
}

void main_shutdown(const char *errmsg)
{
	fprintf(stderr, "Shutting down. Reason: %s\n", errmsg);
	exit(1);
}

static void skip_ws(const char **pp)
{
	while (**pp == ' ' || **pp == '\t')
		(*pp)++;
}

static int parse_step_num(const char **pp)
{
	const char *p = *pp;
	int v = 0;
	int digits = 0;

	while (*p >= '0' && *p <= '9') {
		v = v * 10 + (*p - '0');
		if (v > 7)
			return -1;
		p++;
		digits++;
	}

	if (digits == 0 || v < 1)
		return -1;

	*pp = p;
	return v;
}

static unsigned parse_steps(const char *spec)
{
	const char *p;
	unsigned mask = 0;
	int first = 1;

	if (spec == NULL)
		main_shutdown("Invalid command option(s).");

	p = spec;
	skip_ws(&p);
	if (*p == '\0')
		main_shutdown("Invalid command option(s).");

	while (*p != '\0') {
		int a, b, lo, hi, i;

		if (!first) {
			skip_ws(&p);
			if (*p != ',')
				main_shutdown("Invalid command option(s).");
			p++;
			skip_ws(&p);
		}
		first = 0;

		a = parse_step_num(&p);
		if (a < 0)
			main_shutdown("Invalid command option(s).");

		skip_ws(&p);
		if (*p == '-') {
			p++;
			skip_ws(&p);
			b = parse_step_num(&p);
			if (b < 0)
				main_shutdown("Invalid command option(s).");
		} else {
			b = a;
		}

		if (a < b) {
			lo = a;
			hi = b;
		} else {
			lo = b;
			hi = a;
		}

		for (i = lo; i <= hi; ++i)
			mask |= 1u << i;

		skip_ws(&p);
	}

	if (mask == 0)
		main_shutdown("Invalid command option(s).");

	return mask;
}
