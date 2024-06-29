#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#include "raylib.h"
#include "game_colors.h"

#define DEFAULT_SCREEN_WIDTH 450
#define DEFAULT_SCREEN_HEIGHT 600

#define TITLE "2048"
#define GAME_OVER_TITLE "game over"
#define ANCHOR_TEXT_FONT_SIZE 20
#define ANCHOR_TEXT_WIDTH 46 // == MeasureText(TITLE, ANCHOR_TEXT_FONT_SIZE)

#define PADDING_INCREMENT_RATIO 400
#define MIN_V_PADDING 20
#define MIN_H_PADDING 10
#define MIN_CELLS_PADDING 5

#define SCORE "score"
#define RECORD "record"
#define RESTART "restart"
#define QUIT "quit"
#define SCORE_TITLE_SIZE_RATIO 0.25
#define RECORD_TITLE_SIZE_RATIO SCORE_TITLE_SIZE_RATIO
#define SCORE_PADDING 2
#define RECORD_PADDING SCORE_PADDING

#define CELLS_COUNT 4

#define TASKS_CAPACITY (CELLS_COUNT - 1) * CELLS_COUNT

#define IS_CELL_MERGED(merge_stack, i) (((merge_stack) >> i) & 1)


typedef enum {
    RUNNING,
    ANIMATING,
    PAUSED,
    OVER,
    NULL_STATE, // synthetic
    EXIT
} GameState;

typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT,
} Direction;


typedef struct {
    int screen_width;
    int screen_height;

    int v_padding;
    int h_padding;

    int start_x;
    int start_y;

    int grid_size;
    int grid_x;
    int grid_y;

    int grid_cell_size;
    int grid_cell_padding;
    Rectangle cells_bg[CELLS_COUNT][CELLS_COUNT];

    int title_height;
    int title_width;
    int title_x;
    int title_y;

    int score_cell_x;
    int score_cell_y;
    int score_cell_height;
    int score_cell_width;

    int score_title_x;
    int score_title_y;
    int score_title_height;
    int score_title_width;

    int record_cell_x;
    int record_cell_y;
    int record_cell_height;
    int record_cell_width;

    int record_title_x;
    int record_title_y;
    int record_title_height;
    int record_title_width;
} MainGUI;

typedef struct {
    int game_over_title_width;
    int game_over_title_height;
    int game_over_title_x;
    int game_over_title_y;

    int restart_button_width;
    int restart_button_height;
    int restart_button_x;
    int restart_button_y;
    bool restart_button_hovered;

    int restart_button_text_height;
    int restart_button_text_width;
    int restart_button_text_x;
    int restart_button_text_y;

    int quit_button_width;
    int quit_button_height;
    int quit_button_x;
    int quit_button_y;
    bool quit_button_hovered;

    int quit_button_text_height;
    int quit_button_text_width;
    int quit_button_text_x;
    int quit_button_text_y;
} GameOverGUI; // todo: split into different modules

typedef struct MoveTask{
    double cur_pos;
    double end_pos;
    double step;

    Direction dir;

    int old_x;
    int old_y;

    int new_x;
    int new_y;

    uint16_t deferred_val;
    uint16_t old_val;

    struct MoveTask *prev;
    struct MoveTask *next;

    bool running;
} MoveTask; // linked list

struct Game {
    uint16_t score;
    uint16_t record;

    uint16_t grid[CELLS_COUNT][CELLS_COUNT];
    int free_cells;

    MoveTask *tasks_head;
    MoveTask *tasks_tail;
    int tasks_in_process;

    MainGUI MainGUI;
    GameOverGUI *GameOverGUI;

    GameState state;
    GameState deferred_state; // todo: new task type (universal base task)
};
struct Game Game = {0};


int upper_limit(int value, int limit){
    return value > limit? limit: value;
}

int bottom_limit(int value, int limit){
    return value < limit ? limit : value;
}

int value_log2(uint16_t value){
    int res = 0;
    while (value >>= 1) res++;
    return res;
}

bool is_point_inside_rectangle(Vector2 p, Rectangle rec){
    return (p.x > rec.x && p.x < rec.x + rec.width) && (p.y > rec.y && p.y < rec.y + rec.height);
} 

