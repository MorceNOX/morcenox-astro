/*
 * MorceNOX-ASTRO™
 * Copyright (C) 2026 Amilcar Antonio Mesquita Rizk amilcar.rizk@gmail.com
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as
 * published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://gnu.org>.
 */

//#define _XOPEN_SOURCE
#define NCURSES_WIDECHAR 1
#include "swephexp.h"
#include <ncurses.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <string.h>
#include <wchar.h>
#include <time.h>
#include <sqlite3.h>
#include <sys/stat.h>
#include <menu.h>
#include <ctype.h>
#include <sys/types.h>
#include "var.h"
#include "helper.h"
#include "planet_table.h"
#include "directions.h"
#include "fixed_stars.h"
#include "db-utils.h"

#ifdef _WIN32
#define EPHE_PATH_SEP ";"
#define DIR_CHECK_MODE 0 /* F_OK */
#else
#define EPHE_PATH_SEP ":"
#define DIR_CHECK_MODE (R_OK | X_OK)
#endif



bool path_exists(const char *caminho) {
    struct stat buffer;
    return (stat(caminho, &buffer) == 0);
}


void abrir_no_navegador(const char *url) {
    #if defined(_WIN32) || defined(_WIN64)
        // No Windows, o 'start' precisa do cmd. Usamos spawn ou mantemos um comando em thread.
        // Como o prompt foca em ambiente UNIX pelo erro 'sh:', mantemos o system com '&' para Win:
        char comando[1024];
        snprintf(comando, sizeof(comando), "start \"\" \"%s\"", url);
        system(comando);
    #else
        // Linux / macOS / BSD
        pid_t pid = fork();

        if (pid < 0) {
            // Falha ao criar o processo (raro)
            return;
        }

        if (pid == 0) {
            // --- PROCESSO FILHO ---
            // Redireciona a saída de erro e padrão para o "limbo" (/dev/null)
            // Isso evita que mensagens do navegador fiquem poluindo ou quebrando a tela do ncurses
            freopen("/dev/null", "w", stdout);
            freopen("/dev/null", "w", stderr);

            #if __APPLE__
                // macOS
                execl("/usr/bin/open", "open", url, (char *)NULL);
            #else
                // Linux / BSD
                execl("/usr/bin/xdg-open", "xdg-open", url, (char *)NULL);
            #endif

            // Se o execl falhar (ex: xdg-open não encontrado naquele caminho fixo), 
            // tentamos buscar diretamente pelo PATH do sistema:
            #if __APPLE__
                execlp("open", "open", url, (char *)NULL);
            #else
                execlp("xdg-open", "xdg-open", url, (char *)NULL);
            #endif

            // Caso absolutamente tudo falhe, mata o processo filho para não virar um zumbi
            _exit(127);
        } else {
            // --- PROCESSO PAI ---
            // Usamos waitpid com WNOHANG para limpar o processo filho da memória 
            // assim que ele terminar, sem travar a aplicação atual (evita processos zumbis)
            int status;
            waitpid(pid, &status, WNOHANG);
        }
    #endif
}


#ifdef _WIN32
#include <unicode/uchar.h>

static int wcwidth(wchar_t wc) {
    if (wc == 0) return 0;
    if (wc < 32 || (wc >= 0x7f && wc < 0xa0)) return -1;

    UChar32 cp = (UChar32)wc;
    int32_t gc = u_getIntPropertyValue(cp, UCHAR_GENERAL_CATEGORY);
    if (gc == U_NON_SPACING_MARK || gc == U_ENCLOSING_MARK || gc == U_FORMAT_CHAR) {
        return 0; // Acentos combinantes e caracteres de largura zero
    }

    int32_t eaw = u_getIntPropertyValue(cp, UCHAR_EAST_ASIAN_WIDTH);
    if (eaw == U_EA_FULLWIDTH || eaw == U_EA_WIDE) {
        return 2; // Caracteres largos (CJK / símbolos fullwidth)
    }

    return 1;
}
#endif




// Função auxiliar para descobrir quantos bytes um caractere UTF-8 ocupa na string
// baseando-se em quantas colunas ele ocupa na tela (usando a biblioteca wchar)
int converter_coluna_para_indice_byte(const char *str, int col_alvo) {
    int byte_idx = 0;
    int col_atual = 0;
    mbstate_t ps;
    memset(&ps, 0, sizeof(ps));

    while (str[byte_idx] != '\0' && col_atual < col_alvo) {
        wchar_t wc;
        // Converte o caractere multibyte atual para caractere largo (wide char)
        size_t len = mbrtowc(&wc, &str[byte_idx], MB_CUR_MAX, &ps);
        
        if (len == (size_t)-1 || len == (size_t)-2 || len == 0) {
            // Falha de decodificação ou fim da string, avança 1 byte por segurança
            byte_idx++;
            col_atual++;
        } else {
            // Descobre a largura visual real que o caractere ocupa na tela
            int largura = wcwidth(wc);
            if (largura < 0) largura = 0; // Caracteres de controle, etc.
            
            col_atual += largura;
            byte_idx += len;
        }
    }
    return byte_idx;
}

char* extrair_url_da_posicao(const char *linha_texto, int col_clique) {
    if (!linha_texto) return NULL;

    // 1. Converte a coluna visual do clique no índice real de bytes na string C
    int byte_clique = converter_coluna_para_indice_byte(linha_texto, col_clique);
    
    // Garante que o índice está dentro dos limites da string
    int total_bytes = strlen(linha_texto);
    if (byte_clique < 0 || byte_clique >= total_bytes) return NULL;

    // Se o clique foi em um espaço em branco, ignora
    if (isspace((unsigned char)linha_texto[byte_clique])) return NULL;

    int inicio = byte_clique;
    int fim = byte_clique;

    // 2. Encontra os limites brutos de bytes baseados em espaços em branco
    while (inicio > 0 && !isspace((unsigned char)linha_texto[inicio - 1])) {
        inicio--;
    }
    while (linha_texto[fim] != '\0' && !isspace((unsigned char)linha_texto[fim])) {
        fim++;
    }

    int tamanho = fim - inicio;
    if (tamanho < 7) return NULL; // Menor tamanho possível: "http://"

    // 3. Copia o bloco bruto para manipulação
    char *bloco = (char *)malloc(tamanho + 1);
    if (!bloco) return NULL;
    strncpy(bloco, &linha_texto[inicio], tamanho);
    bloco[tamanho] = '\0';

    int idx_inicio = 0;
    int idx_fim = tamanho - 1;

    // 4. Limpa delimitadores de abertura no início do bloco (<, (, [, etc.)
    while (idx_inicio < idx_fim) {
        char c = bloco[idx_inicio];
        if (c == '<' || c == '(' || c == '[' || c == '{' || c == '"' || c == '\'') {
            idx_inicio++;
        } else {
            break;
        }
    }

    // 5. Limpa delimitadores de fechamento e pontuações no fim do bloco (>, ), ], ., ,, !, etc.)
    while (idx_fim > idx_inicio) {
        char c = bloco[idx_fim];
        if (c == '>' || c == ')' || c == ']' || c == '}' || c == '"' || c == '\'' ||
            c == '.' || c == ',' || c == '!' || c == '?' || c == ';') {
            idx_fim--;
        } else {
            break;
        }
    }

    int novo_tamanho = idx_fim - idx_inicio + 1;
    if (novo_tamanho < 7) {
        free(bloco);
        return NULL;
    }

    // 6. Extrai a string limpa final
    char *url_limpa = (char *)malloc(novo_tamanho + 1);
    if (!url_limpa) {
        free(bloco);
        return NULL;
    }
    strncpy(url_limpa, &bloco[idx_inicio], novo_tamanho);
    url_limpa[novo_tamanho] = '\0';

    free(bloco);

    // 7. Valida se o resultado final inicia de forma correta
    if (strncmp(url_limpa, "http://", 7) == 0 || strncmp(url_limpa, "https://", 8) == 0) {
        return url_limpa;
    }

    free(url_limpa);
    return NULL;
}



