//+------------------------------------------------------------------+
//|                                                                  |
//|   CALCULADORA PROFISSIONAL                                       |
//|   Autor   : Douglas Machado                                      |
//|   Versao  : 1.0                                                  |
//|   Linguagem: C++ / Win32 API                                     |
//|   Compilador: Dev-C++ (MinGW) ou g++ -mwindows                   |
//|                                                                  |
//|   Funcoes:                                                       |
//|   - Operacoes basicas: + - * /                                   |
//|   - Memoria: MC MR MS M+ M-                                      |
//|   - Trigonometria (graus): sin cos tan                           |
//|   - Logaritmos: log (base 10) e ln (natural)                     |
//|   - Matematica: sqrt  x^y  1/x  x!  %  +/-  e^x                 |
//|   - Constantes: pi  e                                            |
//|   - Parenteses: ( )                                              |
//|   - Teclado: 0-9 . + - * / = % ( ) Enter Esc Del Backspace       |
//|                                                                  |
//+------------------------------------------------------------------+

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// ======================================================
// CONSTANTES MATEMATICAS
// ======================================================
#ifndef M_PI
#define M_PI  3.14159265358979323846
#endif
#define M_E   2.71828182845904523836

// ======================================================
// DIMENSOES DO LAYOUT
// ======================================================
#define B_W      74      // Largura de cada botao
#define B_H      44      // Altura de cada botao
#define B_PAD    3       // Espaco entre botoes
#define B_COLS   5       // Numero de colunas
#define B_ROWS   8       // Numero de linhas de botoes
#define MARGIN   3       // Margem lateral

// Posicoes calculadas
#define CLIENT_W  (MARGIN + B_COLS*(B_W+B_PAD) - B_PAD + MARGIN)
#define DISP_Y    8
#define DISP_H    68
#define HIST_Y    (DISP_Y + DISP_H + 4)
#define HIST_H    22
#define BTN_Y     (HIST_Y + HIST_H + 6)
#define CLIENT_H  (BTN_Y + B_ROWS*(B_H+B_PAD) - B_PAD + MARGIN)

// ======================================================
// IDs DOS CONTROLES
// ======================================================
#define IDC_DISPLAY  1000
#define IDC_HISTORY  1001

// Linha 0 - Memoria
#define B_MC       2000
#define B_MR       2001
#define B_MS       2002
#define B_MPLUS    2003
#define B_MMINUS   2004

// Linha 1 - Trigonometria
#define B_SIN      2010
#define B_COS      2011
#define B_TAN      2012
#define B_LOG      2013
#define B_LN       2014

// Linha 2 - Funcoes matematicas
#define B_SQRT     2020
#define B_POW      2021
#define B_INV      2022
#define B_FACT     2023
#define B_PCT      2024

// Linha 3 - Constantes e utilitarios
#define B_PI       2030
#define B_EUL      2031
#define B_SIGN     2032
#define B_CE       2033
#define B_C_BTN    2034

// Linha 4 - 7 8 9 / BS
#define B_7        2040
#define B_8        2041
#define B_9        2042
#define B_DIV      2043
#define B_BS       2044

// Linha 5 - 4 5 6 * (
#define B_4        2050
#define B_5        2051
#define B_6        2052
#define B_MUL      2053
#define B_OPEN     2054

// Linha 6 - 1 2 3 - )
#define B_1        2060
#define B_2        2061
#define B_3        2062
#define B_SUB      2063
#define B_CLOSE    2064

// Linha 7 - 0 . e^x + =
#define B_0        2070
#define B_DOT      2071
#define B_EXP      2072
#define B_ADD      2073
#define B_EQ       2074

// ======================================================
// ESTADO DA CALCULADORA
// ======================================================
static double  g_acc        = 0.0;    // Acumulador
static double  g_mem        = 0.0;    // Memoria
static char    g_op         = 0;      // Operador pendente (+,-,*,/,^)
static BOOL    g_new_input  = TRUE;   // Proximo digito inicia numero novo
static BOOL    g_has_mem    = FALSE;  // Indica se ha valor na memoria
static BOOL    g_error      = FALSE;  // Estado de erro

