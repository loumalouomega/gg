#include "gg/term.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static struct termios g_orig_termios;
static int g_term_active = 0;
static volatile sig_atomic_t g_interrupted = 0;

static void write_all(int fd, const char *buf, size_t len)
{
	size_t off = 0;

	while (off < len) {
		ssize_t n = write(fd, buf + off, len - off);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		off += (size_t)n;
	}
}

static void on_signal(int sig)
{
	(void)sig;
	g_interrupted = 1;
}

void gg_term_shutdown(void)
{
	const char *restore_seq = "\x1b[0m\x1b[?25h\x1b[?1049l";

	if (!g_term_active)
		return;
	g_term_active = 0;
	write_all(STDOUT_FILENO, restore_seq, strlen(restore_seq));
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig_termios);
}

int gg_term_init(void)
{
	struct termios raw;
	struct sigaction sa;
	const char *init_seq = "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H";

	if (g_term_active)
		return 0;

	if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
		return -1;

	if (tcgetattr(STDIN_FILENO, &g_orig_termios) < 0)
		return -1;

	raw = g_orig_termios;
	raw.c_iflag &= (tcflag_t)~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
	raw.c_oflag &= (tcflag_t)~(OPOST);
	raw.c_cflag |= (tcflag_t)(CS8);
	raw.c_lflag &= (tcflag_t)~(ECHO | ICANON | IEXTEN | ISIG);
	raw.c_cc[VMIN] = 0;
	raw.c_cc[VTIME] = 0;

	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0)
		return -1;

	g_interrupted = 0;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = on_signal;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);

	g_term_active = 1;
	atexit(gg_term_shutdown);

	write_all(STDOUT_FILENO, init_seq, strlen(init_seq));
	return 0;
}

void gg_term_get_size(int *cols, int *rows)
{
	struct winsize ws;

	if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 &&
	    ws.ws_col > 0 && ws.ws_row > 0) {
		*cols = (int)ws.ws_col;
		*rows = (int)ws.ws_row;
	} else {
		*cols = 80;
		*rows = 24;
	}
}

int gg_term_interrupted(void)
{
	return (int)g_interrupted;
}

int gg_term_poll_input(struct gg_input_state *in)
{
	unsigned char buf[128];
	ssize_t n;
	ssize_t i = 0;

	memset(in, 0, sizeof(*in));
	n = read(STDIN_FILENO, buf, sizeof(buf));
	if (n <= 0)
		return 0;

	while (i < n) {
		unsigned char c = buf[i++];

		if (c == 0x03) { /* Ctrl-C */
			g_interrupted = 1;
			in->quit = 1;
			continue;
		}
		if (c == 0x1b) {
			if (i + 1 < n && buf[i] == '[') {
				unsigned char code = buf[i + 1];
				i += 2;
				switch (code) {
				case 'A':
					in->jump = 1;
					break;
				case 'B':
					in->crouch = 1;
					break;
				case 'C':
					in->move_right = 1;
					break;
				case 'D':
					in->move_left = 1;
					break;
				default:
					break;
				}
			} else if (i >= n) {
				in->quit = 1;
			}
			continue;
		}

		switch (c) {
		case 'a':
		case 'A':
			in->move_left = 1;
			break;
		case 'd':
		case 'D':
			in->move_right = 1;
			break;
		case 'w':
		case 'W':
			in->jump = 1;
			break;
		case 's':
		case 'S':
			in->crouch = 1;
			break;
		case 'j':
		case 'J':
		case 'z':
		case 'Z':
			in->light_atk = 1;
			break;
		case 'k':
		case 'K':
		case 'x':
		case 'X':
			in->heavy_atk = 1;
			break;
		case 'u':
		case 'U':
			in->ranged_atk = 1;
			break;
		case 'i':
		case 'I':
		case 'b':
		case 'B':
			in->power_atk = 1;
			break;
		case ' ':
		case 'l':
		case 'L':
			in->roll = 1;
			break;
		case 'f':
		case 'F':
		case ';':
			in->dash = 1;
			break;
		case 'p':
		case 'P':
		case 'v':
		case 'V':
			in->parry = 1;
			break;
		case 'e':
		case 'E':
		case 'h':
		case 'H':
			in->heal = 1;
			break;
		case '\r':
		case '\n':
			in->confirm = 1;
			break;
		case 'r':
		case 'R':
		case 'n':
		case 'N':
			in->retry = 1;
			break;
		case 'c':
		case 'C':
			in->class_menu = 1;
			in->ranged_atk = 1;
			break;
		case 'q':
		case 'Q':
			in->quit = 1;
			break;
		default:
			if (c >= '1' && c <= '9')
				in->raw_num = (int)(c - '0');
			break;
		}
	}

	return 1;
}

void gg_term_write_frame(const char *buf, size_t len)
{
	write_all(STDOUT_FILENO, buf, len);
}

void gg_term_sleep_ms(long ms)
{
	struct timespec req;

	if (ms <= 0)
		return;
	req.tv_sec = ms / 1000L;
	req.tv_nsec = (ms % 1000L) * 1000000L;
	while (nanosleep(&req, &req) < 0 && errno == EINTR) {
		if (g_interrupted)
			break;
	}
}

uint64_t gg_term_now_ms(void)
{
	struct timespec ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
		return (uint64_t)ts.tv_sec * 1000ULL +
		       (uint64_t)(ts.tv_nsec / 1000000L);
	}
	return 0;
}
