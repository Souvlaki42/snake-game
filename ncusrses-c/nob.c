#define NOB_IMPLEMENTATION
#include "../libs/nob.h"

int main(int argc, char *argv[]) {
  NOB_GO_REBUILD_URSELF(argc, argv);

  if (!file_exists("highscore")) {
    if (!write_entire_file("highscore", "0", 1))
      return 1;
  }

  Cmd cmd = {0};
  nob_cc(&cmd);
  nob_cc_flags(&cmd);
  cmd_append(&cmd, "-lcurses");
  cmd_append(&cmd, "-lm");
  cmd_append(&cmd, "-ggdb");
  nob_cc_inputs(&cmd, "./main.c");
  nob_cc_output(&cmd, "./snake");

  if (!cmd_run(&cmd))
    return 1;

  cmd_append(&cmd, "./snake");

  if (!cmd_run(&cmd))
    return 1;

  return 0;
}