// Stack de parenteses (suporta ate 8 niveis aninhados)
static double  g_paren_acc[8];
static char    g_paren_op [8];
static int     g_paren_depth = 0;

// Strings de exibicao
static char g_disp[64]  = "0";
static char g_hist[128] = "";

// Handles e recursos
static HWND    g_hDisp      = NULL;
static HWND    g_hHist      = NULL;
static HBRUSH  g_hBrushDark = NULL;
static HBRUSH  g_hBrushMid  = NULL;
static HINSTANCE g_hInst    = NULL;

// ======================================================
// PROTOTIPOS
// ======================================================
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CriarBotoes(HWND hwnd);
void AtualizarTela(void);
void ProcessarBotao(int id);

// ======================================================
// FUNCOES AUXILIARES
// ======================================================

// Obtem o valor numerico do display
static double ObterValor(void) {
    return atof(g_disp);
}

// Define um valor no display, formatando corretamente
static void DefinirValor(double v) {
    // Verificar NaN (v != v e' verdadeiro apenas para NaN)
    if (v != v || v > 1e15 || v < -1e15) {
        if (v != v)
            strcpy(g_disp, "Erro");
        else
            strcpy(g_disp, "Overflow");
        g_error = TRUE;
        return;
    }
    // Numero inteiro: sem casas decimais
    if (v == floor(v) && fabs(v) < 1e12) {
        sprintf(g_disp, "%.0f", v);
    } else {
        sprintf(g_disp, "%.10g", v);
        // Remover zeros desnecessarios apos ponto decimal
        if (strchr(g_disp, '.')) {
            int len = (int)strlen(g_disp);
            while (len > 1 && g_disp[len - 1] == '0') g_disp[--len] = '\0';
            if (len > 0 && g_disp[len - 1] == '.') g_disp[--len] = '\0';
        }
    }
}

// Acrescenta um digito ao display
static void AppendDigito(char c) {
    if (g_error) return;
    if (g_new_input) {
        if (c == '.') strcpy(g_disp, "0.");
        else          { g_disp[0] = c; g_disp[1] = '\0'; }
        g_new_input = FALSE;
    } else {
        int len = (int)strlen(g_disp);
        if (len >= 14) return;
        if (c == '.' && strchr(g_disp, '.')) return;
        if (len == 1 && g_disp[0] == '0' && c != '.') {
            g_disp[0] = c; g_disp[1] = '\0';
        } else {
            g_disp[len] = c; g_disp[len + 1] = '\0';
        }
    }
}

// Aplica o operador pendente: g_acc OP display -> g_acc
static void AplicarOperacao(void) {
    if (!g_op) { g_acc = ObterValor(); return; }
    double a = g_acc;
    double b = ObterValor();
    double r = 0.0;
    switch (g_op) {
        case '+': r = a + b; break;
        case '-': r = a - b; break;
        case '*': r = a * b; break;
        case '/':
            if (b == 0.0) { strcpy(g_disp, "Div/0"); g_error = TRUE; return; }
            r = a / b;
            break;
        case '^': r = pow(a, b); break;
        default:  r = b;
    }
    g_acc = r;
    DefinirValor(r);
}

// Calcula fatorial de n (maximo 20)
static double Fatorial(int n) {
    if (n < 0)  return -1.0;
    if (n > 20) return 2.43290200817664e+18; // 20! aproximado
    double r = 1.0;
    int i;
    for (i = 2; i <= n; i++) r *= i;
    return r;
}