int cell_have_same_neighbour(int x, int y){
    uint16_t cell_val = Game.grid[y][x];
    return (
        (x && Game.grid[y][x-1] == cell_val)                   || 
        (y && Game.grid[y-1][x] == cell_val)                   ||
        ((y+1) % CELLS_COUNT && Game.grid[y+1][x] == cell_val) || 
        ((x+1) % CELLS_COUNT && Game.grid[y][x+1] == cell_val) 
    );
}


Color GetCellColor(uint16_t cell_value){
    return cell_value ? CELL_VALUE_TO_CELL_COLOR[value_log2(cell_value) - 1] : EMPTY_CELL_COLOR;
}

Color GetCellTextColor(uint16_t cell_value){
    return CELL_VALUE_TO_TEXT_COLOR[value_log2(cell_value) - 1];
}

void SetupGameOverGUI(){
    if (Game.GameOverGUI != NULL) free(Game.GameOverGUI);
    Game.GameOverGUI = (GameOverGUI *)malloc(sizeof(GameOverGUI));

    Game.GameOverGUI->game_over_title_width = Game.MainGUI.grid_size - Game.MainGUI.grid_cell_padding*2;
    Game.GameOverGUI->game_over_title_height = (ANCHOR_TEXT_FONT_SIZE * Game.GameOverGUI->game_over_title_width) / MeasureText(GAME_OVER_TITLE, ANCHOR_TEXT_FONT_SIZE);
    Game.GameOverGUI->game_over_title_x = Game.MainGUI.grid_x + (Game.MainGUI.grid_size - Game.GameOverGUI->game_over_title_width) / 2;
    Game.GameOverGUI->game_over_title_y = Game.MainGUI.grid_y + (Game.MainGUI.grid_size - Game.GameOverGUI->game_over_title_height) / 2;

    int free_space = Game.MainGUI.screen_height - Game.GameOverGUI->game_over_title_height - Game.MainGUI.v_padding*3;

    Game.GameOverGUI->restart_button_width = Game.MainGUI.grid_cell_size;
    Game.GameOverGUI->restart_button_height = Game.MainGUI.grid_cell_size / 2;
    Game.GameOverGUI->restart_button_x = Game.MainGUI.grid_x + Game.MainGUI.grid_cell_size / 2;
    Game.GameOverGUI->restart_button_y = Game.GameOverGUI->game_over_title_y + Game.GameOverGUI->game_over_title_height + Game.MainGUI.v_padding;

    int restart_button_text_anchor_width = Game.GameOverGUI->restart_button_width;
    Game.GameOverGUI->restart_button_text_height = (ANCHOR_TEXT_FONT_SIZE * restart_button_text_anchor_width) / MeasureText(RESTART, ANCHOR_TEXT_FONT_SIZE);
    Game.GameOverGUI->restart_button_text_width = MeasureText(RESTART, Game.GameOverGUI->restart_button_text_height);
    Game.GameOverGUI->restart_button_text_x = Game.GameOverGUI->restart_button_x + ((Game.GameOverGUI->restart_button_width - Game.GameOverGUI->restart_button_text_width) / 2);
    Game.GameOverGUI->restart_button_text_y = Game.GameOverGUI->restart_button_y + ((Game.GameOverGUI->restart_button_height - Game.GameOverGUI->restart_button_text_height) / 2);

    Game.GameOverGUI->quit_button_width = Game.MainGUI.grid_cell_size;
    Game.GameOverGUI->quit_button_height = Game.MainGUI.grid_cell_size / 2;
    Game.GameOverGUI->quit_button_x = Game.MainGUI.grid_x + Game.MainGUI.grid_cell_size*2.5;
    Game.GameOverGUI->quit_button_y = Game.GameOverGUI->game_over_title_y + Game.GameOverGUI->game_over_title_height + Game.MainGUI.v_padding;

    int quit_button_text_anchor_width = Game.GameOverGUI->restart_button_width;
    Game.GameOverGUI->quit_button_text_height = (ANCHOR_TEXT_FONT_SIZE * quit_button_text_anchor_width) / MeasureText(RESTART, ANCHOR_TEXT_FONT_SIZE);
    Game.GameOverGUI->quit_button_text_width = MeasureText(QUIT, Game.GameOverGUI->quit_button_text_height);
    Game.GameOverGUI->quit_button_text_x = Game.GameOverGUI->quit_button_x + ((Game.GameOverGUI->quit_button_width - Game.GameOverGUI->quit_button_text_width) / 2);
    Game.GameOverGUI->quit_button_text_y = Game.GameOverGUI->quit_button_y + ((Game.GameOverGUI->quit_button_height - Game.GameOverGUI->quit_button_text_height) / 2);

}

