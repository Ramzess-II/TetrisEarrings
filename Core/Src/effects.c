#include "effects.h"
//----------------------- переменные из других файлов --------------------------------//

//----------------------- переменные из этого файла ----------------------------------//
static uint8_t heart_tick = 0;   // Кадр внутри цикла сердцебиения
static uint8_t heart_level = 0;  // Текущая "сила" удара, 0..100
static uint8_t heart_target = 0; // До какой силы сейчас разгоняется удар (0 - затухание)

//------------------------------ функции ---------------------------------------------//
void DrawSmiley(void) {                                                 // Рисуем тестовый смайлик
    ClearScreen();

    // Рисуем глаза (Green)
    // Координаты X (от 0 до 5), Y (от 0 до 9, где 0 - это самый низ)

    // Левый глаз
    SetPixel(1, 7, 0, 20, 0);
    SetPixel(1, 6, 0, 20, 0);


    // Правый глаз
    SetPixel(4, 7, 0, 20, 0);
    SetPixel(4, 6, 0, 20, 0);

    // Рисуем улыбку (красным цветом)
    SetPixel(0, 4, 20, 0, 0); // Левый край улыбки
    SetPixel(1, 3, 20, 0, 0);
    SetPixel(2, 2, 20, 0, 0); // Центр улыбки
    SetPixel(3, 2, 20, 0, 0); // Центр улыбки
    SetPixel(4, 3, 20, 0, 0);
    SetPixel(5, 4, 20, 0, 0); // Правый край улыбки
}

// Функция для отрисовки сердца с заданной яркостью (от 0 до 255)
void DrawHeart(uint8_t brightness) {
    ClearScreen(); // Очищаем буфер

    // Задаем цвет (чисто красный).
    // Если хочешь розовый, можно добавить немного синего: b = brightness / 3;
    uint8_t r = brightness;
    uint8_t g = 0;
    uint8_t b = 0;

    // Рисуем верхушки (дуги) сердца
    SetPixel(1, 7, r, g, b);
    SetPixel(4, 7, r, g, b);

    // Верхняя широкая часть
    SetPixel(0, 6, r, g, b);
    SetPixel(1, 6, r, g, b);
    SetPixel(2, 6, r, g, b);
    SetPixel(3, 6, r, g, b);
    SetPixel(4, 6, r, g, b);
    SetPixel(5, 6, r, g, b);

    // Средняя широкая часть
    SetPixel(0, 5, r, g, b);
    SetPixel(1, 5, r, g, b);
    SetPixel(2, 5, r, g, b);
    SetPixel(3, 5, r, g, b);
    SetPixel(4, 5, r, g, b);
    SetPixel(5, 5, r, g, b);

    // Сужение к низу
    SetPixel(1, 4, r, g, b);
    SetPixel(2, 4, r, g, b);
    SetPixel(3, 4, r, g, b);
    SetPixel(4, 4, r, g, b);

    // Самый низ (острие)
    SetPixel(2, 3, r, g, b);
    SetPixel(3, 3, r, g, b);
}

// --- ТИК СЕРДЦА: ритм "тук-тук - пауза", как у настоящего сердца ---
#define HEART_CYCLE      36  // Длина цикла в кадрах по 30 мс (~1.1 с, спокойный пульс)
#define HEART_BEAT2_TICK 8   // Второй, более слабый удар через ~240 мс после первого
#define HEART_MIN        5   // Яркость между ударами (сердце тлеет, а не гаснет)
#define HEART_MAX        60  // Яркость на пике удара

void Heart_Tick(void) {
    if (heart_tick == 0) heart_target = 100;               // "Тук"
    if (heart_tick == HEART_BEAT2_TICK) heart_target = 70;  // "тук"

    if (heart_target > heart_level) {
        // Быстрый, но плавный подъем (за ~5 кадров), а не скачок за один кадр
        heart_level += (heart_target - heart_level + 1) / 2;
        if (heart_level + 2 >= heart_target) {
            heart_level = heart_target;
            heart_target = 0;
        }
    } else {
        heart_level = heart_level * 85 / 100; // Мягкое затухание после удара
    }
    heart_tick = (heart_tick + 1) % HEART_CYCLE;

    // Квадратичная кривая: глаз воспринимает яркость светодиода нелинейно,
    // с ней затухание выглядит ровным, без резкого "провала" внизу
    uint8_t brightness = HEART_MIN + (uint16_t)heart_level * heart_level * (HEART_MAX - HEART_MIN) / 10000;
    DrawHeart(brightness);
    UpdateMatrix();
}