// ======================================================
// PROCESSAMENTO DOS BOTOES
// ======================================================
void ProcessarBotao(int id) {
    // Em estado de erro, so aceita C ou CE
    if (g_error && id != B_C_BTN && id != B_CE) return;

    switch (id) {

        // ---- Digitos ----
        case B_0: AppendDigito('0'); break;
        case B_1: AppendDigito('1'); break;
        case B_2: AppendDigito('2'); break;
        case B_3: AppendDigito('3'); break;
        case B_4: AppendDigito('4'); break;
        case B_5: AppendDigito('5'); break;
        case B_6: AppendDigito('6'); break;
        case B_7: AppendDigito('7'); break;
        case B_8: AppendDigito('8'); break;
        case B_9: AppendDigito('9'); break;
        case B_DOT: AppendDigito('.'); break;

        // ---- Operadores basicos ----
        case B_ADD:
        case B_SUB:
        case B_MUL:
        case B_DIV: {
            if (!g_new_input) AplicarOperacao();
            g_acc = ObterValor();
            g_op  = (id == B_ADD) ? '+' :
                    (id == B_SUB) ? '-' :
                    (id == B_MUL) ? '*' : '/';
            sprintf(g_hist, "%.10g %c", g_acc, g_op);
            g_new_input = TRUE;
            break;
        }

        // ---- Potencia x^y ----
        case B_POW: {
            if (!g_new_input) AplicarOperacao();
            g_acc = ObterValor();
            g_op  = '^';
            sprintf(g_hist, "%.10g ^", g_acc);
            g_new_input = TRUE;
            break;
        }

        // ---- Igual ----
        case B_EQ: {
            double b   = ObterValor();
            char op_c  = g_op ? g_op : '+';
            sprintf(g_hist, "%.10g %c %.10g =", g_acc, op_c, b);
            AplicarOperacao();
            g_op = 0;
            g_new_input = TRUE;
            break;
        }

        // ---- Funcoes matematicas ----
        case B_SQRT: {
            double v = ObterValor();
            if (v < 0.0) { strcpy(g_disp, "Erro"); g_error = TRUE; break; }
            DefinirValor(sqrt(v));
            g_new_input = TRUE;
            break;
        }
        case B_INV: {
            double v = ObterValor();
            if (v == 0.0) { strcpy(g_disp, "Div/0"); g_error = TRUE; break; }
            DefinirValor(1.0 / v);
            g_new_input = TRUE;
            break;
        }
        case B_FACT: {
            double v = ObterValor();
            if (v < 0.0 || v != floor(v) || v > 20.0) {
                strcpy(g_disp, "Erro"); g_error = TRUE; break;
            }
            DefinirValor(Fatorial((int)v));
            g_new_input = TRUE;
            break;
        }
        case B_PCT: {
            // Percentagem do acumulador
            DefinirValor(g_acc * ObterValor() / 100.0);
            g_new_input = TRUE;
            break;
        }
        case B_SIGN: {
            double v = ObterValor();
            if (v != 0.0) DefinirValor(-v);
            break;
        }
        case B_EXP: {
            // e elevado a x
            DefinirValor(exp(ObterValor()));
            g_new_input = TRUE;
            break;
        }

        // ---- Trigonometria em GRAUS ----
        case B_SIN: {
            DefinirValor(sin(ObterValor() * M_PI / 180.0));
            g_new_input = TRUE;
            break;
        }
        case B_COS: {
            DefinirValor(cos(ObterValor() * M_PI / 180.0));
            g_new_input = TRUE;
            break;
        }
        case B_TAN: {
            double v   = ObterValor();
            double deg = fmod(fabs(v), 180.0);
            if (fabs(deg - 90.0) < 1e-9) {
                strcpy(g_disp, "Erro"); g_error = TRUE; break;
            }
            DefinirValor(tan(v * M_PI / 180.0));
            g_new_input = TRUE;
            break;
        }

        // ---- Logaritmos ----
        case B_LOG: {
            double v = ObterValor();
            if (v <= 0.0) { strcpy(g_disp, "Erro"); g_error = TRUE; break; }
            DefinirValor(log10(v));
            g_new_input = TRUE;
            break;
        }
        case B_LN: {
            double v = ObterValor();
            if (v <= 0.0) { strcpy(g_disp, "Erro"); g_error = TRUE; break; }
            DefinirValor(log(v));
            g_new_input = TRUE;
            break;
        }

        // ---- Constantes matematicas ----
        case B_PI:  DefinirValor(M_PI); g_new_input = TRUE; break;
        case B_EUL: DefinirValor(M_E);  g_new_input = TRUE; break;

        // ---- Limpar ----
        case B_CE:
            strcpy(g_disp, "0");
            g_new_input = TRUE;
            break;
        case B_C_BTN:
            strcpy(g_disp, "0");
            strcpy(g_hist, "");
            g_acc         = 0.0;
            g_op          = 0;
            g_new_input   = TRUE;
            g_error       = FALSE;
            g_paren_depth = 0;
            break;
        case B_BS: {
            if (!g_new_input) {
                int len = (int)strlen(g_disp);
                if (len > 1) g_disp[len - 1] = '\0';
                else         strcpy(g_disp, "0");
                if (strcmp(g_disp, "-") == 0) strcpy(g_disp, "0");
            }
            break;
        }

        // ---- Memoria ----
        case B_MC:
            g_mem = 0.0;
            g_has_mem = FALSE;
            break;
        case B_MR:
            if (g_has_mem) { DefinirValor(g_mem); g_new_input = TRUE; }
            break;
        case B_MS:
            g_mem = ObterValor();
            g_has_mem = TRUE;
            g_new_input = TRUE;
            break;
        case B_MPLUS:
            g_mem += ObterValor();
            g_has_mem = TRUE;
            g_new_input = TRUE;
            break;
        case B_MMINUS:
            g_mem -= ObterValor();
            g_has_mem = TRUE;
            g_new_input = TRUE;
            break;

        // ---- Parenteses ----
        case B_OPEN: {
            if (g_paren_depth < 8) {
                g_paren_acc[g_paren_depth] = g_acc;
                g_paren_op [g_paren_depth] = g_op;
                g_paren_depth++;
                g_acc = 0.0;
                g_op  = 0;
                g_new_input = TRUE;
            }
            break;
        }
        case B_CLOSE: {
            if (g_paren_depth > 0) {
                AplicarOperacao();
                if (g_error) break;
                double inner     = ObterValor();
                g_paren_depth--;
                double outer_acc = g_paren_acc[g_paren_depth];
                char   outer_op  = g_paren_op [g_paren_depth];
                double result    = inner;
                if (outer_op) {
                    switch (outer_op) {
                        case '+': result = outer_acc + inner; break;
                        case '-': result = outer_acc - inner; break;
                        case '*': result = outer_acc * inner; break;
                        case '/':
                            if (inner == 0.0) { strcpy(g_disp, "Div/0"); g_error = TRUE; break; }
                            result = outer_acc / inner;
                            break;
                        case '^': result = pow(outer_acc, inner); break;
                    }
                }
                if (!g_error) {
                    g_acc = result;
                    g_op  = 0;
                    DefinirValor(result);
                    g_new_input = TRUE;
                }
            }
            break;
        }

    } // fim switch

    AtualizarTela();
}