void mvwprintw_direita(WINDOW *win, int y, int col_fim, const char *str) {
    int largura = get_visual_width(str);
    int col_inicio = col_fim - largura;
    if (col_inicio < 0) col_inicio = 0;
    mvwprintw(win, y, col_inicio, "%s", str);
}





ScrollbarStatus desenhar_scrollbar3(WINDOW *win, int scroll_atual, int total_linhas, int linhas_visiveis, int altura_barra, int offset_y) {
    int col_scrollbar = getmaxx(win) - 2; // Última coluna da janela

    // Se tudo couber na tela, não precisa de barra de rolagem
    if (total_linhas <= linhas_visiveis) {
        for (int i = 0; i < altura_barra; i++) {
            mvwaddwstr(win, offset_y + i, col_scrollbar, L"");
        }
        return NO_SCROLLBAR;
    }

    // Calcula a posição do slider (indicador)
    int max_scroll = total_linhas - linhas_visiveis;
    int posicao_slider = (scroll_atual * (altura_barra - 1)) / max_scroll;

    if (posicao_slider < 0) posicao_slider = 0;
    if (posicao_slider >= altura_barra) posicao_slider = altura_barra - 1;

    // Desenha o fundo da barra e o indicador
    for (int i = 0; i < altura_barra; i++) {
        if (i == posicao_slider) {
            mvwaddch(win, offset_y + i + 1, col_scrollbar, ACS_BLOCK | A_REVERSE | A_DIM); 
        } else {
            // Fundo da calha da scrollbar
            //mvwaddch(win, offset_y + i, col_scrollbar, ACS_VLINE | A_DIM);
            mvwaddwstr(win, offset_y + i + 1, col_scrollbar, L"░");
        }
    }

    return SCROLLBAR_YES;
}






ScrollbarStatus desenhar_scrollbar(WINDOW *win, int scroll_atual, int total_linhas, int linhas_visiveis, int offset_y) {
    int altura_barra = linhas_visiveis;
    int col_scrollbar = getmaxx(win) - 2; // Última coluna da janela

    // Se tudo couber na tela, não precisa de barra de rolagem
    if (total_linhas <= linhas_visiveis) {
        for (int i = 0; i < altura_barra; i++) {
            mvwaddwstr(win, offset_y + i, col_scrollbar, L"");
        }
        return NO_SCROLLBAR;
    }

    // Calcula a posição do slider (indicador)
    int max_scroll = total_linhas - linhas_visiveis;
    int posicao_slider = round(((float)scroll_atual * (float)(altura_barra - 1)) / (float)max_scroll);

    if (posicao_slider < 0) posicao_slider = 0;
    if (posicao_slider >= altura_barra) posicao_slider = altura_barra - 1;

    // Desenha o fundo da barra e o indicador
    for (int i = 0; i < altura_barra; i++) {
        if (i == posicao_slider) {
            mvwaddch(win, offset_y + i + 1, col_scrollbar, ACS_BLOCK | A_REVERSE | A_DIM); 
        } else {
            // Fundo da calha da scrollbar
            //mvwaddch(win, offset_y + i, col_scrollbar, ACS_VLINE | A_DIM);
            mvwaddwstr(win, offset_y + i + 1, col_scrollbar, L"░");
        }
    }
    return SCROLLBAR_YES;
}



// void desenhar_scrollbar(WINDOW *win, int scroll_atual, int total_linhas, int linhas_visiveis, int offset_y) {
//     int altura_barra = linhas_visiveis;
//     int col_scrollbar = getmaxx(win) - 2; // Última coluna da janela

//     // Se tudo couber na tela, não precisa de barra de rolagem
//     if (total_linhas <= linhas_visiveis) {
//         for (int i = 0; i < altura_barra; i++) {
//             mvwaddwstr(win, offset_y + i, col_scrollbar, L"");
//         }
//         return;
//     }

//     // Calcula a posição do slider (indicador)
//     int max_scroll = total_linhas - linhas_visiveis;
//     int r = ((scroll_atual * (altura_barra - 1)) % (max_scroll + 1) == 1 ? 1 : 0);
//     int posicao_slider = (scroll_atual * (altura_barra - 1)) / max_scroll + r;
    
//     if (posicao_slider < 0) posicao_slider = 0;
//     if (posicao_slider >= altura_barra) posicao_slider = altura_barra - 1;
    
//     // Desenha o fundo da barra e o indicador
//     for (int i = 0; i < altura_barra; i++) {
//         if (i == posicao_slider) {
//             mvwaddch(win, offset_y + i + 1, col_scrollbar, ACS_BLOCK | A_REVERSE | A_DIM); 
//         } else {
//             // Fundo da calha da scrollbar
//             //mvwaddch(win, offset_y + i, col_scrollbar, ACS_VLINE | A_DIM);
//             mvwaddwstr(win, offset_y + i + 1, col_scrollbar, L"░");
//         }
//     }
// }

void desenhar_scrollbar2(WINDOW *win, int scroll_atual, int total_linhas, int linhas_visiveis, int offset_y) {
    int altura_barra = linhas_visiveis;
    int col_scrollbar = getmaxx(win) - 2; 

    // 🌟 CORREÇÃO 1: Convertemos o total de planetas lógicos para o total de linhas físicas reais (x2)
    int total_linhas_fisicas = total_linhas * 2;

    // Se as linhas físicas dos planetas couberem na tela, limpa o canal e sai
    if (total_linhas_fisicas <= linhas_visiveis) {
        for (int i = 0; i < altura_barra; i++) {
            mvwaddwstr(win, offset_y + i, col_scrollbar, L""); 
        }
        return;
    }

    // 🌟 CORREÇÃO 2: Convertemos os limites lógicos do scroll para escala física também
    int max_scroll_fisico = total_linhas_fisicas - linhas_visiveis;
    int scroll_atual_fisico = scroll_atual * 2;

    int posicao_slider = (scroll_atual_fisico * (altura_barra - 1)) / max_scroll_fisico;

    // Garante que o slider não estoure as pontas da barra
    if (posicao_slider < 0) posicao_slider = 0;
    if (posicao_slider >= altura_barra) posicao_slider = altura_barra - 1;

    // Desenha a barra e a calha de forma proporcional
    for (int i = 0; i < altura_barra; i++) {
        if (i == posicao_slider) {
            mvwaddch(win, offset_y + i + 1, col_scrollbar, ACS_BLOCK | A_REVERSE | A_DIM); 
        } else {
            mvwaddwstr(win, offset_y + i + 1, col_scrollbar, L"░");
        }
    }
}



void ativar_arrasto_e_scroll_mouse() {
    // Adicionamos BUTTON4 e os eventos gerais de modificação para capturar o scroll
    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON4_PRESSED | BUTTON5_PRESSED | REPORT_MOUSE_POSITION, NULL);
    
    printf("\e[?1003h"); 
    fflush(stdout);
}

void desativar_mouse() {
    // Desativa o rastreamento total
    printf("\e[?1003l"); 
    fflush(stdout);
    mousemask(0, NULL); 
}

void desativar_arrasto_mouse() {
    // Desativa o envio de movimentos do mouse no terminal
    printf("\e[?1002l"); 
    fflush(stdout);
    
    // Configura o ncurses para ignorar eventos complexos de mouse por enquanto
    mousemask(0, NULL); 
}

void ativar_arrasto_mouse() {
    // Reativa as máscaras do ncurses
    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | REPORT_MOUSE_POSITION, NULL);
    
    // Reativa o envio de movimentos do mouse no terminal
    printf("\e[?1002h"); 
    fflush(stdout);

}


