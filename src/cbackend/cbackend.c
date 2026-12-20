/*

				Gurich
	**	Ricoh SP110 series driver **

	Copyright (C) 2016, 2017 Gustaf Haglund <kontakt@ghaglund.se>

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <http://www.gnu.org/licenses/>.

*/

/* Cups backend. */

#include <gurich.h>

static bool handle_cups_command(struct gurich_usb * g, struct gurich_transferdata * bin)
{
	char * line;
	char * saveptr = NULL;

	if (bin->len < 13 || memcmp(bin->data, "#CUPS-COMMAND", 13) != 0) {
		return false;
	}

	/* Null-terminate the buffer so strtok_r can safely walk the command lines. */
	data_append(bin, "", 1);

	for (line = strtok_r(bin->data, "\r\n", &saveptr);
	     line != NULL;
	     line = strtok_r(NULL, "\r\n", &saveptr))
	{
		while (*line == ' ' || *line == '\t') {
			++line;
		}

		if (*line == '\0' || *line == '#') {
			continue;
		}

		if (strncmp(line, "ReportLevels", 12) == 0) {
			/* Levels are already emitted by check_printer_status() above. */
			continue;
		} else if (strncmp(line, "PrintSelfTestPage", 17) == 0) {
			#ifndef _NO_USB
			gurich_testpage(g);
			#else
			(void)g;
			#endif
		} else {
			fprintf(stderr, "WARN: Unsupported CUPS command: %s\n", line);
		}
	}

	return true;
}

int main(int argc, char ** argv)
{
	struct gurich_usb g;
	/* Must start zeroed: data_append() reallocs data->data, so a stack
	 * struct left uninitialised hands realloc() a garbage pointer. */
	struct gurich_transferdata bin = { NULL, 0 };
	g.initialized = false;

	check_printer_usb(&g);
	/* TODO: Use the serial number (cupsBackendDeviceURI()).
	 * For now, it's not possible to have more than one Ricoh printer in function. */

	if (!g.initialized) {
		fprintf(stderr, "DEBUG: Could not find the printer. Quitting.\n\n");
		return CUPS_BACKEND_FAILED;
	}

	if (argc == 1) {
		printf("direct gurich:/usb/%0lx?serial=%0lx \"gurich\" \"SP100/SP110 series\"", g.idProduct, g.iSerialNumber);
		cleanup_usb(&g);
		return CUPS_BACKEND_OK;
	}

	if (!check_printer_status(&g)) {
		cleanup_usb(&g);
		return CUPS_BACKEND_FAILED;
	}

	char binbuf[8192];
	ssize_t readlen;
	int fp = 0;
	bool ok;

	if (argc < 6) {
		fprintf(stderr, "ERROR: Not enough arguments\n");
		cleanup_usb(&g);
		return CUPS_BACKEND_FAILED;
	} else if (argc > 6) {
		fp = open(argv[6], O_RDONLY);

		if (fp < 0) {
			fprintf(stderr, "ERROR: Could not open %s: %s\n", argv[6], strerror(errno));
			cleanup_usb(&g);
			return CUPS_BACKEND_FAILED;
		}
	}

	/* ssize_t, not size_t: a read() error returns -1, which as an unsigned
	 * value would pass "> 0" and be appended as a huge length. */
	while ((readlen = read(fp, binbuf, sizeof(binbuf))) > 0) {
		data_append(&bin, binbuf, (size_t)readlen);
	}

	if (readlen < 0) {
		fprintf(stderr, "ERROR: Could not read the job data: %s\n", strerror(errno));
		free(bin.data);
		if (fp != 0) close(fp);
		cleanup_usb(&g);
		return CUPS_BACKEND_FAILED;
	}

	if (fp != 0) close(fp);

	if (handle_cups_command(&g, &bin)) {
		ok = true;
	} else {
		ok = do_send_usb(&g, &bin);
	}

	free(bin.data);
	cleanup_usb(&g);

	return ok ? CUPS_BACKEND_OK : CUPS_BACKEND_FAILED;
}
