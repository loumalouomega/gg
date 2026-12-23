#include "gg/term.h"

#include <stdlib.h>
#include <string.h>

static void map_ascii_key(unsigned char c, struct gg_input_state *in)
{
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

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#ifndef DISABLE_NEWLINE_AUTO_RETURN
#define DISABLE_NEWLINE_AUTO_RETURN 0x0008
#endif

static HANDLE g_h_in = INVALID_HANDLE_VALUE;
static HANDLE g_h_out = INVALID_HANDLE_VALUE;
static DWORD g_orig_in_mode = 0;
static DWORD g_orig_out_mode = 0;
static int g_term_active = 0;
static volatile LONG g_interrupted = 0;

static void write_all_win(const char *buf, size_t len)
{
	size_t off = 0;

	if (g_h_out == INVALID_HANDLE_VALUE)
		return;
	while (off < len) {
		DWORD chunk = (len - off > 32768U) ? 32768U :
			      (DWORD)(len - off);
		DWORD written = 0;
		if (!WriteConsoleA(g_h_out, buf + off, chunk, &written, NULL) ||
		    written == 0)
			break;
		off += (size_t)written;
	}
}

static BOOL WINAPI on_ctrl_handler(DWORD ctrl_type)
{
	switch (ctrl_type) {
	case CTRL_C_EVENT:
	case CTRL_BREAK_EVENT:
	case CTRL_CLOSE_EVENT:
		InterlockedExchange(&g_interrupted, 1);
		return TRUE;
	default:
		return FALSE;
	}
}

void gg_term_shutdown(void)
{
	const char *restore_seq = "\x1b[0m\x1b[?25h\x1b[?1049l";

	if (!g_term_active)
		return;
	g_term_active = 0;
	write_all_win(restore_seq, strlen(restore_seq));
	SetConsoleMode(g_h_in, g_orig_in_mode);
	SetConsoleMode(g_h_out, g_orig_out_mode);
}

int gg_term_init(void)
{
	DWORD in_mode;
	DWORD out_mode;
	const char *init_seq = "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H";

	if (g_term_active)
		return 0;

	g_h_in = GetStdHandle(STD_INPUT_HANDLE);
	g_h_out = GetStdHandle(STD_OUTPUT_HANDLE);
	if (g_h_in == INVALID_HANDLE_VALUE || g_h_out == INVALID_HANDLE_VALUE)
		return -1;

	if (!GetConsoleMode(g_h_in, &g_orig_in_mode) ||
	    !GetConsoleMode(g_h_out, &g_orig_out_mode))
		return -1;

	in_mode = ENABLE_WINDOW_INPUT;
	if (!SetConsoleMode(g_h_in, in_mode))
		return -1;

	out_mode = g_orig_out_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING |
		   DISABLE_NEWLINE_AUTO_RETURN;
	if (!SetConsoleMode(g_h_out, out_mode)) {
		out_mode = g_orig_out_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
		if (!SetConsoleMode(g_h_out, out_mode)) {
			SetConsoleMode(g_h_in, g_orig_in_mode);
			return -1;
		}
	}

	InterlockedExchange(&g_interrupted, 0);
	SetConsoleCtrlHandler(on_ctrl_handler, TRUE);

	g_term_active = 1;
	atexit(gg_term_shutdown);

	write_all_win(init_seq, strlen(init_seq));
	return 0;
}

void gg_term_get_size(int *cols, int *rows)
{
	CONSOLE_SCREEN_BUFFER_INFO csbi;

	if (g_h_out != INVALID_HANDLE_VALUE &&
	    GetConsoleScreenBufferInfo(g_h_out, &csbi)) {
		int w = (int)(csbi.srWindow.Right - csbi.srWindow.Left + 1);
		int h = (int)(csbi.srWindow.Bottom - csbi.srWindow.Top + 1);
		if (w > 0 && h > 0) {
			*cols = w;
			*rows = h;
			return;
		}
	}
	*cols = 80;
	*rows = 24;
}

int gg_term_interrupted(void)
{
	return InterlockedCompareExchange(&g_interrupted, 0, 0) != 0;
}

int gg_term_poll_input(struct gg_input_state *in)
{
	INPUT_RECORD recs[64];
	DWORD avail = 0;
	DWORD count = 0;
	DWORD i;
	int got_any = 0;

	memset(in, 0, sizeof(*in));
	if (g_h_in == INVALID_HANDLE_VALUE)
		return 0;

	if (!GetNumberOfConsoleInputEvents(g_h_in, &avail) || avail == 0)
		return 0;

	if (!ReadConsoleInputA(g_h_in, recs, 64, &count) || count == 0)
		return 0;

	for (i = 0; i < count; i++) {
		const KEY_EVENT_RECORD *ke;
		unsigned char ch;

		if (recs[i].EventType != KEY_EVENT)
			continue;
		ke = &recs[i].Event.KeyEvent;
		if (!ke->bKeyDown)
			continue;
		got_any = 1;

		switch (ke->wVirtualKeyCode) {
		case VK_LEFT:
			in->move_left = 1;
			continue;
		case VK_RIGHT:
			in->move_right = 1;
			continue;
		case VK_UP:
			in->jump = 1;
			continue;
		case VK_DOWN:
			in->crouch = 1;
			continue;
		case VK_ESCAPE:
			in->quit = 1;
			continue;
		case VK_RETURN:
			in->confirm = 1;
			continue;
		default:
			break;
		}

		ch = (unsigned char)ke->uChar.AsciiChar;
		if (ch == 0x03) {
			InterlockedExchange(&g_interrupted, 1);
			in->quit = 1;
		} else if (ch != 0) {
			map_ascii_key(ch, in);
		}
	}

	return got_any;
}

void gg_term_write_frame(const char *buf, size_t len)
{
	write_all_win(buf, len);
}

void gg_term_sleep_ms(long ms)
{
	if (ms > 0)
		Sleep((DWORD)ms);
}

uint64_t gg_term_now_ms(void)
{
	LARGE_INTEGER freq;
	LARGE_INTEGER counter;

	if (QueryPerformanceFrequency(&freq) &&
	    QueryPerformanceCounter(&counter) && freq.QuadPart > 0) {
		uint64_t f = (uint64_t)freq.QuadPart;
		uint64_t c = (uint64_t)counter.QuadPart;
		return (c / f) * 1000ULL + ((c % f) * 1000ULL) / f;
	}
	return (uint64_t)GetTickCount();
}

#else /* POSIX */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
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

		map_ascii_key(c, in);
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

#endif /* _WIN32 */
