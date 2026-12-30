#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <ctype.h>
#include <stdbool.h>

enum PieceType
{
    PAWN = 0,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
    EMPTY
};

#define PLAYER_WHITE 1
#define PLAYER_BLACK 2

typedef struct piece_t
{
    bool isWhite;
    int type;
} piece_t;

typedef struct pos_t
{
    int letter;
    int num;
} pos_t;

typedef struct chessboard_t
{
    char **board;

    unsigned int short_castling;
    unsigned int long_castling;
    unsigned int check;
    unsigned int mate;
    unsigned int turn;
    unsigned int ply;
    bool flipped;
} chessboard_t;

chessboard_t chessboard;

char *chess_pieces_white[] = {"♙", "♘", "♗", "♖", "♕", "♔"};
char *chess_pieces_black[] = {"♟︎", "♞", "♝", "♜", "♛", "♚"};

void gotoxy(int cursorx, int cursory)
{
    HANDLE hConsoleHandle;
    hConsoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);

    COORD dwPos = {cursorx, cursory};

    SetConsoleCursorPosition(hConsoleHandle, dwPos);
}

int display_piece(char c)
{

    char low_c = tolower(c);
    int idx = -1;
    if (low_c == 'p')
        idx = 0;
    if (low_c == 'n')
        idx = 1;
    if (low_c == 'b')
        idx = 2;
    if (low_c == 'r')
        idx = 3;
    if (low_c == 'q')
        idx = 4;
    if (low_c == 'k')
        idx = 5;
    if (idx == -1)
    {
        putchar(c);
        putchar(c);
    }
    else
    {
        if (tolower(c) == c)
            printf("%s ", chess_pieces_black[idx]);
        else
            printf("%s ", chess_pieces_white[idx]);
    }
    return c;
}

void init_board()
{
    char chessboard_orig[8][8] = {
        {'R', 'N', 'B', 'Q', 'K', 'B', 'N', 'R'},
        {'P', 'P', 'P', 'P', 'P', 'P', 'P', 'P'},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {'p', 'p', 'p', 'p', 'p', 'p', 'p', 'p'},
        {'r', 'n', 'b', 'q', 'k', 'b', 'n', 'r'}};

    chessboard.board = calloc(sizeof(char *), 8);
    for (size_t i = 0; i < sizeof(chessboard_orig[0]); i++)
    {
        chessboard.board[i] = calloc(sizeof(chessboard_orig[i]), 1);
        memcpy(chessboard.board[i], chessboard_orig[i], sizeof(chessboard_orig[i]));
    }
    chessboard.short_castling = PLAYER_WHITE | PLAYER_BLACK;
    chessboard.long_castling = PLAYER_WHITE | PLAYER_BLACK;
    chessboard.check = 0;
    chessboard.mate = 0;
    chessboard.flipped = false;
    chessboard.turn = PLAYER_WHITE;
    chessboard.ply = 0;
}

void get_piece(pos_t pos, piece_t *piece)
{
    char c = chessboard.board[pos.num][pos.letter];
    if (c == ' ')
    {
        piece->type = EMPTY;
        return;
    }
    piece->isWhite = (tolower(c) != c);
    switch (tolower(c))
    {
    case 'p':
        piece->type = PAWN;
        return;
    case 'n':
        piece->type = KNIGHT;
        return;
    case 'b':
        piece->type = BISHOP;
        return;
    case 'r':
        piece->type = ROOK;
        return;
    case 'q':
        piece->type = QUEEN;
        return;
    case 'k':
        piece->type = KING;
        return;
    default:
        piece->type = -1;
    }
}

void decode_pos(char *pos_buf, pos_t *orig, pos_t *dest, bool *valid_move)
{
    // char *ini_posbuf = pos_buf;
    size_t len_buf = strlen(pos_buf);
    if (len_buf != 4)
    {
        *valid_move = false;
        return;
    }

    for (int i = 0; i < len_buf; i++)
        pos_buf[i] = tolower(pos_buf[i]);

    *valid_move = true;

    const char pawn_charset[] = "abcdefgh";
    const char num_pawn_charset[] = "12345678";
    if (pos_buf[0] >= 'a' && pos_buf[0] <= 'h')
        orig->letter = pos_buf[0] - 'a';
    else
        *valid_move = false;

    if (pos_buf[1] >= '1' && pos_buf[1] <= '8')
        orig->num = pos_buf[1] - '1';
    else
        *valid_move = false;

    if (pos_buf[2] >= 'a' && pos_buf[2] <= 'h')
        dest->letter = pos_buf[2] - 'a';
    else
        *valid_move = false;

    if (pos_buf[3] >= '1' && pos_buf[3] <= '8')
        dest->num = pos_buf[3] - '1';
    else
        *valid_move = false;
}