void SetupGUI(int screen_height, int screen_width){
    Game.MainGUI.screen_height = screen_height;
    Game.MainGUI.screen_width = screen_width;
    Game.MainGUI.v_padding = bottom_limit((int)(screen_height / PADDING_INCREMENT_RATIO) * MIN_V_PADDING, MIN_V_PADDING);
    Game.MainGUI.h_padding = bottom_limit((int)(screen_height / PADDING_INCREMENT_RATIO) * MIN_H_PADDING, MIN_H_PADDING);

    int free_space = screen_height - Game.MainGUI.v_padding*3;

    Game.MainGUI.grid_size = upper_limit((int)(free_space*0.8), Game.MainGUI.screen_width);

    Game.MainGUI.title_width = (Game.MainGUI.grid_size-Game.MainGUI.h_padding) / 2;
    Game.MainGUI.title_height = (ANCHOR_TEXT_FONT_SIZE * Game.MainGUI.title_width) / ANCHOR_TEXT_WIDTH;

    Game.MainGUI.start_x = (Game.MainGUI.screen_width - Game.MainGUI.grid_size) / 2;
    Game.MainGUI.start_y = (Game.MainGUI.screen_height - (Game.MainGUI.grid_size + Game.MainGUI.title_height + Game.MainGUI.v_padding)) / 2;

    Game.MainGUI.grid_x = Game.MainGUI.start_x;
    Game.MainGUI.grid_y = Game.MainGUI.start_y + Game.MainGUI.title_height + Game.MainGUI.v_padding;

    Game.MainGUI.grid_cell_padding = bottom_limit((int)(Game.MainGUI.grid_size / PADDING_INCREMENT_RATIO) * MIN_CELLS_PADDING, MIN_CELLS_PADDING);
    Game.MainGUI.grid_cell_size = (Game.MainGUI.grid_size - (Game.MainGUI.grid_cell_padding * (CELLS_COUNT + 1))) / CELLS_COUNT;

    Game.MainGUI.title_x = Game.MainGUI.start_x;
    Game.MainGUI.title_y = Game.MainGUI.start_y;

    Game.MainGUI.score_cell_x = Game.MainGUI.start_x + Game.MainGUI.title_width + Game.MainGUI.h_padding;
    Game.MainGUI.score_cell_y = Game.MainGUI.start_y;
    Game.MainGUI.score_cell_height = Game.MainGUI.title_height;
    Game.MainGUI.score_cell_width = (Game.MainGUI.title_width / 2) - Game.MainGUI.h_padding;

    Game.MainGUI.score_title_height = (int)(Game.MainGUI.score_cell_height * SCORE_TITLE_SIZE_RATIO);
    Game.MainGUI.score_title_width = MeasureText(SCORE, Game.MainGUI.score_title_height);
    Game.MainGUI.score_title_x = Game.MainGUI.score_cell_x + ((Game.MainGUI.score_cell_width - Game.MainGUI.score_title_width) / 2);
    Game.MainGUI.score_title_y = Game.MainGUI.score_cell_y + SCORE_PADDING;

    Game.MainGUI.record_cell_x = Game.MainGUI.score_cell_x + Game.MainGUI.score_cell_width + Game.MainGUI.h_padding;
    Game.MainGUI.record_cell_y = Game.MainGUI.start_y;
    Game.MainGUI.record_cell_height = Game.MainGUI.title_height;
    Game.MainGUI.record_cell_width = Game.MainGUI.score_cell_width;

    Game.MainGUI.record_title_height = (int)(Game.MainGUI.record_cell_height * RECORD_TITLE_SIZE_RATIO);
    Game.MainGUI.record_title_width = MeasureText(RECORD, Game.MainGUI.record_title_height);
    Game.MainGUI.record_title_x = Game.MainGUI.record_cell_x + ((Game.MainGUI.record_cell_width - Game.MainGUI.record_title_width) / 2);
    Game.MainGUI.record_title_y = Game.MainGUI.record_cell_y + RECORD_PADDING;

    for (int y = 0; y < CELLS_COUNT; y++) {
        for (int x = 0; x < CELLS_COUNT; x++) {
            Game.MainGUI.cells_bg[y][x] = (Rectangle){
                .x = Game.MainGUI.grid_x + Game.MainGUI.grid_cell_padding*(x+1) + Game.MainGUI.grid_cell_size*x,
                .y = Game.MainGUI.grid_y + Game.MainGUI.grid_cell_padding*(y+1) + Game.MainGUI.grid_cell_size*y,
                .height = Game.MainGUI.grid_cell_size,
                .width = Game.MainGUI.grid_cell_size
            };
        }
    }
}