void drag_and_drop_on() {
    printf("\033[?1002h"); 
    fflush(stdout);
    flushinp();
}

void drag_and_drop_off() {
    printf("\033[?1002l"); 
    fflush(stdout);
}

double get_exact_aspect_ratio_ncurses(WINDOW *win, int curr_timeout) {
    // Atualiza as variáveis internas de tamanho do ncurses
    // (Importante para quando a função é chamada após um redimensionamento)
    wnoutrefresh(win); 
    doupdate();
    
    int rows = LINES;
    int cols = COLS;

    if (rows <= 0 || cols <= 0) return 2.0;

    // Limpa lixos pendentes no buffer de entrada
    flushinp();

    // Envia a sequência ANSI nativa requisitando os pixels (\e[14t)
    printf("\e[14t");
    fflush(stdout);

    // Configura um timeout curto para não travar se o terminal não responder
    timeout(100); 

    char buffer[64];
    int idx = 0;
    int ch;

    // Captura a resposta caractere por caractere
    while (idx < 63) {
        ch = getch();
        if (ch == ERR) break; 
        buffer[idx++] = (char)ch;
        if (ch == 't') break; 
    }
    buffer[idx] = '\0';

    // Desativa o timeout para voltar ao modo padrão (bloqueante)
    timeout(curr_timeout); 

    int pixel_width = 0, pixel_height = 0;
    
    // Tenta parsear os formatos comuns de resposta do terminal
    if (sscanf(buffer, "%*[^4]4;%d;%d", &pixel_height, &pixel_width) == 2 ||
        sscanf(buffer, "\e[4;%d;%d", &pixel_height, &pixel_width) == 2) {
        
        if (pixel_width > 0 && pixel_height > 0) {
            double cell_width = (double)pixel_width / cols;
            double cell_height = (double)pixel_height / rows;
            return cell_height / cell_width;
        }
    }

    return 2.0; // Fallback se o terminal falhar
}




// double get_exact_aspect_ratio() {
//     struct winsize w;
//     int rows = 0, cols = 0;
//     int pixel_width = 0, pixel_height = 0;

//     // 1. Pegar a quantidade de linhas e colunas (isso o ioctl sempre sabe)
//     if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) != -1) {
//         rows = w.ws_row;
//         cols = w.ws_col;
//     }
    
//     // Se o ncurses já estiver rodando, podemos usar as variáveis globais dele
//     if (rows == 0) rows = LINES;
//     if (cols == 0) cols = COLS;

//     // 2. Fallback de segurança caso a janela seja inválida
//     if (rows <= 0 || cols <= 0) return 2.0;

//     // 3. O TRUQUE: Perguntar a resolução em pixels via sequência ANSI \e[14t
//     // Desativamos temporariamente o eco no terminal para a resposta não "sujar" a tela
//     struct termios oldt, newt;
//     tcgetattr(STDIN_FILENO, &oldt);
//     newt = oldt;
//     newt.c_lflag &= ~(ICANON | ECHO);
//     tcsetattr(STDIN_FILENO, TCSANOW, &newt);

//     // Envia o comando pedindo o tamanho em pixels
//     printf("\e[14t");
//     fflush(stdout);

//     // O terminal responde no formato: \e[4;<height>;<width>t
//     // Exemplo de resposta capturada no stdin: ^[[4;1080;1920t
//     if (scanf("\e[4;%d;%d;t", &pixel_height, &pixel_width) != 2) {
//         // Se falhar a leitura (raro), tenta o formato alternativo sem o 't' final
//         scanf("%*[^t]t"); 
//     }

//     // Restaura as configurações originais do terminal
//     tcsetattr(STDIN_FILENO, TCSANOW, &oldt);

//     // 4. Se conseguimos os pixels, calculamos a proporção exata da fonte atual
//     if (pixel_width > 0 && pixel_height > 0) {
//         double cell_width = (double)pixel_width / cols;
//         double cell_height = (double)pixel_height / rows;
//         return cell_height / cell_width;
//     }

//     // Se tudo falhar (ex: rodando via SSH muito antigo), mantemos o 2.0
//     return 2.0;
// }


// double get_terminal_font_aspect_ratio() {
//     struct winsize w;
    
//     // Query the terminal driver for window sizes
//     if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
//         return 2.0; // Fail-safe default (most monospace fonts are roughly 2:1)
//     }

//     // Some terminals or multiplexers (like tmux/screen) report 0 pixels
//     if (w.ws_xpixel == 0 || w.ws_ypixel == 0 || w.ws_row == 0 || w.ws_col == 0) {
//         return 2.0; // Fallback rule-of-thumb metric
//     }

//     double cell_width = (double)w.ws_xpixel / w.ws_col;
//     double cell_height = (double)w.ws_ypixel / w.ws_row;

//     return cell_height / cell_width;
// }

const char *str_dow(int dow) {
    switch(dow) {
        case 0: return _("Sunday");
        case 1: return _("Monday");
        case 2: return _("Tuesday");
        case 3: return _("Wednesday");
        case 4: return _("Thursday");
        case 5: return _("Friday");
        case 6: return _("Saturday");
    }
    return "";
}

int get_int_greater_if_found(int *array, int count, int n, int distance) {
    int found = 0;    
    do {
        found = 0;
        for (int i = 0; i < count; i++) {
            if (n == array[i]) {
                found = 1;
                break;
            }
        }

        if (found) {
            n += distance;
        }
    } while (found);

    return n;
    
}

int get_int_lesser_if_found(int *array, int count, int n, int distance) {
    int found = 0;    
    do {
        found = 0;
        for (int i = 0; i < count; i++) {
            if (n == array[i]) {
                found = 1;
                break;
            }
        }

        if (found) {
            n -= distance;
        }
    } while (found);

    return n;
    
}

// Para comparar AuxOrdenacao
int comparar_distantes(const void *a, const void *b) {
    double dist_a = ((AuxOrdenacao*)a)->dist_relativa;
    double dist_b = ((AuxOrdenacao*)b)->dist_relativa;
    return (dist_a > dist_b) - (dist_a < dist_b);
}


int comparar_doubles(const void *a, const void *b) {
    double da = *(const double*)a;
    double db = *(const double*)b;
    
    if (da < db) return -1;
    if (da > db) return 1;
    return 0; // Se forem iguais
}



int compare_parans_by_brady(const void *a, const void *b) {
    const ParanEntry *pa = (const ParanEntry *)a;
    const ParanEntry *pb = (const ParanEntry *)b;

    // 1. Primeiro separa pela fase cronológica (Nascendo -> Culminando -> Pondo-se -> IC)
    if (pa->brady_phase != pb->brady_phase) {
        return (pa->brady_phase - pb->brady_phase);
    }

    // 2. Dentro da mesma fase, ordena pela menor orbe (mais exato primeiro)
    if (pa->diff_minutes < pb->diff_minutes) return -1;
    if (pa->diff_minutes > pb->diff_minutes) return 1;

    // 3. Desempate final pela ordem dos planetas
    return (pa->planet_order - pb->planet_order);
}




int compare_parans_by_planet(const void *a, const void *b) {
    const ParanEntry *pa = (const ParanEntry *)a;
    const ParanEntry *pb = (const ParanEntry *)b;

    // 1. Primeiro agrupa pelo planeta (na ordem do array planets: Sol, Lua, Mercúrio...)
    if (pa->planet_order != pb->planet_order) {
        return (pa->planet_order - pb->planet_order);
    }

    // 2. Dentro do mesmo planeta, coloca os Parans mais exatos (menor orbe) no topo
    if (pa->diff_minutes < pb->diff_minutes) return -1;
    if (pa->diff_minutes > pb->diff_minutes) return 1;
    return 0;
}