// ======================================================
// ATUALIZAR CONTROLES VISUAIS
// ======================================================
void AtualizarTela(void) {
    SetWindowText(g_hDisp, g_disp);
    char buf[160];
    if (g_has_mem)
        sprintf(buf, "M    %s", g_hist);
    else
        sprintf(buf, "     %s", g_hist);
    SetWindowText(g_hHist, buf);
}

// ======================================================
// CRIAR TODOS OS BOTOES
// ======================================================
void CriarBotoes(HWND hwnd) {
    HFONT hFontBtn = CreateFont(
        15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial"
    );

    // Tabela de botoes: label, id, coluna, linha
    static const struct { const char *label; int id; int col; int row; } btns[] = {
        // Linha 0 - Memoria
        {"MC",   B_MC,     0, 0},
        {"MR",   B_MR,     1, 0},
        {"MS",   B_MS,     2, 0},
        {"M+",   B_MPLUS,  3, 0},
        {"M-",   B_MMINUS, 4, 0},
        // Linha 1 - Trigonometria e Logaritmos
        {"sin",  B_SIN,    0, 1},
        {"cos",  B_COS,    1, 1},
        {"tan",  B_TAN,    2, 1},
        {"log",  B_LOG,    3, 1},
        {"ln",   B_LN,     4, 1},
        // Linha 2 - Funcoes matematicas
        {"Vx",   B_SQRT,   0, 2},
        {"x^y",  B_POW,    1, 2},
        {"1/x",  B_INV,    2, 2},
        {"x!",   B_FACT,   3, 2},
        {"%",    B_PCT,    4, 2},
        // Linha 3 - Constantes e limpeza
        {"pi",   B_PI,     0, 3},
        {"e",    B_EUL,    1, 3},
        {"+/-",  B_SIGN,   2, 3},
        {"CE",   B_CE,     3, 3},
        {"C",    B_C_BTN,  4, 3},
        // Linha 4 - 7 8 9 / Backspace
        {"7",    B_7,      0, 4},
        {"8",    B_8,      1, 4},
        {"9",    B_9,      2, 4},
        {"/",    B_DIV,    3, 4},
        {"<-",   B_BS,     4, 4},
        // Linha 5 - 4 5 6 * (
        {"4",    B_4,      0, 5},
        {"5",    B_5,      1, 5},
        {"6",    B_6,      2, 5},
        {"*",    B_MUL,    3, 5},
        {"(",    B_OPEN,   4, 5},
        // Linha 6 - 1 2 3 - )
        {"1",    B_1,      0, 6},
        {"2",    B_2,      1, 6},
        {"3",    B_3,      2, 6},
        {"-",    B_SUB,    3, 6},
        {")",    B_CLOSE,  4, 6},
        // Linha 7 - 0 . e^x + =
        {"0",    B_0,      0, 7},
        {".",    B_DOT,    1, 7},
        {"e^x",  B_EXP,    2, 7},
        {"+",    B_ADD,    3, 7},
        {"=",    B_EQ,     4, 7},
    };

    int i, n = sizeof(btns) / sizeof(btns[0]);
    for (i = 0; i < n; i++) {
        int bx = MARGIN + btns[i].col * (B_W + B_PAD);
        int by = BTN_Y  + btns[i].row * (B_H + B_PAD);
        HWND hb = CreateWindow(
            "BUTTON", btns[i].label,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            bx, by, B_W, B_H,
            hwnd, (HMENU)(INT_PTR)btns[i].id,
            g_hInst, NULL
        );
        SendMessage(hb, WM_SETFONT, (WPARAM)hFontBtn, FALSE);
    }
}

