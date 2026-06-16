#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#define NOB_IMPLEMENTATION
#include "nob.h"

#include <curses.h>
#include <stdlib.h>
#include <string.h>

#define DELAY 100000 // 0.1 seconds to microseconds
#define HIGH_SCORE_FILE "highscore"
#define EAT_SFX_FILE "eat.wav"

typedef struct {
  int x;
  int y;
} Point;

bool point_cmp(const Point *this, const Point *other) {
  return this->x == other->x && this->y == other->y;
}

typedef enum {
  FOOD_NORMAL = 2,
  FOOD_POISON = 3,
  FOOD_MULTIPLE = 4,
  FOOD_SHRINK = 5,
} FoodType;

typedef enum {
  GA_UP,
  GA_DOWN,
  GA_LEFT,
  GA_RIGHT,
  GA_QUIT,
  GA_RESTART,
  GA_UNKNOWN,
} GameAction;

typedef struct {
  Point position;
  FoodType type;
} Food;

typedef struct {
  Point *items;
  size_t count;
  size_t capacity;
} Snake;

#define da_insert_at(da, pos, item)                                            \
  do {                                                                         \
    da_reserve((da), (da)->count + 1);                                         \
    for (size_t it = (pos); it < (da)->count; ++it) {                          \
      swap(__typeof__(item), (da)->items[it], (item));                         \
    }                                                                          \
    (da)->items[(da)->count++] = (item);                                       \
  } while (0)

void place_food(Food *food, Snake *snake, const int PLAY_SIZE) {
  for (;;) {
    food->position.x = 1 + (random() % (PLAY_SIZE - 2));
    food->position.y = 1 + (random() % (PLAY_SIZE - 2));

    int chance = random() % 20;
    food->type = chance > 2   ? FOOD_NORMAL
                 : chance > 1 ? FOOD_POISON
                 : chance > 0 ? FOOD_MULTIPLE
                              : FOOD_SHRINK;

    bool found = false;
    for (size_t i = 0; i < snake->count; i++) {
      if (point_cmp(&snake->items[i], &food->position)) {
        found = true;
        break;
      }
    }

    if (!found)
      break;
  }
}

GameAction get_action() {
  int keycode = getch();

  switch (keycode) {
  case KEY_UP:
  case 'W':
  case 'w':
  case 'K':
  case 'k':
    return GA_UP;
  case KEY_DOWN:
  case 'S':
  case 's':
  case 'J':
  case 'j':
    return GA_DOWN;
  case KEY_LEFT:
  case 'A':
  case 'a':
  case 'H':
  case 'h':
    return GA_LEFT;
  case KEY_RIGHT:
  case 'D':
  case 'd':
  case 'L':
  case 'l':
    return GA_RIGHT;
  case 'Q':
  case 'q':
    return GA_QUIT;
  case 'R':
  case 'r':
    return GA_RESTART;
  default: {
    return GA_UNKNOWN;
  }
  }
}

void relative_print_msg(Point dimensions, const char *msg,
                        int rows_below_center) {
  int start_col = (dimensions.x - strlen(msg)) / 2;
  if (start_col < 0)
    start_col = 0;
  mvprintw(dimensions.y / 2 + rows_below_center, start_col, "%s", msg);
}

