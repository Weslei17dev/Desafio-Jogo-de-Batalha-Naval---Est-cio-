#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define N 10
#define MAX_SHIPS 5

typedef enum { EMPTY = 0, SHIP = 1, HIT = 2, MISS = 3 } Cell;

typedef struct {
    int size;
    char name[20];
} ShipType;

const ShipType ship_types[MAX_SHIPS] = {
    {5, "Porta-aviões"},
    {4, "Navio-tanque"},
    {3, "Encouraçado"},
    {3, "Submarino"},
    {2, "Contratorpedeiro"}
};

typedef struct {
    Cell board[N][N];
    int ships_remaining;
} Player;

void clear_stdin() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

void init_player(Player *p) {
    for (int i=0;i<N;i++) for (int j=0;j<N;j++) p->board[i][j] = EMPTY;
    p->ships_remaining = 0;
}

void print_boards(const Player *me, const Player *enemy, int revealEnemy) {
    printf("    Seu tabuleiro\t\t\tTabuleiro do inimigo\n");
    printf("   ");
    for (int j=0;j<N;j++) printf("%2d", j+1);
    printf("     |   ");
    for (int j=0;j<N;j++) printf("%2d", j+1);
    printf("\n");

    for (int i=0;i<N;i++) {
        printf(" %c ", 'A'+i);
        for (int j=0;j<N;j++) {
            char ch;
            switch (me->board[i][j]) {
                case EMPTY: ch = '.'; break;
                case SHIP: ch = 'S'; break;
                case HIT: ch = 'X'; break;
                case MISS: ch = 'o'; break;
                default: ch = '?';
            }
            printf("%2c", ch);
        }
        printf("     |   %c ", 'A'+i);
        for (int j=0;j<N;j++) {
            char ch;
            Cell c = enemy->board[i][j];
            if (c == HIT) ch = 'X';
            else if (c == MISS) ch = 'o';
            else if (c == SHIP && revealEnemy) ch = 'S';
            else ch = '.';
            printf("%2c", ch);
        }
        printf("\n");
    }
    printf("\nLegenda: S = Navio, X = Acerto, o = Erro, . = Água\n\n");
}

int can_place(Cell board[N][N], int r, int c, int size, int horiz) {
    if (horiz) {
        if (c + size > N) return 0;
        for (int j=c;j<c+size;j++) if (board[r][j] != EMPTY) return 0;
    } else {
        if (r + size > N) return 0;
        for (int i=r;i<r+size;i++) if (board[i][c] != EMPTY) return 0;
    }
    return 1;
}

void place_ship(Cell board[N][N], int r, int c, int size, int horiz) {
    if (horiz) {
        for (int j=c;j<c+size;j++) board[r][j] = SHIP;
    } else {
        for (int i=r;i<r+size;i++) board[i][c] = SHIP;
    }
}

void random_place_all(Player *p) {
    for (int s=0;s<MAX_SHIPS;s++) {
        int size = ship_types[s].size;
        int placed = 0;
        while (!placed) {
            int horiz = rand()%2;
            int r = rand()%N;
            int c = rand()%N;
            if (can_place(p->board, r, c, size, horiz)) {
                place_ship(p->board, r, c, size, horiz);
                p->ships_remaining += size;
                placed = 1;
            }
        }
    }
}

void manual_place(Player *p) {
    printf("Escolha as posições dos navios (formato: A5 H/V para horizontal/vertical).\n");
    printf("Exemplo: B3 H (coloca horizontal a partir de B3). Linhas = A-J, Colunas = 1-10\n\n");
    for (int s=0;s<MAX_SHIPS;s++) {
        int size = ship_types[s].size;
        char name[20];
        strcpy(name, ship_types[s].name);
        int placed = 0;
        while (!placed) {
            print_boards(p, p, 1);
            printf("Posicione %s (tamanho %d): ", name, size);
            char line[100];
            if (!fgets(line, sizeof(line), stdin)) return;
            char rowc;
            int col;
            char dir = ' ';
            if (sscanf(line, " %c %d %c", &rowc, &col, &dir) < 2) {
                if (sscanf(line, " %c%d%c", &rowc, &col, &dir) < 2) {
                    printf("Entrada inválida. Tente exemplo: B3 H\n");
                    continue;
                }
            }
            rowc = toupper(rowc);
            dir = toupper(dir);
            if (rowc < 'A' || rowc > 'A'+N-1 || col < 1 || col > N) {
                printf("Coordenada inválida. Linhas A-J, colunas 1-10.\n");
                continue;
            }
            int r = rowc - 'A';
            int c = col - 1;
            int horiz;
            if (dir == 'H' || dir == 'R' || dir == '1') horiz = 1;
            else if (dir == 'V' || dir == 'C' || dir == '0') horiz = 0;
            else {
                printf("Orientação (H = horizontal, V = vertical): ");
                char oline[10];
                if (!fgets(oline, sizeof(oline), stdin)) return;
                if (toupper(oline[0]) == 'H') horiz = 1;
                else horiz = 0;
            }
            if (!can_place(p->board, r, c, size, horiz)) {
                printf("Não é possível posicionar aí (ultrapassa ou sobrepõe). Tente outra posição.\n");
                continue;
            }
            place_ship(p->board, r, c, size, horiz);
            p->ships_remaining += size;
            placed = 1;
        }
    }
}