// ======================================================
// WINDOW PROCEDURE
// ======================================================
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {

        case WM_CREATE: {
            g_hBrushDark = CreateSolidBrush(RGB(20, 20, 20));
            g_hBrushMid  = CreateSolidBrush(RGB(42, 42, 42));

            // Display principal (edit somente leitura)
            g_hDisp = CreateWindowEx(
                WS_EX_CLIENTEDGE, "EDIT", "0",
                WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_READONLY,
                MARGIN, DISP_Y,
                CLIENT_W - 2 * MARGIN, DISP_H,
                hwnd, (HMENU)IDC_DISPLAY, g_hInst, NULL
            );

            // Linha de historico
            g_hHist = CreateWindow(
                "STATIC", "",
                WS_CHILD | WS_VISIBLE | SS_RIGHT,
                MARGIN, HIST_Y,
                CLIENT_W - 2 * MARGIN, HIST_H,
                hwnd, (HMENU)IDC_HISTORY, g_hInst, NULL
            );

            // Fonte grande para o display
            HFONT hFontDisp = CreateFont(
                40, 0, 0, 0, FW_LIGHT, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI"
            );
            // Fallback se Segoe UI nao existir (Windows XP antigo)
            if (!hFontDisp)
                hFontDisp = CreateFont(36, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                    DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, "Arial");
            SendMessage(g_hDisp, WM_SETFONT, (WPARAM)hFontDisp, TRUE);

            // Fonte pequena para o historico
            HFONT hFontHist = CreateFont(
                13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY,
                DEFAULT_PITCH | FF_SWISS, "Arial"
            );
            SendMessage(g_hHist, WM_SETFONT, (WPARAM)hFontHist, TRUE);

            // Criar todos os botoes
            CriarBotoes(hwnd);
            return 0;
        }

        // Botoes pressionados com mouse
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id >= 2000 && id <= 2099) ProcessarBotao(id);
            return 0;
        }

        // Teclas especiais (Enter, Esc, Delete, Backspace)
        case WM_KEYDOWN: {
            switch (LOWORD(wp)) {
                case VK_RETURN: ProcessarBotao(B_EQ);    break;
                case VK_ESCAPE: ProcessarBotao(B_C_BTN); break;
                case VK_DELETE: ProcessarBotao(B_CE);    break;
                case VK_BACK:   ProcessarBotao(B_BS);    break;
            }
            return 0;
        }

        // Caracteres digitados no teclado
        case WM_CHAR: {
            char c = (char)(wp & 0xFF);
            switch (c) {
                case '0': ProcessarBotao(B_0);     break;
                case '1': ProcessarBotao(B_1);     break;
                case '2': ProcessarBotao(B_2);     break;
                case '3': ProcessarBotao(B_3);     break;
                case '4': ProcessarBotao(B_4);     break;
                case '5': ProcessarBotao(B_5);     break;
                case '6': ProcessarBotao(B_6);     break;
                case '7': ProcessarBotao(B_7);     break;
                case '8': ProcessarBotao(B_8);     break;
                case '9': ProcessarBotao(B_9);     break;
                case '.':
                case ',': ProcessarBotao(B_DOT);   break;
                case '+': ProcessarBotao(B_ADD);   break;
                case '-': ProcessarBotao(B_SUB);   break;
                case '*': ProcessarBotao(B_MUL);   break;
                case '/': ProcessarBotao(B_DIV);   break;
                case '=': ProcessarBotao(B_EQ);    break;
                case '%': ProcessarBotao(B_PCT);   break;
                case '(': ProcessarBotao(B_OPEN);  break;
                case ')': ProcessarBotao(B_CLOSE); break;
            }
            return 0;
        }

        // Pintar fundo da janela (cinza escuro)
        case WM_ERASEBKGND: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect((HDC)wp, &rc, g_hBrushMid);
            return 1;
        }

        // Cor do display (fundo preto, texto branco)
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wp;
            SetBkColor  (hdc, RGB(20, 20, 20));
            SetTextColor(hdc, RGB(255, 255, 255));
            return (LRESULT)g_hBrushDark;
        }

        // Cor da linha de historico
        case WM_CTLCOLORSTATIC: {
            HWND hCtl = (HWND)lp;
            if (hCtl == g_hHist) {
                HDC hdc = (HDC)wp;
                SetBkColor  (hdc, RGB(42, 42, 42));
                SetTextColor(hdc, RGB(150, 150, 150));
                return (LRESULT)g_hBrushMid;
            }
            return DefWindowProc(hwnd, msg, wp, lp);
        }

        case WM_DESTROY:
            DeleteObject(g_hBrushDark);
            DeleteObject(g_hBrushMid);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// ======================================================
// PONTO DE ENTRADA - WinMain
// ======================================================
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev,
                   LPSTR lpCmd, int nShow) {
    g_hInst = hInst;

    // Registrar classe da janela
    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize        = sizeof(WNDCLASSEX);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hbrBackground = (HBRUSH)(COLOR_3DFACE + 1);
    wc.lpszClassName = "ProfCalc";
    wc.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    RegisterClassEx(&wc);

    // Calcular tamanho real da janela incluindo barra de titulo e bordas
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = {0, 0, CLIENT_W, CLIENT_H};
    AdjustWindowRect(&rc, style, FALSE);

    // Criar a janela principal
    HWND hwnd = CreateWindowEx(
        0, "ProfCalc",
        "Calculadora Profissional - Douglas Machado",
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right  - rc.left,
        rc.bottom - rc.top,
        NULL, NULL, hInst, NULL
    );

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    // Loop de mensagens
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