void UpdateScore(uint16_t val){
    Game.score += val;
    Game.record = Game.score > Game.record ? Game.score : Game.record;
}

void SpawnNewCell(){
    bool spawned = false;
    int x,y, new_val;

    while (!spawned) {
        x = rand() % 4;
        y = rand() % 4;
        
        uint16_t old_val = Game.grid[y][x];
        if (old_val) continue;

        new_val = (rand() % 10) + 1 > 8 ? 4 : 2;
        Game.grid[y][x] = new_val;
        Game.free_cells--;
        UpdateScore(new_val);

        spawned = true;
    }
}

uint16_t LoadGameRecord(){
    FILE *record_file = fopen("game_record", "a+");
    int max_string_size = 6; // 2^16 + \0
    char record_as_string[max_string_size];
    fgets(record_as_string, max_string_size, record_file);
    fclose(record_file);
    return (uint16_t)(atoi(record_as_string));
}

void SaveGameRecord(){
    FILE *record_file = fopen("game_record", "w");
    char buf[6];
    fputs(itoa(Game.record, buf, 10), record_file);
    fclose(record_file);
}

bool IsAnyMoveLeft(){
    for (int y = 0; y < CELLS_COUNT; y++){
        for (int x = 0; x < CELLS_COUNT; x++){
            if (cell_have_same_neighbour(x, y)) return true;
        }
    }
    return false;
}

void InitGame(){
    srand(time(NULL));

    Game.state = RUNNING;
    Game.deferred_state = NULL_STATE;

    Game.score = 0;
    Game.record = LoadGameRecord();

    memset(Game.grid, 0, sizeof(uint16_t) * CELLS_COUNT * CELLS_COUNT);
    Game.free_cells = CELLS_COUNT * CELLS_COUNT;

    Game.tasks_head = (MoveTask *)malloc(sizeof(MoveTask));
    Game.tasks_head->prev = NULL;
    Game.tasks_head->next = NULL;
    Game.tasks_tail = Game.tasks_head;

    SpawnNewCell();
}

void CreateMoveTask(int start_x, int start_y, int end_x, int end_y, uint16_t defered_val, uint16_t old_val, Direction dir){
    MoveTask *new_task = (MoveTask *)malloc(sizeof(MoveTask));

    Rectangle start_cell = Game.MainGUI.cells_bg[start_y][start_x];
    Rectangle end_cell = Game.MainGUI.cells_bg[end_y][end_x];

    bool transposed = (dir == UP) || (dir == DOWN);

    int start_pos = transposed ? start_cell.y : start_cell.x;
    int end_pos = transposed ? end_cell.y : end_cell.x;

    new_task->old_x = start_x,
    new_task->old_y = start_y;

    new_task->new_x = end_x;
    new_task->new_y = end_y;

    new_task->deferred_val = defered_val;
    new_task->old_val = old_val;

    new_task->dir = dir;

    new_task->cur_pos = start_pos;
    new_task->end_pos = end_pos;
    new_task->step = (end_pos - start_pos) / (120*0.1);

    new_task->running = true;

    new_task->next = NULL;
    new_task->prev = Game.tasks_tail;
    Game.tasks_tail->next = new_task;
    Game.tasks_tail = new_task;

    Game.tasks_in_process++;
    DeferGameStateUpdate(ANIMATING);
}