// --- АНИМАЦИЯ ПЕРЕХОДА (ШТОРКА) ---
void ModeTransition(void) {
    // Плавно стираем экран сверху вниз
    for (int y = MAX_Y - 1; y >= 0; y--) {
        for (int x = 0; x < MAX_X; x++) {
            SetPixel(x, y, 0, 0, 0);
        }
        UpdateMatrix();
        HAL_Delay(40); // Задержка для плавности шторки
    }
    HAL_Delay(300); // Пауза в полной темноте перед новым режимом
}

// --- АНИМАЦИЯ ВЫКЛЮЧЕНИЯ ("СХЛОПЫВАНИЕ", КАК У СТАРЫХ ЭЛТ-ТЕЛЕВИЗОРОВ) ---
// Экран стягивается по вертикали в узкую полосу, затем по горизонтали - в яркую
// точку по центру, которая вспыхивает и гаснет. Вызывается один раз перед тем,
// как окончательно погасить матрицу и снять питание.
void ShutdownAnim(void) {
    const uint8_t r = 18, g = 26, b = 18; // Холодноватое бело-зеленое свечение, как у люминофора ЭЛТ

    // 1. Схлопываем экран по вертикали к двум центральным строкам (4 и 5)
    for (int8_t h = MAX_Y / 2 - 1; h >= 0; h--) {
        ClearScreen();
        for (int8_t y = 0; y < MAX_Y; y++) {
            int8_t dist = (y <= 4) ? (4 - y) : (y - 5);
            if (dist <= h) {
                for (int8_t x = 0; x < MAX_X; x++) SetPixel(x, y, r, g, b);
            }
        }
        UpdateMatrix();
        HAL_Delay(35);
    }

    // 2. Стягиваем получившуюся полосу по горизонтали к центру (колонки 2 и 3)
    for (int8_t w = MAX_X / 2 - 1; w >= 0; w--) {
        ClearScreen();
        for (int8_t x = 0; x < MAX_X; x++) {
            int8_t dist = (x <= 2) ? (2 - x) : (x - 3);
            if (dist <= w) {
                SetPixel(x, 4, r, g, b);
                SetPixel(x, 5, r, g, b);
            }
        }
        UpdateMatrix();
        HAL_Delay(35);
    }

    // 3. Короткая яркая вспышка получившейся точки...
    SetPixel(2, 4, 45, 65, 45); SetPixel(3, 4, 45, 65, 45);
    SetPixel(2, 5, 45, 65, 45); SetPixel(3, 5, 45, 65, 45);
    UpdateMatrix();
    HAL_Delay(60);

    // 4. ...и плавное угасание точки в полную темноту
    for (uint8_t fade = 5; fade > 0; fade--) {
        uint8_t fr = (r * fade) / 5, fg = (g * fade) / 5, fb = (b * fade) / 5;
        SetPixel(2, 4, fr, fg, fb); SetPixel(3, 4, fr, fg, fb);
        SetPixel(2, 5, fr, fg, fb); SetPixel(3, 5, fr, fg, fb);
        UpdateMatrix();
        HAL_Delay(40);
    }

    ClearScreen();
    UpdateMatrix();
}

// ================= РЕЖИМ: ОГОНЬ (Динамичный, с отрывом пламени) =================
// Огонь делит память с другими режимами - без очистки первые кадры показывали бы их остатки
void Fire_Init(void) {
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) heat_map[y][x] = 0;
    }
}

