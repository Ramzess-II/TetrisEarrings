#include "games.h"
//----------------------- переменные из других файлов --------------------------------//

//----------------------- переменные из этого файла ----------------------------------//
int current_brightness = 5; // Начальная яркость
int fade_step = 2;          // Шаг изменения яркости (скорость пульсации)
// Цвета для 7 классических фигур (плюс 0 - пустая клетка). Формат {R, G, B}
const uint8_t colors[8][3] = {
  {0, 0, 0},       // 0: Пусто
  {0, 20, 20},     // 1: I - Голубой
  {0, 0, 20},      // 2: J - Синий
  {20, 10, 0},     // 3: L - Оранжевый
  {20, 20, 0},     // 4: O - Желтый
  {0, 20, 0},      // 5: S - Зеленый
  {15, 0, 15},     // 6: T - Фиолетовый
  {20, 0, 0}       // 7: Z - Красный
};

// Массив фигур: 7 фигур по 4 состояния поворота
const uint16_t tetrominoes[7][4] = {
  {0x0F00, 0x2222, 0x00F0, 0x4444}, // I
  {0x44C0, 0x8E00, 0x6440, 0x0E20}, // J
  {0x4460, 0x0E80, 0xC440, 0x2E00}, // L
  {0xCC00, 0xCC00, 0xCC00, 0xCC00}, // O
  {0x06C0, 0x8C40, 0x6C00, 0x4620}, // S
  {0x0E40, 0x4C40, 0x4E00, 0x4640}, // T
  {0x0C60, 0x4C80, 0xC600, 0x2640}  // Z
};

// Счетчик тиков для независимой анимации
uint8_t game_tick_counter = 0;

//------------------------------ функции ---------------------------------------------//
void DrawGame(void) {                               // Обновленная функция отрисовки (исправлено направление оси Y)
  ClearScreen();
  for (int y = 0; y < MAX_Y; y++) {                 // 1. Отрисовываем "стакан" (уже упавшие фигуры)
	  for (int x = 0; x < MAX_X; x++) {
		  if (gameBoard[y][x] != 0) {
			  uint8_t c_id = gameBoard[y][x];
			  SetPixel(x, y, colors[c_id][0], colors[c_id][1], colors[c_id][2]);
		  }
	  }
  }
  // 2. Отрисовываем текущую падающую фигуру
  uint16_t piece = tetrominoes[current_id][current_rotation];
  uint8_t c_id = current_id + 1;
  for (int px = 0; px < 4; px++) {
	  for (int py = 0; py < 4; py++) {
		  if (piece & (1 << (15 - (py * 4 + px)))) {
			  int draw_x = current_x + px;
			  int draw_y = current_y - py;         // Y направлен вверх, фигура вычитается вниз

			  if (draw_x >= 0 && draw_x < MAX_X && draw_y >= 0 && draw_y < MAX_Y) {
				  SetPixel(draw_x, draw_y, colors[c_id][0], colors[c_id][1], colors[c_id][2]);
			  }
		  }
	  }
  }
}
// Проверка столкновений
uint8_t CheckCollision(int8_t test_x, int8_t test_y, int8_t test_rot) {
  uint16_t piece = tetrominoes[current_id][test_rot];
  for (int px = 0; px < 4; px++) {
	  for (int py = 0; py < 4; py++) {
		  if (piece & (1 << (15 - (py * 4 + px)))) {
			  int board_x = test_x + px;
			  int board_y = test_y - py;
			  if (board_x < 0 || board_x >= MAX_X || board_y < 0) {       // Столкновение со стенами и полом
				  return 1;
			  }
			  if (board_y < MAX_Y && gameBoard[board_y][board_x] != 0) {  // Столкновение с другими блоками (если мы в пределах поля)
				  return 1;
			  }
		  }
	  }
  }
  return 0;                                                               // Путь свободен
}

void LockPiece(void) {                                                    // Фиксация фигуры в стакане
  uint16_t piece = tetrominoes[current_id][current_rotation];
  for (int px = 0; px < 4; px++) {
	  for (int py = 0; py < 4; py++) {
		  if (piece & (1 << (15 - (py * 4 + px)))) {
			  int board_x = current_x + px;
			  int board_y = current_y - py;
			  if (board_y >= 0 && board_y < MAX_Y && board_x >= 0 && board_x < MAX_X) {
				  gameBoard[board_y][board_x] = current_id + 1;
			  }
		  }
	  }
  }
}