int compare_parans_by_orb(const void *a, const void *b) {
    const ParanEntry *pa = (const ParanEntry *)a;
    const ParanEntry *pb = (const ParanEntry *)b;

    if (pa->diff_minutes < pb->diff_minutes) return -1;
    if (pa->diff_minutes > pb->diff_minutes) return 1;
    return (pa->planet_order - pb->planet_order);
}




int comparar_directions_por_idade(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;
    return 0; // Caso sejam iguais
}



int comparar_directions_por_idade_aspecto(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    if (objA->aspecto_id < objB->aspecto_id) return -1;
    if (objA->aspecto_id > objB->aspecto_id) return 1;
    
    return 0; // Caso sejam iguais
}




int comparar_directions_por_idade_sentido_promissor_aspecto(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    //4. Quarto desempate: Sentido (Direta [0] antes de Conversa)
    if (objA->sentido < objB->sentido) return -1;
    if (objA->sentido > objB->sentido) return 1;

    if (objA->promissor_id < objB->promissor_id) return -1;
    if (objA->promissor_id > objB->promissor_id) return 1;

    if (objA->aspecto_id < objB->aspecto_id) return -1;
    if (objA->aspecto_id > objB->aspecto_id) return 1;

    return 0; // Caso sejam iguais
}





int comparar_directions_por_idade_tipo_sentido_promissor_aspecto(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    // 3. Terceiro desempate: Tipo de Direção usando inteiros (Zodiacal [0] vem ANTES de Mundana)
    if (objA->tipo_direcao_id < objB->tipo_direcao_id) return -1;
    if (objA->tipo_direcao_id > objB->tipo_direcao_id) return 1;

    //4. Quarto desempate: Sentido (Direta [0] antes de Conversa)
    if (objA->sentido < objB->sentido) return -1;
    if (objA->sentido > objB->sentido) return 1;

    if (objA->promissor_id < objB->promissor_id) return -1;
    if (objA->promissor_id > objB->promissor_id) return 1;

    if (objA->aspecto_id < objB->aspecto_id) return -1;
    if (objA->aspecto_id > objB->aspecto_id) return 1;

    return 0; // Caso sejam iguais
}



int comparar_directions_por_idade_promissor_aspecto(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    if (objA->promissor_id < objB->promissor_id) return -1;
    if (objA->promissor_id > objB->promissor_id) return 1;

    if (objA->aspecto_id < objB->aspecto_id) return -1;
    if (objA->aspecto_id > objB->aspecto_id) return 1;

    return 0; // Caso sejam iguais
}

int comparar_directions_por_idade_tipo_sentido_aspecto(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    if (objA->tipo_direcao_id < objB->tipo_direcao_id) return -1;
    if (objA->tipo_direcao_id > objB->tipo_direcao_id) return 1;

    if (objA->sentido < objB->sentido) return -1;
    if (objA->sentido > objB->sentido) return 1;

    if (objA->aspecto_id < objB->aspecto_id) return -1;
    if (objA->aspecto_id > objB->aspecto_id) return 1;

    return 0; // Caso sejam iguais
}



int comparar_directions_por_idade_tipo_termo(const void *a, const void *b) {
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 1. Prioridade Máxima: Idade Cronológica
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    // 2. CRUCIAL PARA O TIME-LORD: Se acontecerem na mesmíssima idade,
    // a mudança de termo que gera o NOVO DIVISOR (Zodiacal Direta) DEVE vir primeiro que tudo!
    int eh_divisorA = (objA->promissor_type == PROM_TERM && objA->tipo_direcao_id == DIRECAO_ZODIACAL && objA->sentido == 0);
    int eh_divisorB = (objB->promissor_type == PROM_TERM && objB->tipo_direcao_id == DIRECAO_ZODIACAL && objB->sentido == 0);
    
    if (eh_divisorA && !eh_divisorB) return -1;
    if (!eh_divisorA && eh_divisorB) return 1;

    // 3. Terceiro desempate: Tipo de Direção usando inteiros (Zodiacal [0] vem ANTES de Mundana)
    if (objA->tipo_direcao_id < objB->tipo_direcao_id) return -1;
    if (objA->tipo_direcao_id > objB->tipo_direcao_id) return 1;

    //4. Quarto desempate: Sentido (Direta [0] antes de Conversa)
    if (objA->sentido < objB->sentido) return -1;
    if (objA->sentido > objB->sentido) return 1;

    //5. Quinto desempate: Outros Termos (ex: mundanos ou conversos) vêm antes de aspectos planetários normais
    if (objA->promissor_type == PROM_TERM && objB->promissor_type != PROM_TERM) return -1;
    if (objA->promissor_type != PROM_TERM && objB->promissor_type == PROM_TERM) return 1;
    
    return 0; 
}


int comparar_directions_por_idade_termo_temp(const void *a, const void *b) {
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 1. Prioridade Máxima: Idade Cronológica
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    // 2. CRUCIAL PARA O TIME-LORD: Se acontecerem na mesmíssima idade,
    // a mudança de termo que gera o NOVO DIVISOR (Zodiacal Direta) DEVE vir primeiro que tudo!
    int eh_divisorA = (objA->promissor_type == PROM_TERM);
    int eh_divisorB = (objB->promissor_type == PROM_TERM);
    
    if (eh_divisorA && !eh_divisorB) return -1;
    if (!eh_divisorA && eh_divisorB) return 1;

    //3. Terceiro desempate: Glifo do Significador (para limpar o array temporário)
    int eh_tempA = (objA->significador_glifo[0] == '0');
    int eh_tempB = (objB->significador_glifo[0] == '0');

    if (eh_tempA && !eh_tempB) return -1;
    if (!eh_tempA && eh_tempB) return 1;
        
    return 0; 
}



int comparar_directions_por_idade_termo_temp_tipo_sentido(const void *a, const void *b) {
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 1. Prioridade Máxima: Idade Cronológica
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    // 2. CRUCIAL PARA O TIME-LORD: Se acontecerem na mesmíssima idade,
    // a mudança de termo que gera o NOVO DIVISOR (Zodiacal Direta) DEVE vir primeiro que tudo!
    int eh_divisorA = (objA->promissor_type == PROM_TERM);
    int eh_divisorB = (objB->promissor_type == PROM_TERM);
    
    if (eh_divisorA && !eh_divisorB) return -1;
    if (!eh_divisorA && eh_divisorB) return 1;

    //3. Terceiro desempate: Glifo do Significador (para limpar o array temporário)
    int eh_tempA = (objA->significador_glifo[0] == '0');
    int eh_tempB = (objB->significador_glifo[0] == '0');

    if (eh_tempA && !eh_tempB) return -1;
    if (!eh_tempA && eh_tempB) return 1;

    // 4. Quarto desempate: Tipo de Direção usando inteiros (Zodiacal [0] vem ANTES de Mundana)
    if (objA->tipo_direcao_id < objB->tipo_direcao_id) return -1;
    if (objA->tipo_direcao_id > objB->tipo_direcao_id) return 1;

    //5. Quinto desempate: Sentido (Direta [0] antes de Conversa)
    if (objA->sentido < objB->sentido) return -1;
    if (objA->sentido > objB->sentido) return 1;
    
    return 0; 
}



int comparar_directions_por_idade_termo(const void *a, const void *b) {
    const LinhaDirecao *objA = (const LinhaDirecao *)a;
    const LinhaDirecao *objB = (const LinhaDirecao *)b;

    // 1. Prioridade Máxima: Idade Cronológica
    if (objA->idade_evento < objB->idade_evento) return -1;
    if (objA->idade_evento > objB->idade_evento) return 1;

    // 2. CRUCIAL PARA O TIME-LORD: Se acontecerem na mesmíssima idade,
    // a mudança de termo que gera o NOVO DIVISOR (Zodiacal Direta) DEVE vir primeiro que tudo!
    int eh_divisorA = (objA->promissor_type == PROM_TERM && objA->tipo_direcao_id == DIRECAO_ZODIACAL);
    int eh_divisorB = (objB->promissor_type == PROM_TERM && objB->tipo_direcao_id == DIRECAO_ZODIACAL);
    
    if (eh_divisorA && !eh_divisorB) return -1;
    if (!eh_divisorA && eh_divisorB) return 1;

        
    return 0; 
}







