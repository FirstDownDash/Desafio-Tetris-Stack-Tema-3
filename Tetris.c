#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Bibliotecas específicas da plataforma para entrada não bloqueante e tempo
#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <unistd.h>
#include <termios.h>
// Função para simular _kbhit() em sistemas não-Windows
int _kbhit(void) {
    struct timeval tv;
    fd_set fds;
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
    return FD_ISSET(STDIN_FILENO, &fds);
}
// Função para simular _getch()
int _getch(void) {
    struct termios oldt, newt;
    int ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}
#define Sleep(x) usleep(x * 1000)
#endif


// --- Constantes do Jogo ---
#define BOARD_WIDTH 12
#define BOARD_HEIGHT 22
#define EMPTY_SPACE ' '
#define BORDER_CHAR '#'
#define PIECE_CHAR 'X'

// --- Estruturas de Dados ---

// Representa a peça atualmente em jogo
typedef struct {
    int x;
    int y;
    int type;
    int rotation;
} CurrentPiece;

// Matriz global com as definições de todas as peças e suas rotações
// Formato: [tipo_da_peça][rotação][linha][coluna]
const int TETROMINOES[7][4][4][4] = {
    // I
    {{{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}}, {{0,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,1,0,0}}, {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}}, {{0,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,1,0,0}}},
    // O
    {{{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}},
    // T
    {{{0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,0,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}}, {{0,0,0,0}, {1,1,1,0}, {0,1,0,0}, {0,0,0,0}}, {{0,1,0,0}, {1,1,0,0}, {0,1,0,0}, {0,0,0,0}}},
    // L
    {{{0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,0,0}, {0,1,0,0}, {0,1,1,0}, {0,0,0,0}}, {{0,0,0,0}, {1,1,1,0}, {1,0,0,0}, {0,0,0,0}}, {{1,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}}},
    // J
    {{{1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,1,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}}, {{0,0,0,0}, {1,1,1,0}, {0,0,1,0}, {0,0,0,0}}, {{0,1,0,0}, {0,1,0,0}, {1,1,0,0}, {0,0,0,0}}},
    // S
    {{{0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0}}, {{0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}}, {{0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0}}},
    // Z
    {{{1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}}, {{1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}, {{0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}}}
};

// --- Protótipos das Funções ---
void init_board(char board[BOARD_HEIGHT][BOARD_WIDTH]);
void draw_board(char board[BOARD_HEIGHT][BOARD_WIDTH], const CurrentPiece *piece, int score);
void spawn_new_piece(CurrentPiece *piece);
int check_collision(const char board[BOARD_HEIGHT][BOARD_WIDTH], const CurrentPiece *piece);
void lock_piece(char board[BOARD_HEIGHT][BOARD_WIDTH], const CurrentPiece *piece);
void clear_lines(char board[BOARD_HEIGHT][BOARD_WIDTH], int *score);

// --- Função Principal ---
int main() {
    srand(time(NULL));
    char board[BOARD_HEIGHT][BOARD_WIDTH];
    CurrentPiece piece;
    int game_over = 0;
    int score = 0;

    long long last_time = clock();
    int game_speed = 500; // Milissegundos por queda

    init_board(board);
    spawn_new_piece(&piece);

    while (!game_over) {
        // --- CONTROLE DE ENTRADA ---
        if (_kbhit()) {
            CurrentPiece temp_piece = piece;
            switch (_getch()) {
                case 'a': case 'A': temp_piece.x--; break; // Esquerda
                case 'd': case 'D': temp_piece.x++; break; // Direita
                case 's': case 'S': temp_piece.y++; break; // Acelerar queda
                case 'w': case 'W': // Girar peça
                    temp_piece.rotation = (temp_piece.rotation + 1) % 4;
                    break;
            }
            if (!check_collision(board, &temp_piece)) {
                piece = temp_piece;
            }
        }

        // --- LÓGICA DO JOGO (GRAVIDADE) ---
        if ((clock() - last_time) > game_speed) {
            last_time = clock();
            CurrentPiece temp_piece = piece;
            temp_piece.y++;

            if (check_collision(board, &temp_piece)) {
                lock_piece(board, &piece);
                clear_lines(board, &score);
                spawn_new_piece(&piece);

                // Verifica se a nova peça já colide, indicando fim de jogo
                if (check_collision(board, &piece)) {
                    game_over = 1;
                }
            } else {
                piece = temp_piece;
            }
        }

        // --- RENDERIZAÇÃO ---
        draw_board(board, &piece, score);
        Sleep(50); // Pequena pausa para não sobrecarregar a CPU
    }

    // --- TELA DE FIM DE JOGO ---
    #ifdef _WIN32
    system("cls");
    #else
    system("clear");
    #endif
    printf("\n\n\n\n");
    printf("        ==========================\n");
    printf("        =        GAME OVER       =\n");
    printf("        ==========================\n\n");
    printf("        Sua pontuacao final: %d\n\n\n\n", score);

    return 0;
}

// --- Implementação das Funções ---

void init_board(char board[BOARD_HEIGHT][BOARD_WIDTH]) {
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            if (j == 0 || j == BOARD_WIDTH - 1 || i == BOARD_HEIGHT - 1) {
                board[i][j] = BORDER_CHAR;
            } else {
                board[i][j] = EMPTY_SPACE;
            }
        }
    }
}