void Fire_Tick(void) {
    // 1. Остывание и движение вверх (читаем сверху вниз)
    for (int y = MAX_Y - 1; y >= 1; y--) {
        for (int x = 0; x < MAX_X; x++) {
            int from_x = x;

            // Виляем влево/вправо только с вероятностью 25%
            if (rand() % 4 == 0) {
                from_x = x + (rand() % 3) - 1;
                if (from_x < 0) from_x = 0;
                if (from_x >= MAX_X) from_x = MAX_X - 1;
            }

            int heat = heat_map[y - 1][from_x];

            // Прогрессивное остывание
            int cooling = rand() % 4;
            cooling += y;

            // Ледяной потолок
            if (y >= MAX_Y - 2) {
                cooling += 20;
            }

            if (heat > cooling) {
                heat_map[y][x] = heat - cooling;
            } else {
                heat_map[y][x] = 0;
            }
        }
    }

    // 2. АГРЕССИВНОЕ остывание дна (чтобы пламя отрывалось)
    for (int x = 0; x < MAX_X; x++) {
        // Остужаем на случайную величину от 10 до 20 за кадр (раньше было всего 5)
        int bottom_cooling = 10 + (rand() % 10);
        if (heat_map[0][x] > bottom_cooling) {
            heat_map[0][x] -= bottom_cooling;
        } else {
            heat_map[0][x] = 0;
        }
    }

    // 3. Рваная генерация искр
    // Даем 40% шанс на то, что кадр будет "пустым".
    // В эти моменты пламя как раз будет отрываться от земли и улетать вверх!
    if (rand() % 100 < 60) {
        int sparks_count = 1 + (rand() % 2); // 1 или 2 узких очага
        for (int i = 0; i < sparks_count; i++) {
            int spark_x = rand() % MAX_X;
            // Делаем искру чуть ярче (60-89), чтобы она успела пролететь высоко, прежде чем потухнет
            heat_map[0][spark_x] = 60 + (rand() % 30);
        }
    }

    // 4. Рендер в цвета
    ClearScreen();
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) {
            uint8_t h = heat_map[y][x];
            if (h > 0) {
                uint8_t r = h;
                // Желтизна только в самых горячих точках у основания (h > 40)
                uint8_t g = (h > 40) ? (h - 40) : 0;
                uint8_t b = 0;

                SetPixel(x, y, r, g, b);
            }
        }
    }
    UpdateMatrix();
}

// ================= РЕЖИМ: МАТРИЦА =================
void Matrix_Init(void) {
    for(int x = 0; x < MAX_X; x++) {
        m_heads[x] = -1; // -1 означает, что в колонке пока нет падающей капли
        for(int y = 0; y < MAX_Y; y++) m_grid[y][x] = 0;
    }
}

// ================= РЕЖИМ: МАТРИЦА (Только зеленый) =================
// Вызывается раз в 40 мс. Каждая капля падает со своей скоростью (раз в 2..4 кадра),
// поэтому быстрые капли оставляют длинный след, медленные - короткий: появляется глубина.
void Matrix_Tick(void) {
    // 1. Плавное затухание старых следов
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) {
            if (m_grid[y][x] >= 3) m_grid[y][x] -= 3; // Скорость исчезновения хвоста
            else m_grid[y][x] = 0;
        }
    }

    // 2. Движение капель вниз
    for (int x = 0; x < MAX_X; x++) {
        if (m_heads[x] >= 0) {
            if (--m_wait[x] == 0) {
                m_wait[x] = m_speed[x];
                m_grid[m_heads[x]][x] = 60; // Голова уходит ниже, оставляя за собой яркий след
                m_heads[x]--;
            }
        } else if (rand() % 24 == 0) {      // Шанс появления новой капли сверху
            m_heads[x] = MAX_Y - 1;
            m_speed[x] = 2 + rand() % 3;
            m_wait[x] = m_speed[x];
        }
    }

    // 3. Рендер: зеленый след и голова чуть другого, салатового оттенка зеленого
    ClearScreen();
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) {
            uint8_t val = m_grid[y][x];
            if (val > 0) SetPixel(x, y, 0, val, 0);
        }
    }
    for (int x = 0; x < MAX_X; x++) {
        if (m_heads[x] >= 0) SetPixel(x, m_heads[x], 14, 70, 0);
    }
    UpdateMatrix();
}

// ================= РЕЖИМ: ЗВЕЗДНОЕ НЕБО =================
void Stars_Init(void) {
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) {
            st_bright[y][x] = 0;
            st_state[y][x] = 0;
        }
    }
}

#define STAR_RISING  0x80  // Флаг в st_state: звезда еще разгорается
#define STAR_COLOR   0x07  // Младшие биты st_state: оттенок звезды (1..3), 0 - клетка пустая

