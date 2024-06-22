#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


#define DEFAULT_SCREEN_WIDTH 450
#define DEFAULT_SCREEN_HEIGHT 600

#define TITLE "2048"
#define ANCHOR_TEXT_FONT_SIZE 20
#define ANCHOR_TEXT_WIDTH 46 // == MeasureText(TITLE, ANCHOR_TEXT_FONT_SIZE)

#define PADDING_INCREMENT_RATIO 400
#define MIN_V_PADDING 20
#define MIN_H_PADDING 10
#define MIN_CELLS_PADDING 5

#define CELLS_COUNT 4

#define TASKS_CAPACITY (CELLS_COUNT - 1) * CELLS_COUNT

#define IS_CELL_MERGED(merge_stack, i) (((merge_stack) >> i) & 1)


typedef enum {
    RUNNING,
    ANIMATING,
    PAUSED,
    OVER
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

    int grid_size;
    int grid_x;
    int grid_y;

    int cell_size;
    int cell_padding;
    Rectangle cells_bg[CELLS_COUNT][CELLS_COUNT];

    int title_height;
    int title_width;
    int title_x;
    int title_y;

    int start_x;
    int start_y;

    int score_x;
    int score_y;
    int score_height;
    int score_width;

    int record_x;
    int record_y;
    int record_height;
    int record_width;
} GUI;

typedef struct MoveTask{
    double cur_pos;
    double end_pos;
    double step;

    Direction dir;

    int old_x;
    int old_y;

    int new_x;
    int new_y;

    int deferred_val;
    int old_val;

    struct MoveTask *prev;
    struct MoveTask *next;

    bool running;
} MoveTask; // linked list

struct Game {
    int score;
    int record;
    int grid[CELLS_COUNT][CELLS_COUNT];
    MoveTask *tasks_head;
    MoveTask *tasks_tail;
    int tasks_in_process;
    GUI GUI;
    GameState state;
};


struct Game Game = {0};

const Color GAME_BACKGROUND_COLOR = (Color){238, 228, 218, 255};
const Color GRID_BACKGROUND_COLOR = (Color){146, 135, 125, 255};
const Color EMPTY_CELL_COLOR = (Color){158, 148, 138, 255};

const Color CELL_2 = (Color){237, 224, 200, 255};


int upper_limit(int value, int limit){
    return value > limit? limit: value;
}

int bottom_limit(int value, int limit){
    return value < limit ? limit : value;
}

void SetupGUI(int screen_height, int screen_width){
    Game.GUI.screen_height = screen_height;
    Game.GUI.screen_width = screen_width;
    Game.GUI.v_padding = bottom_limit((int)(screen_height / PADDING_INCREMENT_RATIO) * MIN_V_PADDING, MIN_V_PADDING);
    Game.GUI.h_padding = bottom_limit((int)(screen_height / PADDING_INCREMENT_RATIO) * MIN_H_PADDING, MIN_H_PADDING);

    int free_space = screen_height - Game.GUI.v_padding*3;

    Game.GUI.grid_size = upper_limit((int)(free_space*0.8), Game.GUI.screen_width);

    Game.GUI.title_width = (Game.GUI.grid_size-Game.GUI.h_padding) / 2;
    Game.GUI.title_height = (ANCHOR_TEXT_FONT_SIZE * Game.GUI.title_width) / ANCHOR_TEXT_WIDTH;

    Game.GUI.start_x = (Game.GUI.screen_width - Game.GUI.grid_size) / 2;
    Game.GUI.start_y = (Game.GUI.screen_height - (Game.GUI.grid_size + Game.GUI.title_height + Game.GUI.v_padding)) / 2;

    Game.GUI.grid_x = Game.GUI.start_x;
    Game.GUI.grid_y = Game.GUI.start_y + Game.GUI.title_height + Game.GUI.v_padding;

    Game.GUI.cell_padding = bottom_limit((int)(Game.GUI.grid_size / PADDING_INCREMENT_RATIO) * MIN_CELLS_PADDING, MIN_CELLS_PADDING);
    Game.GUI.cell_size = (Game.GUI.grid_size - (Game.GUI.cell_padding * (CELLS_COUNT + 1))) / CELLS_COUNT;

    Game.GUI.title_x = Game.GUI.start_x;
    Game.GUI.title_y = Game.GUI.start_y;

    Game.GUI.score_x = Game.GUI.start_x + Game.GUI.title_width + Game.GUI.h_padding;
    Game.GUI.score_y = Game.GUI.start_y;
    Game.GUI.score_height = Game.GUI.title_height;
    Game.GUI.score_width = (Game.GUI.title_width / 2) - Game.GUI.h_padding;

    Game.GUI.record_x = Game.GUI.score_x + Game.GUI.score_width + Game.GUI.h_padding;
    Game.GUI.record_y = Game.GUI.start_y;
    Game.GUI.record_height = Game.GUI.title_height;
    Game.GUI.record_width = Game.GUI.score_width;

    for (int y = 0; y < CELLS_COUNT; y++) {
        for (int x = 0; x < CELLS_COUNT; x++) {
            Game.GUI.cells_bg[y][x] = (Rectangle){
                .x = Game.GUI.grid_x + Game.GUI.cell_padding*(x+1) + Game.GUI.cell_size*x,
                .y = Game.GUI.grid_y + Game.GUI.cell_padding*(y+1) + Game.GUI.cell_size*y,
                .height = Game.GUI.cell_size,
                .width = Game.GUI.cell_size
            };
        }
    }
}