void draw_board(char board[BOARD_HEIGHT][BOARD_WIDTH], const CurrentPiece *piece, int score) {
    // Cria uma cópia temporária do tabuleiro para desenhar a peça caindo
    char temp_board[BOARD_HEIGHT][BOARD_WIDTH];
    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            temp_board[i][j] = board[i][j];
        }
    }

    // "Carimba" a peça atual na cópia do tabuleiro
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (TETROMINOES[piece->type][piece->rotation][i][j] == 1) {
                temp_board[piece->y + i][piece->x + j] = PIECE_CHAR;
            }
        }
    }

    // Limpa a tela e redesenha tudo
    #ifdef _WIN32
    system("cls");
    #else
    system("clear");
    #endif

    printf("TETRIS STACK\n");
    printf("Pontuacao: %d\n", score);
    printf("----------------\n");

    for (int i = 0; i < BOARD_HEIGHT; i++) {
        for (int j = 0; j < BOARD_WIDTH; j++) {
            printf("%c", temp_board[i][j]);
        }
        printf("\n");
    }
    printf("----------------\n");
    printf("Controles: A(Esq) D(Dir) S(Desce) W(Gira)\n");
}

void spawn_new_piece(CurrentPiece *piece) {
    piece->x = BOARD_WIDTH / 2 - 2;
    piece->y = 0;
    piece->type = rand() % 7;
    piece->rotation = 0;
}

int check_collision(const char board[BOARD_HEIGHT][BOARD_WIDTH], const CurrentPiece *piece) {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (TETROMINOES[piece->type][piece->rotation][i][j] == 1) {
                int board_x = piece->x + j;
                int board_y = piece->y + i;

                // Verifica se a peça está tocando em algo que não seja um espaço vazio
                if (board[board_y][board_x] != EMPTY_SPACE) {
                    return 1; // Colisão detectada
                }
            }
        }
    }
    return 0; // Sem colisão
}

void lock_piece(char board[BOARD_HEIGHT][BOARD_WIDTH], const CurrentPiece *piece) {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (TETROMINOES[piece->type][piece->rotation][i][j] == 1) {
                board[piece->y + i][piece->x + j] = PIECE_CHAR;
            }
        }
    }
}

void clear_lines(char board[BOARD_HEIGHT][BOARD_WIDTH], int *score) {
    for (int i = BOARD_HEIGHT - 2; i >= 0; i--) {
        int is_line_full = 1;
        for (int j = 1; j < BOARD_WIDTH - 1; j++) {
            if (board[i][j] == EMPTY_SPACE) {
                is_line_full = 0;
                break;
            }
        }

        if (is_line_full) {
            (*score) += 100;
            // Desloca todas as linhas acima para baixo
            for (int k = i; k > 0; k--) {
                for (int j = 1; j < BOARD_WIDTH - 1; j++) {
                    board[k][j] = board[k - 1][j];
                }
            }
            // A linha do topo fica vazia
            for (int j = 1; j < BOARD_WIDTH - 1; j++) {
                board[0][j] = EMPTY_SPACE;
            }
            i++; // Verifica a mesma linha novamente, pois ela agora contém o conteúdo da linha de cima
        }
    }
}