int comparar_plots_por_id(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const PlotObject *objA = (const PlotObject *)a;
    const PlotObject *objB = (const PlotObject *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->id < objB->id) return -1;
    if (objA->id > objB->id) return 1;
    return 0; // Caso sejam iguais
}

int comparar_plots_por_longitude(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const PlotObject *objA = (const PlotObject *)a;
    const PlotObject *objB = (const PlotObject *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->longitude < objB->longitude) return -1;
    if (objA->longitude > objB->longitude) return 1;
    return 0; // Caso sejam iguais
}

int comparar_zodiac_por_longitude(const void *a, const void *b) {
    // 1. Converte os ponteiros void para ponteiros da sua struct
    const ZodiacLongitude *objA = (const ZodiacLongitude *)a;
    const ZodiacLongitude *objB = (const ZodiacLongitude *)b;

    // 2. Compara os valores double evitando erros de precisão no retorno int
    if (objA->longitude < objB->longitude) return -1;
    if (objA->longitude > objB->longitude) return 1;
    return 0; // Caso sejam iguais
}




static void append_ephe_dir(char *lista, size_t max_len, const char *dir) {
    if (access(dir, DIR_CHECK_MODE) == 0) {
        if (lista[0] != '\0') {
            strncat(lista, EPHE_PATH_SEP, max_len - strlen(lista) - 1);
        }
        strncat(lista, dir, max_len - strlen(lista) - 1);
    }
}


/**
 * Função auxiliar para testar se o caminho de efemérides atual contém arquivos válidos.
 * Tenta calcular o Sol usando alta precisão. Se falhar, o caminho é inválido.
 */
int testar_caminho_efemerides() {
    double x2[6];
    char err_msg[256];
    // Dia Juliano arbitrário para o teste (J2000.0)
    double jd_teste = 2451545.0; 
    
    // Força a busca pelo arquivo físico de alta precisão (SEFLG_SWIEPH)
    if (swe_calc_ut(jd_teste, SE_SUN, SEFLG_SWIEPH, x2, err_msg) == ERR) {
        return 0; // Falhou: Arquivos ausentes ou corrompidos no caminho definido
    }
    return 1; // Sucesso: Caminho funcional
}


int verificar_arquivos_efemerides(void) {
    double julian_day = 2461215.0;
    double xx[6];
    char serr[AS_MAXCH]; // Use a constante oficial da Swiss Ephemeris (256)

    int32 return_flags = swe_calc_ut(julian_day, SE_SUN, SEFLG_SWIEPH, xx, serr);

    if (return_flags < 0 || (return_flags & SEFLG_MOSEPH)) {
        return 0;
    }

    return (return_flags & SEFLG_SWIEPH) ? 1 : 0;
}

static EpheInitStatus status_ephe_atual = EPHE_INIT_ERROR;
static char caminho_efemerides_ativo[1024] = "";

EpheInitStatus obter_status_ephemeris(void) {
    return status_ephe_atual;
}

const char* obter_caminho_efemerides(void) {
    return caminho_efemerides_ativo;
}

int estrelas_fixas_disponiveis(void) {
    return (status_ephe_atual == EPHE_INIT_OK);
}

int verificar_estrelas_fixas(void) {
    char star_name[AS_MAXCH] = "Sirius";
    double xx[6];
    char serr[AS_MAXCH];
    
    // Testa se a Swiss Ephemeris consegue localizar e ler o sefstars.txt
    int32 ret = swe_fixstar2(star_name, 2461215.0, SEFLG_SWIEPH, xx, serr);
    return (ret >= 0) ? 1 : 0;
}


EpheInitStatus inicializar_swiss_ephemeris(void) {
    char lista_caminhos[2048] = "";
    char candidato[1024];
    const char *env_path = getenv("SE_EPHE_PATH");

    // 1. Variável de ambiente SE_EPHE_PATH
    if (env_path != NULL && env_path[0] != '\0') {
        strncat(lista_caminhos, env_path, sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
    }

    // 2. CONFIG_PATH/ephe
    snprintf(candidato, sizeof(candidato), "%s/ephe", CONFIG_PATH);
    append_ephe_dir(lista_caminhos, sizeof(lista_caminhos), candidato);

    // 3. APP_DATADIR/ephe (/usr/share/MorceNOX-Astro/ephe)
    snprintf(candidato, sizeof(candidato), "%s/ephe", APP_DATADIR);
    append_ephe_dir(lista_caminhos, sizeof(lista_caminhos), candidato);

#ifdef _WIN32
    // 4. <pasta_do_astro.exe>/ephe (Pacote portátil Windows)
    char exe_dir[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exe_dir, sizeof(exe_dir));
    if (len > 0 && len < sizeof(exe_dir)) {
        char *sep = strrchr(exe_dir, '\\');
        if (!sep) sep = strrchr(exe_dir, '/');
        if (sep) {
            *sep = '\0';
            snprintf(candidato, sizeof(candidato), "%s/ephe", exe_dir);
            append_ephe_dir(lista_caminhos, sizeof(lista_caminhos), candidato);
        }
    }
#endif

    // 5. ./ephe
    append_ephe_dir(lista_caminhos, sizeof(lista_caminhos), "./ephe");

    // Testa os caminhos encontrados
    if (lista_caminhos[0] != '\0') {
        swe_set_ephe_path(lista_caminhos);
        if (verificar_arquivos_efemerides()) {
            strncpy(caminho_efemerides_ativo, lista_caminhos, sizeof(caminho_efemerides_ativo) - 1);
            caminho_efemerides_ativo[sizeof(caminho_efemerides_ativo) - 1] = '\0';

            status_ephe_atual = verificar_estrelas_fixas() ? EPHE_INIT_OK : EPHE_INIT_NO_STARS;
            return status_ephe_atual;
        }
    }

    // Fallback Moshier:
    swe_set_ephe_path("");
    strcpy(caminho_efemerides_ativo, "Moshier (Built-in)");
    status_ephe_atual = EPHE_INIT_MOSHIER;
    return status_ephe_atual;
}




// EpheInitStatus inicializar_swiss_ephemeris(void) {
//     char lista_caminhos[2048] = "";
//     char candidato[1024];
//     const char *env_path = getenv("SE_EPHE_PATH");

//     // 1. Variável de ambiente SE_EPHE_PATH
//     if (env_path != NULL && env_path[0] != '\0') {
//         strncat(lista_caminhos, env_path, sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
//     }

//     // 2. CONFIG_PATH/ephe
//     snprintf(candidato, sizeof(candidato), "%s/ephe", CONFIG_PATH);
//     if (access(candidato, R_OK | X_OK) == 0) {
//         if (lista_caminhos[0] != '\0') strncat(lista_caminhos, ":", sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
//         strncat(lista_caminhos, candidato, sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
//     }

//     // 3. APP_DATADIR/ephe (/usr/share/MorceNOX-Astro/ephe)
//     snprintf(candidato, sizeof(candidato), "%s/ephe", APP_DATADIR);
//     if (access(candidato, R_OK | X_OK) == 0) {
//         if (lista_caminhos[0] != '\0') strncat(lista_caminhos, ":", sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
//         strncat(lista_caminhos, candidato, sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
//     }

//     // 4. ./ephe
//     if (access("./ephe", R_OK | X_OK) == 0) {
//         if (lista_caminhos[0] != '\0') strncat(lista_caminhos, ":", sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
//         strncat(lista_caminhos, "./ephe", sizeof(lista_caminhos) - strlen(lista_caminhos) - 1);
//     }

//     // Testa os caminhos encontrados
//     if (lista_caminhos[0] != '\0') {
//         swe_set_ephe_path(lista_caminhos);
//         if (verificar_arquivos_efemerides()) {
//             strncpy(caminho_efemerides_ativo, lista_caminhos, sizeof(caminho_efemerides_ativo) - 1);
//             caminho_efemerides_ativo[sizeof(caminho_efemerides_ativo) - 1] = '\0';

//             status_ephe_atual = verificar_estrelas_fixas() ? EPHE_INIT_OK : EPHE_INIT_NO_STARS;
//             return status_ephe_atual;
//         }
//     }

//     // Fallback Moshier:
//     swe_set_ephe_path("");
//     strcpy(caminho_efemerides_ativo, "Moshier (Built-in)");
//     status_ephe_atual = EPHE_INIT_MOSHIER;
//     return status_ephe_atual;
// }

    

int get_visual_width(const char *str) {
    if (str == NULL) return 0;
    size_t len = mbstowcs(NULL, str, 0);
    if (len == (size_t)-1) return strlen(str); 

    wchar_t *wstr = malloc((len + 1) * sizeof(wchar_t));
    mbstowcs(wstr, str, len + 1);

    int width = 0;
    for (size_t i = 0; i < len; i++) {
        int w = wcwidth(wstr[i]);
        if (w > 0) width += w;
    }
    free(wstr);
    return width;
}


// unsigned short get_terminal_width(void) {
//     struct winsize ws;
    
//     if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
//         return ws.ws_col;
//     } else if (ioctl(STDIN_FILENO, TIOCGWINSZ, &ws) == 0) {
//         return ws.ws_col;
//     } else if (ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == 0) {
//         return ws.ws_col;
//     }

//     return 80;
// }

// unsigned short get_terminal_height(void) {
//     struct winsize ws;
    
//     if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
//         return ws.ws_row;
//     } else if (ioctl(STDIN_FILENO, TIOCGWINSZ, &ws) == 0) {
//         return ws.ws_row;
//     } else if (ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == 0) {
//         return ws.ws_row;
//     }

//     return 80;
// }

unsigned short get_terminal_width(void) {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
        return (unsigned short)(csbi.srWindow.Right - csbi.srWindow.Left + 1);
    }
    return 80;
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_col;
    } else if (ioctl(STDIN_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_col;
    } else if (ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_col;
    }
    return 80;
#endif
}