void DoneMoveTask(MoveTask *task){
    MoveTask *next = task->next;
    MoveTask *prev = task->prev;

    prev->next = next;
    if (Game.tasks_tail == task) {
        Game.tasks_tail = prev;
    }
    if (next != NULL){
        next->prev = task->prev;
    }

    Game.grid[task->new_y][task->new_x] = task->deferred_val;
    UpdateScore(task->deferred_val - task->old_val);
    Game.tasks_in_process--;
    Game.free_cells += task->deferred_val != task->old_val;

    free(task);

}

void MakeTurn(Direction dir){
    int new_x, new_y;
    uint16_t old_val, new_val;
    int merge_stack;
    uint16_t row_copy[CELLS_COUNT];
    bool is_merging;

    uint16_t matrix_to_work[CELLS_COUNT][CELLS_COUNT] = {0};

    bool transposed = false;
    bool reversed = (dir == RIGHT || dir  == DOWN);

    switch (dir){
        case LEFT:
        case RIGHT:
            memcpy(matrix_to_work, Game.grid, sizeof(uint16_t) * CELLS_COUNT * CELLS_COUNT);
            break;
        case UP:
        case DOWN:
            for (int y = 0; y < CELLS_COUNT; y++){
                for (int x = 0; x < CELLS_COUNT; x++){
                    matrix_to_work[y][x] = Game.grid[x][y];
                }
            }
            transposed = true;
    }

    for (int y = 0; y < CELLS_COUNT; y++){
        new_x = -1;
        new_y = y;
        merge_stack = 0;
        memcpy(row_copy, matrix_to_work[y], sizeof(uint16_t) * CELLS_COUNT);

        for (
        int x = reversed ? CELLS_COUNT - 1 : 0;
                reversed ? x >= 0 : x < CELLS_COUNT;
                reversed ? x-- : x++
        ){
            old_val = row_copy[x];

            if (!old_val) continue;

            for (
            int k = reversed ? x + 1 : x - 1;
                    reversed ? k < CELLS_COUNT : k >= 0;
                    reversed ? k++ : k--
            ){
                new_val = row_copy[k];
                if (!new_val){
                    new_x = k;
                } else if (new_val == old_val){
                    new_x = IS_CELL_MERGED(merge_stack, k) ? new_x : k;
                    break;
                } else {
                    break;
                }
            }
            if (new_x != -1) {
                new_val = row_copy[new_x];
                is_merging = new_val == old_val;
                if(is_merging) merge_stack |= (1 << new_x);

                row_copy[new_x] = is_merging ? new_val * 2 : old_val;                
                row_copy[x] = 0;

                if (transposed) {
                    Game.grid[x][y] = 0;
                    CreateMoveTask(y, x, new_y, new_x, row_copy[new_x], old_val, dir);
                } else {
                    Game.grid[y][x] = 0;                
                    CreateMoveTask(x, y, new_x, new_y, row_copy[new_x], old_val, dir);
                }
            }
        }
    }
}

void HandleTasks(){
    MoveTask *current_task = Game.tasks_head->next;
    MoveTask *next;
    bool all_tasks_done;

    while (current_task != NULL){
        next = current_task->next;
        if (current_task->running){
            current_task->cur_pos += current_task->step;
            switch (current_task->dir){
                case LEFT:
                case UP:
                    current_task->running = current_task->cur_pos >= current_task->end_pos;
                    break;
                case RIGHT:
                case DOWN:
                    current_task->running = current_task->cur_pos <= current_task->end_pos;
                    break;
            }
        } else {
            DoneMoveTask(current_task);
        }
        current_task = next;
    }

    all_tasks_done = !Game.tasks_in_process;
    if (all_tasks_done) {
        SpawnNewCell();
        DeferGameStateUpdate(!Game.free_cells && !IsAnyMoveLeft() ? OVER : RUNNING);
    }
}

