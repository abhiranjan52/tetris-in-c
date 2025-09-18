#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>

#define HEIGHT	40
#define WIDTH	10
#define block2	"██"
#define block1	"[]"

typedef struct TETROMINO {
	int pos[4][2];
	char type;
} tetromino;

int clear_lines(char board[HEIGHT][WIDTH]);
void print_board(char board[HEIGHT][WIDTH]);
char wait_for_keypress(double milliseconds);
void init_tetronimo(tetromino *tet, char type);
bool check_loss(char board[HEIGHT][WIDTH], tetromino *tet);
void create_frame(char board[HEIGHT][WIDTH], tetromino *tet);
void lock_tetromino(char board[HEIGHT][WIDTH], tetromino *tet);
bool move_tetronimo(tetromino *tet, char board[HEIGHT][WIDTH], char dir);
bool rotate_tetronimo(tetromino *tet, char board[HEIGHT][WIDTH], char dir);

int main(int argc, char *argv[]) {
	struct termios old_tio, new_tio;
	tcgetattr(STDIN_FILENO, &old_tio);

	new_tio = old_tio;
	new_tio.c_lflag &= (~ICANON & ~ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);

	int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
	fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);

	// setup
	srand(time(NULL));
	tetromino tet;
	init_tetronimo(&tet, rand() % 7 + 1);
	char board[HEIGHT][WIDTH];
	memset(board, 0, sizeof(char [HEIGHT][WIDTH]));
	create_frame(board, &tet);
	printf("\e[1;1H\e[2J");
	print_board(board);

	// loop
	int lines_cleared = 0;
	bool can_hold = true;
	char held_piece = 0;
	bool game_over = false;
	while (!game_over) {
		char key = wait_for_keypress(500);
		bool collision = false;
		switch (key) {
			case 0:
			case 'B': // down arrow key = soft drop
				collision = move_tetronimo(&tet, board, 'd');
				break;
			case 'A': // up arrow key = rotate anticlockwise
				rotate_tetronimo(&tet, board, 'l');
				break;
			case 'z': // z key = rotate clockwise
				rotate_tetronimo(&tet, board, 'r');
				break;
			case 'C': // right arrow key = move right
				collision = move_tetronimo(&tet, board, 'r');
				break;
			case 'D': // left arrow key = move left
				collision = move_tetronimo(&tet, board, 'l');
				break;
			case ' ': // spacebar = hard drop
				while (!(collision = move_tetronimo(&tet, board, 'd')));
				break;
			case 'c': // c key = hold queue
				if (can_hold) {
					can_hold = false;
					if (held_piece) {
						char hold = tet.type;
						init_tetronimo(&tet, held_piece);
						held_piece = hold;
					} else {
						held_piece = tet.type;
						init_tetronimo(&tet, rand() % 7 + 1);
					}
				}
				break;
		}

		create_frame(board, &tet);
		if (collision) {
			lock_tetromino(board, &tet);
			can_hold = true;
			lines_cleared += clear_lines(board);
			game_over = check_loss(board, &tet);
			create_frame(board, &tet);
		}
		printf("\e[H");
		print_board(board);
		printf("LINES CLEARED = %d\n", lines_cleared);
		if (game_over) printf("GAME OVER\n");
	}

	tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);

	return 0;
}

char wait_for_keypress(double milliseconds) {
	char c;
	double start = (double) clock() * 1000 / CLOCKS_PER_SEC, found;
	while ((found = (double) clock() * 1000 / CLOCKS_PER_SEC) - start < milliseconds) {
		if (read(STDIN_FILENO, &c, 1) <= 0) {
			continue;
		}
		if (c == '\033' || c == ' ' || c == 'z' || c == 'c') {
			if (c == '\033') {
				read(STDIN_FILENO, &c, 1);
            	read(STDIN_FILENO, &c, 1);
			}
			return c;
		}
	}

	return 0;
}