void display_board(char *board[])
{
    printf("%d. %s to play\n", chessboard.ply / 2 + 1, chessboard.turn == PLAYER_WHITE ? "White" : "Black");
    if (chessboard.check > 0)
        printf("%s is in check!\n", chessboard.turn == PLAYER_WHITE ? "White" : "Black");
    if (chessboard.turn == PLAYER_WHITE)
    {
        for (int i = 7; i >= 0; i--)
        {
            for (int j = 0; j < 8; j++)
                display_piece(board[i][j]);

            printf("| %d\n", i + 1);
        }
        puts("a b c d e f g h");
    }
    else
    {
        for (int i = 0; i < 8; i++)
        {
            for (int j = 7; j >= 0; j--)
                display_piece(board[i][j]);

            printf("| %d\n", i + 1);
        }

        puts("h g f e d c b a");
    }
}

bool pos_equal(pos_t p1, pos_t p2)
{
    return p1.letter == p2.letter && p1.num == p2.num;
}

bool legal(pos_t orig, pos_t dest)
{
    char piece = chessboard.board[orig.num][orig.letter];
    if (piece == ' ')
        return false;

    if (chessboard.turn == PLAYER_WHITE && tolower(piece) == piece)
        return false;
    if (chessboard.turn == PLAYER_BLACK && toupper(piece) == piece)
        return false;

    piece_t orig_piece, dest_piece;
    get_piece(orig, &orig_piece);
    get_piece(dest, &dest_piece);
    if (orig_piece.isWhite == dest_piece.isWhite && dest_piece.type != EMPTY)
        return false; // cannot overlap oneself pieces

    if (pos_equal(orig, dest)) // must move a piece per turn
        return false;

    int delta_x = dest.letter - orig.letter;
    int delta_y = dest.num - orig.num;
    int dist_x = abs(delta_x);
    int dist_y = abs(delta_y);
    int sign_x = (delta_x < 0) ? -1 : 1;
    int sign_y = (delta_y < 0) ? -1 : 1;

    switch (orig_piece.type)
    {
    case KNIGHT:

        return (dist_x == 1 && dist_y == 2) || (dist_x == 2 && dist_y == 1);
    case PAWN:
        if ((delta_y > 0 && !orig_piece.isWhite) || (delta_y < 0 && orig_piece.isWhite)) // pawns cannot move backwards
            return false;
        if (dest_piece.type == EMPTY)
        {
            if (delta_x != 0)
                return false;

            // TODO: MISSING PROMOTION

            if (dist_y == 2) // double pawn move, initial
                return (orig_piece.isWhite && orig.num == 1) || (!orig_piece.isWhite && orig.num == 6);

            return (dist_y == 1); // single pawn move
        }
        return (delta_y == 1 && dist_x == 1 && orig_piece.isWhite) || (delta_y == -1 && dist_x == 1 && !orig_piece.isWhite);

    case BISHOP:
        if (dist_x != dist_y || dist_x == 0 || dist_y == 0) // must be diagonal
            return false;

        for (int i = 1; i <= dist_x; i++)
        {
            pos_t pos_bishop = {orig.letter + i * sign_x, orig.num + i * sign_y};
            piece_t piece_bishop;
            get_piece(pos_bishop, &piece_bishop);
            if (piece_bishop.type != EMPTY && piece_bishop.isWhite == orig_piece.isWhite) // own piece overlapping the diagonal
                return false;
            if (piece_bishop.type != EMPTY && piece_bishop.isWhite != orig_piece.isWhite && !pos_equal(pos_bishop, dest))
                return false;
        }
        return true;

    case ROOK:
        if (dist_x > 0 && dist_y > 0)
            return false; // can only move one axis

        int dist_total = (dist_x > 0) ? dist_x : dist_y;
        for (int i = 1; i < dist_total; i++)
        {
            pos_t pos_rook = {orig.letter, orig.num};
            if (dist_x > 0)
                pos_rook.letter = orig.letter + i * sign_x;
            else
                pos_rook.num = orig.num + i * sign_y;
            piece_t piece_rook;
            get_piece(pos_rook, &piece_rook);

            if (piece_rook.type != EMPTY && piece_rook.isWhite == orig_piece.isWhite) // own piece overlapping the diagonal
                return false;
            if (piece_rook.type != EMPTY && piece_rook.isWhite != orig_piece.isWhite && !pos_equal(pos_rook, dest))
                return false;
        }
        return true;
    case QUEEN:

        if ((dist_x == 0 && dist_y == 0)) // must move
            return false;
        if (dist_x != dist_y && dist_x > 0 && dist_y > 0) // non diagonal
            return false;

        bool asRook = false;
        bool asBishop = false;
        if (dist_x > 0 && dist_y > 0)
            asBishop = true;
        if ((dist_x == 0 && dist_y > 0) || (dist_x > 0 && dist_y == 0))
            asRook = true;

        if (asRook && asBishop || (!asRook && !asBishop))
            return false;

        if (asBishop)
        {
            for (int i = 1; i <= dist_x; i++)
            {
                pos_t pos_bishop = {orig.letter + i * sign_x, orig.num + i * sign_y};
                piece_t piece_bishop;
                get_piece(pos_bishop, &piece_bishop);
                if (piece_bishop.type != EMPTY && piece_bishop.isWhite == orig_piece.isWhite) // own piece overlapping the diagonal
                    return false;
                if (piece_bishop.type != EMPTY && piece_bishop.isWhite != orig_piece.isWhite && !pos_equal(pos_bishop, dest))
                    return false;
            }
            return true;
        }

        if (asRook)
        {
            int dist_total = (dist_x > 0) ? dist_x : dist_y;
            for (int i = 1; i < dist_total; i++)
            {
                pos_t pos_rook = {orig.letter, orig.num};
                if (dist_x > 0)
                    pos_rook.letter = orig.letter + i * sign_x;
                else
                    pos_rook.num = orig.num + i * sign_y;
                piece_t piece_rook;
                get_piece(pos_rook, &piece_rook);

                if (piece_rook.type != EMPTY && piece_rook.isWhite == orig_piece.isWhite) // own piece overlapping the diagonal
                    return false;
                if (piece_rook.type != EMPTY && piece_rook.isWhite != orig_piece.isWhite && !pos_equal(pos_rook, dest))
                    return false;
            }
            return true;
        }
        return false;

    case KING:
        if (dist_x >= 2 || dist_y >= 2) // max one adjacent squares
            return false;

        return true;

        default:
            return false;
    }
}