void DrawCellValueText(Rectangle cell_to_draw, uint16_t cell_value){
    if (!cell_value) return;

    const char *cell_value_text = TextFormat("%d", cell_value);

    float initial_text_padding = cell_to_draw.height * 0.15;
    int cell_value_text_height = cell_to_draw.height * 0.70;
    int cell_value_text_width = MeasureText(cell_value_text, cell_value_text_height);
    int text_width_threshold = cell_to_draw.width - initial_text_padding;
    if (cell_value_text_width > text_width_threshold){
        cell_value_text_height = (cell_value_text_height * text_width_threshold) / cell_value_text_width;
        cell_value_text_width = text_width_threshold; 
    }

    int cell_value_text_x = cell_to_draw.x + ((cell_to_draw.width - cell_value_text_width) / 2);
    int cell_value_text_y = cell_to_draw.y + ((cell_to_draw.height - cell_value_text_height) / 2);

    DrawText(
        cell_value_text,
        cell_value_text_x,
        cell_value_text_y,
        cell_value_text_height,
        GetCellTextColor(cell_value)
    );
}

void DrawScoreValueText(){
    const char *score_value_text = TextFormat("%d", Game.score);

    int score_value_text_height = Game.MainGUI.score_cell_height - Game.MainGUI.score_title_height - SCORE_PADDING*3;
    int score_value_text_width = MeasureText(score_value_text, score_value_text_height);
    int text_width_threshold = Game.MainGUI.score_cell_width - SCORE_PADDING*2;
    if (score_value_text_width > text_width_threshold){
        score_value_text_height = (score_value_text_height * text_width_threshold) / score_value_text_width;
        score_value_text_width = text_width_threshold; 
    }

    int score_value_text_x = Game.MainGUI.score_cell_x + ((Game.MainGUI.score_cell_width - score_value_text_width) / 2);
    int free_v_space = Game.MainGUI.score_cell_height - Game.MainGUI.score_title_height - SCORE_PADDING;
    int start_y = Game.MainGUI.score_title_y + Game.MainGUI.score_title_height + SCORE_PADDING;
    int score_value_text_y = start_y + ((free_v_space - score_value_text_height) / 2);

    DrawText(
        score_value_text,
        score_value_text_x,
        score_value_text_y,
        score_value_text_height,
        GAME_BACKGROUND_COLOR
    );
}

void DrawRecordValueText(){
    const char *record_value_text = TextFormat("%d", Game.record);

    int record_value_text_height = Game.MainGUI.record_cell_height - Game.MainGUI.record_title_height - RECORD_PADDING*3;
    int record_value_text_width = MeasureText(record_value_text, record_value_text_height);
    int text_width_threshold = Game.MainGUI.record_cell_width - RECORD_PADDING*2;
    if (record_value_text_width > text_width_threshold){
        record_value_text_height = (record_value_text_height * text_width_threshold) / record_value_text_width;
        record_value_text_width = text_width_threshold; 
    }

    int record_value_text_x = Game.MainGUI.record_cell_x + ((Game.MainGUI.record_cell_width - record_value_text_width) / 2);
    int free_v_space = Game.MainGUI.record_cell_height - Game.MainGUI.record_title_height - RECORD_PADDING;
    int start_y = Game.MainGUI.record_title_y + Game.MainGUI.record_title_height + RECORD_PADDING;
    int record_value_text_y = start_y + ((free_v_space - record_value_text_height) / 2);

    DrawText(
        record_value_text,
        record_value_text_x,
        record_value_text_y,
        record_value_text_height,
        GAME_BACKGROUND_COLOR
    );
}