unsigned short get_terminal_height(void) {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
        return (unsigned short)(csbi.srWindow.Bottom - csbi.srWindow.Top + 1);
    }
    return 24;
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_row;
    } else if (ioctl(STDIN_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_row;
    } else if (ioctl(STDERR_FILENO, TIOCGWINSZ, &ws) == 0) {
        return ws.ws_row;
    }
    return 24;
#endif
}

double get_exact_aspect_ratio(void) {
    int rows = get_terminal_height();
    int cols = get_terminal_width();
    int pixel_width = 0, pixel_height = 0;

    if (rows == 0) rows = LINES;
    if (cols == 0) cols = COLS;
    if (rows <= 0 || cols <= 0) return 2.0;

#ifdef _WIN32
    HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
    DWORD old_mode = 0;
    GetConsoleMode(hStdin, &old_mode);
    SetConsoleMode(hStdin, old_mode & ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT));

    printf("\x1b[14t");
    fflush(stdout);

    if (scanf("\x1b[4;%d;%d;t", &pixel_height, &pixel_width) != 2) {
        scanf("%*[^t]t");
    }

    SetConsoleMode(hStdin, old_mode);
#else
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    printf("\e[14t");
    fflush(stdout);

    if (scanf("\e[4;%d;%d;t", &pixel_height, &pixel_width) != 2) {
        scanf("%*[^t]t");
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif

    if (pixel_width > 0 && pixel_height > 0) {
        double cell_width = (double)pixel_width / cols;
        double cell_height = (double)pixel_height / rows;
        return cell_height / cell_width;
    }

    return 2.0;
}

double get_terminal_font_aspect_ratio(void) {
#ifdef _WIN32
    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(cfi);
    if (GetCurrentConsoleFontEx(GetStdHandle(STD_OUTPUT_HANDLE), FALSE, &cfi)) {
        if (cfi.dwFontSize.X > 0 && cfi.dwFontSize.Y > 0) {
            return (double)cfi.dwFontSize.Y / (double)cfi.dwFontSize.X;
        }
    }
    return 2.0;
#else
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
        return 2.0;
    }
    if (w.ws_xpixel == 0 || w.ws_ypixel == 0 || w.ws_row == 0 || w.ws_col == 0) {
        return 2.0;
    }

    double cell_width = (double)w.ws_xpixel / w.ws_col;
    double cell_height = (double)w.ws_ypixel / w.ws_row;
    return cell_height / cell_width;
#endif
}






void trim(char *str) {
    if (str == NULL || *str == '\0') return;

    char *inicio = str;
    char *fim;

    // 1. Avança o ponteiro 'inicio' enquanto houver espaços em branco
    while (*inicio && isspace((unsigned char)*inicio)) {
        inicio++;
    }

    // Se a string inteira era composta apenas por espaços
    if (*inicio == '\0') {
        *str = '\0';
        return;
    }

    // 2. Encontra o fim da string e recua enquanto houver espaços
    fim = inicio;
    while (*fim) {
        fim++;
    }
    fim--; // Aponta para o último caractere antes do '\0'

    while (fim > inicio && isspace((unsigned char)*fim)) {
        fim--;
    }

    // 3. Desloca a string válida para o começo do ponteiro 'str' original
    char *destino = str;
    while (inicio <= fim) {
        *destino++ = *inicio++;
    }

    // 4. Finaliza a nova string com o caractere nulo
    *destino = '\0';
}


/**
 * Handles: Visual width calculation, padding math, and ncurses drawing.
 * @param win: The window to draw on
 * @param y: Vertical position
 * @param x: Horizontal starting position
 * @param available_width: The width of the area we are centering within
 * @param text: The string to print
 * @param attr: The ncurses attribute (color/bold/etc)
 */
void draw_centered_text(WINDOW *win, int y, int x, int available_width, const char *text, int attr) {
    if (!text) return;

    int text_w = get_visual_width(text);
    
    // If text is wider than the area, we just print it normally starting at x
    if (text_w >= available_width) {
        wattron(win, attr);
        mvwprintw(win, y, x, "%s", text);
        wattroff(win, attr);
        //wrefresh(win);
        return;
    }

    int padding_left = (available_width - text_w) / 2;
    int padding_right = available_width - text_w - padding_left;

    wattron(win, attr);
    // We use %*s to handle the left padding and then the right padding
    mvwprintw(win, y, x, "%*s%s%*s", padding_left, "", text, padding_right, "");
    wattroff(win, attr);
    //wrefresh(win);
    
}



int find_first_item_with_letter_offset(const char **items, int count, int start_index, char letter, int offset) {
    // O texto real do tópico começa após "Index XX: " (9 caracteres do padrão + 1 do espaço opcional)

    // Busca a partir do start_index em diante
    for (int i = start_index; i < count; i++) {
        if (items[i] && (int)strlen(items[i]) > offset) {
            // Se houver um espaço após o ':', avançamos para o caractere 10
            int inicio_real = (items[i][offset] == ' ') ? offset + 1 : offset;
            
            if (tolower(items[i][inicio_real]) == tolower(letter)) {
                return i;
            }
        }
    }
    
    // Se não encontrou até o fim, busca a partir do início do array
    for (int i = 0; i < start_index; i++) {
        if (items[i] && (int)strlen(items[i]) > offset) {
            // Mesma verificação de espaço para garantir precisão
            int inicio_real = (items[i][offset] == ' ') ? offset + 1 : offset;
            
            if (tolower(items[i][inicio_real]) == tolower(letter)) {
                return i;
            }
        }
    }
    
    return start_index; // Retorna o índice atual se nenhuma correspondência for encontrada
}