void Stars_Tick(void) {
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) {
            uint8_t s = st_state[y][x];

            if (s == 0) {
                // Новая звезда появляется редко (0.3% на клетку за кадр) и с нулевой яркости
                if (rand() % 1000 < 3) {
                    // Выбираем оттенок: 1 (Красный), 2 (Синий), 3 (Фиолетовый)
                    st_state[y][x] = (1 + (rand() % 3)) | STAR_RISING;
                    st_bright[y][x] = 0;
                }
            } else if (s & STAR_RISING) {
                // Быстро, но плавно разгорается и в случайный момент на пике начинает гаснуть
                st_bright[y][x] += 8;
                if (st_bright[y][x] >= 72 || (st_bright[y][x] >= 40 && rand() % 3 == 0)) {
                    st_state[y][x] = s & STAR_COLOR;
                }
            } else {
                // Медленно гаснет: чем тусклее, тем медленнее - глазу это кажется ровным угасанием
                uint8_t b = st_bright[y][x];
                b -= b / 12 + 1;
                if (b < 2) {
                    st_bright[y][x] = 0;
                    st_state[y][x] = 0; // Звезда погасла, клетка свободна
                } else {
                    st_bright[y][x] = b;
                }
            }
        }
    }

    // Отрисовка
    ClearScreen();
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) {
            uint8_t color = st_state[y][x] & STAR_COLOR;
            if (color == 0) continue;
            uint8_t b = st_bright[y][x];
            if (color == 1)      SetPixel(x, y, b, 0, b / 6);      // Красный
            else if (color == 2) SetPixel(x, y, b / 6, 0, b);      // Синий
            else                 SetPixel(x, y, b / 2, 0, b);      // Фиолетовый
        }
    }
    UpdateMatrix();
}

// ================= Вспомогательная функция для Радуги =================
// Переводит позицию (0-255) в цвет RGB.
void ColorWheel(uint8_t pos, uint8_t *r, uint8_t *g, uint8_t *b) {
    pos = 255 - pos;
    if (pos < 85) {
        *r = 255 - pos * 3;
        *g = 0;
        *b = pos * 3;
    } else if (pos < 170) {
        pos -= 85;
        *r = 0;
        *g = pos * 3;
        *b = 255 - pos * 3;
    } else {
        pos -= 170;
        *r = pos * 3;
        *g = 255 - pos * 3;
        *b = 0;
    }
    // Приглушаем яркость в 8 раз, чтобы серьги не выжгли глаза (получаем ~12% яркости)
    *r = *r / 8;
    *g = *g / 8;
    *b = *b / 8;
}

// ================= РЕЖИМ: РАДУЖНАЯ ВОЛНА =================
static uint8_t rainbow_offset = 0; // Сдвиг волны (глобальная переменная, памяти почти не ест)

void Rainbow_Tick(void) {
    rainbow_offset += 3; // Скорость движения волны

    ClearScreen();
    for (int y = 0; y < MAX_Y; y++) {
        for (int x = 0; x < MAX_X; x++) {
            uint8_t r, g, b;

            // Математика диагонали: умножаем координаты на "ширину" полосы
            uint8_t pixel_hue = (x * 20) + (y * 20) + rainbow_offset;

            ColorWheel(pixel_hue, &r, &g, &b);
            SetPixel(x, y, r, g, b);
        }
    }
    UpdateMatrix();
}

// Функция для случайного цвета при ударе
void ChangeBallColor(uint8_t idx) {
    uint8_t c = rand() % 6;
    if (c == 0) { balls_data[idx].r = 40; balls_data[idx].g = 0;  balls_data[idx].b = 0;  }
    else if (c == 1) { balls_data[idx].r = 0;  balls_data[idx].g = 40; balls_data[idx].b = 0;  }
    else if (c == 2) { balls_data[idx].r = 0;  balls_data[idx].g = 0;  balls_data[idx].b = 40; }
    else if (c == 3) { balls_data[idx].r = 30; balls_data[idx].g = 30; balls_data[idx].b = 0;  }
    else if (c == 4) { balls_data[idx].r = 30; balls_data[idx].g = 0;  balls_data[idx].b = 30; }
    else if (c == 5) { balls_data[idx].r = 0;  balls_data[idx].g = 30; balls_data[idx].b = 30; }
}