void DrawAnimation(){
    MoveTask *current_task = Game.tasks_head->next;
    Rectangle cell_to_draw;
    uint16_t cell_value;

    while (current_task != NULL){
        cell_to_draw = Game.MainGUI.cells_bg[current_task->old_y][current_task->old_x];
        cell_value = current_task->old_val;
        if (current_task->dir == LEFT || current_task->dir == RIGHT) {
            cell_to_draw.x = current_task->cur_pos;
        } else {
            cell_to_draw.y = current_task->cur_pos;
        }
        DrawRectangleRec(cell_to_draw, GetCellColor(cell_value));
        DrawCellValueText(cell_to_draw, cell_value);
        current_task = current_task->next;
    }
}

void DrawGUI(){
    ClearBackground(GAME_BACKGROUND_COLOR);
    /*
    Title
    */
    DrawText(TITLE, Game.MainGUI.title_x, Game.MainGUI.title_y, Game.MainGUI.title_height, TITLE_COLOR);
    /*
    Grid
    */
    DrawRectangle(
        Game.MainGUI.grid_x,
        Game.MainGUI.grid_y,
        Game.MainGUI.grid_size,
        Game.MainGUI.grid_size,
        GRID_BACKGROUND_COLOR
    );
    /*
    Current score
    */
    DrawRectangle(
        Game.MainGUI.score_cell_x,
        Game.MainGUI.score_cell_y,
        Game.MainGUI.score_cell_width,
        Game.MainGUI.score_cell_height,
        GRID_BACKGROUND_COLOR
    );
    DrawText(
        SCORE,
        Game.MainGUI.score_title_x,
        Game.MainGUI.score_title_y,
        Game.MainGUI.score_title_height,
        GAME_BACKGROUND_COLOR
    );
    DrawScoreValueText();
    /*
    Score record
    */
    DrawRectangle(
        Game.MainGUI.record_cell_x,
        Game.MainGUI.record_cell_y,
        Game.MainGUI.record_cell_width,
        Game.MainGUI.record_cell_height,
        GRID_BACKGROUND_COLOR
    );
    DrawText(
        RECORD,
        Game.MainGUI.record_title_x,
        Game.MainGUI.record_title_y,
        Game.MainGUI.record_title_height,
        GAME_BACKGROUND_COLOR
    );
    DrawRecordValueText();
    /*
    Cells
    */
   Rectangle cell_to_draw;
   uint16_t cell_value;
    for (int y = 0; y < CELLS_COUNT; y++) {
        for (int x = 0; x < CELLS_COUNT; x++) {
            cell_to_draw = Game.MainGUI.cells_bg[y][x];
            cell_value = Game.grid[y][x];

            DrawRectangleRec(cell_to_draw, GetCellColor(cell_value));
            DrawCellValueText(cell_to_draw, cell_value);
        }
    }
}

void DrawGameOver() {
    /*
    Transparent white rectangle
    */
    DrawRectangle(
        Game.MainGUI.grid_x,
        Game.MainGUI.grid_y,
        Game.MainGUI.grid_size,
        Game.MainGUI.grid_size,
        TRANSPARENT_WHITE
    );
    /*
    GAME OVER
    */
    DrawText(
        GAME_OVER_TITLE,
        Game.GameOverGUI->game_over_title_x,
        Game.GameOverGUI->game_over_title_y,
        Game.GameOverGUI->game_over_title_height,
        TITLE_COLOR
    );
    /*
    Restart button
    */
    DrawRectangle(
        Game.GameOverGUI->restart_button_x,
        Game.GameOverGUI->restart_button_y,
        Game.GameOverGUI->restart_button_width,
        Game.GameOverGUI->restart_button_height,
        Game.GameOverGUI->restart_button_hovered ? GRID_BACKGROUND_COLOR : EMPTY_CELL_COLOR
    );
    DrawText(
        RESTART,
        Game.GameOverGUI->restart_button_text_x,
        Game.GameOverGUI->restart_button_text_y,
        Game.GameOverGUI->restart_button_text_height,
        GAME_BACKGROUND_COLOR
    );
    /*
    Quit button
    */
    DrawRectangle(
        Game.GameOverGUI->quit_button_x,
        Game.GameOverGUI->quit_button_y,
        Game.GameOverGUI->quit_button_width,
        Game.GameOverGUI->quit_button_height,
        Game.GameOverGUI->quit_button_hovered ? GRID_BACKGROUND_COLOR : EMPTY_CELL_COLOR
    );
    DrawText(
        QUIT,
        Game.GameOverGUI->quit_button_text_x,
        Game.GameOverGUI->quit_button_text_y,
        Game.GameOverGUI->quit_button_text_height,
        GAME_BACKGROUND_COLOR
    );
}