int find_first_item_with_letter(const char **items, int count, int start_index, char letter) {
    // Search from start_index onwards
    for (int i = start_index; i < count; i++) {
        if (items[i] && items[i][0] && 
            (tolower(items[i][0]) == tolower(letter))) {
            return i;
        }
    }
    // If not found from start_index, search from beginning
    for (int i = 0; i < start_index; i++) {
        if (items[i] && items[i][0] && 
            (tolower(items[i][0]) == tolower(letter))) {
            return i;
        }
    }
    return start_index; // Return current index if no match found
}



int find_first_country_with_letter(CountryItem *items, int count, int start_index, char letter) {
    // Search from start_index onwards
    for (int i = start_index; i < count; i++) {
        if (items[i].display_name && items[i].display_name[0] && 
            (tolower(items[i].display_name[0]) == tolower(letter))) {
            return i;
        }
    }
    // If not found from start_index, search from beginning
    for (int i = 0; i < start_index; i++) {
        if (items[i].display_name && items[i].display_name[0] && 
            (tolower(items[i].display_name[0]) == tolower(letter))) {
            return i;
        }
    }
    return start_index; // Return current index if no match found
}


int calculate_max_display_items(int menu_height) {
    // Subtract space for border, title, and any padding
    return menu_height - 4;  // 4 = 1 border + 1 title + 1 padding + 1 padding
}






void draw_scrolled_menu(WINDOW *win, const char **items, int count, int selected, int start_index, int max_items) {
    // Clear the window content
    werase(win);
    
    // Draw border
    wattron(win, COLOR_PAIR(2) | A_DIM);
    box(win, 0, 0);
    wattroff(win, COLOR_PAIR(2) | A_DIM);
    
    // Draw title
    mvwprintw(win, 0, 2, "Select Item");
    
    // Draw items with scrolling
    int display_count = (count < max_items) ? count : max_items;
    for (int i = 0; i < display_count; i++) {
        int item_index = i + start_index;
        if (item_index < count) {
            int attr = (i == selected) ? (COLOR_PAIR(3) | A_REVERSE | A_BOLD) : COLOR_PAIR(2);
            wattron(win, attr);
            mvwprintw(win, i + 2, 2, "%s", items[item_index]);
            wattroff(win, attr);
        }
    }
    
    wrefresh(win);
}

char* load_file_content(const char* filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        return NULL;
    }
    
    // Get file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // Allocate memory for file content
    char *content = malloc(file_size + 1);
    if (!content) {
        fclose(file);
        return NULL;
    }
    
    // Read file content
    size_t bytes_read = fread(content, 1, file_size, file);
    content[bytes_read] = '\0';
    
    fclose(file);
    return content;
}

// Add this helper function to split content into lines
char** split_lines(char* content, int* line_count) {
    if (!content) {
        *line_count = 0;
        return NULL;
    }
    
    // Count newlines to estimate number of lines
    int count = 1; // At least one line
    for (int i = 0; content[i]; i++) {
        if (content[i] == '\n') {
            count++;
        }
    }
    
    char** lines = malloc((count + 1) * sizeof(char*)); // +1 for NULL terminator
    if (!lines) {
        *line_count = 0;
        return NULL;
    }
    
    char* line_start = content;
    int line_index = 0;
    
    for (int i = 0; content[i]; i++) {
        if (content[i] == '\n') {
            content[i] = '\0'; // Null terminate current line
            lines[line_index] = strdup(line_start);
            line_index++;
            line_start = content + i + 1; // Next line starts after newline
        }
    }
    
    // Handle last line (no trailing newline)
    if (line_start[0] != '\0') {
        lines[line_index] = strdup(line_start);
        line_index++;
    }
    
    lines[line_index] = NULL; // NULL terminator
    *line_count = line_index;
    
    return lines;
}


char** split_lines_wrap(char* content, int* line_count, int max_width) {
    if (!content) {
        *line_count = 0;
        return NULL;
    }

    int contador = 0;
    char **lines = NULL;
    
    char *ptr = content;
    char buffer[4096]; // Buffer generoso para capturar cada linha original do arquivo

    while (*ptr) {
        // Isola uma linha física do arquivo original (até achar '\n' ou '\0')
        int i = 0;
        while (*ptr && *ptr != '\n' && i < (int)sizeof(buffer) - 1) {
            buffer[i++] = *ptr++;
        }
        buffer[i] = '\0';
        
        if (*ptr == '\n') ptr++; // Pula o caractere de nova linha original

        // --- PROTEÇÃO DO ASCII ART ---
        // Se a linha original já cabe perfeitamente na janela (menor ou igual a max_width),
        // nós salvamos ela INTEGRALMENTE, sem rodar nenhuma lógica de espaço ou quebra.
        if ((int)get_visual_width(buffer) <= max_width) {
            char **temp = realloc(lines, (contador + 1) * sizeof(char*));
            if (!temp) break;
            lines = temp;
            lines[contador++] = strdup(buffer);
            continue; // Avança direto para a próxima linha do arquivo
        }

        // --- CÓDIGO DE WRAPPING (RODA APENAS PARA PARÁGRAFOS EXCEPCIONALMENTE LONGOS) ---
        char *texto_restante = buffer;
        while (get_visual_width(texto_restante) > 0) {
            if (get_visual_width(texto_restante) < max_width) {
                char **temp = realloc(lines, (contador + 1) * sizeof(char*));
                if (!temp) break;
                lines = temp;
                lines[contador++] = strdup(texto_restante);
                break;
            }

            // Procura o último espaço em branco antes do limite da janela
            int ponto_quebra = max_width - 1;
            while (ponto_quebra > 0 && (texto_restante[ponto_quebra] != ' ')) {
                ponto_quebra--;
            }

            // Se for uma palavra gigante sem espaços, força a quebra no limite máximo
            if (ponto_quebra == 0) {
                ponto_quebra = max_width - 1;
            }

            char **temp = realloc(lines, (contador + 1) * sizeof(char*));
            if (!temp) break;
            lines = temp;

            lines[contador] = malloc(ponto_quebra + 1);
            if (lines[contador]) {
                strncpy(lines[contador], texto_restante, ponto_quebra);
                lines[contador][ponto_quebra] = '\0';
                contador++;
            }

            texto_restante += ponto_quebra;
            if (*texto_restante == ' ') {
                texto_restante++;
            }
        }
    }

    // Adiciona o terminador nulo para o seu laço de cleanup
    char **temp = realloc(lines, (contador + 1) * sizeof(char*));
    if (temp) {
        lines = temp;
        lines[contador] = NULL;
    }
    
    *line_count = contador;
    return lines;
}


int print_split_lines(WINDOW *win, const char *text, int max_width) {
    char **lines;
    int num_lines = 0;

    lines = split_lines_wrap((char *)text, &num_lines, max_width);

    for (int i = 0; i < num_lines; i++) {
        wprintw(win, lines[i]);
        wprintw(win, "\n");
    }
    wprintw(win, "\n");

    return num_lines + 1;

}


/**
 * Imprime uma string no ncurses quebrando-a em quantas linhas forem necessárias.
 * A quebra respeita caracteres UTF-8 e procura sempre o último espaço disponível dentro do limite.
 *
 * @param win               A janela (WINDOW*) do ncurses.
 * @param linha_inicial     A linha (Y) onde o texto começará a ser impresso.
 * @param coluna_inicial    A coluna (X) onde todas as linhas geradas se alinharão.
 * @param max_colunas_linha O limite visual de colunas para cada linha.
 * @param texto             A string original em formato UTF-8 (char*).
 * @return int              O número total de linhas que foram utilizadas para imprimir o texto.
 */