void ClearLines(void) {                                                   // Удаление заполненных линий
  for (int y = 0; y < MAX_Y; y++) {
	  uint8_t full = 1;
	  for (int x = 0; x < MAX_X; x++) {
		  if (gameBoard[y][x] == 0) {
			  full = 0;
			  break;
		  }
	  }
	  if (full) {                                                         // Сдвигаем всё, что выше, на одну строку вниз
		  for (int shift_y = y; shift_y < MAX_Y - 1; shift_y++) {
			  for (int x = 0; x < MAX_X; x++) {
				  gameBoard[shift_y][x] = gameBoard[shift_y + 1][x];
			  }
		  }
		  for (int x = 0; x < MAX_X; x++) {                               // Очищаем самую верхнюю строку
			  gameBoard[MAX_Y - 1][x] = 0;
		  }
		  y--;                                                            // Проверяем эту же строку еще раз (так как в нее упали новые блоки)
	  }
  }
}

// Анимация проигрыша
void GameOverAnim(void) {
  // 1. Прячем текущую (новую) фигуру далеко за пределы экрана,
  // чтобы она не перекрывала красную анимацию своим цветом
  current_y = 100;
  // 2. Плавно заливаем экран красным снизу вверх
  for (int y = 0; y < MAX_Y; y++) {
	  for (int x = 0; x < MAX_X; x++) {
		  gameBoard[y][x] = 7;
	  }
	  DrawGame();
	  UpdateMatrix();
	  HAL_Delay(50); // Чуть ускорили анимацию
  }

  // 3. Небольшая пауза на полностью красном экране
  HAL_Delay(500);

  // 4. Очищаем стакан для новой игры
  for (int y = 0; y < MAX_Y; y++) {
	  for (int x = 0; x < MAX_X; x++) {
		  gameBoard[y][x] = 0;
	  }
  }
}

// Бот-"ИИ": перебирает все повороты и колонки для текущей фигуры,
// на лету укладывает её в копию стакана и оценивает результат простой
// эвристикой (высота стакана, дыры под фигурой, перепад высот колонок,
// собранные линии) - в духе классических Tetris-ботов (Dellacherie/El-Tetris),
// но на целых числах, без float, чтобы не раздувать прошивку на Cortex-M0.
static void ChooseBestMove(void) {
  int16_t best_score = -32000;
  int8_t best_rot = 0;
  int8_t best_x = current_x;

  for (int8_t rot = 0; rot < 4; rot++) {
    for (int8_t x = -3; x < MAX_X + 3; x++) {
      if (CheckCollision(x, MAX_Y, rot)) continue; // Фигура тут не помещается по ширине

      // Находим, на какую строку фигура реально упадет
      int8_t y = MAX_Y;
      while (!CheckCollision(x, y - 1, rot)) y--;

      // Пробуем уложить фигуру в копию стакана
      uint8_t temp[MAX_Y][MAX_X];
      for (int8_t ty = 0; ty < MAX_Y; ty++) {
        for (int8_t tx = 0; tx < MAX_X; tx++) temp[ty][tx] = gameBoard[ty][tx];
      }

      uint16_t piece = tetrominoes[current_id][rot];
      for (int8_t px = 0; px < 4; px++) {
        for (int8_t py = 0; py < 4; py++) {
          if (piece & (1 << (15 - (py * 4 + px)))) {
            int8_t bx = x + px;
            int8_t by = y - py;
            if (bx >= 0 && bx < MAX_X && by >= 0 && by < MAX_Y) temp[by][bx] = 1;
          }
        }
      }

      // Высота каждой колонки и дыры под фигурами
      int8_t heights[MAX_X];
      int16_t holes = 0;
      for (int8_t tx = 0; tx < MAX_X; tx++) {
        int8_t top = -1;
        for (int8_t ty = MAX_Y - 1; ty >= 0; ty--) {
          if (temp[ty][tx] != 0) { top = ty; break; }
        }
        heights[tx] = top + 1;
        for (int8_t ty = 0; ty < top; ty++) {
          if (temp[ty][tx] == 0) holes++;
        }
      }

      int16_t agg_height = 0, bumpiness = 0;
      for (int8_t tx = 0; tx < MAX_X; tx++) {
        agg_height += heights[tx];
        if (tx > 0) {
          int8_t d = heights[tx] - heights[tx - 1];
          bumpiness += (d < 0) ? -d : d;
        }
      }

      int16_t lines = 0;
      for (int8_t ty = 0; ty < MAX_Y; ty++) {
        uint8_t full = 1;
        for (int8_t tx = 0; tx < MAX_X; tx++) {
          if (temp[ty][tx] == 0) { full = 0; break; }
        }
        if (full) lines++;
      }

      int16_t score = (lines * 8) - (agg_height * 4) - (holes * 6) - (bumpiness * 2);

      if (score > best_score) {
        best_score = score;
        best_rot = rot;
        best_x = x;
      }
    }
  }

  target_rot = best_rot;
  target_x = best_x;
}