// ================= ФУНКЦИЯ ПЛАВНОЙ ОТРИСОВКИ МЯЧИКА (Anti-Aliasing) =================
void DrawSmoothBall(int16_t x, int16_t y, uint8_t r, uint8_t g, uint8_t b) {
    // "Пол"-деление и остаток вместо обычных / и % — те округляют к нулю и для
    // отрицательных x/y дают отрицательный остаток, из-за чего rx/ry (uint8_t)
    // заворачиваются в огромные значения и веса w00..w11 вылетают за 0..100.
    int16_t px16 = x / 100;
    int16_t rx16 = x % 100;
    if (rx16 < 0) { rx16 += 100; px16--; }

    int16_t py16 = y / 100;
    int16_t ry16 = y % 100;
    if (ry16 < 0) { ry16 += 100; py16--; }

    int8_t px = (int8_t)px16;     // Основной пиксель X
    int8_t py = (int8_t)py16;     // Основной пиксель Y
    uint8_t rx = (uint8_t)rx16;   // Смещение от 0 до 99
    uint8_t ry = (uint8_t)ry16;   // Смещение от 0 до 99

    // Вычисляем процент свечения (от 0 до 100) для 4 соседних светодиодов
    uint8_t w00 = ((100 - rx) * (100 - ry)) / 100; // Левый верхний
    uint8_t w10 = (rx * (100 - ry)) / 100;         // Правый верхний
    uint8_t w01 = ((100 - rx) * ry) / 100;         // Левый нижний
    uint8_t w11 = (rx * ry) / 100;                 // Правый нижний

    // Отрисовываем 4 пикселя, пропорционально распределяя яркость цвета. AddPixel складывает
    // свет с уже нарисованным, поэтому перекрывшиеся мячики не "выедают" друг друга.
    if (w00 > 0) AddPixel(px,     py,     (r * w00)/100, (g * w00)/100, (b * w00)/100);
    if (w10 > 0) AddPixel(px + 1, py,     (r * w10)/100, (g * w10)/100, (b * w10)/100);
    if (w01 > 0) AddPixel(px,     py + 1, (r * w01)/100, (g * w01)/100, (b * w01)/100);
    if (w11 > 0) AddPixel(px + 1, py + 1, (r * w11)/100, (g * w11)/100, (b * w11)/100);
}

// ================= РЕЖИМ: ПИНГ-ПОНГ =================
void Balls_Init(void) {
    balls_data[0].x = 100; balls_data[0].y = 100;
    balls_data[0].dx = 12; balls_data[0].dy = 18;
    ChangeBallColor(0);

    balls_data[1].x = 400; balls_data[1].y = 200;
    balls_data[1].dx = -16; balls_data[1].dy = 12;
    ChangeBallColor(1);

    balls_data[2].x = 200; balls_data[2].y = 700;
    balls_data[2].dx = 14; balls_data[2].dy = -20;
    ChangeBallColor(2);
}