void lock_tetromino(char board[HEIGHT][WIDTH], tetromino *tet) {
	for (int i = 0; i < 4; i++) {
		board[tet->pos[i][0]][tet->pos[i][1]] |= 0x10;
	}
	init_tetronimo(tet, rand() % 7 + 1);
}

bool check_loss(char board[HEIGHT][WIDTH], tetromino *tet) {
	for (int i = 0; i < 4; i++)
		if (board[tet->pos[i][0]][tet->pos[i][1]] & 0x10)
			return true;
	return false;
}

bool check_line(char line[WIDTH]) {
	for (int i = 0; i < WIDTH; i++)
		if ((line[i] & 0x10) == 0)
			return false;
	return true;
}

int clear_lines(char board[HEIGHT][WIDTH]) {
	int lines = 0;
	int ptr1  = 0;
	for (int i = HEIGHT - 1; i > HEIGHT / 2 - 1; i--) {
		if (check_line(board[i])) {
			lines++;
			ptr1 = i;
			break;
		}
	}
	
	if (lines == 0) return lines;

	for (ptr1; ptr1 > HEIGHT / 2 - 1; ptr1--) {
		if (check_line(board[ptr1-lines])) {
			lines++;
			ptr1++;
			continue;
		}
		memcpy(board[ptr1], board[ptr1-lines], sizeof(char [WIDTH]));
	}

	memset(board[ptr1-lines], 0, sizeof(char [WIDTH])*lines);

	return lines;
}

bool move_tetronimo(tetromino *tet, char board[HEIGHT][WIDTH], char dir) {
	if (dir == 'd') {
		for (int i = 0; i < 4; i++) {
			int row = tet->pos[i][0] + 1;
			int col = tet->pos[i][1];
			if (row >= HEIGHT || board[row][col] & 0x10)
				return true;
		}
		for (int i = 0; i < 4; i++) {
			tet->pos[i][0]++;
		}
	} else if (dir == 'l' || dir == 'r') {
		int off = dir == 'l' ? -1 : 1;
		for (int i = 0; i < 4; i++) {
			int row = tet->pos[i][0];
			int col = tet->pos[i][1] + off;
			if (col < 0 || col >= WIDTH || board[row][col] & 0x10)
				return false;
		}
		for (int i = 0; i < 4; i++) {
			tet->pos[i][1] += off;
		}
	}
	return false;
}

bool rotate_tetronimo(tetromino *tet, char board[HEIGHT][WIDTH], char dir) {
	if (tet->type & 0xf == 0x4)
		return false;
	int sin_theta = dir == 'l' ? 1 : -1;
	int rot_x, rot_y;
	switch (tet->type & 0xf) {
		case 0x1:
			rot_x = tet->pos[1][1], rot_y = tet->pos[1][0];
			break;
		case 0x6:
			rot_x = tet->pos[3][1], rot_y = tet->pos[3][0];
			break;
		case 0x2:
		case 0x3:
		case 0x5:
		case 0x7:
			rot_x = tet->pos[2][1], rot_y = tet->pos[2][0];
			break;
	}
	for (int i = 0; i < 4; i++) {
		int x = tet->pos[i][1] - rot_x, y = rot_y - tet->pos[i][0];
		int row = rot_y - x * sin_theta, col = rot_x - y * sin_theta;
		if (row >= HEIGHT || col < 0 || col >= WIDTH || board[row][col] & 0x10)
			return true;
	}
	for (int i = 0; i < 4; i++) {
		int x = tet->pos[i][1] - rot_x, y = rot_y - tet->pos[i][0];
		tet->pos[i][0] = rot_y - x * sin_theta;
		tet->pos[i][1] = rot_x - y * sin_theta;
	}
	return false;
}