void SpawnPiece(void) {
  // 1. Генерируем параметры для новой фигуры
  current_id = rand() % 7;
  current_rotation = 0;
  current_x = 2;
  current_y = MAX_Y;

  ChooseBestMove(); // Вместо случайной цели - осознанный выбор поворота и колонки

  // 2. Проверяем, есть ли место на поле
  if (CheckCollision(current_x, MAX_Y - 1, current_rotation)) {
	  // Места нет - запускаем красивый финал (фигура прячется на Y=100)
	  GameOverAnim();

	  // 3. ИСПРАВЛЕНИЕ: После очистки стакана генерируем фигуру заново,
	  // чтобы она появилась прямо над экраном, а не падала с высоты 100!
	  current_id = rand() % 7;
	  current_rotation = 0;
	  current_x = 2;
	  current_y = MAX_Y;
	  ChooseBestMove();
  }
}

// Пошагово ведет фигуру к цели, выбранной в ChooseBestMove (поворот, затем сдвиг)
void BotMove(void) {
  // Сначала пытаемся повернуть фигуру, если цель еще не достигнута
  if (current_rotation != target_rot) {
	  int8_t next_rot = (current_rotation + 1) % 4;
	  if (!CheckCollision(current_x, current_y, next_rot)) {
		  current_rotation = next_rot;
	  } else {
		  target_rot = current_rotation; // Уперлись — отменяем план поворота
	  }
  }
  // Если повернули как надо, начинаем двигаться по горизонтали
  else if (current_x < target_x) {
	  if (!CheckCollision(current_x + 1, current_y, current_rotation)) {
		  current_x++;
	  } else {
		  target_x = current_x; // Уперлись в стену или блок — остаемся тут
	  }
  }
  else if (current_x > target_x) {
	  if (!CheckCollision(current_x - 1, current_y, current_rotation)) {
		  current_x--;
	  } else {
		  target_x = current_x;
	  }
  }
}
// Собранные линии вспыхивают белым и плавно гаснут, прежде чем исчезнуть
static void LineClearAnim(void) {
  uint16_t full_rows = 0;
  for (int y = 0; y < MAX_Y; y++) {
	  uint8_t full = 1;
	  for (int x = 0; x < MAX_X; x++) {
		  if (gameBoard[y][x] == 0) { full = 0; break; }
	  }
	  if (full) full_rows |= (1 << y);
  }
  if (!full_rows) return;

  const uint8_t levels[] = {35, 35, 35, 28, 21, 14, 7, 0}; // Вспышка ~100 мс и затухание
  DrawGame();
  for (uint8_t s = 0; s < sizeof(levels); s++) {
	  for (int y = 0; y < MAX_Y; y++) {
		  if (!(full_rows & (1 << y))) continue;
		  for (int x = 0; x < MAX_X; x++) SetPixel(x, y, levels[s], levels[s], levels[s]);
	  }
	  UpdateMatrix();
	  HAL_Delay(40);
  }
}

#define TETRIS_BOT_TICKS     2   // Бот поворачивает/сдвигает фигуру раз в 2 тика (100 мс)
#define TETRIS_GRAVITY_TICKS 5   // Фигура падает на строку раз в 5 тиков (250 мс)