void Balls_Tick(void) {
    int16_t max_x = (MAX_X - 1) * 100;
    int16_t max_y = (MAX_Y - 1) * 100;

    // 1. Двигаем мячики и отбиваем от стен
    for (int i = 0; i < 3; i++) {
        balls_data[i].x += balls_data[i].dx;
        balls_data[i].y += balls_data[i].dy;

        uint8_t bounced = 0;

        if (balls_data[i].x <= 0) {
            balls_data[i].x = 0;
            balls_data[i].dx = -balls_data[i].dx;
            bounced = 1;
        } else if (balls_data[i].x >= max_x) {
            balls_data[i].x = max_x;
            balls_data[i].dx = -balls_data[i].dx;
            bounced = 1;
        }

        if (balls_data[i].y <= 0) {
            balls_data[i].y = 0;
            balls_data[i].dy = -balls_data[i].dy;
            bounced = 1;
        } else if (balls_data[i].y >= max_y) {
            balls_data[i].y = max_y;
            balls_data[i].dy = -balls_data[i].dy;
            bounced = 1;
        }

        if (bounced) ChangeBallColor(i);
    }

    // 2. Проверяем столкновения друг с другом
    for (int i = 0; i < 3; i++) {
        for (int j = i + 1; j < 3; j++) {
            int16_t dist_x = (balls_data[i].x > balls_data[j].x) ? (balls_data[i].x - balls_data[j].x) : (balls_data[j].x - balls_data[i].x);
            int16_t dist_y = (balls_data[i].y > balls_data[j].y) ? (balls_data[i].y - balls_data[j].y) : (balls_data[j].y - balls_data[i].y);

            // Сталкиваем, только если мячики сближаются. Тогда после обмена скоростями они
            // сами разлетаются в следующих кадрах, и не нужно рывком расталкивать их на
            // целый пиксель (раньше от этого мячики заметно дергались в момент удара).
            int16_t rel_x = balls_data[i].x - balls_data[j].x;
            int16_t rel_y = balls_data[i].y - balls_data[j].y;
            int16_t rel_dx = balls_data[i].dx - balls_data[j].dx;
            int16_t rel_dy = balls_data[i].dy - balls_data[j].dy;
            int32_t approach = (int32_t)rel_x * rel_dx + (int32_t)rel_y * rel_dy;

            if (dist_x < 100 && dist_y < 100 && approach < 0) {
                int16_t temp_dx = balls_data[i].dx;
                int16_t temp_dy = balls_data[i].dy;
                balls_data[i].dx = balls_data[j].dx;
                balls_data[i].dy = balls_data[j].dy;
                balls_data[j].dx = temp_dx;
                balls_data[j].dy = temp_dy;

                ChangeBallColor(i);
                ChangeBallColor(j);
            }
        }
    }

    // 3. Плавная отрисовка
    ClearScreen();
    for (int i = 0; i < 3; i++) {
        // Вместо одного грубого пикселя рисуем сглаженный субпиксельный мячик!
        DrawSmoothBall(balls_data[i].x, balls_data[i].y, balls_data[i].r, balls_data[i].g, balls_data[i].b);
    }
    UpdateMatrix();
}

// ================= РЕЖИМ: СНЕГОПАД =================
#define SNOW_FLAKES       8   // Сколько снежинок может лететь одновременно
#define SNOW_PILE_ROWS    3   // Сугроб растет максимум на 3 нижние строки
#define SNOW_CELL_FULL    60  // Сколько "снега" вмещает одна клетка сугроба
#define SNOW_FADE_STEP    10  // На сколько % за кадр легшая снежинка гаснет (10 кадров = 0.3 с)
#define SNOW_DROP         2   // Сколько снега за кадр растворения снежинка отдает сугробу (итого 20)
#define SNOW_SLOPE        20  // При таком перепаде высот соседних колонок снег осыпается вбок
#define SNOW_SPAWN_MIN    8   // Пауза между снежинками: от 8 кадров (0.24 с)...
#define SNOW_SPAWN_MAX    24  // ...до 24 кадров (0.72 с)
#define SNOW_SPEED_MIN    7   // Скорость падения: от 7 до 11 субпикселей за кадр
#define SNOW_SPEED_MAX    11  // (строка за 0.3..0.5 с) - у каждой снежинки своя
#define SNOW_DRIFT_CHANCE 3   // На каждой строке снежинка с шансом 1 из N сдвигается в соседнюю колонку
#define SNOW_STEP_FADE    30  // Какую часть (%) шага на строку вниз светодиоды перетекают; остальное время снежинка стоит четко в своей клетке
#define SNOW_FLAKE_LUM    45  // Яркость снежинки

// Скорость таяния строк сугроба: клетка теряет единицу снега с шансом 1 из N за кадр.
// Нижняя строка тает медленнее всех, верхняя - быстрее всех.
static const uint8_t snow_melt_chance[SNOW_PILE_ROWS] = {60, 25, 7};

void Snow_Init(void) {
    for (int i = 0; i < SNOW_FLAKES; i++) snow_flakes[i].active = 0;
    for (int y = 0; y < SNOW_PILE_ROWS; y++) {
        for (int x = 0; x < MAX_X; x++) snow_pile[y][x] = 0; // При старте сугроба нет - он намерзает постепенно
    }
    snow_next_spawn = 0; // Первая снежинка - сразу
}

// Сколько нижних строк в колонке уже заполнено снегом целиком
static uint8_t SnowGroundLevel(int8_t x) {
    if (x < 0 || x >= MAX_X) return 0;
    uint8_t level = 0;
    while (level < SNOW_PILE_ROWS && snow_pile[level][x] >= SNOW_CELL_FULL) level++;
    return level;
}