void print_board(char board[HEIGHT][WIDTH]) {
	printf("╔");
	for (int i = 0; i < WIDTH; i++)
		printf("══");
	printf("╗\n");

	for (int i = 20; i < HEIGHT; i++) {
		printf("║");
		for (int j = 0; j < WIDTH; j++) {
			switch (board[i][j] & 0xf) {
				case 0:
					printf("  ");
					break;
				case 0x1:
					printf("\e[38;5;51m%s\e[0m", block2);
					break;
				case 0x2:
					printf("\e[38;5;21m%s\e[0m", block2);
					break;
				case 0x3:
					printf("\e[38;5;129m%s\e[0m", block2);
					break;
				case 0x4:
					printf("\e[38;5;190m%s\e[0m", block2);
					break;
				case 0x5:
					printf("\e[38;5;208m%s\e[0m", block2);
					break;
				case 0x6:
					printf("\e[38;5;46m%s\e[0m", block2);
					break;
				case 0x7:
					printf("\e[38;5;196m%s\e[0m", block2);
					break;
				case 0x8:
					printf("\e[38;5;245m%s\e[0m", block2);
					break;
			}
		}
		printf("║\n");
	}

	printf("╚");
    for (int i = 0; i < WIDTH; i++)
        printf("══");
    printf("╝\n");
}

void create_frame(char board[HEIGHT][WIDTH], tetromino *tet) {
	static tetromino ghost;
	for (int i = 0; i < HEIGHT; i++) {
		for (int j = 0; j < WIDTH; j++) {
			if ((board[i][j] & 0xf) != 0 && (board[i][j] & 0x10) == 0) {
				board[i][j] = 0;
			}
		}
	}

	memcpy(ghost.pos, tet->pos, sizeof(int [4][2]));
	while (!move_tetronimo(&ghost, board, 'd'));
	for (int i = 0; i < 4; i++) {
		if (ghost.pos[i][0] > -1 && ghost.pos[i][0] < HEIGHT && ghost.pos[i][1] > -1 && ghost.pos[i][1] < WIDTH)
			board[ghost.pos[i][0]][ghost.pos[i][1]] = 0x8; // 0x8 means ghost piece
	}

	for (int i = 0; i < 4; i++) {
		if (tet->pos[i][0] > -1 && tet->pos[i][0] < HEIGHT && tet->pos[i][1] > -1 && tet->pos[i][1] < WIDTH)
			board[tet->pos[i][0]][tet->pos[i][1]] = tet->type;
	}
}

void init_tetronimo(tetromino *tet, char type) {
	static int I[4][2] = {{20, 3}, {20, 4}, {20, 5}, {20, 6}};
	static int O[4][2] = {{20, 4}, {20, 5}, {21, 4}, {21, 5}};
	static int T[4][2] = {{20, 4}, {21, 3}, {21, 4}, {21, 5}};
	static int J[4][2] = {{20, 3}, {21, 3}, {21, 4}, {21, 5}};
	static int L[4][2] = {{20, 5}, {21, 3}, {21, 4}, {21, 5}};
	static int S[4][2] = {{20, 4}, {20, 5}, {21, 3}, {21, 4}};
	static int Z[4][2] = {{20, 4}, {20, 5}, {21, 5}, {21, 6}};

	switch (type) {
		case 0x1: // 0x1: I
			memcpy(tet->pos, I, sizeof(I));
			tet->type = type;
			break;
		case 0x2: // 0x2: J
			memcpy(tet->pos, J, sizeof(J));
			tet->type = type;
			break;
		case 0x3: // 0x3: T
			memcpy(tet->pos, T, sizeof(T));
			tet->type = type;
			break;
		case 0x4: // 0x4: O
			memcpy(tet->pos, O, sizeof(O));
			tet->type = type;
			break;
		case 0x5: // 0x5: L
			memcpy(tet->pos, L, sizeof(L));
			tet->type = type;
			break;
		case 0x6: // 0x6: S
			memcpy(tet->pos, S, sizeof(S));
			tet->type = type;
			break;
		case 0x7: // 0x7: Z
			memcpy(tet->pos, Z, sizeof(Z));
			tet->type = type;
			break;
	}
}