void SpawnNewCell(){
    bool spawned = false;
    int x,y;
    while (!spawned) {
        x = rand() % 4;
        y = rand() % 4;
        int cell_val = Game.grid[y][x];
        if (cell_val) continue;
        Game.grid[y][x] = (rand() % 10) + 1 > 8 ? 4 : 2;
        spawned = true;
    }
}

void PrintGrid(const char *msg){
    printf("%s", msg);
    for (int y = 0; y < CELLS_COUNT; y++) {
        printf("%d: ", y);
        for (int x = 0; x < CELLS_COUNT; x++) {
            printf("%d ", Game.grid[y][x]);
        }
        printf("\n");
    }
}

void PrintTasks(const char *msg){
    printf("%s", msg);
    MoveTask *head = Game.tasks_head;
    MoveTask *current_task = head->next;
    while (current_task != NULL){
        printf("task - {%f, %f, %f, %d, %d, %d}\n", current_task->cur_pos, current_task->end_pos, current_task->step, current_task->old_x, current_task->old_y, current_task->running);
        current_task = current_task->next;
    }
}

void InitGame(bool restart){
    srand(time(NULL));
    Game.score = 0;
    Game.record = 0; // todo
    memset(Game.grid, 0, sizeof(int) * CELLS_COUNT * CELLS_COUNT);
    Game.tasks_head = (MoveTask *)malloc(sizeof(MoveTask));
    Game.tasks_head->prev = NULL;
    Game.tasks_head->next = NULL;
    Game.tasks_tail = Game.tasks_head;
    SetupGUI(DEFAULT_SCREEN_HEIGHT, DEFAULT_SCREEN_WIDTH);
    SpawnNewCell();
    PrintTasks("[tasks] init:\n");
}

void CreateMoveTask(int start_x, int start_y, int end_x, int end_y, int defered_val, int old_val, Direction dir){
    MoveTask *new_task = (MoveTask *)malloc(sizeof(MoveTask));

    Rectangle start_cell = Game.GUI.cells_bg[start_y][start_x];
    Rectangle end_cell = Game.GUI.cells_bg[end_y][end_x];

    bool transposed = (dir == UP) || (dir == DOWN);

    int start_pos = transposed ? start_cell.y : start_cell.x;
    int end_pos = transposed ? end_cell.y : end_cell.x;

    printf("create task (%d): [%d, %d] (%d) -> [%d, %d] (%d) | (%d)\n", transposed, start_y, start_x, start_pos, end_y, end_x, end_pos, defered_val);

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
    printf("def val: %d\n", task->deferred_val);
    free(task);
    Game.tasks_in_process--;
}


void MakeTurn(Direction dir){
    PrintGrid("[grid] before:\n");
    int new_x, new_y;
    int old_val, new_val;
    int k;
    int merge_stack;
    int row_copy[CELLS_COUNT];
    bool is_merging;
    int defered_value;

    int matrix_to_work[CELLS_COUNT][CELLS_COUNT] = {0};

    bool transposed = false;
    bool reversed = (dir == RIGHT || dir  == DOWN);

    switch (dir){
        case LEFT:
        case RIGHT:
            memcpy(matrix_to_work, Game.grid, sizeof(int) * CELLS_COUNT * CELLS_COUNT);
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
        memcpy(row_copy, matrix_to_work[y], sizeof(int) * CELLS_COUNT);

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
                    new_x = IS_CELL_MERGED(merge_stack, new_x) ? new_x : k;
                    break;
                } else {
                    break;
                }
            }

            if (new_x != -1) {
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
    PrintGrid("[grid] after:\n");
}