// Главный игровой тик
void GameTick(void) {
  static uint8_t bot_tick = 0;

  if (current_rotation != target_rot || current_x != target_x) {
	  // Пока бот не довел фигуру до выбранного места, она не падает - иначе при высоком
	  // стакане фигура ложилась по пути раньше, чем бот успевал ее довернуть и додвинуть
	  if (++bot_tick >= TETRIS_BOT_TICKS) {
		  bot_tick = 0;
		  BotMove();
	  }
	  game_tick_counter = 0;
  } else if (++game_tick_counter >= TETRIS_GRAVITY_TICKS) {
	  game_tick_counter = 0;

	  if (!CheckCollision(current_x, current_y - 1, current_rotation)) {
		  current_y--;
	  } else {
		  LockPiece();
		  LineClearAnim();
		  ClearLines();
		  SpawnPiece();
	  }
  }

  DrawGame();
  UpdateMatrix();
}

static uint8_t Snake_Occupies(int8_t x, int8_t y) {
  for (int i = 0; i < snake_len; i++) {
	  if (snake[i].x == x && snake[i].y == y) return 1;
  }
  return 0;
}

// Еда в случайной свободной клетке. Выбираем среди реально свободных клеток, а не
// "кидаем кубик, пока не попадем" - иначе на почти заполненном поле цикл крутился
// бы долго, а на полностью заполненном - вечно. Возвращает 0, если места нет.
uint8_t Snake_SpawnFood(void) {
  uint8_t free_count = MAX_X * MAX_Y - snake_len;
  if (free_count == 0) return 0;
  uint8_t pick = rand() % free_count;
  for (int8_t y = 0; y < MAX_Y; y++) {
	  for (int8_t x = 0; x < MAX_X; x++) {
		  if (Snake_Occupies(x, y)) continue;
		  if (pick == 0) {
			  food.x = x;
			  food.y = y;
			  return 1;
		  }
		  pick--;
	  }
  }
  return 0;
}

// Сброс и инициализация игры Змейка
void Snake_Init(void) {
  snake_len = 3;
  // Начальное положение змейки по центру
  snake[0].x = 3; snake[0].y = 5; // Голова
  snake[1].x = 2; snake[1].y = 5;
  snake[2].x = 1; snake[2].y = 5; // Хвост

  dir_x = 1; // Движемся вправо
  dir_y = 0;

  Snake_SpawnFood();
}

// Проверка: безопасна ли клетка для шага?
uint8_t Snake_IsSafe(int8_t x, int8_t y) {
  // Выход за границы поля
  if (x < 0 || x >= MAX_X || y < 0 || y >= MAX_Y) return 0;

  // Врезание в себя (не проверяем самый последний сегмент хвоста, так как он уедет)
  for (int i = 0; i < snake_len - 1; i++) {
	  if (snake[i].x == x && snake[i].y == y) return 0;
  }
  return 1;
}

// Сколько клеток окажется доступно голове, если она шагнет в (sx, sy). Тело (кроме
// хвоста, который уедет) считаем стеной и "заливаем" поле от новой головы.
static uint8_t Snake_FreeArea(int8_t sx, int8_t sy) {
  uint8_t occ[MAX_Y][MAX_X] = {0}; // 0 - свободно, 1 - тело, 2 - достижимо
  for (int i = 0; i < snake_len - 1; i++) occ[snake[i].y][snake[i].x] = 1;
  occ[sy][sx] = 2;

  uint8_t area = 0, changed = 1;
  while (changed) {
	  changed = 0;
	  for (int8_t y = 0; y < MAX_Y; y++) {
		  for (int8_t x = 0; x < MAX_X; x++) {
			  if (occ[y][x] != 0) continue;
			  if ((x > 0 && occ[y][x - 1] == 2) || (x < MAX_X - 1 && occ[y][x + 1] == 2) ||
				  (y > 0 && occ[y - 1][x] == 2) || (y < MAX_Y - 1 && occ[y + 1][x] == 2)) {
				  occ[y][x] = 2;
				  area++;
				  changed = 1;
			  }
		  }
	  }
  }
  return area;
}