int parse_shot(const char *input, int *r, int *c) {
    char rowc;
    int col;
    if (sscanf(input, " %c%d", &rowc, &col) >= 2) {
        rowc = toupper(rowc);
        if (rowc < 'A' || rowc > 'A'+N-1) return 0;
        if (col < 1 || col > N) return 0;
        *r = rowc - 'A';
        *c = col - 1;
        return 1;
    }
    return 0;
}

int take_shot(Player *attacker_view, Player *defender, int r, int c) {
    if (attacker_view->board[r][c] == HIT || attacker_view->board[r][c] == MISS) {
        return -1; 
    }
    if (defender->board[r][c] == SHIP) {
        defender->board[r][c] = HIT;
        attacker_view->board[r][c] = HIT;
        defender->ships_remaining--;
        return 1; 
    } else {
        attacker_view->board[r][c] = MISS;
        if (defender->board[r][c] == EMPTY) defender->board[r][c] = MISS;
        return 0; 
    }
}

int all_ships_sunk(const Player *p) {
    return p->ships_remaining <= 0;
}

void player_turn(Player *me_view, Player *enemy) {
    char line[100];
    int r,c;
    while (1) {
        print_boards(me_view, enemy, 0);
        printf("Seu turno - Digite onde atirar (ex: A5): ");
        if (!fgets(line, sizeof(line), stdin)) exit(0);
        if (!parse_shot(line, &r, &c)) {
            printf("Entrada inválida.\n");
            continue;
        }
        int res = take_shot(me_view, enemy, r, c);
        if (res == -1) {
            printf("Você já atirou aí. Tente outra posição.\n");
            continue;
        } else if (res == 1) {
            printf("Acertou em %c%d!\n", 'A'+r, c+1);
            if (all_ships_sunk(enemy)) {
                printf("Você afundou todos os navios inimigos! Você venceu!\n");
            } else {
                printf("Você pode jogar novamente (acerto permite novo tiro).\n");
                continue;
            }
        } else {
            printf("Errou em %c%d.\n", 'A'+r, c+1);
        }
        break; 
    }
}

void computer_turn(Player *comp_view, Player *player) {
    int r,c,res;
    do {
        r = rand()%N;
        c = rand()%N;
    } while (comp_view->board[r][c] == HIT || comp_view->board[r][c] == MISS);
    printf("Inimigo atira em %c%d ... ", 'A'+r, c+1);
    res = take_shot(comp_view, player, r, c);
    if (res == 1) {
        printf("Acertou!\n");
        if (all_ships_sunk(player)) {
            printf("O inimigo afundou todos os seus navios. Você perdeu.\n");
        } else {
            printf("Inimigo tem outro tiro (acerto) ...\n");
            computer_turn(comp_view, player); 
        }
    } else if (res == 0) {
        printf("Errou.\n");
    } else {
        printf("Algo estranho aconteceu (tiro repetido).\n");
    }
}

int ask_yesno(const char *prompt) {
    char buf[10];
    while (1) {
        printf("%s (S/N): ", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) exit(0);
        if (toupper(buf[0]) == 'S') return 1;
        if (toupper(buf[0]) == 'N') return 0;
    }
}

int main(void) {
    srand((unsigned)time(NULL));
    Player human, human_view; 
    Player computer, computer_view; 

    init_player(&human);
    init_player(&human_view);
    init_player(&computer);
    init_player(&computer_view);

    printf("=== Batalha Naval - Humano vs Computador ===\n\n");
    if (ask_yesno("Deseja posicionar os navios manualmente?")) {
        manual_place(&human);
    } else {
        random_place_all(&human);
    }

    random_place_all(&computer);

    printf("Posicionamento concluído. Vamos começar a batalha!\n\n");

    while (1) {
        player_turn(&human_view, &computer);
        if (all_ships_sunk(&computer)) {
            printf("Parabéns! Você venceu o jogo!\n");
            break;
        }

        computer_turn(&computer_view, &human);
        if (all_ships_sunk(&human)) {
            printf("Fim de jogo. O computador venceu.\n");
            break;
        }
    }

    printf("\n--- Tabuleiros finais ---\n");
    print_boards(&human, &computer, 1);

    printf("Obrigado por jogar!\n");
    return 0;
}