// Насыпаем снег в колонку: сначала в нижнюю строку, излишек - строкой выше
static void SnowDeposit(int8_t x, uint8_t amount) {
    if (x < 0 || x >= MAX_X) return;
    for (uint8_t row = 0; row < SNOW_PILE_ROWS; row++) {
        uint8_t room = SNOW_CELL_FULL - snow_pile[row][x];
        if (amount <= room) {
            snow_pile[row][x] += amount;
            return;
        }
        snow_pile[row][x] = SNOW_CELL_FULL;
        amount -= room;
    }
}

// Снимаем единицу снега с верхушки колонки (для осыпания вбок)
static void SnowTakeTop(int8_t x) {
    for (int8_t row = SNOW_PILE_ROWS - 1; row >= 0; row--) {
        if (snow_pile[row][x] > 0) {
            snow_pile[row][x]--;
            return;
        }
    }
}

// Строка, в которую снежинка спускается на текущем шаге: y лежит в (seg*100, seg*100+100].
// При y = seg*100+100 она еще целиком в строке seg+1, при y = seg*100 - уже целиком в строке seg.
static int16_t SnowSegment(int16_t y) {
    return (y + 99) / 100 - 1; // y всегда >= 0, деление безопасно
}

// На новой строке снежинка иногда сдвигается в соседнюю колонку - снег падает хаотично.
// Сдвиг запрещен, если в той колонке сугроб уже выше строки, куда спускаемся.
static void SnowPickNext(uint8_t i, int16_t seg) {
    int8_t nx = snow_flakes[i].x;
    if (rand() % SNOW_DRIFT_CHANCE == 0) nx += (rand() & 1) ? 1 : -1;
    if (nx < 0 || nx >= MAX_X || SnowGroundLevel(nx) > seg) nx = snow_flakes[i].x;
    snow_flakes[i].nx = nx;
}

// Добавляем снежинку в буфер яркости. Большую часть шага она стоит четко в своей клетке,
// и только в середине шага (SNOW_STEP_FADE %) светодиоды плавно перетекают из клетки
// (x, seg+1) в клетку (nx, seg) - без размазывания на несколько клеток.
static void SnowDrawFlake(uint8_t lum[MAX_Y][MAX_X], uint8_t i, uint8_t intensity) {
    int16_t seg = SnowSegment(snow_flakes[i].y);
    int16_t frac = snow_flakes[i].y - seg * 100; // 1..100, 100 - целиком в верхней клетке

    int16_t w = (frac - (50 - SNOW_STEP_FADE / 2)) * 100 / SNOW_STEP_FADE; // Доля верхней клетки, %
    if (w < 0) w = 0;
    else if (w > 100) w = 100;

    uint8_t up = intensity * w / 100;
    uint8_t parts[2] = {intensity - up, up};
    int8_t cols[2] = {snow_flakes[i].nx, snow_flakes[i].x};
    for (uint8_t k = 0; k < 2; k++) {
        int16_t r = seg + k;
        if (r >= 0 && r < MAX_Y && parts[k] > 0) {
            uint16_t sum = lum[r][cols[k]] + parts[k];
            lum[r][cols[k]] = (sum > 255) ? 255 : sum;
        }
    }
}