// Логика выбора направления для Авто-Бота: идем к еде, но только туда, где
// после хода останется места не меньше длины змейки - чтобы не заезжать в тупики
void Snake_BotLogic(void) {
  Point head = snake[0];

  // Возможные направления: Вверх, Вниз, Влево, Вправо
  int8_t dx[4] = {0, 0, -1, 1};
  int8_t dy[4] = {1, -1, 0, 0};

  int best_dir = -1, min_dist = 999;     // Лучший "просторный" ход к еде
  int roomiest_dir = -1, max_area = -1;  // Запасной вариант: ход с максимумом места

  for (int i = 0; i < 4; i++) {
	  if (dx[i] == -dir_x && dy[i] == -dir_y) continue; // Нельзя разворачиваться на 180 градусов

	  int8_t next_x = head.x + dx[i];
	  int8_t next_y = head.y + dy[i];
	  if (!Snake_IsSafe(next_x, next_y)) continue;

	  int area = Snake_FreeArea(next_x, next_y);
	  int dist = abs(food.x - next_x) + abs(food.y - next_y); // Манхэттенское расстояние до еды

	  if (area >= snake_len && dist < min_dist) {
		  min_dist = dist;
		  best_dir = i;
	  }
	  if (area > max_area) {
		  max_area = area;
		  roomiest_dir = i;
	  }
  }

  if (best_dir == -1) best_dir = roomiest_dir;
  if (best_dir != -1) {
	  dir_x = dx[best_dir];
	  dir_y = dy[best_dir];
  }
}

// Отрисовка змейки с общей яркостью pct (%): голова красная, тело зеленое
// с градиентом от яркой шеи к тусклому хвосту - так видно, куда она ползет
static void Snake_Draw(uint8_t pct) {
  ClearScreen();
  SetPixel(food.x, food.y, 0, 0, 40 * pct / 100); // Приманка (синяя)
  for (int i = 1; i < snake_len; i++) {
	  uint8_t g = 8 + 22 * (snake_len - 1 - i) / (snake_len - 1);
	  SetPixel(snake[i].x, snake[i].y, 0, g * pct / 100, 0);
  }
  SetPixel(snake[0].x, snake[0].y, 40 * pct / 100, 0, 0);
  UpdateMatrix();
}

// Конец игры: вместо резких красных вспышек на весь экран змейка плавно гаснет
void Snake_GameOverAnim(void) {
  for (int8_t pct = 90; pct >= 0; pct -= 10) {
	  Snake_Draw(pct);
	  HAL_Delay(60);
  }
  HAL_Delay(300);
  Snake_Init(); // Перезапускаем игру
}

// Главный тик Змейки
void Snake_Tick(void) {
  Snake_BotLogic(); // Бот делает выбор

  int8_t new_x = snake[0].x + dir_x;
  int8_t new_y = snake[0].y + dir_y;

  // Если ходить больше некуда — проигрыш
  if (!Snake_IsSafe(new_x, new_y)) {
	  Snake_GameOverAnim();
	  return;
  }

  uint8_t ate_food = (new_x == food.x && new_y == food.y);
  if (ate_food && snake_len < SNAKE_MAX_LEN) snake_len++;

  // Двигаем тело (каждый сегмент занимает место предыдущего) и голову
  for (int i = snake_len - 1; i > 0; i--) {
	  snake[i] = snake[i - 1];
  }
  snake[0].x = new_x;
  snake[0].y = new_y;

  // Новую еду ставим только после сдвига тела, иначе она могла появиться под головой
  if (ate_food && !Snake_SpawnFood()) {
	  // Змейка заполнила всё поле - победа! Плавно гасим и начинаем заново
	  Snake_GameOverAnim();
	  return;
  }

  Snake_Draw(100);
}

// --- ИНИЦИАЛИЗАЦИЯ ТЕТРИСА ---
void Tetris_Init(void) {
  for(int y = 0; y < MAX_Y; y++) {
	  for(int x = 0; x < MAX_X; x++) {
		  gameBoard[y][x] = 0;
	  }
  }
  SpawnPiece();
}

//------------------------------ примечания --------------------------------------------//