void HandleKeyboardInput(){
    switch (GetKeyPressed()){
        case KEY_A:
            MakeTurn(LEFT);
            break;
        case KEY_D:
            MakeTurn(RIGHT);
            break;
        case KEY_S:
            MakeTurn(DOWN);
            break;
        case KEY_W:
            MakeTurn(UP);
            break;
        case KEY_R:
            InitGame();
            break;
    }
}

void HandleMouseInput(){
    Vector2 mouse_pos = GetMousePosition();
    Rectangle restart_button = (Rectangle){
        .x = Game.GameOverGUI->restart_button_x,
        .y = Game.GameOverGUI->restart_button_y,
        .width = Game.GameOverGUI->restart_button_width,
        .height = Game.GameOverGUI->restart_button_height
    }; // todo: use rectangles bruv
    Rectangle quit_button = (Rectangle){
        .x = Game.GameOverGUI->quit_button_x,
        .y = Game.GameOverGUI->quit_button_y,
        .width = Game.GameOverGUI->quit_button_width,
        .height = Game.GameOverGUI->quit_button_height
    }; // todo: use rectangles bruv
    if (is_point_inside_rectangle(mouse_pos, restart_button)){
        Game.GameOverGUI->restart_button_hovered = true;
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) InitGame();
    } else {
        Game.GameOverGUI->restart_button_hovered = false;
    }

    if (is_point_inside_rectangle(mouse_pos, quit_button)){
        Game.GameOverGUI->quit_button_hovered = true;
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) Game.state = EXIT;
    } else {
        Game.GameOverGUI->quit_button_hovered = false;
    }
}

void UnloadGameOverGUI(){
    if (Game.GameOverGUI != NULL){
        free(Game.GameOverGUI);
        Game.GameOverGUI = NULL;
    }
}

void DeferGameStateUpdate(GameState new_state){
    switch (new_state){
        case OVER:
            SetupGameOverGUI();
            break;
        case RUNNING:
            break;
        case ANIMATING:
            break;
    }
    Game.deferred_state = new_state;
}

void UpdateGameState(){
    if (Game.deferred_state == NULL_STATE) return;
    switch (Game.deferred_state){
        case OVER:
            WaitTime(0.35);
            break;
    }
    Game.state = Game.deferred_state;
    Game.deferred_state = NULL_STATE;
}

void TearDown(){
    SaveGameRecord();
    MoveTask *cur = Game.tasks_head;
    MoveTask *prev;
    while (cur != NULL){
        prev = cur;
        cur = cur->next;
        free(prev);
    }
    UnloadGameOverGUI();
}

int main(void){
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitGame();
    InitWindow(DEFAULT_SCREEN_WIDTH, DEFAULT_SCREEN_HEIGHT, TITLE);
    SetupGUI(DEFAULT_SCREEN_HEIGHT, DEFAULT_SCREEN_WIDTH);
    SetTargetFPS(120);

    while (!WindowShouldClose() && Game.state != EXIT)
    {
        if (IsWindowResized()) {
            SetupGUI(GetScreenHeight(), GetScreenWidth());
            if (Game.state == OVER) SetupGameOverGUI();
        }

        UpdateGameState();

        switch (Game.state) {
            case RUNNING:
                HandleKeyboardInput();
                break;
            case ANIMATING:
                HandleTasks();
                break;
            case OVER:
                HandleMouseInput();
                break;
        }

        BeginDrawing();
        DrawGUI();
        switch (Game.state) {
            case RUNNING:
                break;
            case ANIMATING:
                DrawAnimation();
                break;
            case OVER:
                DrawGameOver();
                break;
        }
        EndDrawing();
    }

    CloseWindow();
    TearDown();
    return 0;
}