void HandleTasks(){
    // if (Game.state != ANIMATING) return;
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
    if (all_tasks_done) SpawnNewCell();
}

void DrawCellValueText(Rectangle cell_to_draw, int cell_value){
    if (!cell_value) return;
    const char *cell_value_text;
    int cell_value_text_height;
    int cell_value_text_width;
    int cell_value_text_x;
    int cell_value_text_y;

    int text_width_threshold;

    float initial_text_padding;

    cell_value_text = TextFormat("%d", cell_value);

    initial_text_padding = cell_to_draw.height * 0.15;
    cell_value_text_height = cell_to_draw.height * 0.70;
    cell_value_text_width = MeasureText(cell_value_text, cell_value_text_height);
    text_width_threshold = cell_to_draw.width - initial_text_padding;
    if (cell_value_text_width > text_width_threshold){
        cell_value_text_height = (cell_value_text_height * text_width_threshold) / cell_value_text_width;
        cell_value_text_width = text_width_threshold; 
    }

    cell_value_text_x = cell_to_draw.x + ((cell_to_draw.width - cell_value_text_width) / 2);
    cell_value_text_y = cell_to_draw.y + ((cell_to_draw.height - cell_value_text_height) / 2);

    DrawText(
        cell_value_text,
        cell_value_text_x,
        cell_value_text_y,
        cell_value_text_height,
        BLACK
    );
}

void DrawAnimation(){
    MoveTask *current_task = Game.tasks_head->next;
    Rectangle cell_to_draw;
    int cell_value;
    while (current_task != NULL){
        cell_to_draw = Game.GUI.cells_bg[current_task->old_y][current_task->old_x];
        cell_value = current_task->old_val;
        if (current_task->dir == LEFT || current_task->dir == RIGHT) {
            cell_to_draw.x = current_task->cur_pos;
        } else {
            cell_to_draw.y = current_task->cur_pos;
        }
        DrawRectangleRec(cell_to_draw, CELL_2);
        DrawCellValueText(cell_to_draw, cell_value);
        current_task = current_task->next;
    }
}

void DrawGUI(){
    ClearBackground(GAME_BACKGROUND_COLOR);
    /*
    Title
    */
    DrawText(TITLE, Game.GUI.title_x, Game.GUI.title_y, Game.GUI.title_height, (Color){119, 110, 101, 255});
    /*
    Grid
    */
    DrawRectangle(
        Game.GUI.grid_x,
        Game.GUI.grid_y,
        Game.GUI.grid_size,
        Game.GUI.grid_size,
        GRID_BACKGROUND_COLOR
    );
    /*
    Current score
    */
    DrawRectangle(
        Game.GUI.score_x,
        Game.GUI.score_y,
        Game.GUI.score_width,
        Game.GUI.score_height,
        GRID_BACKGROUND_COLOR
    );
    /*
    Score record
    */
    DrawRectangle(
        Game.GUI.record_x,
        Game.GUI.record_y,
        Game.GUI.record_width,
        Game.GUI.record_height,
        GRID_BACKGROUND_COLOR
    );
    /*
    Cells
    */
   Rectangle cell_to_draw;
   int cell_value;

    for (int y = 0; y < CELLS_COUNT; y++) {
        for (int x = 0; x < CELLS_COUNT; x++) {
            cell_to_draw = Game.GUI.cells_bg[y][x];
            cell_value = Game.grid[y][x];

            DrawRectangleRec(cell_to_draw, cell_value ? CELL_2 : EMPTY_CELL_COLOR); // todo: score -> color
            DrawCellValueText(cell_to_draw, cell_value);
        }
    }
}

void HandleUserInput(){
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
        case KEY_SPACE:
            SpawnNewCell();
            break;
        case KEY_R:
            InitGame(1);
            break;
    }
}

int main(void){
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitGame(0);
    Game.grid[0][0] = 4;
    Game.grid[0][1] = 4;
    Game.grid[0][2] = 4;
    Game.grid[0][3] = 2;
    InitWindow(Game.GUI.screen_width, Game.GUI.screen_height, TITLE);
    SetTargetFPS(120);
    while (!WindowShouldClose())
    {
        if (IsWindowResized()) SetupGUI(GetScreenHeight(), GetScreenWidth());

        Game.state = Game.tasks_in_process? ANIMATING : RUNNING;

        switch (Game.state) {
            case RUNNING:
                HandleUserInput();
                break;
            case ANIMATING:
                HandleTasks();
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
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
