#include <raylib.h>

const Color CELL_VALUE_TO_CELL_COLOR[16] = {
	(Color){238, 228, 218, 255},
	(Color){237, 224, 200, 255},
	(Color){242, 177, 121, 255},
	(Color){245, 149, 99, 255},
	(Color){246, 124, 95, 255},
	(Color){246, 94, 59, 255},
	(Color){237, 207, 114, 255},
	(Color){237, 204, 97, 255},
	(Color){237, 200, 80, 255},
	(Color){237, 197, 63, 255},
	(Color){237, 194, 46, 255},
	(Color){238, 228, 218, 255},
	(Color){237, 194, 46, 255},
	(Color){242, 177, 121, 255},
	(Color){245, 149, 99, 255},
	(Color){246, 124, 95, 255}
};

const Color CELL_VALUE_TO_TEXT_COLOR[16] = {
	(Color){119, 110, 101, 255},
	(Color){119, 110, 101, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){249, 246, 242, 255},
	(Color){119, 110, 101, 255},
	(Color){249, 246, 242, 255},
	(Color){119, 110, 101, 255},
	(Color){119, 110, 101, 255},
	(Color){249, 246, 242, 255}
};

const Color GAME_BACKGROUND_COLOR = (Color){238, 228, 218, 255};
const Color GRID_BACKGROUND_COLOR = (Color){146, 135, 125, 255};
const Color EMPTY_CELL_COLOR = (Color){158, 148, 138, 255};
const Color TITLE_COLOR = (Color){119, 110, 101, 255};
const Color RECORD_TITLE_COLOR = (Color){194, 181, 169, 255};
const Color TRANSPARENT_WHITE = (Color){255, 255, 255, 127};
