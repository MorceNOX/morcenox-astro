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


#include <ncurses.h>

#ifndef HELPER_H
#define HELPER_H

typedef struct {
    char *db_name;       // Nome original
    char *display_name;  // Nome traduzido (ex: "Alemanha") -> vai para a tela e qsort
} CountryItem;


typedef enum {
    SCROLLBAR_YES,
    NO_SCROLLBAR
} ScrollbarStatus;


typedef struct {
    int index_original;
    double dist_relativa;
    int type;
} AuxOrdenacao;

// Enum opcional para exibir na tela de "Sobre" ou barra de status do ncurses
typedef enum {
    EPHE_MODE_NONE = 0,
    EPHE_MODE_SWIEPH,
    EPHE_MODE_MOSHIER
} EpheMode;

typedef enum {
    EPHE_INIT_ERROR = 0,
    EPHE_INIT_OK = 1,          // .se1 e sefstars.txt carregados
    EPHE_INIT_NO_STARS = 2,    // .se1 carregados, mas sefstars.txt ausente
    EPHE_INIT_MOSHIER = 3      // Fallback Moshier (sem arquivos)
} EpheInitStatus;

EpheInitStatus inicializar_swiss_ephemeris(void);
EpheInitStatus obter_status_ephemeris(void);
int estrelas_fixas_disponiveis(void);

bool path_exists(const char *caminho);
void abrir_no_navegador(const char *url);
int converter_coluna_para_indice_byte(const char *str, int col_alvo);
char* extrair_url_da_posicao(const char *linha_texto, int col_clique);
void mvwprintw_direita(WINDOW *win, int y, int col_fim, const char *str);
ScrollbarStatus desenhar_scrollbar3(WINDOW *win, int scroll_atual, int total_linhas, int linhas_visiveis, int altura_barra, int offset_y);
ScrollbarStatus desenhar_scrollbar(WINDOW *win, int scroll_atual, int total_linhas, int linhas_visiveis, int offset_y);
void desenhar_scrollbar2(WINDOW *win, int scroll_atual, int total_linhas, int linhas_visiveis, int offset_y);
void ativar_arrasto_e_scroll_mouse();
void desativar_mouse();
void desativar_arrasto_mouse();
void ativar_arrasto_mouse();
void drag_and_drop_on();
void drag_and_drop_off();
double get_exact_aspect_ratio_ncurses(WINDOW *win, int curr_timeout);
double get_exact_aspect_ratio();
double get_terminal_font_aspect_ratio();
const char *str_dow(int dow);
int get_int_greater_if_found(int *array, int count, int n, int distance);
int get_int_lesser_if_found(int *array, int count, int n, int distance);
int compare_parans_by_brady(const void *a, const void *b);
int compare_parans_by_planet(const void *a, const void *b);
int compare_parans_by_orb(const void *a, const void *b);
int comparar_plots_por_id(const void *a, const void *b);
int comparar_plots_por_longitude(const void *a, const void *b);
int comparar_zodiac_por_longitude(const void *a, const void *b);
int comparar_directions_por_idade(const void *a, const void *b);
int comparar_directions_por_idade_aspecto(const void *a, const void *b);
int comparar_directions_por_idade_promissor_aspecto(const void *a, const void *b);
int comparar_directions_por_idade_sentido_promissor_aspecto(const void *a, const void *b);
int comparar_directions_por_idade_tipo_sentido_aspecto(const void *a, const void *b);
int comparar_directions_por_idade_tipo_sentido_promissor_aspecto(const void *a, const void *b);
int comparar_directions_por_idade_tipo_termo(const void *a, const void *b);
int comparar_directions_por_idade_termo_temp(const void *a, const void *b);
int comparar_directions_por_idade_termo_temp_tipo_sentido(const void *a, const void *b);
int comparar_directions_por_idade_termo(const void *a, const void *b);
int comparar_distantes(const void *a, const void *b);
int comparar_doubles(const void *a, const void *b);
int testar_caminho_efemerides();
int verificar_estrelas_fixas(void);
int verificar_arquivos_efemerides();
int get_visual_width(const char *str);
unsigned short get_terminal_width(void);
unsigned short get_terminal_height(void);
void draw_centered_text(WINDOW *win, int y, int x, int available_width, const char *text, int attr);
void trim(char *str);
int find_first_item_with_letter(const char **items, int count, int start_index, char letter);
int find_first_country_with_letter(CountryItem *items, int count, int start_index, char letter);
int find_first_item_with_letter_offset(const char **items, int count, int start_index, char letter, int offset);
int calculate_max_display_items(int menu_height);
void draw_scrolled_menu(WINDOW *win, const char **items, int count, int selected, int start_index, int max_items);
char* load_file_content(const char* filename);
char** split_lines(char* content, int* line_count);
char** split_lines_wrap(char* content, int* line_count, int max_width);
int print_split_lines(WINDOW *win, const char *text, int max_width);
int print_text_multiline(WINDOW *win, int linha_inicial, int coluna_inicial, int max_colunas_linha, const char *texto);
int imprimir_texto_fluxo(WINDOW *win, int coluna_inicial, int max_colunas_linha, const char *texto);
#endif