int print_text_multiline(WINDOW *win, int linha_inicial, int coluna_inicial, int max_colunas_linha, const char *texto) {
    if (texto == NULL || win == NULL) return 0;

    // Se o texto inteiro couber em uma única linha, imprime direto e retorna 1 linha
    if (get_visual_width(texto) <= max_colunas_linha) {
        mvwprintw(win, linha_inicial, coluna_inicial, "%s", texto);
        return 1;
    }

    // Converte a string UTF-8 para caracteres largos (wchar_t)
    size_t len_chars = mbstowcs(NULL, texto, 0);
    if (len_chars == (size_t)-1) {
        // Fallback de segurança se o locale falhar: imprime tudo na linha inicial
        mvwprintw(win, linha_inicial, coluna_inicial, "%s", texto);
        return 1;
    }

    wchar_t *w_texto = malloc((len_chars + 1) * sizeof(wchar_t));
    mbstowcs(w_texto, texto, len_chars + 1);

    size_t indice_atual = 0;
    int linhas_impressas = 0;

    // Laço principal que consome a string até o fim
    while (indice_atual < len_chars) {
        // Ignora espaços em branco no início de uma nova linha (evita desalinhamentos)
        while (indice_atual < len_chars && w_texto[indice_atual] == L' ') {
            indice_atual++;
        }

        // Se a string acabou após remover os espaços, encerra o laço
        if (indice_atual >= len_chars) {
            break;
        }

        int colunas_acumuladas = 0;
        size_t ultimo_espaco = 0;
        size_t i = indice_atual;

        // Mede o tamanho dos próximos caracteres para descobrir onde quebrar a linha atual
        while (i < len_chars && colunas_acumuladas < max_colunas_linha) {
            int largura_char = wcwidth(w_texto[i]);
            if (largura_char < 0) largura_char = 0; // Ignora caracteres de controle

            // Se o caractere estourar o limite de colunas da linha atual, interrompe a busca
            if (colunas_acumuladas + largura_char > max_colunas_linha) {
                break;
            }

            colunas_acumuladas += largura_char;

            // Registra a posição do último espaço encontrado nesta linha
            if (w_texto[i] == L' ') {
                ultimo_espaco = i;
            }
            i++;
        }

        size_t indice_quebra = i;

        // Se não chegamos ao fim da string inteira, precisamos aplicar a lógica do espaço
        if (i < len_chars) {
            // Se encontramos um espaço dentro do limite da linha, quebramos nele
            if (ultimo_espaco > indice_atual) {
                indice_quebra = ultimo_espaco;
            } 
            // Caso crítico: uma palavra gigante sem nenhum espaço que supera 'max_colunas_linha'.
            // Forçamos a quebra no limite exato de colunas para não entrar em loop infinito.
            else if (indice_quebra == indice_atual) {
                indice_quebra = indice_atual + 1;
            }
        }

        // Isola temporariamente a fatia de texto correspondente à linha atual
        wchar_t caractere_salvo = w_texto[indice_quebra];
        w_texto[indice_quebra] = L'\0';

        // Move o cursor e imprime a linha atualizada na tela
        wmove(win, linha_inicial + linhas_impressas, coluna_inicial);
        waddwstr(win, &w_texto[indice_atual]);
        linhas_impressas++;

        // Restaura o caractere e avança o ponteiro de leitura para a próxima linha
        w_texto[indice_quebra] = caractere_salvo;
        indice_atual = indice_quebra;
    }

    free(w_texto);
    return linhas_impressas;
}




/**
 * Imprime uma string no ncurses no fluxo natural do cursor, quebrando-a
 * inteligentemente com base no limite de colunas e expandindo o pad se necessário.
 */
int imprimir_texto_fluxo(WINDOW *win, int coluna_inicial, int max_colunas_linha, const char *texto) {
    if (texto == NULL || win == NULL) return 0;

    int max_y_janela = getmaxy(win);
    int max_x_janela = getmaxx(win);
    int y_cursor = getcury(win);

    // EXPANSÃO DINÂMICA: Se o cursor estiver perto do fim do pad (últimas 2 linhas ou além),
    // expande o pad adicionando mais 50 linhas dinamicamente para o texto caber.
    if (y_cursor >= max_y_janela - 2) {
        max_y_janela += 50; 
        wresize(win, max_y_janela, max_x_janela);
    }

    size_t tamanho_bytes = strlen(texto);
    if (tamanho_bytes == 0) return 0;

    size_t len_chars = mbstowcs(NULL, texto, tamanho_bytes);
    if (len_chars == (size_t)-1) {
        // Fallback de segurança contra UTF-8 truncado
        len_chars = mbstowcs(NULL, texto, tamanho_bytes - 1);
        if (len_chars == (size_t)-1) {
            waddstr(win, texto);
            return 1;
        }
    }

    wchar_t *w_texto = malloc((len_chars + 1) * sizeof(wchar_t));
    if (w_texto == NULL) return 0;
    
    mbstowcs(w_texto, texto, len_chars);
    w_texto[len_chars] = L'\0';

    size_t indice_atual = 0;
    int linhas_impressas = 0;

    while (indice_atual < len_chars) {
        // Garante que o pad se expanda mesmo se o texto crescer muito dentro deste laço
        if (getcury(win) >= max_y_janela - 2) {
            max_y_janela += 50;
            wresize(win, max_y_janela, max_x_janela);
        }

        if (linhas_impressas > 0 && w_texto[indice_atual] == L' ') {
            if (indice_atual > 0 && w_texto[indice_atual - 1] != L'\n') {
                while (indice_atual < len_chars && w_texto[indice_atual] == L' ') {
                    indice_atual++;
                }
            }
        }

        if (indice_atual >= len_chars) break;

        int x_atual = getcurx(win);
        int limite_desta_linha = max_colunas_linha - x_atual;

        if (limite_desta_linha <= 5) { 
            waddch(win, '\n');
            wmove(win, getcury(win), coluna_inicial);
            x_atual = coluna_inicial;
            limite_desta_linha = max_colunas_linha - x_atual;
            linhas_impressas++;
        }

        int colunas_acumuladas = 0;
        size_t ultimo_espaco = 0;
        size_t i = indice_atual;
        int encontrou_newline_manual = 0;

        while (i < len_chars && colunas_acumuladas < limite_desta_linha) {
            if (w_texto[i] == L'\n') {
                encontrou_newline_manual = 1;
                i++; 
                break;
            }

            int largura_char = wcwidth(w_texto[i]);
            if (largura_char < 0) largura_char = 0;

            if (colunas_acumuladas + largura_char > limite_desta_linha) {
                break;
            }

            colunas_acumuladas += largura_char;

            if (w_texto[i] == L' ') {
                ultimo_espaco = i;
            }
            i++;
        }

        size_t indice_quebra = i;

        if (!encontrou_newline_manual && i < len_chars) {
            if (ultimo_espaco > indice_atual) {
                indice_quebra = ultimo_espaco;
            } 
            else if (indice_quebra == indice_atual) {
                indice_quebra = indice_atual + 1;
            }
        }

        wchar_t caractere_salvo = w_texto[indice_quebra];
        w_texto[indice_quebra] = L'\0';

        waddwstr(win, &w_texto[indice_atual]);

        if (!encontrou_newline_manual && indice_quebra < len_chars) {
            waddch(win, '\n');
            wmove(win, getcury(win), coluna_inicial);
        }
        
        linhas_impressas++;

        w_texto[indice_quebra] = caractere_salvo;
        indice_atual = indice_quebra;
    }

    free(w_texto);
    return linhas_impressas;
}
