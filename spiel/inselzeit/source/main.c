/* Inselzeit - ein kleines Inselspiel fuer den Nintendo 3DS */
#include "game.h"

int main(void)
{
	if (!plat_init())
		return 1;
	game_init();
	while (plat_running() && !game_quit_requested()) {
		Input in;
		plat_input(&in);
		game_update(&in);
		plat_frame_begin();
		game_draw();
		plat_frame_end();
	}
	plat_exit();
	return 0;
}