void Snow_Tick(void) {
    // 1. Новая снежинка по таймеру в случайной колонке. Появляется над экраном,
    //    так что сама плавно "въезжает" в верхнюю строку.
    if (snow_next_spawn > 0) {
        snow_next_spawn--;
    } else {
        int8_t nx = rand() % MAX_X;
        uint8_t crowded = 0;
        for (int i = 0; i < SNOW_FLAKES; i++) {
            if (snow_flakes[i].active && !snow_flakes[i].landed && abs(snow_flakes[i].x - nx) <= 1
                && snow_flakes[i].y > (MAX_Y - 1) * 100) crowded = 1; // Рядом еще не отлетела прошлая снежинка
        }
        for (int i = 0; i < SNOW_FLAKES && !crowded; i++) {
            if (!snow_flakes[i].active) {
                snow_flakes[i].x = nx;
                snow_flakes[i].y = MAX_Y * 100; // Строкой выше экрана
                snow_flakes[i].speed = SNOW_SPEED_MIN + rand() % (SNOW_SPEED_MAX - SNOW_SPEED_MIN + 1);
                snow_flakes[i].bright = 100;
                snow_flakes[i].landed = 0;
                snow_flakes[i].active = 1;
                SnowPickNext(i, MAX_Y - 1);
                snow_next_spawn = SNOW_SPAWN_MIN + rand() % (SNOW_SPAWN_MAX - SNOW_SPAWN_MIN);
                break;
            }
        }
    }

    // 2. Падение; легшая на сугроб снежинка замирает, плавно гаснет и понемногу отдает снег сугробу
    for (int i = 0; i < SNOW_FLAKES; i++) {
        if (!snow_flakes[i].active) continue;

        if (!snow_flakes[i].landed) {
            int16_t seg_old = SnowSegment(snow_flakes[i].y);
            snow_flakes[i].y -= snow_flakes[i].speed;
            int16_t rest = SnowGroundLevel(snow_flakes[i].nx) * 100;
            if (snow_flakes[i].y <= rest) {
                snow_flakes[i].y = rest;                 // Легла на верхушку сугроба
                snow_flakes[i].x = snow_flakes[i].nx;
                snow_flakes[i].landed = 1;
            } else {
                int16_t seg = SnowSegment(snow_flakes[i].y);
                if (seg != seg_old) {                    // Дошла до новой строки - выбираем, куда дальше
                    snow_flakes[i].x = snow_flakes[i].nx;
                    SnowPickNext(i, seg);
                }
            }
        } else {
            SnowDeposit(snow_flakes[i].x, SNOW_DROP);
            snow_flakes[i].bright = (snow_flakes[i].bright > SNOW_FADE_STEP) ? snow_flakes[i].bright - SNOW_FADE_STEP : 0;
            if (snow_flakes[i].bright == 0) snow_flakes[i].active = 0;
        }
    }

    // 3. Сугроб: снег оседает вниз, осыпается с горок к соседям и тает (верхние строки - быстрее)
    for (int8_t x = 0; x < MAX_X; x++) {
        for (uint8_t row = 0; row < SNOW_PILE_ROWS - 1; row++) {
            uint8_t room = SNOW_CELL_FULL - snow_pile[row][x];
            uint8_t move = (snow_pile[row + 1][x] < room) ? snow_pile[row + 1][x] : room;
            snow_pile[row][x] += move;
            snow_pile[row + 1][x] -= move;
        }
    }
    for (int8_t x = 0; x < MAX_X - 1; x++) {
        int16_t h0 = 0, h1 = 0;
        for (uint8_t row = 0; row < SNOW_PILE_ROWS; row++) {
            h0 += snow_pile[row][x];
            h1 += snow_pile[row][x + 1];
        }
        if (h0 > h1 + SNOW_SLOPE) {
            SnowTakeTop(x);
            SnowDeposit(x + 1, 1);
        } else if (h1 > h0 + SNOW_SLOPE) {
            SnowTakeTop(x + 1);
            SnowDeposit(x, 1);
        }
    }
    for (int8_t x = 0; x < MAX_X; x++) {
        for (uint8_t row = 0; row < SNOW_PILE_ROWS; row++) {
            if (snow_pile[row][x] > 0 && rand() % snow_melt_chance[row] == 0) snow_pile[row][x]--;
        }
    }

    // 4. Отрисовка через буфер яркости: сугроб и снежинки складываются, а не затирают
    //    друг друга, так что легшая снежинка мягко "растворяется" в снегу
    uint8_t lum[MAX_Y][MAX_X] = {0};
    for (uint8_t row = 0; row < SNOW_PILE_ROWS; row++) {
        for (uint8_t x = 0; x < MAX_X; x++) lum[row][x] = snow_pile[row][x] * 2 / 3;
    }
    for (int i = 0; i < SNOW_FLAKES; i++) {
        if (snow_flakes[i].active) SnowDrawFlake(lum, i, SNOW_FLAKE_LUM * snow_flakes[i].bright / 100);
    }
    for (uint8_t y = 0; y < MAX_Y; y++) {
        for (uint8_t x = 0; x < MAX_X; x++) {
            uint8_t L = lum[y][x];
            SetPixel(x, y, L * 7 / 10, L * 3 / 4, L); // Холодный бело-голубой оттенок
        }
    }

    UpdateMatrix();
}
//------------------------------ примечания --------------------------------------------//