int main() {
  srand(time(NULL));

  // Open file only for reading initially
  int highscore = 0;

  String_Builder highscore_file = {0};
  if (!read_entire_file(HIGH_SCORE_FILE, &highscore_file)) {
    nob_log(WARNING, "Couldn't read the highscore");
  } else {
    sb_append_null(&highscore_file);
    highscore = atoi(highscore_file.items);
  }

  initscr();
  cbreak();
  noecho();
  keypad(stdscr, true);
  nodelay(stdscr, true);
  curs_set(0);
  leaveok(stdscr, true);   // Don't update cursor position
  scrollok(stdscr, false); // Disable scrolling

  Point dimensions;
  getmaxyx(stdscr, dimensions.y, dimensions.x);

  ma_engine audio;
  if (ma_engine_init(NULL, &audio) != MA_SUCCESS) {
    endwin();
    nob_log(ERROR, "Failed to initialize audio engine.\n");
    return 1;
  }

  if (has_colors()) {
    start_color();
    init_pair(1, COLOR_WHITE, COLOR_BLACK);
    init_pair(2, COLOR_RED, COLOR_BLACK);
    init_pair(3, COLOR_GREEN, COLOR_BLACK);
    init_pair(4, COLOR_YELLOW, COLOR_BLACK);
    init_pair(5, COLOR_BLUE, COLOR_BLACK);
  }

  const int PLAY_SIZE = (dimensions.y / 10) * 10;

  Snake snake = {0};
  Point initial_pos = {.x = PLAY_SIZE / 2, .y = PLAY_SIZE / 2};
  da_append(&snake, initial_pos);

  Food food = {0};
  Point dir = {1, 0};
  place_food(&food, &snake, PLAY_SIZE);

  int score = 0;
  bool game_over = false;

  while (!game_over) {
    GameAction action = get_action();

    if (action == GA_LEFT && dir.x != 1) {
      dir = (Point){-1, 0};
    } else if (action == GA_RIGHT && dir.x != -1) {
      dir = (Point){1, 0};
    } else if (action == GA_UP && dir.y != 1) {
      dir = (Point){0, -1};
    } else if (action == GA_DOWN && dir.y != -1) {
      dir = (Point){0, 1};
    }

    Point new_head = {da_first(&snake).x + dir.x, da_first(&snake).y + dir.y};

    if (new_head.x < 1 || new_head.x >= PLAY_SIZE - 1 || new_head.y < 1 ||
        new_head.y >= PLAY_SIZE - 1) {
      game_over = true;
      break;
    }

    for (size_t i = 0; i < snake.count; i++) {
      if (point_cmp(&snake.items[i], &new_head)) {
        game_over = true;
        break;
      }
    }

    da_insert_at(&snake, 0, new_head);

    if (point_cmp(&new_head, &food.position)) {
      switch (food.type) {
      case FOOD_NORMAL: {
        score++;
        break;
      }
      case FOOD_POISON: {
        score--;
        break;
      }
      case FOOD_MULTIPLE: {
        score += random() % 9 + 2;
        break;
      }
      case FOOD_SHRINK: {
        size_t parts_to_remove = random() % (snake.count - 1) + 1;
        for (size_t i = 0; i < parts_to_remove; i++) {
          UNUSED(da_pop(&snake));
        }
        break;
      }
      }
      ma_engine_play_sound(&audio, EAT_SFX_FILE, NULL);
      place_food(&food, &snake, PLAY_SIZE);
    } else {
      UNUSED(da_pop(&snake));
    }

    erase();

    for (int i = 0; i <= PLAY_SIZE; ++i) {
      mvaddch(0, i, '#');
      mvaddch(PLAY_SIZE, i, '#');
      mvaddch(i, 0, '#');
      mvaddch(i, PLAY_SIZE, '#');
    }

    attron(COLOR_PAIR(3));
    for (size_t i = 0; i < snake.count; i++) {
      mvaddch(snake.items[i].y + 1, snake.items[i].x + 1, i == 0 ? 'O' : '*');
    }
    attroff(COLOR_PAIR(3));

    attron(COLOR_PAIR(food.type));
    mvaddch(food.position.y + 1, food.position.x + 1, '&');
    attroff(COLOR_PAIR(food.type));

    mvprintw(PLAY_SIZE + 2, 0, "Score: %d", score);

    refresh();

    usleep(DELAY);
  }

  erase();

  if (score > highscore) {
    highscore = score;
    const char *text = temp_sprintf("%d", highscore);

    // Open file for writing only when needed
    if (!write_entire_file(HIGH_SCORE_FILE, text, strlen(text)))
      nob_log(WARNING, "Couldn't write new high score");
  }

  relative_print_msg(dimensions, "GAME OVER!", 0);
  relative_print_msg(dimensions, temp_sprintf("Final Score: %d", score), 1);
  relative_print_msg(dimensions, temp_sprintf("High Score: %d", highscore), 2);
  relative_print_msg(dimensions, "Press \"r\" to restart or \"q\" to exit...",
                     3);

  nodelay(stdscr, false);
  GameAction action = {0};
  for (;;) {
    action = get_action();
    if (action == GA_QUIT || action == GA_RESTART) {
      break;
    }
  }

  ma_engine_uninit(&audio);
  endwin();
  temp_reset();

  if (action == GA_RESTART) {
    return main();
  }

  return 0;
}
