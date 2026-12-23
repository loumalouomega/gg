#ifndef GG_TERM_H
#define GG_TERM_H

#include <stddef.h>
#include <stdint.h>

enum gg_key {
	GG_KEY_NONE = 0,
	GG_KEY_LEFT,
	GG_KEY_RIGHT,
	GG_KEY_UP,
	GG_KEY_DOWN,
	GG_KEY_LIGHT_ATK,
	GG_KEY_HEAVY_ATK,
	GG_KEY_RANGED_ATK,
	GG_KEY_POWER_ATK,
	GG_KEY_ROLL,
	GG_KEY_DASH,
	GG_KEY_PARRY,
	GG_KEY_HEAL,
	GG_KEY_CONFIRM,
	GG_KEY_RETRY,
	GG_KEY_CLASS_MENU,
	GG_KEY_QUIT
};

struct gg_input_state {
	int move_left;
	int move_right;
	int jump;
	int crouch;
	int light_atk;
	int heavy_atk;
	int ranged_atk;
	int power_atk;
	int roll;
	int dash;
	int parry;
	int heal;
	int confirm;
	int retry;
	int class_menu;
	int quit;
	int raw_num; /* 1..9 if digit pressed, else 0 */
};

int gg_term_init(void);
void gg_term_shutdown(void);
void gg_term_get_size(int *cols, int *rows);
int gg_term_poll_input(struct gg_input_state *in);
int gg_term_interrupted(void);
void gg_term_write_frame(const char *buf, size_t len);
void gg_term_sleep_ms(long ms);
uint64_t gg_term_now_ms(void);

#endif /* GG_TERM_H */