int main(int argc, char *argv[])
{

    int moved_pawns;

    system("color f0 & chcp 65001 > nul");
    init_board();

    int move_count = 1;
    int charpos, numpos;
    char move_buf[10];
    while (chessboard.mate == 0)
    {
        pos_t orig, dest;
        bool valid_move = false;
        display_board(chessboard.board);
        fgets(move_buf, sizeof(move_buf), stdin);
        move_buf[strcspn(move_buf, "\r\n")] = '\0';
        decode_pos(move_buf, &orig, &dest, &valid_move);
        if (!valid_move)
        {
            printf("Invalid move! Try again (algebraic notation)\n");
            continue;
        }
        // printf("CHR: orig: %c%c, dest: %c%c\n", orig.letter + 'a', orig.num + '1', dest.letter + 'a', dest.num + '1');
        // printf("DEC: orig: %d%d, dest: %d%d\n", orig.letter, orig.num, dest.letter, dest.num);

        char piece = chessboard.board[orig.num][orig.letter];

        printf("legal: %d, piece: %c\n", legal(orig, dest), piece);
        if (legal(orig, dest))
        {
            chessboard.board[dest.num][dest.letter] = piece;
            chessboard.board[orig.num][orig.letter] = ' ';
            piece_t piece;
            get_piece((pos_t) {dest.letter, dest.num}, &piece);
            if(piece.type == PAWN)
            {
                if((piece.isWhite && dest.num == 7) || (!piece.isWhite && dest.num == 0))
                    chessboard.board[dest.num][dest.letter] = piece.isWhite ? 'Q' : 'q'; // promotion
            }
        }
        else
        {
            printf("Illegal move! Try again.\n");
            continue;
        }

        if (chessboard.turn == PLAYER_WHITE)
        {
            chessboard.turn = PLAYER_BLACK;
            chessboard.flipped = true;
        }
        else
        {
            chessboard.turn = PLAYER_WHITE;
            chessboard.flipped = false;
        }
        chessboard.ply++;
    }
    if (chessboard.mate & PLAYER_WHITE)
        printf("Black won!\n");
    else if (chessboard.mate & PLAYER_BLACK)
        printf("White won!\n");
}