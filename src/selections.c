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
#include <ncursesw/curses.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/ioctl.h>
#endif

#include <stdlib.h>
#include <unistd.h>
#include <locale.h>
#include <string.h>
#include <wchar.h>
#include <time.h>
#include <menu.h>
#include <ctype.h>
#include <sqlite3.h>
//#include <regex.h>
#include <stdio.h>
#include <libintl.h>
#include <wctype.h>

#include "helper.h"
#include "selections.h"
#include "var.h"
#include "number_helper.h"
#include "db-utils.h"
#include "directions.h"
#include "fuso-horario.h"


int show_confirm_yesno(const char *name, const char *text) {

    int term_w, term_h;
    getmaxyx(stdscr, term_h, term_w);

    int w1 = get_visual_width(name);
    int w2 = get_visual_width(text);
    int width = (w1 > w2 ? w1 + 4 : w2 + 4);

    int pop_w = width + 4 > 54 ? width + 4 : 54;
    int pop_h = 8;
    int pop_x = (term_w - pop_w) / 2;
    int pop_y = (term_h - pop_h) / 2;

    WINDOW *pop_win = newwin(pop_h, pop_w, pop_y, pop_x);
    WINDOW *pop_shadow = newwin(pop_h, pop_w, pop_y + 1, pop_x + 1);

    nodelay(pop_win, FALSE);
    keypad(pop_win, TRUE);
    //curs_set(0);

    // Desenha sombra
    werase(pop_shadow);
    wbkgd(pop_shadow, COLOR_PAIR(24));
    wnoutrefresh(pop_shadow);

    // Configura e desenha a estrutura fixa da janela principal
    werase(pop_win);
    wbkgd(pop_win, COLOR_PAIR(26) | FLAGS);
    wattron(pop_win, COLOR_PAIR(27) | A_BOLD);
    box(pop_win, 0, 0);

    const char *title = _(" CONFIRM ");

    mvwprintw(pop_win, 0, (pop_w - get_visual_width(title)) / 2, title);
    wattroff(pop_win, COLOR_PAIR(27) | A_BOLD);

    mvwprintw(pop_win, 2, 4, "%s", text);
    mvwprintw(pop_win, 3, 4, "%s", name);

    int botao_focado = 0; // 0 = Confirmar, 1 = Cancelar
    int confirmado = 0;
    int ch;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (1) {
        // Redesenha os botões dinamicamente com base no foco
        // Botão CONFIRM
        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
        wattron(pop_win, attr_confirm);
        mvwprintw(pop_win, 5, 8, _("    YES    "));
        wattroff(pop_win, attr_confirm);

        wattron(pop_win, COLOR_PAIR(26));
        mvwprintw(pop_win, 5, 19, "▖");
        mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(pop_win, COLOR_PAIR(26));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
        wattron(pop_win, attr_cancel);
        mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
        wattroff(pop_win, attr_cancel);

        wattron(pop_win, COLOR_PAIR(26));
        mvwprintw(pop_win, 5, pop_w - 7, "▖");
        mvwprintw(pop_win, 6, pop_w - 16,    "▀▀▀▀▀▀▀▀▀▘");
        wattroff(pop_win, COLOR_PAIR(26));

        wnoutrefresh(pop_win);
        doupdate();

        ch = wgetch(pop_win);

        if (ch == KEY_LEFT || ch == KEY_RIGHT) {
            // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
            botao_focado = 1 - botao_focado;
        } 
        else if (ch == 10) { // ENTER
            // Se der Enter no Confirm, retorna 1. Se for no Cancel, retorna 0.
            confirmado = (botao_focado == 0) ? 1 : 0;

            if (confirmado) {
                mvwprintw(pop_win, 5, 8, "            ");
                            
                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_confirm);
                mvwprintw(pop_win, 6, 9, _("    YES    "));
                wattroff(pop_win, attr_confirm);

                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);

                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_confirm);
                mvwprintw(pop_win, 5, 8, _("    YES    "));
                wattroff(pop_win, attr_confirm);
        
                wattron(pop_win, COLOR_PAIR(26));
                mvwprintw(pop_win, 5, 19, "▖");
                mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                wattroff(pop_win, COLOR_PAIR(26));

                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);
            }
            else {
                mvwprintw(pop_win, 5, pop_w - 17, "           ");

                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_cancel);
                mvwprintw(pop_win, 6, pop_w - 16, _("    NO    "));
                wattroff(pop_win, attr_cancel);

                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_cancel);
                mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
                wattroff(pop_win, attr_cancel);

                wattron(pop_win, COLOR_PAIR(26));
                mvwprintw(pop_win, 5, pop_w - 7, "▖");
                mvwprintw(pop_win, 6, pop_w -16,    "▀▀▀▀▀▀▀▀▀▘ ");
                wattroff(pop_win, COLOR_PAIR(26));
        
                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);

                
            }
            break;
        } 
        else if (ch == 'n' || ch == 'N' || ch == 27) { // Atalhos para cancelar direto
            mvwprintw(pop_win, 5, pop_w - 17, "           ");

            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_cancel);
            mvwprintw(pop_win, 6, pop_w - 16, _("    NO    "));
            wattroff(pop_win, attr_cancel);

            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_cancel);
            mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
            wattroff(pop_win, attr_cancel);

            wattron(pop_win, COLOR_PAIR(26));
            mvwprintw(pop_win, 5, pop_w - 7, "▖");
            mvwprintw(pop_win, 6, pop_w -16,    "▀▀▀▀▀▀▀▀▀▘ ");
            wattroff(pop_win, COLOR_PAIR(26));
    
            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            confirmado = 0;
            break;
        }
        else if (ch == 'y' || ch == 'Y') { // Atalho para confirmar direto
            mvwprintw(pop_win, 5, 8, "            ");
                            
            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 6, 9, _("    YES    "));
            wattroff(pop_win, attr_confirm);

            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 5, 8, _("    YES    "));
            wattroff(pop_win, attr_confirm);
    
            wattron(pop_win, COLOR_PAIR(26));
            mvwprintw(pop_win, 5, 19, "▖");
            mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
            wattroff(pop_win, COLOR_PAIR(26));

            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            confirmado = 1;
            break;
        }
        else if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK) {
                // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA pop_win
                int linha_clique_janela = event.y - getbegy(pop_win);
                int col_clique_janela = event.x - getbegx(pop_win);
                
                // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                int linha_botao = 5;
                int col_inicio_botao_ok = 9;
                int col_fim_botao_ok = col_inicio_botao_ok + 11;
                
                int col_inicio_botao_cancel = pop_w - 17;
                int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                if (linha_clique_janela == linha_botao) {
                    
                    // 🌟 CASO 1: Clicou exatamente no YES
                    if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                        botao_focado = 0;
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            mvwprintw(pop_win, 5, 8, "            ");
                            
                            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 6, 9, _("    YES    "));
                            wattroff(pop_win, attr_confirm);

                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 5, 8, _("    YES    "));
                            wattroff(pop_win, attr_confirm);
                    
                            wattron(pop_win, COLOR_PAIR(26));
                            mvwprintw(pop_win, 5, 19, "▖");
                            mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                            wattroff(pop_win, COLOR_PAIR(26));

                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            confirmado = 1;
                            break; 
                        }
                    }
                    // 🌟 CASO 2: Clicou exatamente no NO
                    else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) {                        
                        botao_focado = 1;
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            mvwprintw(pop_win, 5, pop_w - 17, "           ");

                            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_cancel);
                            mvwprintw(pop_win, 6, pop_w - 16, _("    NO    "));
                            wattroff(pop_win, attr_cancel);

                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_cancel);
                            mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
                            wattroff(pop_win, attr_cancel);

                            wattron(pop_win, COLOR_PAIR(26));
                            mvwprintw(pop_win, 5, pop_w - 7, "▖");
                            mvwprintw(pop_win, 6, pop_w -16,    "▀▀▀▀▀▀▀▀▀▘ ");
                            wattroff(pop_win, COLOR_PAIR(26));
                    
                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            confirmado = 0;
                            break; 
                        }
                    }
                    // Se clicar na linha 5 mas no espaço vazio, o código ignora e não fecha o pop-up!
                }
            }                
        }
    }

    // Limpa a tela antes de fechar o popup
    werase(pop_shadow);
    wnoutrefresh(pop_shadow);
    werase(pop_win);
    wnoutrefresh(pop_win);
    
    doupdate();
    
    delwin(pop_win);
    delwin(pop_shadow);

    touchwin(stdscr);

    refresh();
               
    return confirmado;
}




int show_confirm_yesno_win(WINDOW *win, WINDOW *shadow, const char *name, const char *text) {

    int term_w, term_h;
    getmaxyx(stdscr, term_h, term_w);

    int w1 = get_visual_width(name);
    int w2 = get_visual_width(text);
    int width = (w1 > w2 ? w1 + 4 : w2 + 4);

    int pop_w = width + 4 > 54 ? width + 4 : 54;
    int pop_h = 8;
    int pop_x = (term_w - pop_w) / 2;
    int pop_y = (term_h - pop_h) / 2;

    WINDOW *pop_win = newwin(pop_h, pop_w, pop_y, pop_x);
    WINDOW *pop_shadow = newwin(pop_h, pop_w, pop_y + 1, pop_x + 1);

    nodelay(pop_win, FALSE);
    keypad(pop_win, TRUE);
    //curs_set(0);

    // Desenha sombra
    werase(pop_shadow);
    wbkgd(pop_shadow, COLOR_PAIR(24));
    wnoutrefresh(pop_shadow);

    // Configura e desenha a estrutura fixa da janela principal
    werase(pop_win);
    wbkgd(pop_win, COLOR_PAIR(26) | FLAGS);
    wattron(pop_win, COLOR_PAIR(27) | A_BOLD);
    box(pop_win, 0, 0);

    const char *title = _(" CONFIRM ");

    mvwprintw(pop_win, 0, (pop_w - get_visual_width(title)) / 2, title);
    wattroff(pop_win, COLOR_PAIR(27) | A_BOLD);

    mvwprintw(pop_win, 2, 4, "%s", text);
    mvwprintw(pop_win, 3, 4, "%s", name);

    int botao_focado = 0; // 0 = Confirmar, 1 = Cancelar
    int confirmado = 0;
    int ch;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (1) {
        // Redesenha os botões dinamicamente com base no foco
        // Botão CONFIRM
        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
        wattron(pop_win, attr_confirm);
        mvwprintw(pop_win, 5, 8, _("    YES    "));
        wattroff(pop_win, attr_confirm);

        wattron(pop_win, COLOR_PAIR(26));
        mvwprintw(pop_win, 5, 19, "▖");
        mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(pop_win, COLOR_PAIR(26));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
        wattron(pop_win, attr_cancel);
        mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
        wattroff(pop_win, attr_cancel);

        wattron(pop_win, COLOR_PAIR(26));
        mvwprintw(pop_win, 5, pop_w - 7, "▖");
        mvwprintw(pop_win, 6, pop_w - 16,    "▀▀▀▀▀▀▀▀▀▘");
        wattroff(pop_win, COLOR_PAIR(26));

        wnoutrefresh(pop_win);
        doupdate();

        ch = wgetch(pop_win);

        if (ch == KEY_LEFT || ch == KEY_RIGHT) {
            // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
            botao_focado = 1 - botao_focado;
        } 
        else if (ch == 10) { // ENTER
            // Se der Enter no Confirm, retorna 1. Se for no Cancel, retorna 0.
            confirmado = (botao_focado == 0) ? 1 : 0;

            if (confirmado) {
                mvwprintw(pop_win, 5, 8, "            ");
                            
                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_confirm);
                mvwprintw(pop_win, 6, 9, _("    YES    "));
                wattroff(pop_win, attr_confirm);

                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);

                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_confirm);
                mvwprintw(pop_win, 5, 8, _("    YES    "));
                wattroff(pop_win, attr_confirm);
        
                wattron(pop_win, COLOR_PAIR(26));
                mvwprintw(pop_win, 5, 19, "▖");
                mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                wattroff(pop_win, COLOR_PAIR(26));

                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);
            }
            else {
                mvwprintw(pop_win, 5, pop_w - 17, "           ");

                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_cancel);
                mvwprintw(pop_win, 6, pop_w - 16, _("    NO    "));
                wattroff(pop_win, attr_cancel);

                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(pop_win, attr_cancel);
                mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
                wattroff(pop_win, attr_cancel);

                wattron(pop_win, COLOR_PAIR(26));
                mvwprintw(pop_win, 5, pop_w - 7, "▖");
                mvwprintw(pop_win, 6, pop_w -16,    "▀▀▀▀▀▀▀▀▀▘ ");
                wattroff(pop_win, COLOR_PAIR(26));
        
                wnoutrefresh(pop_win);                    
                doupdate();
                napms(125);

                
            }
            break;
        } 
        else if (ch == 'n' || ch == 'N' || ch == 27) { // Atalhos para cancelar direto
            mvwprintw(pop_win, 5, pop_w - 17, "           ");

            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_cancel);
            mvwprintw(pop_win, 6, pop_w - 16, _("    NO    "));
            wattroff(pop_win, attr_cancel);

            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_cancel);
            mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
            wattroff(pop_win, attr_cancel);

            wattron(pop_win, COLOR_PAIR(26));
            mvwprintw(pop_win, 5, pop_w - 7, "▖");
            mvwprintw(pop_win, 6, pop_w -16,    "▀▀▀▀▀▀▀▀▀▘ ");
            wattroff(pop_win, COLOR_PAIR(26));
    
            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            confirmado = 0;
            break;
        }
        else if (ch == 'y' || ch == 'Y') { // Atalho para confirmar direto
            mvwprintw(pop_win, 5, 8, "            ");
                            
            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 6, 9, _("    YES    "));
            wattroff(pop_win, attr_confirm);

            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 5, 8, _("    YES    "));
            wattroff(pop_win, attr_confirm);
    
            wattron(pop_win, COLOR_PAIR(26));
            mvwprintw(pop_win, 5, 19, "▖");
            mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
            wattroff(pop_win, COLOR_PAIR(26));

            wnoutrefresh(pop_win);                    
            doupdate();
            napms(125);

            confirmado = 1;
            break;
        }
        else if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK) {
                // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA pop_win
                int linha_clique_janela = event.y - getbegy(pop_win);
                int col_clique_janela = event.x - getbegx(pop_win);
                
                // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                int linha_botao = 5;
                int col_inicio_botao_ok = 9;
                int col_fim_botao_ok = col_inicio_botao_ok + 11;
                
                int col_inicio_botao_cancel = pop_w - 17;
                int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                if (linha_clique_janela == linha_botao) {
                    
                    // 🌟 CASO 1: Clicou exatamente no YES
                    if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                        botao_focado = 0;
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            mvwprintw(pop_win, 5, 8, "            ");
                            
                            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 6, 9, _("    YES    "));
                            wattroff(pop_win, attr_confirm);

                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 5, 8, _("    YES    "));
                            wattroff(pop_win, attr_confirm);
                    
                            wattron(pop_win, COLOR_PAIR(26));
                            mvwprintw(pop_win, 5, 19, "▖");
                            mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                            wattroff(pop_win, COLOR_PAIR(26));

                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            confirmado = 1;
                            break; 
                        }
                    }
                    // 🌟 CASO 2: Clicou exatamente no NO
                    else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) {                        
                        botao_focado = 1;
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            mvwprintw(pop_win, 5, pop_w - 17, "           ");

                            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_cancel);
                            mvwprintw(pop_win, 6, pop_w - 16, _("    NO    "));
                            wattroff(pop_win, attr_cancel);

                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                            wattron(pop_win, attr_cancel);
                            mvwprintw(pop_win, 5, pop_w - 17, _("    NO    "));
                            wattroff(pop_win, attr_cancel);

                            wattron(pop_win, COLOR_PAIR(26));
                            mvwprintw(pop_win, 5, pop_w - 7, "▖");
                            mvwprintw(pop_win, 6, pop_w -16,    "▀▀▀▀▀▀▀▀▀▘ ");
                            wattroff(pop_win, COLOR_PAIR(26));
                    
                            wnoutrefresh(pop_win);                    
                            doupdate();
                            napms(125);

                            confirmado = 0;
                            break; 
                        }
                    }
                    // Se clicar na linha 5 mas no espaço vazio, o código ignora e não fecha o pop-up!
                }
            }                
        }
    }

    // Limpa a tela antes de fechar o popup
    werase(pop_shadow);
    wnoutrefresh(pop_shadow);
    werase(pop_win);
    wnoutrefresh(pop_win);
    
    doupdate();
    
    delwin(pop_win);
    delwin(pop_shadow);

    touchwin(stdscr);
    refresh();

    touchwin(shadow);
    wrefresh(shadow);
    touchwin(win);
    wrefresh(win);
               
    return confirmado;
}






int show_confirm_delete_popup(const char *name) {
    int term_w, term_h;
    getmaxyx(stdscr, term_h, term_w);

    int w1 = get_visual_width(name);
    int width = w1 + 4;

    int pop_w = width + 4 > 54 ? width + 4 : 54;
    int pop_h = 8;
    int pop_x = (term_w - pop_w) / 2;
    int pop_y = (term_h - pop_h) / 2;

    WINDOW *pop_win = newwin(pop_h, pop_w, pop_y, pop_x);
    WINDOW *pop_shadow = newwin(pop_h, pop_w, pop_y + 1, pop_x + 1);

    nodelay(pop_win, FALSE);
    keypad(pop_win, TRUE);
    //curs_set(0);

    werase(pop_shadow);
    wattron(pop_shadow, COLOR_PAIR(24));
    box(pop_shadow, 0, 0);
    wattroff(pop_shadow, COLOR_PAIR(24));
    wnoutrefresh(pop_shadow);

    werase(pop_win);
    wbkgd(pop_win, COLOR_PAIR(26) | FLAGS);
    wattron(pop_win, COLOR_PAIR(27) | A_BOLD);
    box(pop_win, 0, 0);

    const char *title =  _(" CONFIRM DELETE ");
    mvwprintw(pop_win, 0, (pop_w - get_visual_width(title)) / 2, title);
    wattroff(pop_win, COLOR_PAIR(27) | A_BOLD);

    mvwprintw(pop_win, 2, 4, _("Are you sure you want to permanently delete:"));
    mvwprintw(pop_win, 3, 4, "\"%s\" ?", name);

    int botao_focado = 0; // 0 = Confirmar, 1 = Cancelar
    int confirmado = 0;
    int ch;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (1) {
        // Redesenha os botões dinamicamente com base no foco
        // Botão CONFIRM
        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(pop_win, attr_confirm);
        mvwprintw(pop_win, 5, 8, _("  CONFIRM  "));
        wattroff(pop_win, attr_confirm);

        wattron(pop_win, COLOR_PAIR(26));
        mvwprintw(pop_win, 5, 19, "▖");
        mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(pop_win, COLOR_PAIR(26));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(pop_win, attr_cancel);
        mvwprintw(pop_win, 5, 32, _("  CANCEL  "));
        wattroff(pop_win, attr_cancel);

        wattron(pop_win, COLOR_PAIR(26));
        mvwprintw(pop_win, 5, 42, "▖");
        mvwprintw(pop_win, 6, 33,    "▀▀▀▀▀▀▀▀▀▘");
        wattroff(pop_win, COLOR_PAIR(26));

        wnoutrefresh(pop_win);
        doupdate();

        ch = wgetch(pop_win);

        if (ch == KEY_LEFT || ch == KEY_RIGHT) {
            // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
            botao_focado = 1 - botao_focado;
        } 
        else if (ch == 10) { // ENTER
            // Se der Enter no Confirm, retorna 1. Se for no Cancel, retorna 0.
            confirmado = (botao_focado == 0) ? 1 : 0;

            if (confirmado) {
                mvwprintw(pop_win, 5, 8, "              ");

                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(pop_win, attr_confirm);
                mvwprintw(pop_win, 6, 9, _("  CONFIRM  "));
                wattroff(pop_win, attr_confirm);
                
                wnoutrefresh(pop_win);
                doupdate();
                napms(125);

                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(pop_win, attr_confirm);
                mvwprintw(pop_win, 5, 8, _("  CONFIRM  "));
                wattroff(pop_win, attr_confirm);

                wattron(pop_win, COLOR_PAIR(26));
                mvwprintw(pop_win, 5, 19, "▖");
                mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                wattroff(pop_win, COLOR_PAIR(26));

                wnoutrefresh(pop_win);
                doupdate();
                napms(125);
            }
            else {
                mvwprintw(pop_win, 5, 32, "             ");

                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(pop_win, attr_cancel);
                mvwprintw(pop_win, 6, 33, _("  CANCEL  "));
                wattroff(pop_win, attr_cancel);

                wnoutrefresh(pop_win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(pop_win, attr_cancel);
                mvwprintw(pop_win, 5, 32, _("  CANCEL  "));
                wattroff(pop_win, attr_cancel);
        
                wattron(pop_win, COLOR_PAIR(26));
                mvwprintw(pop_win, 5, 42, "▖");
                mvwprintw(pop_win, 6, 33,    "▀▀▀▀▀▀▀▀▀▘ ");
                wattroff(pop_win, COLOR_PAIR(26));
        
                wnoutrefresh(pop_win);
                doupdate();
                napms(125);
            }
            break;
        } 
        else if (ch == 'n' || ch == 'N' || ch == 27) { // Atalhos para cancelar direto

            mvwprintw(pop_win, 5, 32, "             ");

            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(pop_win, attr_cancel);
            mvwprintw(pop_win, 6, 33, _("  CANCEL  "));
            wattroff(pop_win, attr_cancel);

            wnoutrefresh(pop_win);
            doupdate();
            napms(125);

            attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(pop_win, attr_cancel);
            mvwprintw(pop_win, 5, 32, _("  CANCEL  "));
            wattroff(pop_win, attr_cancel);
    
            wattron(pop_win, COLOR_PAIR(26));
            mvwprintw(pop_win, 5, 42, "▖");
            mvwprintw(pop_win, 6, 33,    "▀▀▀▀▀▀▀▀▀▘ ");
            wattroff(pop_win, COLOR_PAIR(26));
    
            wnoutrefresh(pop_win);
            doupdate();
            napms(125);

            confirmado = 0;
            break;
        }
        else if (ch == 'y' || ch == 'Y') { // Atalho para confirmar direto
            mvwprintw(pop_win, 5, 8, "              ");

            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 6, 9, _("  CONFIRM  "));
            wattroff(pop_win, attr_confirm);
            
            wnoutrefresh(pop_win);
            doupdate();
            napms(125);

            attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 5, 8, _("  CONFIRM  "));
            wattroff(pop_win, attr_confirm);

            wattron(pop_win, COLOR_PAIR(26));
            mvwprintw(pop_win, 5, 19, "▖");
            mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
            wattroff(pop_win, COLOR_PAIR(26));

            wnoutrefresh(pop_win);
            doupdate();
            napms(125);

            confirmado = 1;
            break;
        }
        else if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK) {
                // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA pop_win
                int linha_clique_janela = event.y - getbegy(pop_win);
                int col_clique_janela = event.x - getbegx(pop_win);
                
                // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                int linha_botao = 5;
                int col_inicio_botao_ok = 9;
                int col_fim_botao_ok = col_inicio_botao_ok + 11;
                
                int col_inicio_botao_cancel = 32;
                int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                if (linha_clique_janela == linha_botao) {
                    
                    // 🌟 CASO 1: Clicou exatamente no YES
                    if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                        botao_focado = 0;
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            mvwprintw(pop_win, 5, 8, "              ");

                            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 6, 9, _("  CONFIRM  "));
                            wattroff(pop_win, attr_confirm);
                            
                            wnoutrefresh(pop_win);
                            doupdate();
                            napms(125);

                            attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 5, 8, _("  CONFIRM  "));
                            wattroff(pop_win, attr_confirm);

                            wattron(pop_win, COLOR_PAIR(26));
                            mvwprintw(pop_win, 5, 19, "▖");
                            mvwprintw(pop_win, 6, 9,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                            wattroff(pop_win, COLOR_PAIR(26));

                            wnoutrefresh(pop_win);
                            doupdate();
                            napms(125);

                            confirmado = 1;
                            break; 
                        }
                    }
                    // 🌟 CASO 2: Clicou exatamente no NO
                    else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) {                        
                        botao_focado = 1;
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            mvwprintw(pop_win, 5, 32, "             ");

                            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                            wattron(pop_win, attr_cancel);
                            mvwprintw(pop_win, 6, 33, _("  CANCEL  "));
                            wattroff(pop_win, attr_cancel);

                            wnoutrefresh(pop_win);
                            doupdate();
                            napms(125);

                            attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                            wattron(pop_win, attr_cancel);
                            mvwprintw(pop_win, 5, 32, _("  CANCEL  "));
                            wattroff(pop_win, attr_cancel);
                    
                            wattron(pop_win, COLOR_PAIR(26));
                            mvwprintw(pop_win, 5, 42, "▖");
                            mvwprintw(pop_win, 6, 33,    "▀▀▀▀▀▀▀▀▀▘ ");
                            wattroff(pop_win, COLOR_PAIR(26));
                    
                            wnoutrefresh(pop_win);
                            doupdate();
                            napms(125);

                            confirmado = 0;
                            break; 
                        }
                    }
                    // Se clicar na linha 5 mas no espaço vazio, o código ignora e não fecha o pop-up!
                }
            }                
        }
    }

    // Limpa a tela antes de fechar o popup
    werase(pop_shadow);
    wnoutrefresh(pop_shadow);
    werase(pop_win);
    wnoutrefresh(pop_win);
    
    doupdate();

    delwin(pop_win);
    delwin(pop_shadow);

    touchwin(stdscr);

    refresh();
           
    return confirmado;
}



void show_alert_popup(const char *txt_line1, const char *txt_line2) {
    int term_w, term_h;
    getmaxyx(stdscr, term_h, term_w);

    int w1 = get_visual_width(txt_line1);
    int w2 = get_visual_width(txt_line2);
    int width = (w1 > w2 ? w1 + 4 : w2 + 4);

    int pop_w = width + 4 > 54 ? width + 4 : 54;
    int pop_h = 8;
    int pop_x = (term_w - pop_w) / 2;
    int pop_y = (term_h - pop_h) / 2;

    WINDOW *pop_win = newwin(pop_h, pop_w, pop_y, pop_x);
    WINDOW *pop_shadow = newwin(pop_h, pop_w, pop_y + 1, pop_x + 1);

    nodelay(pop_win, FALSE);
    keypad(pop_win, TRUE);
    //curs_set(0);

    werase(pop_shadow);
    wattron(pop_shadow, COLOR_PAIR(24));
    box(pop_shadow, 0, 0);
    wattroff(pop_shadow, COLOR_PAIR(24));
    wnoutrefresh(pop_shadow);

    werase(pop_win);
    wbkgd(pop_win, COLOR_PAIR(26) | FLAGS);
    wattron(pop_win, COLOR_PAIR(27) | A_BOLD);
    box(pop_win, 0, 0);

    const char *title =  _(" ALERT ");

    mvwprintw(pop_win, 0, (pop_w - get_visual_width(title)) / 2, title);
    wattroff(pop_win, COLOR_PAIR(27) | A_BOLD);

    mvwprintw(pop_win, 2, 4, "%s", txt_line1);
    mvwprintw(pop_win, 3, 4, "%s", txt_line2);

    int ch;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (1) {
        int attr_confirm = (COLOR_PAIR(23) | A_REVERSE | A_BOLD);
        wattron(pop_win, attr_confirm);
        mvwprintw(pop_win, 5, (pop_w - 10) / 2, _("    OK    "));
        wattroff(pop_win, attr_confirm);

        wattron(pop_win, COLOR_PAIR(26));
        mvwprintw(pop_win, 5, (pop_w - 10) / 2 + 10, "▖");
        mvwprintw(pop_win, 6, (pop_w - 10) / 2 + 1,    "▀▀▀▀▀▀▀▀▀▘");
        wattroff(pop_win, COLOR_PAIR(26));

        wnoutrefresh(pop_win);
        doupdate();

        ch = wgetch(pop_win);

        if (ch == 10) { // ENTER
            mvwprintw(pop_win, 5, (pop_w - 10) / 2, "            ");

            int attr_confirm = (COLOR_PAIR(23) | A_REVERSE | A_BOLD);
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 6, (pop_w - 10) / 2 + 1, _("    OK    "));
            wattroff(pop_win, attr_confirm);

            wnoutrefresh(pop_win);
            doupdate();
            napms(125);

            attr_confirm = (COLOR_PAIR(23) | A_REVERSE | A_BOLD);
            wattron(pop_win, attr_confirm);
            mvwprintw(pop_win, 5, (pop_w - 10) / 2, _("    OK    "));
            wattroff(pop_win, attr_confirm);
    
            wattron(pop_win, COLOR_PAIR(26));
            mvwprintw(pop_win, 5, (pop_w - 10) / 2 + 10, "▖");
            mvwprintw(pop_win, 6, (pop_w - 10) / 2 + 1,    "▀▀▀▀▀▀▀▀▀▘");
            wattroff(pop_win, COLOR_PAIR(26));
    
            wnoutrefresh(pop_win);
            doupdate();
            napms(125);

            break;
        }
        else if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK) {
                // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA pop_win
                int linha_clique_janela = event.y - getbegy(pop_win);
                int col_clique_janela = event.x - getbegx(pop_win);
                
                // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                int linha_botao = 5;
                int col_inicio_botao = (pop_w - 10) / 2;
                int col_fim_botao = col_inicio_botao + 10; // largura de "    OK    "

                // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                if (linha_clique_janela == linha_botao) {
                    if (col_clique_janela >= col_inicio_botao && col_clique_janela < col_fim_botao) {
                        
                        // 4. Aceita clique simples (liberado/pressionado) ou duplo clique para fechar
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            mvwprintw(pop_win, 5, (pop_w - 10) / 2, "            ");

                            int attr_confirm = (COLOR_PAIR(23) | A_REVERSE | A_BOLD);
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 6, (pop_w - 10) / 2 + 1, _("    OK    "));
                            wattroff(pop_win, attr_confirm);

                            wnoutrefresh(pop_win);
                            doupdate();
                            napms(125);

                            attr_confirm = (COLOR_PAIR(23) | A_REVERSE | A_BOLD);
                            wattron(pop_win, attr_confirm);
                            mvwprintw(pop_win, 5, (pop_w - 10) / 2, _("    OK    "));
                            wattroff(pop_win, attr_confirm);
                    
                            wattron(pop_win, COLOR_PAIR(26));
                            mvwprintw(pop_win, 5, (pop_w - 10) / 2 + 10, "▖");
                            mvwprintw(pop_win, 6, (pop_w - 10) / 2 + 1,    "▀▀▀▀▀▀▀▀▀▘");
                            wattroff(pop_win, COLOR_PAIR(26));
                    
                            wnoutrefresh(pop_win);
                            doupdate();
                            napms(125);

                            break; // Fecha o pop-up imediatamente
                        }
                    }
                }
            }                
        }

        
    }
    werase(pop_shadow);
    wnoutrefresh(pop_shadow);
    werase(pop_win);
    wnoutrefresh(pop_win);
    
    doupdate();

    delwin(pop_win);
    delwin(pop_shadow);

    touchwin(stdscr);

    refresh();
           
}






ChartOptions load_default_options() {
    ChartOptions options;
    
    options.dark_mode = DARK_MODE;
    options.house_system = HOUSE_SYSTEM;
    options.triplicity_system = 1;
    options.terms_system = 1;
    options.modern_planets_rulling = false;
    options.show_modern_planets = false;
    options.ant_prom = false;
    options.star_prom = false;
    options.gender = GENDER;
    options.time_key = TIME_KEY;
    snprintf(options.language, 10, "%s", LANGUAGE);
    options.zod_pd_with_lat = ZOD_PD_WITH_LAT;
    options.pd_arc_calc = METODO_CALCULO_ATIVO;
    options.star_classes = 1;
    options.theme = 1;


    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;

    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in load_default_options\n");
        return options;
    }

    const char *sql_select = "SELECT dark_mode, house_system, triplicity_system, terms_system, modern_planets_rulling, show_modern_planets, gender, language, time_key, antiscia_as_promissor, pd_arc_calc, zod_pd_with_lat, stars_as_promissor, star_classes_selection, theme FROM profiles WHERE profile = ?;";
    rc = sqlite3_prepare_v2(db, sql_select, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement (load_default_options): %s\n", sqlite3_errmsg(db));
        close_database(db);
        return options;
    }
    sqlite3_bind_text(stmt, 1, "default", -1, SQLITE_STATIC);
    
    int found = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {        
        int dark_mode = sqlite3_column_int(stmt, 0);
        const char *house_system = (const char*)sqlite3_column_text(stmt, 1);
        int triplicity_system = sqlite3_column_int(stmt, 2);
        int terms_system = sqlite3_column_int(stmt, 3);
        int modern_planets_rulling = sqlite3_column_int(stmt, 4);
        int show_modern_planets = sqlite3_column_int(stmt, 5);
        int gender_id = sqlite3_column_int(stmt, 6);
        const char *lang_cod = (const char*)sqlite3_column_text(stmt, 7);
        int key = sqlite3_column_int(stmt, 8);
        int ant_prom = sqlite3_column_int(stmt, 9);
        int pd_arc_calc = sqlite3_column_int(stmt, 10);
        int zod_pd_with_lat = sqlite3_column_int(stmt, 11);
        int star_prom = sqlite3_column_int(stmt, 12);
        int star_classes = sqlite3_column_int(stmt, 13);
        int theme_id = sqlite3_column_int(stmt, 14);

        options.dark_mode = dark_mode;
        options.house_system = house_system[0];
        options.triplicity_system = triplicity_system;
        options.terms_system = terms_system;
        options.modern_planets_rulling = modern_planets_rulling;
        options.show_modern_planets = show_modern_planets;
        options.ant_prom = ant_prom;
        options.gender = gender_id;
        snprintf(options.language, 10, "%s", lang_cod);
        options.time_key = key;
        options.pd_arc_calc = pd_arc_calc;
        options.zod_pd_with_lat = zod_pd_with_lat;
        options.star_prom = star_prom;
        options.star_classes = star_classes;
        options.theme = theme_id;

        found = 1;
    }

    if (!found) {
        fprintf(stderr, "Failed to retrieve default options from the database in load_default_options\n");    
    }
    
    sqlite3_finalize(stmt);
    close_database(db);

    return options;
}




int save_orbis_settings(double planet_orbis[], double parallel_orbis, double antissia_orbis, double paran_orbis) {
    sqlite3 *db;
    sqlite3_stmt *stmt_plan_ram = NULL;
    sqlite3_stmt *stmt_plan_disc = NULL;
    sqlite3_stmt *stmt_prof_ram = NULL;
    sqlite3_stmt *stmt_prof_disc = NULL;

    db = open_database();
    if (!db) return 0;

    // 1. Conecta o arquivo físico do disco dinamicamente
    char *sql_attach = sqlite3_mprintf("ATTACH DATABASE %Q AS disco;", DB_PATH);
    sqlite3_exec(db, sql_attach, NULL, NULL, NULL);
    sqlite3_free(sql_attach);

    // Queries espelhadas para os planetas
    const char *sql_plan_ram  = "UPDATE main.planets SET orbis = ? WHERE id = ?;";
    const char *sql_plan_disc = "UPDATE disco.planets SET orbis = ? WHERE id = ?;";

    // Queries espelhadas para o perfil
    const char *sql_prof_ram  = "UPDATE main.profiles SET parallel_orbis = ?, antissia_orb = ?, paran_orb = ? WHERE profile = 'default';";
    const char *sql_prof_disc = "UPDATE disco.profiles SET parallel_orbis = ?, antissia_orb = ?, paran_orb = ? WHERE profile = 'default';";

    // 2. Prepara todos os statements lógicos de forma independente
    if (sqlite3_prepare_v2(db, sql_plan_ram, -1, &stmt_plan_ram, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, sql_plan_disc, -1, &stmt_plan_disc, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, sql_prof_ram, -1, &stmt_prof_ram, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, sql_prof_disc, -1, &stmt_prof_disc, NULL) != SQLITE_OK) {
        
        fprintf(stderr, "Failed to prepare orbis statements: %s\n", sqlite3_errmsg(db));
        if (stmt_plan_ram) sqlite3_finalize(stmt_plan_ram);
        if (stmt_plan_disc) sqlite3_finalize(stmt_plan_disc);
        if (stmt_prof_ram) sqlite3_finalize(stmt_prof_ram);
        if (stmt_prof_disc) sqlite3_finalize(stmt_prof_disc);
        sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);
        return 0;
    }

    int sucesso = 1;

    // 3. Atualiza os 12 planetas na RAM e no Disco (Otimizado com sqlite3_reset)
    sqlite3_stmt *plan_statements[2] = {stmt_plan_ram, stmt_plan_disc};
    
    for (int i = 0; i < 12; i++) {
        // Lógica para o nodo sul
        if (i == 11) planet_orbis[i] = planet_orbis[i - 1];

        for (int j = 0; j < 2; j++) {
            if (!plan_statements[j]) continue;

            sqlite3_reset(plan_statements[j]); // Limpa a execução anterior de forma ultra rápida
            sqlite3_bind_double(plan_statements[j], 1, planet_orbis[i]);
            sqlite3_bind_int(plan_statements[j], 2, i + 1);

            if (sqlite3_step(plan_statements[j]) != SQLITE_DONE) {
                sucesso = 0;
            }
        }
    }

    // 4. Atualiza os dados de perfil (agrupados em uma única query para RAM e Disco)
    sqlite3_stmt *prof_statements[2] = {stmt_prof_ram, stmt_prof_disc};
    for (int j = 0; j < 2; j++) {
        if (!prof_statements[j]) continue;
        
        sqlite3_bind_double(prof_statements[j], 1, parallel_orbis);
        sqlite3_bind_double(prof_statements[j], 2, antissia_orbis);
        sqlite3_bind_double(prof_statements[j], 3, paran_orbis);
        
        if (sqlite3_step(prof_statements[j]) != SQLITE_DONE) {
            sucesso = 0;
        }
    }

    // 5. Finaliza as estruturas e libera o arquivo físico do disco
    sqlite3_finalize(stmt_plan_ram);
    sqlite3_finalize(stmt_plan_disc);
    sqlite3_finalize(stmt_prof_ram);
    sqlite3_finalize(stmt_prof_disc);

    sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);
    close_database(db);

    return sucesso;
}









OptionsEdition select_options() {
    ChartOptions options = load_default_options();

    OptionsEdition ed;
    ed.options = options;
    ed.changed = 0;

    int campo_atual = 0;
    int key;
    int options_confirmed = 0;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w); // Captura o tamanho do terminal atual
    
    int w_width = 95, w_height = 37;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    keypad(win, TRUE);
    nodelay(win, FALSE);

    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;

    int *pd_arc_calc_ids = NULL;
    char **pd_arc_calc_names = NULL;
    int pd_arc_calc_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_pd_arc_systems = "SELECT id, name FROM pd_arc_calc ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_pd_arc_systems, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                pd_arc_calc_ids = realloc(pd_arc_calc_ids, (pd_arc_calc_count + 1) * sizeof(int));
                pd_arc_calc_names = realloc(pd_arc_calc_names, (pd_arc_calc_count + 1) * sizeof(char*));
                
                // Store triplicity system ID and name
                pd_arc_calc_ids[pd_arc_calc_count] = id;
                
                pd_arc_calc_names[pd_arc_calc_count] = malloc(strlen(name) + 1);
                strcpy(pd_arc_calc_names[pd_arc_calc_count], name);
                
                pd_arc_calc_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }



    int *pd_zod_lat_ids = NULL;
    char **pd_zod_lat_names = NULL;
    int pd_zod_lat_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_lat_systems = "SELECT id, description FROM pd_zod_latitude ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_lat_systems, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const char *description = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                pd_zod_lat_ids = realloc(pd_zod_lat_ids, (pd_zod_lat_count + 1) * sizeof(int));
                pd_zod_lat_names = realloc(pd_zod_lat_names, (pd_zod_lat_count + 1) * sizeof(char*));
                
                // Store triplicity system ID and name
                pd_zod_lat_ids[pd_zod_lat_count] = id;
                
                pd_zod_lat_names[pd_zod_lat_count] = malloc(strlen(description) + 1);
                strcpy(pd_zod_lat_names[pd_zod_lat_count], description);
                
                pd_zod_lat_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }



    // Load house systems from database
    char **house_systems = NULL;
    char **house_system_names = NULL;
    int house_system_count = 0;


    db = open_database();
    if (db) {
        const char *sql_select_house_systems = "SELECT id, name FROM house_system ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_house_systems, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char *id = (const char*)sqlite3_column_text(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                house_systems = realloc(house_systems, (house_system_count + 1) * sizeof(char*));
                house_system_names = realloc(house_system_names, (house_system_count + 1) * sizeof(char*));
                
                // Store house system ID as char (first character) and name
                house_systems[house_system_count] = malloc(2);
                house_systems[house_system_count][0] = id[0];
                house_systems[house_system_count][1] = '\0';
                
                house_system_names[house_system_count] = malloc(strlen(name) + 1);
                strcpy(house_system_names[house_system_count], name);
                
                house_system_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }

    // Load triplicity systems from database
    int *triplicity_ids = NULL;
    char **triplicity_names = NULL;
    int triplicity_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_triplicity_systems = "SELECT id, name FROM triplicity_systems ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_triplicity_systems, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                triplicity_ids = realloc(triplicity_ids, (triplicity_count + 1) * sizeof(int));
                triplicity_names = realloc(triplicity_names, (triplicity_count + 1) * sizeof(char*));
                
                // Store triplicity system ID and name
                triplicity_ids[triplicity_count] = id;
                
                triplicity_names[triplicity_count] = malloc(strlen(name) + 1);
                strcpy(triplicity_names[triplicity_count], name);
                
                triplicity_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }



    // Load terms systems from database
    int *terms_ids = NULL;
    char **terms_names = NULL;
    int terms_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_terms_systems = "SELECT id, name FROM terms_systems ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_terms_systems, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                terms_ids = realloc(terms_ids, (terms_count + 1) * sizeof(int));
                terms_names = realloc(terms_names, (terms_count + 1) * sizeof(char*));
                
                // Store terms system ID and name
                terms_ids[terms_count] = id;
                
                terms_names[terms_count] = malloc(strlen(name) + 1);
                strcpy(terms_names[terms_count], name);
                
                terms_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }



    // Load time keys from database
    int *key_ids = NULL;
    char **key_names = NULL;
    int *key_types = NULL;
    double *key_values = NULL;
    int key_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_time_keys = "SELECT id, name, type, value FROM time_keys ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_time_keys, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                int type = sqlite3_column_int(stmt, 2);
                double key_value = sqlite3_column_double(stmt, 3);
                
                // Resize arrays
                key_ids = realloc(key_ids, (key_count + 1) * sizeof(int));
                key_names = realloc(key_names, (key_count + 1) * sizeof(char*));
                key_types = realloc(key_types, (key_count + 1) * sizeof(int));
                key_values = realloc(key_values, (key_count + 1) * sizeof(double));
                
                key_ids[key_count] = id;                
                key_names[key_count] = malloc(strlen(name) + 1);
                strcpy(key_names[key_count], name);
                key_types[key_count] = type;
                key_values[key_count] = key_value;

                key_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }



    // loading the star classes selections
    unsigned int *star_classes_ids = NULL;
    char **star_classes_names = NULL;
    int star_classes_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_star_classes = "SELECT opt, classes FROM star_classes_selection ORDER BY opt;";
        rc = sqlite3_prepare_v2(db, sql_select_star_classes, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                star_classes_ids = realloc(star_classes_ids, (star_classes_count + 1) * sizeof(int));
                star_classes_names = realloc(star_classes_names, (star_classes_count + 1) * sizeof(char*));
                
                // Store terms system ID and name
                star_classes_ids[star_classes_count] = id;
                
                star_classes_names[star_classes_count] = malloc(strlen(name) + 1);
                strcpy(star_classes_names[star_classes_count], name);
                
                star_classes_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }




    // Load planet orbis values from database
    double planet_orbis[12] = {0.0}; // Sun through Pluto
    db = open_database();
    if (db) {
        const char *sql_select_orbis = "SELECT orbis FROM planets WHERE id BETWEEN 1 AND 11 ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_orbis, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            int index = 0;
            while (sqlite3_step(stmt) == SQLITE_ROW && index < 11) {
                planet_orbis[index] = sqlite3_column_double(stmt, 0);
                index++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }

    // Load parallel aspect orbis from database
    double parallel_orbis = 0.0;
    db = open_database();
    if (db) {
        const char *sql_select_p_orbis = "SELECT parallel_orbis FROM profiles WHERE profile = 'default';";
        rc = sqlite3_prepare_v2(db, sql_select_p_orbis, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                parallel_orbis = sqlite3_column_double(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }

    // Load antissia aspect orbis from database
    double antissia_orbis = 0.0;
    db = open_database();
    if (db) {
        const char *sql_select_p_orbis = "SELECT antissia_orb FROM profiles WHERE profile = 'default';";
        rc = sqlite3_prepare_v2(db, sql_select_p_orbis, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                antissia_orbis = sqlite3_column_double(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }


    // Load paran orbis from database
    double paran_orbis = 0.0;
    db = open_database();
    if (db) {
        const char *sql_select_p_orbis = "SELECT paran_orb FROM profiles WHERE profile = 'default';";
        rc = sqlite3_prepare_v2(db, sql_select_p_orbis, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                paran_orbis = sqlite3_column_double(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }


    // Load languages from database
    char **lang_cods = NULL;
    char **lang_names = NULL;
    int lang_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_lang = "SELECT cod, name FROM languages ORDER BY name;";
        rc = sqlite3_prepare_v2(db, sql_select_lang, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char *cod = (const char*)sqlite3_column_text(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                lang_cods = realloc(lang_cods, (lang_count + 1) * sizeof(char*));
                lang_names = realloc(lang_names, (lang_count + 1) * sizeof(char*));
                
                lang_cods[lang_count] = malloc(strlen(cod) + 1);
                strcpy(lang_cods[lang_count], cod);
                
                lang_names[lang_count] = malloc(strlen(name) + 1);
                strcpy(lang_names[lang_count], name);
                
                lang_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }


    // Load themes from database
    int *themes_ids = NULL;
    char **themes_names = NULL;
    int themes_count = 0;

    db = open_database();
    if (db) {
        const char *sql_select_themes = "SELECT id, theme FROM themes ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_themes, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const char *name = (const char*)sqlite3_column_text(stmt, 1);
                
                // Resize arrays
                themes_ids = realloc(themes_ids, (themes_count + 1) * sizeof(int));
                themes_names = realloc(themes_names, (themes_count + 1) * sizeof(char*));
                
                themes_ids[themes_count] = id;
                
                themes_names[themes_count] = malloc(strlen(name) + 1);
                strcpy(themes_names[themes_count], name);
                
                themes_count++;
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }


    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    werase(win);
    wattron(win, COLOR_PAIR(22));
    wbkgd(win, COLOR_PAIR(22) | FLAGS);
    box(win, 0, 0);
    
    wattron(win, A_BOLD);
    const char *title =  _(" Settings ");

    mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);

    wattroff(win, A_BOLD);

    int col_fechar = getmaxx(win) - 4; // Abre espaço para 3 caracteres: '[', 'X', ']'

    mvwprintw(win, 0, col_fechar, "[");
    mvwprintw(win, 0, col_fechar + 2, "]");

    wattron(win, A_BOLD);
    mvwprintw(win, 0, col_fechar + 1, "✖");
    wattroff(win, A_BOLD);
    
    mvwprintw(win, w_height - 1, 2, _("[↓↑] Select. [← →] Adjust. [Enter] Confirm. [ESC] Cancel."));
    wattroff(win, COLOR_PAIR(2));
    wnoutrefresh(win);


    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    int total_options = 28;

    // option:         0  1  2  3  4  5  6   7   8   9  10  11  12  13  14  15  16  17  18  19  20  21  22  23  24  25  26  27
    int opt_lines[] = {2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22, 23, 25, 26, 27, 28, 30, 31, 32, 33};

    int botao_focado = 0; // 0 = Confirmar, 1 = Cancelar

    while (!options_confirmed) {
        
        werase(win);
        box(win, 0, 0);
    
        wattron(win, A_BOLD);
        const char *title =  _(" Settings ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD); 

        mvwprintw(win, 0, col_fechar, "[");
        mvwprintw(win, 0, col_fechar + 2, "]");
    
        wattron(win, A_BOLD);
        mvwprintw(win, 0, col_fechar + 1, "✖");
        wattroff(win, A_BOLD);


        // Botão CONFIRM
        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
        wattron(win, attr_confirm);
        mvwprintw(win, w_height - 3, w_width - 28, _("[ CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, w_height - 3, w_width - 16, "▖");
        mvwprintw(win, w_height - 2, w_width - 27,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
        wattron(win, attr_cancel);
        mvwprintw(win, w_height - 3, w_width - 14, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, w_height - 3, w_width - 2, "▖");
        mvwprintw(win, w_height - 2, w_width - 13,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));


        mvwprintw(win, w_height - 1, 2, _("[↓↑] Select. [← →] Adjust. [Enter] Confirm. [ESC] Cancel."));
        wattroff(win, COLOR_PAIR(22));     

        // Renderização dos campos com destaque no selecionado
        for (int i = 0; i < total_options; i++) {
            if (i == campo_atual) wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            else wattron(win, COLOR_PAIR(22));
            
            if (i == 0) {
                // Show the char id and the name of the house system
                char house_system_name[128];
                snprintf(house_system_name, 128, "%s", _("Unknown"));
                if (house_system_count > 0) {
                    // Find the name for the current house system
                    for (int j = 0; j < house_system_count; j++) {
                        if (house_systems[j][0] == options.house_system) {
                            snprintf(house_system_name, sizeof(house_system_name), "%c (%s)", 
                                    options.house_system, house_system_names[j]);
                            break;
                        }
                    }
                }
                const char *house_system_text = _("House System");
                mvwprintw(win, 2, 2, " ◀◦▶ %s: %s ", house_system_text, house_system_name);
            }
            else if (i == 1) {
                // Show the name of the triplicity system instead of just the number
                char triplicity_system_name[128];
                snprintf(triplicity_system_name, 128, "%s", _("Unknown"));
                if (triplicity_count > 0) {
                    // Find the name for the current triplicity system
                    for (int j = 0; j < triplicity_count; j++) {
                        if (triplicity_ids[j] == options.triplicity_system) {
                            snprintf(triplicity_system_name, sizeof(triplicity_system_name), "%d (%s)", 
                                    options.triplicity_system, triplicity_names[j]);
                            break;
                        }
                    }
                }
                const char *trip_text = _("Triplicity System");

                mvwprintw(win, 3, 2, " ◀◦▶ %s: %s ", trip_text, triplicity_system_name);
            }
            else if (i == 2) {
                // Show the name of the terms system instead of just the number
                char terms_system_name[128];
                snprintf(terms_system_name, 128, "%s", _("Unknown"));
                if (terms_count > 0) {
                    // Find the name for the current terms system
                    for (int j = 0; j < terms_count; j++) {
                        if (terms_ids[j] == options.terms_system) {
                            snprintf(terms_system_name, sizeof(terms_system_name), "%d (%s)", 
                                    options.terms_system, terms_names[j]);
                            break;
                        }
                    }
                }

                const char *terms_text = _("Terms (bounds) System");
                mvwprintw(win, 4, 2, " ◀◦▶ %s: %s ", terms_text, terms_system_name);
            }
            else if (i == 3) {
                char star_classes_name[128];
                snprintf(star_classes_name, 128, "%s", _("Unknown"));
                if (star_classes_count > 0) {
                    for (int j = 0; j < star_classes_count; j++) {
                        if (star_classes_ids[j] == options.star_classes) {
                            snprintf(star_classes_name, sizeof(star_classes_name), "%d (%s)", 
                                    options.star_classes, star_classes_names[j]);
                            break;
                        }
                    }
                }

                const char *star_classes_text = _("Calculated Stars Classes");
                mvwprintw(win, 5, 2, " ◀◦▶ %s: %s ", star_classes_text, star_classes_name);
            }
            
            
            else if (i == 4) {
                const char *orb1 = _("Sun orb");
                mvwprintw(win, 7, 2, " ◀◦▶ %s: %.1f° ", orb1, planet_orbis[0]);
            }
            else if (i == 5) {
                const char *orb2 = _("Moon orb");
                mvwprintw(win, 8, 2, " ◀◦▶ %s: %.1f° ", orb2, planet_orbis[1]);
            }
            else if (i == 6) {
                const char *orb3 = _("Mercury orb");
                mvwprintw(win, 9, 2, " ◀◦▶ %s: %.1f° ", orb3, planet_orbis[2]);
            }
            else if (i == 7) {
                const char *orb4 = _("Venus orb");
                mvwprintw(win, 10, 2, " ◀◦▶ %s: %.1f° ", orb4, planet_orbis[3]);
            }
            else if (i == 8) {
                const char *orb5 = _("Mars orb");
                mvwprintw(win, 11, 2, " ◀◦▶ %s: %.1f° ", orb5, planet_orbis[4]);
            }
            else if (i == 9) {
                const char *orb6 = _("Jupiter orb");
                mvwprintw(win, 12, 2, " ◀◦▶ %s: %.1f° ", orb6, planet_orbis[5]);
            }
            else if (i == 10) {
                const char *orb7 = _("Saturn orb");
                mvwprintw(win, 13, 2, " ◀◦▶ %s: %.1f° ", orb7, planet_orbis[6]);
            }
            else if (i == 11) {
                const char *orb8 = _("Uranus orb");
                mvwprintw(win, 14, 2, " ◀◦▶ %s: %.1f° ", orb8, planet_orbis[7]);
            }
            else if (i == 12) {
                const char *orb9 = _("Neptune orb");
                mvwprintw(win, 15, 2, " ◀◦▶ %s: %.1f° ", orb9, planet_orbis[8]);
            }
            else if (i == 13) {
                const char *orb10 = _("Pluto orb");
                mvwprintw(win, 16, 2, " ◀◦▶ %s: %.1f° ", orb10, planet_orbis[9]);
            }
            else if (i == 14) {
                const char *orb11 = _("Lunar Nodes orb");
                mvwprintw(win, 17, 2, " ◀◦▶ %s: %.1f° ", orb11, planet_orbis[10]);
            }

            else if (i == 15) {
                const char *orb12 = _("Parallel / Contra-parallel orb");
                mvwprintw(win, 18, 2, " ◀◦▶ %s: %.1f° ", orb12, parallel_orbis);
            }

            else if (i == 16) {
                const char *orb13 = _("Antiscia / Contrantiscia orb");
                mvwprintw(win, 19, 2, " ◀◦▶ %s: %.1f° ", orb13, antissia_orbis);
            }

            else if (i == 17) {
                const char *orb14 = _("Paran orb (time in minutes)");
                mvwprintw(win, 20, 2, " ◀◦▶ %s: %.1f min ", orb14, paran_orbis);
            }

            else if (i == 18) {
                // Show 'yes' or 'no' instead of 0 or 1
                const char *consider_modern_planets_str = options.modern_planets_rulling ? _("yes") : _("no");
                const char *consider_text = _("Consider Modern Planets Rulling by Exaltation?");
                mvwprintw(win, 22, 2, " ◀◦▶ %s %s ", consider_text, consider_modern_planets_str);
            }

            else if (i == 19) {
                // Show 'yes' or 'no' instead of 0 or 1
                const char *show_modern_planets_str = options.show_modern_planets ? _("yes") : _("no");
                const char *use_text = _("Use Modern Planets?");

                mvwprintw(win, 23, 2, " ◀◦▶ %s %s ", use_text, show_modern_planets_str);
            }
            else if (i == 20) {
                // Show the name of the time key instead of just the number
                char time_key_name[128];
                snprintf(time_key_name, 128, "%s", _("Unknown"));
                if (key_count > 0) {
                    for (int j = 0; j < key_count; j++) {
                        if (key_ids[j] == options.time_key) {
                            if (key_types[j] == 1) {
                                snprintf(time_key_name, sizeof(time_key_name), "%d - %s (%8.6f°)", 
                                options.time_key, 
                                get_key_name(options.time_key), //key_names[j], 
                                key_values[j]);
                            } else {
                                snprintf(time_key_name, sizeof(time_key_name), "%d - %s (%s)", 
                                options.time_key, 
                                get_key_name(options.time_key), //key_names[j], 
                                _("Dynamic"));
                            }
                            break;
                          
                        }
                    }
                }

                const char *key_text = _("Time Key (Prim. Directions)");
                mvwprintw(win, 25, 2, " ◀◦▶ %s: %s ", key_text, time_key_name);
            }
            else if (i == 21) {
                // Show 'yes' or 'no' instead of 0 or 1
                const char *ant_prom_str = options.ant_prom ? _("yes") : _("no");

                const char *ant_prom_text = _("Antiscia/Contrantiscia as Promissors in Primary Directions?");
                mvwprintw(win, 26, 2, " ◀◦▶ %s %s ", ant_prom_text, ant_prom_str);
            }
            else if (i == 22) {
                // Show 'yes' or 'no' instead of 0 or 1
                const char *star_prom_str = options.star_prom ? _("yes") : _("no");

                const char *star_prom_text = _("Fixed Stars as Promissors in Primary Directions?");
                mvwprintw(win, 27, 2, " ◀◦▶ %s %s ", star_prom_text, star_prom_str);
            }

            // else if (i == 20) {
            //     char pd_zod_lat_name[128];
            //     snprintf(pd_zod_lat_name, 128, "%s", _("Unknown"));
            //     if (pd_zod_lat_count > 0) {
            //         for (int j = 0; j < pd_zod_lat_count; j++) {
            //             if (pd_zod_lat_ids[j] == (int)options.zod_pd_with_lat) {
            //                 snprintf(pd_zod_lat_name, sizeof(pd_zod_lat_name), "%d (%s)", 
            //                         options.zod_pd_with_lat, pd_zod_lat_names[j]);
            //                 break;
            //             }
            //         }
            //     }
            //     const char *pd_zod_lat_text = _("Zodiacal Prim Dir with Latitude for");

            //     mvwprintw(win, 24, 2, " ◀◦▶ %s: %s ", pd_zod_lat_text, pd_zod_lat_name);
            // }
            else if (i == 23) {
                char pd_arc_calc_name[128];
                snprintf(pd_arc_calc_name, 128, "%s", _("Unknown"));
                if (pd_arc_calc_count > 0) {
                    for (int j = 0; j < pd_arc_calc_count; j++) {
                        if (pd_arc_calc_ids[j] == (int)options.pd_arc_calc) {
                            snprintf(pd_arc_calc_name, sizeof(pd_arc_calc_name), "%d (%s)", 
                                    options.pd_arc_calc, pd_arc_calc_names[j]);
                            break;
                        }
                    }
                }
                const char *pd_arc_calc_text = _("Prim Dir Arc Calculation Method");

                mvwprintw(win, 28, 2, " ◀◦▶ %s: %s ", pd_arc_calc_text, pd_arc_calc_name);
            }
            else if (i == 24) {
                char language_name[128];
                snprintf(language_name, 128, "%s", _("Unknown"));
                if (lang_count > 0) {
                    for (int j = 0; j < lang_count; j++) {
                        if (strcmp(lang_cods[j], options.language) == 0) {
                            snprintf(language_name, sizeof(language_name), "%s (%s)", 
                                    options.language, lang_names[j]);
                            break;
                        }
                    }
                }
                const char *lang_text = _("Interface Language");

                mvwprintw(win, 30, 2, " ◀◦▶ %s: %s ", lang_text, language_name);
            }
            else if (i == 25) {
                // Show 'yes' or 'no' instead of 0 or 1
                const char *dark_mode_str = options.dark_mode ? _("yes") : _("no");

                const char *dark_mode_text = _("Dark Mode");
                mvwprintw(win, 31, 2, " ◀◦▶ %s: %s ", dark_mode_text, dark_mode_str);
            }
            else if (i == 26) {
                const char *gender_str = options.gender == 1 ? _("Male") : (options.gender == 2 ? _("Female") : _("Neuter"));
                const char *gen_text = _("Default Gender");

                mvwprintw(win, 32, 2, " ◀◦▶ %s: %s ", gen_text, gender_str);
            }
            else if (i == 27) {
                // Show the name of the the themes instead of just the number
                char theme_name[128];
                snprintf(theme_name, 128, "%s", _("Unknown"));
                if (themes_count > 0) {
                    for (int j = 0; j < themes_count; j++) {
                        if (themes_ids[j] == options.theme) {
                            snprintf(theme_name, sizeof(theme_name), "%d (%s)", 
                                    options.theme, themes_names[j]);
                            break;
                        }
                    }
                }
                const char *theme_text = _("Chart Wheel Color Theme");

                mvwprintw(win, 33, 2, " ◀◦▶ %s: %s ", theme_text, theme_name);
            }
            
            if (i == campo_atual) wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            else wattroff(win, COLOR_PAIR(22));
        }

        wnoutrefresh(win);

        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_UP:
                campo_atual = (campo_atual - 1 + total_options) % total_options;
                break;
            case KEY_DOWN:
                campo_atual = (campo_atual + 1) % total_options;
                break;
            case KEY_RIGHT:
                
                if (campo_atual == 0) { 
                    // Cycle through house systems
                    if (house_system_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < house_system_count; j++) {
                            if (house_systems[j][0] == options.house_system) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to next system
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % house_system_count;
                            options.house_system = house_systems[next_pos][0];
                        } else {
                            // If not found, start with first
                            options.house_system = house_systems[0][0];
                        }
                    }
                }
                else if (campo_atual == 1) {
                    // Cycle through triplicity systems
                    if (triplicity_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < triplicity_count; j++) {
                            if (triplicity_ids[j] == options.triplicity_system) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to next system
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % triplicity_count;
                            options.triplicity_system = triplicity_ids[next_pos];
                        } else {
                            // If not found, start with first
                            options.triplicity_system = triplicity_ids[0];
                        }
                    }
                }
                else if (campo_atual == 2) {
                    // Cycle through terms systems
                    if (terms_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < terms_count; j++) {
                            if (terms_ids[j] == options.terms_system) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to next system
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % terms_count;
                            options.terms_system = terms_ids[next_pos];
                        } else {
                            // If not found, start with first
                            options.terms_system = terms_ids[0];
                        }
                    }
                }
                else if (campo_atual == 3) {
                    if (star_classes_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < star_classes_count; j++) {
                            if (star_classes_ids[j] == options.star_classes) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to next system
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % star_classes_count;
                            options.star_classes = star_classes_ids[next_pos];
                        } else {
                            // If not found, start with first
                            options.star_classes = star_classes_ids[0];
                        }
                    }
                }
                else if (campo_atual >= 4 && campo_atual <= 14) {
                    // Increment planet orbis value
                    int planet_index = campo_atual - 4;
                    if (planet_orbis[planet_index] < 30.0) {
                        planet_orbis[planet_index] += 0.5;
                    }
                }
                else if (campo_atual == 15) {
                    if (parallel_orbis < 5.0) {
                        parallel_orbis += 0.5;
                    }
                }
                else if (campo_atual == 16) {
                    if (antissia_orbis < 5.0) {
                        antissia_orbis += 0.5;
                    }
                }
                else if (campo_atual == 17) {
                    if (paran_orbis < MAX_ORB_PARAN) {
                        paran_orbis += 0.5;
                    }
                }
                else if (campo_atual == 18) {
                    options.modern_planets_rulling = !options.modern_planets_rulling;
                }
                else if (campo_atual == 19) {
                    options.show_modern_planets = !options.show_modern_planets;
                }
                else if (campo_atual == 20) {
                    if (key_count > 0) {
                        int current_pos = -1;
                        for (int j = 0; j < key_count; j++) {
                            if (key_ids[j] == options.time_key) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to next system
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % key_count;
                            options.time_key = key_ids[next_pos];
                        } else {
                            // If not found, start with first
                            options.time_key = key_ids[0];
                        }
                    }
                }
                else if (campo_atual == 21) {
                    // Toggle antiscia as promissor
                    options.ant_prom = !options.ant_prom;
                }
                else if (campo_atual == 22) {
                    options.star_prom = !options.star_prom;
                }
                // else if (campo_atual == 20) {
                //     if (pd_zod_lat_count > 0) {
                //         // Find current position
                //         int current_pos = -1;
                //         for (int j = 0; j < pd_zod_lat_count; j++) {
                //             if (pd_zod_lat_ids[j] == (int)options.zod_pd_with_lat) {
                //                 current_pos = j;
                //                 break;
                //             }
                //         }
                        
                //         // Move to next system
                //         if (current_pos >= 0) {
                //             int next_pos = (current_pos + 1) % pd_zod_lat_count;
                //             options.zod_pd_with_lat = pd_zod_lat_ids[next_pos];
                //         } else {
                //             // If not found, start with first
                //             options.zod_pd_with_lat = pd_zod_lat_ids[0];
                //         }
                //     }
                // }
                else if (campo_atual == 23) {
                    if (pd_arc_calc_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < pd_arc_calc_count; j++) {
                            if (pd_arc_calc_ids[j] == (int)options.pd_arc_calc) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to next system
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % pd_arc_calc_count;
                            options.pd_arc_calc = (int)pd_arc_calc_ids[next_pos];
                        } else {
                            // If not found, start with first
                            options.pd_arc_calc = (int)pd_arc_calc_ids[0];
                        }
                    }
                }
                else if (campo_atual == 24) {
                    if (lang_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < lang_count; j++) {
                            if (strcmp(lang_cods[j], options.language) == 0) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % lang_count;
                            snprintf(options.language, 10, "%s", lang_cods[next_pos]);
                        } else {
                            snprintf(options.language, 10, "%s", lang_cods[0]);
                        }
                    }
                }
                else if (campo_atual == 25) {
                    // Toggle dark mode
                    options.dark_mode = !options.dark_mode;
                }
                else if (campo_atual == 26) {
                    if (options.gender < 4) options.gender++;
                    if (options.gender == 4) options.gender = 1;            
                }
                else if (campo_atual == 27) {
                    if (themes_count > 0) {
                        int current_pos = -1;
                        for (int j = 0; j < themes_count; j++) {
                            if (themes_ids[j] == options.theme) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        if (current_pos >= 0) {
                            int next_pos = (current_pos + 1) % themes_count;
                            options.theme = themes_ids[next_pos];
                        } else {
                            options.theme = themes_ids[0];
                        }
                    }            
                }
                break;

            case KEY_LEFT:
               
                if (campo_atual == 0) { 
                    // Cycle backwards through house systems
                    if (house_system_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < house_system_count; j++) {
                            if (house_systems[j][0] == options.house_system) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to previous system
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + house_system_count) % house_system_count;
                            options.house_system = house_systems[prev_pos][0];
                        } else {
                            // If not found, start with first
                            options.house_system = house_systems[0][0];
                        }
                    }
                }
                else if (campo_atual == 1) {
                    // Cycle backwards through triplicity systems
                    if (triplicity_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < triplicity_count; j++) {
                            if (triplicity_ids[j] == options.triplicity_system) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to previous system
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + triplicity_count) % triplicity_count;
                            options.triplicity_system = triplicity_ids[prev_pos];
                        } else {
                            // If not found, start with first
                            options.triplicity_system = triplicity_ids[0];
                        }
                    }
                }
                else if (campo_atual == 2) {
                    // Cycle backwards through terms systems
                    if (terms_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < terms_count; j++) {
                            if (terms_ids[j] == options.terms_system) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to previous system
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + terms_count) % terms_count;
                            options.terms_system = terms_ids[prev_pos];
                        } else {
                            // If not found, start with first
                            options.terms_system = terms_ids[0];
                        }
                    }
                }
                else if (campo_atual == 3) {
                    if (star_classes_count > 0) {
                        int current_pos = -1;
                        for (int j = 0; j < star_classes_count; j++) {
                            if (star_classes_ids[j] == options.star_classes) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + star_classes_count) % star_classes_count;
                            options.star_classes = star_classes_ids[prev_pos];
                        } else {
                            options.star_classes = star_classes_ids[0];
                        }
                    }
                }
                else if (campo_atual >= 4 && campo_atual <= 14) {
                    // Decrement planet orbis value
                    int planet_index = campo_atual - 4;
                    if (planet_orbis[planet_index] > 2.0) {
                        planet_orbis[planet_index] -= 0.5;
                    }
                }
                else if (campo_atual == 15) {
                    if (parallel_orbis > 1.0) {
                        parallel_orbis -= 0.5;
                    }
                }
                else if (campo_atual == 16) {
                    if (antissia_orbis > 1.0) {
                        antissia_orbis -= 0.5;
                    }
                }
                else if (campo_atual == 17) {
                    if (paran_orbis > ORB_PARAN_EXACT) {
                        paran_orbis -= 0.5;
                    }
                }
                else if (campo_atual == 18) {
                    options.modern_planets_rulling = !options.modern_planets_rulling;
                }
                else if (campo_atual == 19) {
                    options.show_modern_planets = !options.show_modern_planets;
                }
                else if (campo_atual == 20) {
                    if (key_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < key_count; j++) {
                            if (key_ids[j] == options.time_key) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to previous system
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + key_count) % key_count;
                            options.time_key = key_ids[prev_pos];
                        } else {
                            // If not found, start with first
                            options.time_key = key_ids[0];
                        }
                    }

                }
                else  if (campo_atual == 21) {
                    // Toggle antiscia / c.antiscia as promissor
                    options.ant_prom = !options.ant_prom;
                }
                else  if (campo_atual == 22) {
                    options.star_prom = !options.star_prom;
                }
                // else if (campo_atual == 20) {
                //     // Cycle backwards through triplicity systems
                //     if (pd_zod_lat_count > 0) {
                //         // Find current position
                //         int current_pos = -1;
                //         for (int j = 0; j < pd_zod_lat_count; j++) {
                //             if (pd_zod_lat_ids[j] == (int)options.zod_pd_with_lat) {
                //                 current_pos = j;
                //                 break;
                //             }
                //         }
                        
                //         // Move to previous system
                //         if (current_pos >= 0) {
                //             int prev_pos = (current_pos - 1 + pd_zod_lat_count) % pd_zod_lat_count;
                //             options.zod_pd_with_lat = pd_zod_lat_ids[prev_pos];
                //         } else {
                //             // If not found, start with first
                //             options.zod_pd_with_lat = pd_zod_lat_ids[0];
                //         }
                //     }
                // }
                else if (campo_atual == 23) {
                    if (pd_arc_calc_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < pd_arc_calc_count; j++) {
                            if (pd_arc_calc_ids[j] == (int)options.pd_arc_calc) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to previous system
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + pd_arc_calc_count) % pd_arc_calc_count;
                            options.pd_arc_calc = pd_arc_calc_ids[prev_pos];
                        } else {
                            // If not found, start with first
                            options.pd_arc_calc = pd_arc_calc_ids[0];
                        }
                    }
                }
                else if (campo_atual == 24) {
                    if (lang_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < lang_count; j++) {
                            if (strcmp(lang_cods[j], options.language) == 0) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        // Move to previous system
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + lang_count) % lang_count;
                            snprintf(options.language, 10, "%s", lang_cods[prev_pos]);
                        } else {
                            snprintf(options.language, 10, "%s", lang_cods[0]);
                        }
                    }
                }
                else  if (campo_atual == 25) {
                    // Toggle dark mode
                    options.dark_mode = !options.dark_mode;
                }
                else if (campo_atual == 26) {
                    if (options.gender > 0) options.gender--;
                    if (options.gender == 0) options.gender = 3;
                }
                else if (campo_atual == 27) {
                    if (themes_count > 0) {
                        // Find current position
                        int current_pos = -1;
                        for (int j = 0; j < themes_count; j++) {
                            if (themes_ids[j] == options.theme) {
                                current_pos = j;
                                break;
                            }
                        }
                        
                        if (current_pos >= 0) {
                            int prev_pos = (current_pos - 1 + themes_count) % themes_count;
                            options.theme = themes_ids[prev_pos];
                        } else {
                            // If not found, start with first
                            options.theme = themes_ids[0];
                        }
                    }
                }
                break;
            case 10: // Enter
                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23)); 
                mvwprintw(win, w_height - 3, w_width - 28, "             ");
                wattron(win, attr_confirm);
                mvwprintw(win, w_height - 2, w_width - 27, _("[ CONFIRM  ]"));
                wattroff(win, attr_confirm);
            
                wnoutrefresh(win);
                doupdate();
                napms(125); 
            
                wattron(win, attr_confirm);
                mvwprintw(win, w_height - 3, w_width - 28, _("[ CONFIRM  ]"));
                wattroff(win, attr_confirm);
            
                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, w_height - 3, w_width - 16, "▖");
                mvwprintw(win, w_height - 2, w_width - 27,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));
            
                wnoutrefresh(win);
                doupdate();
                napms(125); 
            
                // CHAMA A FUNÇÃO ENCAPSULADA: Salva na RAM e no Disco de uma vez só!
                if (!save_orbis_settings(planet_orbis, parallel_orbis, antissia_orbis, paran_orbis)) {
                    // Opcional: mostrar um alerta se falhar o salvamento
                }
            
                options_confirmed = 1;
                ed.options = options;
                ed.changed = 1;
                break;
            
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = w_height - 3;
                    int col_inicio_botao_ok = w_width - 28;
                    int col_fim_botao_ok = col_inicio_botao_ok + 12;
                    
                    int col_inicio_botao_cancel = w_width - 14;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                    int col_prev = 3;
                    int col_next = 5;


                    int win_beg_x = getbegx(win);
                    int win_beg_y = getbegy(win);
                    int win_max_x = getmaxx(win);
                    int win_max_y = getmaxy(win);

                    // Verifica se o clique ocorreu dentro dos limites da janela de opções (win)
                    if (event.y >= win_beg_y && event.y < win_beg_y + win_max_y &&
                        event.x >= win_beg_x && event.x < win_beg_x + win_max_x) {
                        
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            int linha_relativa_janela = event.y - win_beg_y;
                            int col_clique_janela = event.x - win_beg_x;

                            int opt = -1;
                            for (int i = 0; i < total_options; i++) {
                                if (linha_relativa_janela == opt_lines[i]) {
                                    opt = i;
                                    break;
                                }
                            }

                            if (opt >= 0 && opt < total_options) {
                                campo_atual = opt;

                                if (col_clique_janela == col_prev) {

                                    if (campo_atual == 0) { 
                                        // Cycle backwards through house systems
                                        if (house_system_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < house_system_count; j++) {
                                                if (house_systems[j][0] == options.house_system) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to previous system
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + house_system_count) % house_system_count;
                                                options.house_system = house_systems[prev_pos][0];
                                            } else {
                                                // If not found, start with first
                                                options.house_system = house_systems[0][0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 1) {
                                        // Cycle backwards through triplicity systems
                                        if (triplicity_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < triplicity_count; j++) {
                                                if (triplicity_ids[j] == options.triplicity_system) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to previous system
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + triplicity_count) % triplicity_count;
                                                options.triplicity_system = triplicity_ids[prev_pos];
                                            } else {
                                                // If not found, start with first
                                                options.triplicity_system = triplicity_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 2) {
                                        // Cycle backwards through terms systems
                                        if (terms_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < terms_count; j++) {
                                                if (terms_ids[j] == options.terms_system) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to previous system
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + terms_count) % terms_count;
                                                options.terms_system = terms_ids[prev_pos];
                                            } else {
                                                // If not found, start with first
                                                options.terms_system = terms_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 3) {
                                        if (star_classes_count > 0) {
                                            int current_pos = -1;
                                            for (int j = 0; j < star_classes_count; j++) {
                                                if (star_classes_ids[j] == options.star_classes) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + star_classes_count) % star_classes_count;
                                                options.star_classes = star_classes_ids[prev_pos];
                                            } else {
                                                options.star_classes = star_classes_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual >= 4 && campo_atual <= 14) {
                                        // Decrement planet orbis value
                                        int planet_index = campo_atual - 4;
                                        if (planet_orbis[planet_index] > 2.0) {
                                            planet_orbis[planet_index] -= 0.5;
                                        }
                                    }
                                    else if (campo_atual == 15) {
                                        if (parallel_orbis > 1.0) {
                                            parallel_orbis -= 0.5;
                                        }
                                    }
                                    else if (campo_atual == 16) {
                                        if (antissia_orbis > 1.0) {
                                            antissia_orbis -= 0.5;
                                        }
                                    }
                                    else if (campo_atual == 17) {
                                        if (paran_orbis > ORB_PARAN_EXACT) {
                                            paran_orbis -= 0.5;
                                        }
                                    }
                                    else if (campo_atual == 18) {
                                        options.modern_planets_rulling = !options.modern_planets_rulling;
                                    }
                                    else if (campo_atual == 19) {
                                        options.show_modern_planets = !options.show_modern_planets;
                                    }
                                    else if (campo_atual == 20) {
                                        if (key_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < key_count; j++) {
                                                if (key_ids[j] == options.time_key) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to previous system
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + key_count) % key_count;
                                                options.time_key = key_ids[prev_pos];
                                            } else {
                                                // If not found, start with first
                                                options.time_key = key_ids[0];
                                            }
                                        }
                    
                                    }
                                    else  if (campo_atual == 21) {
                                        // Toggle antiscia / c.antiscia as promissor
                                        options.ant_prom = !options.ant_prom;
                                    }
                                    else  if (campo_atual == 22) {
                                        options.star_prom = !options.star_prom;
                                    }
                                    // else if (campo_atual == 20) {
                                    //     // Cycle backwards through triplicity systems
                                    //     if (pd_zod_lat_count > 0) {
                                    //         // Find current position
                                    //         int current_pos = -1;
                                    //         for (int j = 0; j < pd_zod_lat_count; j++) {
                                    //             if (pd_zod_lat_ids[j] == (int)options.zod_pd_with_lat) {
                                    //                 current_pos = j;
                                    //                 break;
                                    //             }
                                    //         }
                                            
                                    //         // Move to previous system
                                    //         if (current_pos >= 0) {
                                    //             int prev_pos = (current_pos - 1 + pd_zod_lat_count) % pd_zod_lat_count;
                                    //             options.zod_pd_with_lat = pd_zod_lat_ids[prev_pos];
                                    //         } else {
                                    //             // If not found, start with first
                                    //             options.zod_pd_with_lat = pd_zod_lat_ids[0];
                                    //         }
                                    //     }
                                    // }
                                    else if (campo_atual == 23) {
                                        if (pd_arc_calc_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < pd_arc_calc_count; j++) {
                                                if (pd_arc_calc_ids[j] == (int)options.pd_arc_calc) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to previous system
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + pd_arc_calc_count) % pd_arc_calc_count;
                                                options.pd_arc_calc = pd_arc_calc_ids[prev_pos];
                                            } else {
                                                // If not found, start with first
                                                options.pd_arc_calc = pd_arc_calc_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 24) {
                                        if (lang_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < lang_count; j++) {
                                                if (strcmp(lang_cods[j], options.language) == 0) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to previous system
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + lang_count) % lang_count;
                                                snprintf(options.language, 10, "%s", lang_cods[prev_pos]);
                                            } else {
                                                snprintf(options.language, 10, "%s", lang_cods[0]);
                                            }
                                        }
                                    }
                                    else  if (campo_atual == 25) {
                                        // Toggle dark mode
                                        options.dark_mode = !options.dark_mode;
                                    }
                                    else if (campo_atual == 26) {
                                        if (options.gender > 0) options.gender--;
                                        if (options.gender == 0) options.gender = 3;
                                    }
                                    else if (campo_atual == 27) {
                                        if (themes_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < themes_count; j++) {
                                                if (themes_ids[j] == options.theme) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            if (current_pos >= 0) {
                                                int prev_pos = (current_pos - 1 + themes_count) % themes_count;
                                                options.theme = themes_ids[prev_pos];
                                            } else {
                                                // If not found, start with first
                                                options.theme = themes_ids[0];
                                            }
                                        }
                                    }

                                } else if (col_clique_janela == col_next) {

                                    if (campo_atual == 0) { 
                                        // Cycle through house systems
                                        if (house_system_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < house_system_count; j++) {
                                                if (house_systems[j][0] == options.house_system) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to next system
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % house_system_count;
                                                options.house_system = house_systems[next_pos][0];
                                            } else {
                                                // If not found, start with first
                                                options.house_system = house_systems[0][0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 1) {
                                        // Cycle through triplicity systems
                                        if (triplicity_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < triplicity_count; j++) {
                                                if (triplicity_ids[j] == options.triplicity_system) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to next system
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % triplicity_count;
                                                options.triplicity_system = triplicity_ids[next_pos];
                                            } else {
                                                // If not found, start with first
                                                options.triplicity_system = triplicity_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 2) {
                                        // Cycle through terms systems
                                        if (terms_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < terms_count; j++) {
                                                if (terms_ids[j] == options.terms_system) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to next system
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % terms_count;
                                                options.terms_system = terms_ids[next_pos];
                                            } else {
                                                // If not found, start with first
                                                options.terms_system = terms_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 3) {
                                        if (star_classes_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < star_classes_count; j++) {
                                                if (star_classes_ids[j] == options.star_classes) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to next system
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % star_classes_count;
                                                options.star_classes = star_classes_ids[next_pos];
                                            } else {
                                                // If not found, start with first
                                                options.star_classes = star_classes_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual >= 4 && campo_atual <= 14) {
                                        // Increment planet orbis value
                                        int planet_index = campo_atual - 4;
                                        if (planet_orbis[planet_index] < 30.0) {
                                            planet_orbis[planet_index] += 0.5;
                                        }
                                    }
                                    else if (campo_atual == 15) {
                                        if (parallel_orbis < 5.0) {
                                            parallel_orbis += 0.5;
                                        }
                                    }
                                    else if (campo_atual == 16) {
                                        if (antissia_orbis < 5.0) {
                                            antissia_orbis += 0.5;
                                        }
                                    }
                                    else if (campo_atual == 17) {
                                        if (paran_orbis < MAX_ORB_PARAN) {
                                            paran_orbis += 0.5;
                                        }
                                    }
                                    else if (campo_atual == 18) {
                                        options.modern_planets_rulling = !options.modern_planets_rulling;
                                    }
                                    else if (campo_atual == 19) {
                                        options.show_modern_planets = !options.show_modern_planets;
                                    }
                                    else if (campo_atual == 20) {
                                        if (key_count > 0) {
                                            int current_pos = -1;
                                            for (int j = 0; j < key_count; j++) {
                                                if (key_ids[j] == options.time_key) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to next system
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % key_count;
                                                options.time_key = key_ids[next_pos];
                                            } else {
                                                // If not found, start with first
                                                options.time_key = key_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 21) {
                                        // Toggle antiscia as promissor
                                        options.ant_prom = !options.ant_prom;
                                    }
                                    else if (campo_atual == 22) {
                                        options.star_prom = !options.star_prom;
                                    }
                                    // else if (campo_atual == 20) {
                                    //     if (pd_zod_lat_count > 0) {
                                    //         // Find current position
                                    //         int current_pos = -1;
                                    //         for (int j = 0; j < pd_zod_lat_count; j++) {
                                    //             if (pd_zod_lat_ids[j] == (int)options.zod_pd_with_lat) {
                                    //                 current_pos = j;
                                    //                 break;
                                    //             }
                                    //         }
                                            
                                    //         // Move to next system
                                    //         if (current_pos >= 0) {
                                    //             int next_pos = (current_pos + 1) % pd_zod_lat_count;
                                    //             options.zod_pd_with_lat = pd_zod_lat_ids[next_pos];
                                    //         } else {
                                    //             // If not found, start with first
                                    //             options.zod_pd_with_lat = pd_zod_lat_ids[0];
                                    //         }
                                    //     }
                                    // }
                                    else if (campo_atual == 23) {
                                        if (pd_arc_calc_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < pd_arc_calc_count; j++) {
                                                if (pd_arc_calc_ids[j] == (int)options.pd_arc_calc) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            // Move to next system
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % pd_arc_calc_count;
                                                options.pd_arc_calc = (int)pd_arc_calc_ids[next_pos];
                                            } else {
                                                // If not found, start with first
                                                options.pd_arc_calc = (int)pd_arc_calc_ids[0];
                                            }
                                        }
                                    }
                                    else if (campo_atual == 24) {
                                        if (lang_count > 0) {
                                            // Find current position
                                            int current_pos = -1;
                                            for (int j = 0; j < lang_count; j++) {
                                                if (strcmp(lang_cods[j], options.language) == 0) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % lang_count;
                                                snprintf(options.language, 10, "%s", lang_cods[next_pos]);
                                            } else {
                                                snprintf(options.language, 10, "%s", lang_cods[0]);
                                            }
                                        }
                                    }
                                    else if (campo_atual == 25) {
                                        // Toggle dark mode
                                        options.dark_mode = !options.dark_mode;
                                    }
                                    else if (campo_atual == 26) {
                                        if (options.gender < 4) options.gender++;
                                        if (options.gender == 4) options.gender = 1;            
                                    }
                                    else if (campo_atual == 27) {
                                        if (themes_count > 0) {
                                            int current_pos = -1;
                                            for (int j = 0; j < themes_count; j++) {
                                                if (themes_ids[j] == options.theme) {
                                                    current_pos = j;
                                                    break;
                                                }
                                            }
                                            
                                            if (current_pos >= 0) {
                                                int next_pos = (current_pos + 1) % themes_count;
                                                options.theme = themes_ids[next_pos];
                                            } else {
                                                options.theme = themes_ids[0];
                                            }
                                        }            
                                    }

                                }

                                break;
                            }
                        }
                    }


                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            // Cleanup allocated memory
                            if (house_systems) {
                                for (int i = 0; i < house_system_count; i++) {
                                    free(house_systems[i]);
                                }
                                free(house_systems);
                            }
                            if (house_system_names) {
                                for (int i = 0; i < house_system_count; i++) {
                                    free(house_system_names[i]);
                                }
                                free(house_system_names);
                            }
                            if (triplicity_ids) {
                                free(triplicity_ids);
                            }
                            if (triplicity_names) {
                                for (int i = 0; i < triplicity_count; i++) {
                                    free(triplicity_names[i]);
                                }
                                free(triplicity_names);
                            }
                            if (terms_ids) {
                                free(terms_ids);
                            }
                            if (terms_names) {
                                for (int i = 0; i < terms_count; i++) {
                                    free(terms_names[i]);
                                }
                                free(terms_names);
                            }
                            if (star_classes_ids) {
                                free(star_classes_ids);
                            }
                            if (star_classes_names) {
                                for (int i = 0; i < star_classes_count; i++) {
                                    free(star_classes_names[i]);
                                }
                                free(star_classes_names);
                            }
                            if (lang_names) {
                                for (int i = 0; i < lang_count; i++) {
                                    free(lang_names[i]);
                                }
                                free(lang_names);
                            }
                            if (lang_cods) {
                                for (int i = 0; i < lang_count; i++) {
                                    free(lang_cods[i]);
                                }
                                free(lang_cods);
                            }
                            if (key_ids) {
                                free(key_ids);
                            }
                            if (key_types) {
                                free(key_types);
                            }
                            if (key_values) {
                                free(key_values);
                            }
                            if (key_names) {
                                for (int i = 0; i < key_count; i++) {
                                    free(key_names[i]);
                                }
                                free(key_names);
                            }                            
                            if (pd_zod_lat_ids) {
                                free(pd_zod_lat_ids);
                            }
                            if (pd_zod_lat_names) {
                                for (int i = 0; i < pd_zod_lat_count; i++) {
                                    free(pd_zod_lat_names[i]);
                                }
                                free(pd_zod_lat_names);
                            }                            
                            if (pd_arc_calc_ids) {
                                free(pd_arc_calc_ids);
                            }
                            if (pd_arc_calc_names) {
                                for (int i = 0; i < pd_arc_calc_count; i++) {
                                    free(pd_arc_calc_names[i]);
                                }
                                free(pd_arc_calc_names);
                            }
                            if (themes_ids) {
                                free(themes_ids);
                            }
                            if (themes_names) {
                                for (int i = 0; i < themes_count; i++) {
                                    free(themes_names[i]);
                                }
                                free(themes_names);
                            }
                            delwin(win);
                            ed.changed = 0;
                            return ed;
                        }
                    }
                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    else if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23)); 
                                mvwprintw(win, w_height - 3, w_width - 28, "             ");
                                wattron(win, attr_confirm);
                                mvwprintw(win, w_height - 2, w_width - 27, _("[ CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                            
                                wnoutrefresh(win);
                                doupdate();
                                napms(125); 
                            
                                wattron(win, attr_confirm);
                                mvwprintw(win, w_height - 3, w_width - 28, _("[ CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                            
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, w_height - 3, w_width - 16, "▖");
                                mvwprintw(win, w_height - 2, w_width - 27,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));
                            
                                wnoutrefresh(win);
                                doupdate();
                                napms(125); 
                            
                                // CHAMA A FUNÇÃO ENCAPSULADA: Salva na RAM e no Disco de uma vez só!
                                if (!save_orbis_settings(planet_orbis, parallel_orbis, antissia_orbis, paran_orbis)) {
                                    // Opcional: mostrar um alerta se falhar o salvamento
                                }
                            
                                options_confirmed = 1;
                                ed.options = options;
                                ed.changed = 1;
                                break;
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) {                        
                            botao_focado = 1;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {

                                // Botão CANCEL
                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23)); 
                                mvwprintw(win, w_height - 3, w_width - 14, "             ");
                                wattron(win, attr_cancel);                                
                                mvwprintw(win, w_height - 2, w_width - 13, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
    
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                                wattron(win, attr_cancel);
                                mvwprintw(win, w_height - 3, w_width - 14, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, w_height - 3, w_width - 2, "▖");
                                mvwprintw(win, w_height - 2, w_width - 13,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
    
                                napms(125);

                                // Cleanup allocated memory
                                if (house_systems) {
                                    for (int i = 0; i < house_system_count; i++) {
                                        free(house_systems[i]);
                                    }
                                    free(house_systems);
                                }
                                if (house_system_names) {
                                    for (int i = 0; i < house_system_count; i++) {
                                        free(house_system_names[i]);
                                    }
                                    free(house_system_names);
                                }
                                if (triplicity_ids) {
                                    free(triplicity_ids);
                                }
                                if (triplicity_names) {
                                    for (int i = 0; i < triplicity_count; i++) {
                                        free(triplicity_names[i]);
                                    }
                                    free(triplicity_names);
                                }
                                if (terms_ids) {
                                    free(terms_ids);
                                }
                                if (terms_names) {
                                    for (int i = 0; i < terms_count; i++) {
                                        free(terms_names[i]);
                                    }
                                    free(terms_names);
                                }
                                if (star_classes_ids) {
                                    free(star_classes_ids);
                                }
                                if (star_classes_names) {
                                    for (int i = 0; i < star_classes_count; i++) {
                                        free(star_classes_names[i]);
                                    }
                                    free(star_classes_names);
                                }
                                if (lang_names) {
                                    for (int i = 0; i < lang_count; i++) {
                                        free(lang_names[i]);
                                    }
                                    free(lang_names);
                                }
                                if (lang_cods) {
                                    for (int i = 0; i < lang_count; i++) {
                                        free(lang_cods[i]);
                                    }
                                    free(lang_cods);
                                }
                                if (key_ids) {
                                    free(key_ids);
                                }
                                if (key_types) {
                                    free(key_types);
                                }
                                if (key_values) {
                                    free(key_values);
                                }
                                if (key_names) {
                                    for (int i = 0; i < key_count; i++) {
                                        free(key_names[i]);
                                    }
                                    free(key_names);
                                }
                                if (pd_zod_lat_names) {
                                    for (int i = 0; i < pd_zod_lat_count; i++) {
                                        free(pd_zod_lat_names[i]);
                                    }
                                    free(pd_zod_lat_names);
                                }                            
                                if (pd_arc_calc_ids) {
                                    free(pd_arc_calc_ids);
                                }
                                if (pd_arc_calc_names) {
                                    for (int i = 0; i < pd_arc_calc_count; i++) {
                                        free(pd_arc_calc_names[i]);
                                    }
                                    free(pd_arc_calc_names);
                                }
                                if (themes_ids) {
                                    free(themes_ids);
                                }
                                if (themes_names) {
                                    for (int i = 0; i < themes_count; i++) {
                                        free(themes_names[i]);
                                    }
                                    free(themes_names);
                                }
                                delwin(win);
                                ed.changed = 0;
                                return ed;                            
                            }                    
                        }                    
                    }
                    break;
            
                }
            }
            break;
            case 27: { // ESC

                // Botão CANCEL
                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23)); 
                mvwprintw(win, w_height - 3, w_width - 14, "             ");
                wattron(win, attr_cancel);                                
                mvwprintw(win, w_height - 2, w_width - 13, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();

                napms(125);


                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(36) | A_REVERSE | A_BOLD) : (COLOR_PAIR(23));
                wattron(win, attr_cancel);
                mvwprintw(win, w_height - 3, w_width - 14, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, w_height - 3, w_width - 2, "▖");
                mvwprintw(win, w_height - 2, w_width - 13,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();

                napms(125);

                // Cleanup allocated memory
                if (house_systems) {
                    for (int i = 0; i < house_system_count; i++) {
                        free(house_systems[i]);
                    }
                    free(house_systems);
                }
                if (house_system_names) {
                    for (int i = 0; i < house_system_count; i++) {
                        free(house_system_names[i]);
                    }
                    free(house_system_names);
                }
                if (triplicity_ids) {
                    free(triplicity_ids);
                }
                if (triplicity_names) {
                    for (int i = 0; i < triplicity_count; i++) {
                        free(triplicity_names[i]);
                    }
                    free(triplicity_names);
                }
                if (terms_ids) {
                    free(terms_ids);
                }
                if (terms_names) {
                    for (int i = 0; i < terms_count; i++) {
                        free(terms_names[i]);
                    }
                    free(terms_names);
                }
                if (star_classes_ids) {
                    free(star_classes_ids);
                }
                if (star_classes_names) {
                    for (int i = 0; i < star_classes_count; i++) {
                        free(star_classes_names[i]);
                    }
                    free(star_classes_names);
                }
                if (lang_names) {
                    for (int i = 0; i < lang_count; i++) {
                        free(lang_names[i]);
                    }
                    free(lang_names);
                }
                if (lang_cods) {
                    for (int i = 0; i < lang_count; i++) {
                        free(lang_cods[i]);
                    }
                    free(lang_cods);
                }
                if (key_ids) {
                    free(key_ids);
                }
                if (key_types) {
                    free(key_types);
                }
                if (key_values) {
                    free(key_values);
                }
                if (key_names) {
                    for (int i = 0; i < key_count; i++) {
                        free(key_names[i]);
                    }
                    free(key_names);
                }
                if (pd_zod_lat_names) {
                    for (int i = 0; i < pd_zod_lat_count; i++) {
                        free(pd_zod_lat_names[i]);
                    }
                    free(pd_zod_lat_names);
                }                            
                if (pd_arc_calc_ids) {
                    free(pd_arc_calc_ids);
                }
                if (pd_arc_calc_names) {
                    for (int i = 0; i < pd_arc_calc_count; i++) {
                        free(pd_arc_calc_names[i]);
                    }
                    free(pd_arc_calc_names);
                }
                if (themes_ids) {
                    free(themes_ids);
                }
                if (themes_names) {
                    for (int i = 0; i < themes_count; i++) {
                        free(themes_names[i]);
                    }
                    free(themes_names);
                }
                delwin(win);
                ed.changed = 0;
                return ed;
            }
        }
    }

    // Cleanup allocated memory
    if (house_systems) {
        for (int i = 0; i < house_system_count; i++) {
            free(house_systems[i]);
        }
        free(house_systems);
    }
    if (house_system_names) {
        for (int i = 0; i < house_system_count; i++) {
            free(house_system_names[i]);
        }
        free(house_system_names);
    }
    if (triplicity_ids) {
        free(triplicity_ids);
    }
    if (triplicity_names) {
        for (int i = 0; i < triplicity_count; i++) {
            free(triplicity_names[i]);
        }
        free(triplicity_names);
    }
    if (terms_ids) {
        free(terms_ids);
    }
    if (terms_names) {
        for (int i = 0; i < terms_count; i++) {
            free(terms_names[i]);
        }
        free(terms_names);
    }
    if (star_classes_ids) {
        free(star_classes_ids);
    }
    if (star_classes_names) {
        for (int i = 0; i < star_classes_count; i++) {
            free(star_classes_names[i]);
        }
        free(star_classes_names);
    }
    if (lang_names) {
        for (int i = 0; i < lang_count; i++) {
            free(lang_names[i]);
        }
        free(lang_names);
    }
    if (lang_cods) {
        for (int i = 0; i < lang_count; i++) {
            free(lang_cods[i]);
        }
        free(lang_cods);
    }
    if (key_ids) {
        free(key_ids);
    }
    if (key_types) {
        free(key_types);
    }
    if (key_values) {
        free(key_values);
    }
    if (key_names) {
        for (int i = 0; i < key_count; i++) {
            free(key_names[i]);
        }
        free(key_names);
    }
    if (pd_zod_lat_names) {
        for (int i = 0; i < pd_zod_lat_count; i++) {
            free(pd_zod_lat_names[i]);
        }
        free(pd_zod_lat_names);
    }                            
    if (pd_arc_calc_ids) {
        free(pd_arc_calc_ids);
    }
    if (pd_arc_calc_names) {
        for (int i = 0; i < pd_arc_calc_count; i++) {
            free(pd_arc_calc_names[i]);
        }
        free(pd_arc_calc_names);
    }
    if (themes_ids) {
        free(themes_ids);
    }
    if (themes_names) {
        for (int i = 0; i < themes_count; i++) {
            free(themes_names[i]);
        }
        free(themes_names);
    }
    
    delwin(win);
    return ed;
}



double selecionar_idade_visual_fracionada(double idade_inicial) {
    double idade = idade_inicial;
    int confirmado = 0;
    int key;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 45, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    werase(shadow);
    wattron(shadow, COLOR_PAIR(24)); 
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    keypad(win, TRUE);
    nodelay(win, FALSE);

    //curs_set(0); // Oculta o cursor piscante
    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {

        werase(win);
        wattron(win, COLOR_PAIR(22));
        box(win, 0, 0);
        
    
        wbkgd(win, COLOR_PAIR(22) | FLAGS);

        wattron(win, A_BOLD);

        const char *title = _(" Target Age Selection ");

        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 5, 9, _("  CONFIRM  "));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 5, 20, "▖");
        mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 5, 28, _("  CANCEL  "));
        wattroff(win, attr_cancel);
    
        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 5, 38, "▖");
        mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        mvwprintw(win, 7, 3, _("Use [↑/↓] [PgUp/PgDn] to adjust."));
        mvwprintw(win, 8, 3, _("[Enter] confirm | [ESC] cancel."));
        wattroff(win, COLOR_PAIR(22));

        /* Renderiza o campo de idade destacado com uma casa decimal (%.1f) */
        wattron(win, COLOR_PAIR(8) | A_BOLD | A_REVERSE);

        const char *age_text = _("Age");
        const char *years_text = _("years");
        mvwprintw(win, 2, 12, "  %s: %8.4f %s  ", age_text, idade, years_text);
        wattroff(win, COLOR_PAIR(8) | A_BOLD | A_REVERSE);

        wnoutrefresh(win);
        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
            case KEY_RIGHT:
                // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                botao_focado = 1 - botao_focado;
                break;
            case KEY_UP:
                /* Incrementa em frações de 0.1 (uma casa decimal por clique) */
                if (idade < MAX_AGE - 0.1) {
                    idade += 0.1;
                } else {
                    idade = MAX_AGE;
                }
                break;
            case KEY_DOWN:
                /* Decrementa em frações de 0.1 */
                if (idade > 0.1) {
                    idade -= 0.1;
                }
                else {
                    idade = 0.0;
                }
                break;
            case KEY_PPAGE:
                /* Incrementa em 1 */
                if (idade < MAX_AGE - 1.0) {
                    idade += 1.0;
                }
                else {
                    idade = MAX_AGE;
                }
                break;
            case KEY_NPAGE:
                /* Decrementa em 1 */
                if (idade > 1.0) {
                    idade -= 1.0;
                }
                else {
                    idade = 0.0;
                }
                break;
            case 10: /* ENTER */
                if (botao_focado == 0) {
                    mvwprintw(win, 5, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 10, _("  CONFIRM  "));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 5, 9, _("  CONFIRM  "));
                    wattroff(win, attr_confirm);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 20, "▖");
                    mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    confirmado = 1;
                } else {
                    mvwprintw(win, 5, 28, "            ");

                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 29, _("  CANCEL  "));
                    wattroff(win, attr_cancel);
    
                    wnoutrefresh(win);  
                    doupdate();
    
                    napms(125);
    
                    // Botão CANCEL
                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 5, 28, _("  CANCEL  "));
                    wattroff(win, attr_cancel);
                
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 38, "▖");
                    mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));
    
                    wnoutrefresh(win);  
                    doupdate();
    
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    return -1.0;
                }
                break;
            case 27: /* ESC */
                mvwprintw(win, 5, 28, "            ");

                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 29, _("  CANCEL  "));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);  
                doupdate();

                napms(125);

                // Botão CANCEL
                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 5, 28, _("  CANCEL  "));
                wattroff(win, attr_cancel);
            
                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 5, 38, "▖");
                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);  
                doupdate();

                napms(125);

                delwin(win);
                delwin(shadow);
                return -1.0; /* Retorna flag de cancelado em double */
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 5;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 12;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 5, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 10, _("  CONFIRM  "));
                                wattroff(win, attr_confirm);
    
                                wnoutrefresh(win);
                                doupdate();
                                napms(125);
    
                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 5, 9, _("  CONFIRM  "));
                                wattroff(win, attr_confirm);
    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 20, "▖");
                                mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                                wattroff(win, COLOR_PAIR(57));
    
                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                confirmado = 1;
                                break; 
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {   
                                mvwprintw(win, 5, 28, "            ");

                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 29, _("  CANCEL  "));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);  
                                doupdate();

                                napms(125);

                                // Botão CANCEL
                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 5, 28, _("  CANCEL  "));
                                wattroff(win, attr_cancel);
                            
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 38, "▖");
                                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);  
                                doupdate();

                                napms(125);
                                
                                delwin(win);
                                delwin(shadow);
                                return -1.0;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    delwin(win);
    delwin(shadow);
    return idade;
}




int selecionar_idade_visual(int idade_inicial) {
    int idade = idade_inicial;
    int confirmado = 0;
    int key;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 45, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    werase(shadow);
    wattron(shadow, COLOR_PAIR(24)); 
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    keypad(win, TRUE);
    nodelay(win, FALSE);

    //curs_set(0); // Oculta o cursor piscante

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {

        werase(win);
        wattron(win, COLOR_PAIR(22));
        box(win, 0, 0);
    
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
    
        wattron(win, A_BOLD);
        const char *title = _(" Target Age Selection ");

        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 5, 9, _("  CONFIRM  "));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 5, 20, "▖");
        mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 5, 28, _("  CANCEL  "));
        wattroff(win, attr_cancel);
    
        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 5, 38, "▖");
        mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
        
        mvwprintw(win, 7, 3, _("Use [↑/↓] to adjust. [Enter] to confirm."));
        mvwprintw(win, 8, 3, _("[ESC] to cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Renderiza o campo de idade destacado (Pares de cor 3 ou 8)
        wattron(win, COLOR_PAIR(8) | A_BOLD | A_REVERSE);
        const char *age_text = _("Age");
        const char *years_text = _("years");
        mvwprintw(win, 2, 12, "  %s: %3d %s  ", age_text, idade, years_text);
        wattroff(win, COLOR_PAIR(8) | A_BOLD | A_REVERSE);

        wnoutrefresh(win);
        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
            case KEY_RIGHT:
                // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                botao_focado = 1 - botao_focado;
                break;
            case KEY_UP:
                if (idade < MAX_AGE) idade++; // Limite humano seguro
                break;
            case KEY_DOWN:
                if (idade > 0) idade--;
                break;
            case KEY_PPAGE:
                if (idade < MAX_AGE - 10) {
                    idade += 10;
                }
                else {
                    idade = MAX_AGE;
                }
                break;
            case KEY_NPAGE:
                if (idade > 10) {
                    idade -= 10;
                }
                else {
                    idade = 0;
                }
                break;
                case 10: /* ENTER */
                if (botao_focado == 0) {
                    mvwprintw(win, 5, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 10, _("  CONFIRM  "));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 5, 9, _("  CONFIRM  "));
                    wattroff(win, attr_confirm);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 20, "▖");
                    mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    confirmado = 1;

                } else {
                    mvwprintw(win, 5, 28, "            ");

                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 29, _("  CANCEL  "));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);  
                    doupdate();

                    napms(125);

                    // Botão CANCEL
                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 5, 28, _("  CANCEL  "));
                    wattroff(win, attr_cancel);
                
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 38, "▖");
                    mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);  
                    doupdate();

                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    return -1;
                }
                break;
            case 27: // ESC
                
                mvwprintw(win, 5, 28, "            ");

                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 29, _("  CANCEL  "));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);  
                doupdate();

                napms(125);

                // Botão CANCEL
                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 5, 28, _("  CANCEL  "));
                wattroff(win, attr_cancel);
            
                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 5, 38, "▖");
                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);  
                doupdate();

                napms(125);

                delwin(win);
                delwin(shadow);
                return -1; // Retorna flag de cancelado
                
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 5;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 12;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                                 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 5, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 10, _("  CONFIRM  "));
                                wattroff(win, attr_confirm);
    
                                wnoutrefresh(win);
                                doupdate();
                                napms(125);
    
                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 5, 9, _("  CONFIRM  "));
                                wattroff(win, attr_confirm);
    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 20, "▖");
                                mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▘ ");
                                wattroff(win, COLOR_PAIR(57));
    
                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                confirmado = 1;
                                break; 
                            }                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {   
                                mvwprintw(win, 5, 28, "            ");

                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 29, _("  CANCEL  "));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);  
                                doupdate();

                                napms(125);

                                // Botão CANCEL
                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 5, 28, _("  CANCEL  "));
                                wattroff(win, attr_cancel);
                            
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 38, "▖");
                                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);  
                                doupdate();

                                napms(125);

                                delwin(win);
                                delwin(shadow);
                                return -1;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    delwin(win);
    delwin(shadow);
    return idade;
}



int set_elevation() {
    char input[10] = "";
    int input_pos = 0;
    int input_str_len = 0;
    int key;

    // Inicializa o buffer com o offset atual
    snprintf(input, sizeof(input), "%.2f", ELEV);
    input_str_len = strlen(input);
    input_pos = input_str_len;

    int confirmado = 0;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 50, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    keypad(win, TRUE);
    curs_set(1);

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Elevation ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
    
   
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));

        const char *str1 = _("Enter the Elevation Value");

        wattron(win, COLOR_PAIR(22));
        mvwprintw(win, 3, 4, "%s:", str1);
        wattroff(win, COLOR_PAIR(22));
        
        // Exibe a string usando a função de caracteres largos do ncursesw
        wattron(win, COLOR_PAIR(28) | A_REVERSE);
        mvwprintw(win, 4, 10, ">                ");
        mvwprintw(win, 4, 12, "%s", input);
        wattroff(win, COLOR_PAIR(28) | A_REVERSE);
        
        // Move o cursor físico para a posição baseada no número de caracteres (e não de bytes)
        wmove(win, 4, 12 + input_pos);
        wnoutrefresh(win);

        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
                if (botao_focado <= 1 ) {
                    // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                    botao_focado = 1 - botao_focado;
                }
                else {
                    if (input_pos > 0) input_pos--;
                }
                break;
            case KEY_RIGHT:
                if (botao_focado <= 1 ) {
                    // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                    botao_focado = 1 - botao_focado;
                }
                else {
                    if (input_pos < input_str_len) input_pos++;
                }
                break;
            case KEY_UP:
                if (botao_focado <= 1 ) {
                    botao_focado = 2;
                }
                else {
                    botao_focado = 1;
                }
                break;
            case KEY_DOWN:
                if (botao_focado <= 1 ) {
                    botao_focado = 2;
                }
                else {
                    botao_focado = 0;
                }
                break;
            case KEY_BACKSPACE:
            case 127: 
            case 8:   
                if (input_pos > 0) {
                    for (int i = input_pos - 1; i < input_str_len; i++) {
                        input[i] = input[i + 1];
                    }
                    input_str_len--;
                    input_pos--;
                }
                break;
                
            case KEY_DC: // Tecla DEL
                if (input_pos < input_str_len) {
                    for (int i = input_pos; i < input_str_len; i++) {
                        input[i] = input[i + 1];
                    }
                    input_str_len--;
                }
                break;
            case 10: // ENTER
                if (botao_focado == 0) {
                    mvwprintw(win, 6, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 22, "▖");
                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    double val = atof(input);
                    ELEV = val;

                    confirmado = 1;
                } else {
                    mvwprintw(win, 6, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    curs_set(0);

                    return 0;
                }
                break;
            case 27: // ESC
                mvwprintw(win, 6, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 6, 40, "▖");
                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                curs_set(0);

                return 0;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 6;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 6, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 22, "▖");
                                mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                double val = atof(input);
                                ELEV = val;

                                confirmado = 1;
                                break; 
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 6, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 40, "▖");
                                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                delwin(win);
                                delwin(shadow);
                                curs_set(0);

                                return 0;
                            }
                        }
                    }
                }
            }
            break;
            default:
            {
                int is_valid_char = 0;

                if (isdigit(key)) {
                    is_valid_char = 1;
                } 
                // Regra do sinal de menos: posição 0 E não pode existir outro na string
                else if (key == '-') {
                    if (input_pos == 0 && strchr(input, '-') == NULL) {
                        is_valid_char = 1;
                    }
                } 
                // Regra do ponto/vírgula: só um no texto todo
                else if (key == '.' || key == ',') {
                    if (strchr(input, '.') == NULL && strchr(input, ',') == NULL) {
                        is_valid_char = 1;
                    }
                }

                // Se passou nas validações de caracteres, faz a inserção por deslocamento
                if (is_valid_char) {
                    if (input_str_len < (int)(sizeof(input) - 1)) {
                        for (int i = input_str_len; i >= input_pos; i--) {
                            input[i + 1] = input[i];
                        }
                        input[input_pos] = (char)key;
                        input_str_len++;
                        input_pos++;
                    }
                }
            }
            break;
        }
    }

    delwin(win);
    delwin(shadow);
    curs_set(0);

    return 1;
}


int select_gender() {
    int gender_id = 1;
    int confirmado = 0;
    int key;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 50, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    keypad(win, TRUE);
    curs_set(0); // Oculta o cursor piscante

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Gender Selection ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
        
        
        mvwprintw(win, w_height - 2, 3, _("Use [↑/↓] to adjust. [Enter] to confirm."));
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Renderiza o campo gênero destacado (Pares de cor 3 ou 8)
        wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);

        const char *gen_text = _("Gender");
        mvwprintw(win, 2, 14, "  %s: %3s  ", gen_text, (gender_id == 1)?_("Masculine"):((gender_id == 2)?_("Feminine"):_("Neuter")));
        wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);

        wnoutrefresh(win);

        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
            case KEY_RIGHT:
                // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                botao_focado = 1 - botao_focado;
                break;
            case KEY_UP:
                if (gender_id < 4) gender_id++;
                if (gender_id == 4) gender_id = 1;
                break;
            case KEY_DOWN:
                if (gender_id > 0) gender_id--;
                if (gender_id == 0) gender_id = 3;
                break;
            case 10: // ENTER
                if (botao_focado == 0) {
                    mvwprintw(win, 6, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 22, "▖");
                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    confirmado = 1;
                } else {
                    mvwprintw(win, 6, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    return 0;
                }
                break;
            case 27: // ESC
                mvwprintw(win, 6, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 6, 40, "▖");
                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                return 0;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 6;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 6, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 22, "▖");
                                mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                confirmado = 1;
                                break; 
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 6, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 40, "▖");
                                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                delwin(win);
                                delwin(shadow);
                                return 0;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    delwin(win);
    delwin(shadow);
    return gender_id;
}






int select_calendar_mode() {
    int cal_id = CAL_AUTO;
    int confirmado = 0;
    int key;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 50, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    keypad(win, TRUE);
    curs_set(0); // Oculta o cursor piscante

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Calendar Selection ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
        
        
        mvwprintw(win, w_height - 2, 3, _("Use [↑/↓] to adjust. [Enter] to confirm."));
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Renderiza o campo gênero destacado (Pares de cor 3 ou 8)
        wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);

        const char *cal_text = _("Calendar");
        mvwprintw(win, 2, 14, "  %s: %3s  ", cal_text, (cal_id == CAL_AUTO)?_("Auto"):((cal_id == CAL_GREGORIANO)?_("Gregorian"):_("Julian")));
        wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);

        wnoutrefresh(win);

        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
            case KEY_RIGHT:
                botao_focado = 1 - botao_focado;
                break;
            case KEY_UP:
                if (cal_id < 3) cal_id++;
                if (cal_id > 2) cal_id = 0;
                break;
            case KEY_DOWN:
                cal_id--;
                if (cal_id < 0) cal_id = 2;
                break;
            case 10: // ENTER
                if (botao_focado == 0) {
                    mvwprintw(win, 6, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 22, "▖");
                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    confirmado = 1;
                } else {
                    mvwprintw(win, 6, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    return -1;
                }
                break;
            case 27: // ESC
                mvwprintw(win, 6, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 6, 40, "▖");
                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                return -1;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 6;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 6, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 22, "▖");
                                mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                confirmado = 1;
                                break; 
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 6, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 40, "▖");
                                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                delwin(win);
                                delwin(shadow);
                                return -1;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    delwin(win);
    delwin(shadow);
    return cal_id;
}






int select_location_type(char *type) {
    int type_id = 2;
    int confirmado = 0;
    int key;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 60, w_height = 12;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    keypad(win, TRUE);
    curs_set(0);

    int botao_focado = 0;


    char *location_types[] = {
        _("abandoned"),
        _("adm"),
        _("city"),
        _("county"),
        _("destroyed"),
        _("district"),
        _("locality"),
        _("oblast"),
        _("parish"),
        _("province"),
        _("regency"),
        _("section"),
        _("setlement"),
        _("subdistrict"),
        _("town"),
        _("village"),
        _("small village")
    };

    char *loc_types[] = {
        "abandoned",
        "adm",
        "city",
        "county",
        "destroyed",
        "district",
        "locality",
        "oblast",
        "parish",
        "province",
        "regency",
        "section",
        "setlement",
        "subdistrict",
        "town",
        "village",
        "small village"
    };

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Location Type Selection ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
        
        
        mvwprintw(win, w_height - 2, 3, _("Use [↑/↓] to adjust. [Enter] to confirm."));
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Renderiza o campo gênero destacado (Pares de cor 3 ou 8)
        wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);

        const char *type_text = _("Location Type");
        mvwprintw(win, 2, 14, "  %s: %3s  ", type_text, location_types[type_id]);
        wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);

        wnoutrefresh(win);

        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
            case KEY_RIGHT:
                // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                botao_focado = 1 - botao_focado;
                break;
            case KEY_UP:
                if (type_id < 16) type_id++;
                if (type_id == 16) type_id = 0;
                break;
            case KEY_DOWN:
                if (type_id > 0) type_id--;
                if (type_id == 0) type_id = 15;
                break;
            case 10: // ENTER
                if (botao_focado == 0) {
                    mvwprintw(win, 6, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 22, "▖");
                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    confirmado = 1;
                } else {
                    mvwprintw(win, 6, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    return 0;
                }
                break;
            case 27: // ESC
                mvwprintw(win, 6, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 6, 40, "▖");
                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                return 0;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 6;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 6, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 22, "▖");
                                mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                confirmado = 1;
                                break; 
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 6, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 40, "▖");
                                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                delwin(win);
                                delwin(shadow);
                                return 0;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    snprintf(type, 100, "%s", loc_types[type_id]);

    delwin(win);
    delwin(shadow);
    return 1;
}






DateEdition selecionar_data() {
    //DataNascimento dt = {1850, 3, 15}; // Padrão inicial histórico
    DataNascimento dt = {YY, MM, DD};
    DataNascimento dt_prev = {YY, MM, DD};

    DateEdition ed;
    ed.date = dt;
    ed.changed = 0;
    
    int campo_atual = 0; // 0=Ano, 1=Mês, 2=Dia
    int key;
    int data_confirmada = 0;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w); // Captura o tamanho do terminal atual
    
    int w_width = 50, w_height = 9;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);

    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    keypad(win, TRUE);
    nodelay(win, FALSE);

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    int botao_focado = 0;

    //curs_set(0); // Oculta o cursor piscante para navegação visual

    int max_dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    while (!data_confirmada) {
        
        werase(win);
        wattron(win, COLOR_PAIR(22));
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Date ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
        
        mvwprintw(win, w_height - 2, 2, _("Use [←↓↑→] to ajust. [Enter] confirm."));
        mvwprintw(win, w_height - 1, 2, _("[ESC] Cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Validação simples de ano bissexto para o mês de Fevereiro
        if (dt.ano <= 1923) {
            if ((dt.ano % 4 == 0)) {
                max_dias[1] = 29;
            } else {
                max_dias[1] = 28;
            }
        } else {
            if ((dt.ano % 4 == 0 && dt.ano % 100 != 0) || (dt.ano % 400 == 0)) {
                max_dias[1] = 29;
            } else {
                max_dias[1] = 28;
            }
        }
        if (dt.dia > max_dias[dt.mes - 1]) dt.dia = max_dias[dt.mes - 1];

        // Renderização dos campos com destaque no selecionado
        for (int i = 0; i < 3; i++) {
            if (i == campo_atual) wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            else wattron(win, COLOR_PAIR(22));

            const char *yt = _("Year");
            const char *mt = _("Month");
            const char *dayt = _("Day");

            if (i == 0) mvwprintw(win, 2, 5, " %s: %04d ", yt, dt.ano);
            if (i == 1) mvwprintw(win, 2, 18, " %s: %02d ", mt, dt.mes);
            if (i == 2) mvwprintw(win, 2, 29, " %s: %02d ", dayt, dt.dia);

            if (i == campo_atual) wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            else wattroff(win, COLOR_PAIR(22));

            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_confirm);
            mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
            wattroff(win, attr_confirm);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 5, 22, "▖");
            mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));

            // Botão CANCEL
            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_cancel);
            mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
            wattroff(win, attr_cancel);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 5, 40, "▖");
            mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));
        }

        wnoutrefresh(win);

        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
                campo_atual = (campo_atual - 1 + 3) % 3;
                break;
            case KEY_RIGHT:
                campo_atual = (campo_atual + 1) % 3;
                break;
            case KEY_UP:
                if (campo_atual == 0) dt.ano++;
                if (campo_atual == 1) { dt.mes++; if(dt.mes > 12) dt.mes = 1; }
                if (campo_atual == 2) { dt.dia++; if(dt.dia > max_dias[dt.mes - 1]) dt.dia = 1; }
                break;
            case KEY_DOWN:
                if (campo_atual == 0) dt.ano--;
                if (campo_atual == 1) { dt.mes--; if(dt.mes < 1) dt.mes = 12; }
                if (campo_atual == 2) { dt.dia--; if(dt.dia < 1) dt.dia = max_dias[dt.mes - 1]; }
                break;
            case 10: // Enter
                if (botao_focado == 0) {
                    mvwprintw(win, 5, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 22, "▖");
                    mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    data_confirmada = 1;
                    ed.date = dt;
                    ed.changed = 1;
                }
                else {
                    mvwprintw(win, 5, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 40, "▖");
                    mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    ed.changed = 0;
                    ed.date = dt_prev;
                    return ed;  
                }
                break;
            case 27: // ESC
                mvwprintw(win, 5, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 5, 40, "▖");
                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                ed.changed = 0;
                ed.date = dt_prev;
                return ed;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 5;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 5, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 22, "▖");
                                mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                data_confirmada = 1;
                                ed.date = dt;
                                ed.changed = 1;
                                break;
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 5, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 40, "▖");
                                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                delwin(win);
                                delwin(shadow);
                                ed.changed = 0;
                                ed.date = dt_prev;
                                return ed;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    delwin(win);
    delwin(shadow);
    return ed;
}





DateEdition select_chart_date(int calendar_mode) {
    //DataNascimento dt = {1850, 3, 15}; // Padrão inicial histórico
    DataNascimento dt = {YY, MM, DD};
    DataNascimento dt_prev = {YY, MM, DD};

    DateEdition ed;
    ed.date = dt;
    ed.changed = 0;
    
    int campo_atual = 0; // 0=Ano, 1=Mês, 2=Dia
    int key;
    int data_confirmada = 0;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w); // Captura o tamanho do terminal atual
    
    int w_width = 50, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);

    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    keypad(win, TRUE);
    nodelay(win, FALSE);

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    int botao_focado = 0;

    //curs_set(0); // Oculta o cursor piscante para navegação visual

    int max_dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    while (!data_confirmada) {
        
        werase(win);
        wattron(win, COLOR_PAIR(22));
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Date ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
        
        mvwprintw(win, w_height - 2, 2, _("Use [←↓↑→] to ajust. [Enter] confirm."));
        mvwprintw(win, w_height - 1, 2, _("[ESC] Cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Validação simples de ano bissexto para o mês de Fevereiro
        if ((dt.ano <= 1923 && calendar_mode == CAL_AUTO) || calendar_mode == CAL_JULIANO) {
            if ((dt.ano % 4 == 0)) {
                max_dias[1] = 29;
            } else {
                max_dias[1] = 28;
            }
        } else {
            if ((dt.ano % 4 == 0 && dt.ano % 100 != 0) || (dt.ano % 400 == 0)) {
                max_dias[1] = 29;
            } else {
                max_dias[1] = 28;
            }
        }
        if (dt.dia > max_dias[dt.mes - 1]) dt.dia = max_dias[dt.mes - 1];

        // Renderização dos campos com destaque no selecionado
        for (int i = 0; i < 3; i++) {
            if (i == campo_atual) wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            else wattron(win, COLOR_PAIR(22));

            const char *yt = _("Year");
            const char *mt = _("Month");
            const char *dayt = _("Day");

            if (i == 0) mvwprintw(win, 2, 5, " %s: %04d ", yt, dt.ano);
            if (i == 1) mvwprintw(win, 2, 18, " %s: %02d ", mt, dt.mes);
            if (i == 2) mvwprintw(win, 2, 29, " %s: %02d ", dayt, dt.dia);

            if (i == campo_atual) wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            else wattroff(win, COLOR_PAIR(22));

            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_confirm);
            mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
            wattroff(win, attr_confirm);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 5, 22, "▖");
            mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));

            // Botão CANCEL
            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_cancel);
            mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
            wattroff(win, attr_cancel);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 5, 40, "▖");
            mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));
        }

        wnoutrefresh(win);

        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
                campo_atual = (campo_atual - 1 + 3) % 3;
                break;
            case KEY_RIGHT:
                campo_atual = (campo_atual + 1) % 3;
                break;
            case KEY_UP:
                if (campo_atual == 0) dt.ano++;
                if (campo_atual == 1) { dt.mes++; if(dt.mes > 12) dt.mes = 1; }
                if (campo_atual == 2) { dt.dia++; if(dt.dia > max_dias[dt.mes - 1]) dt.dia = 1; }
                break;
            case KEY_DOWN:
                if (campo_atual == 0) dt.ano--;
                if (campo_atual == 1) { dt.mes--; if(dt.mes < 1) dt.mes = 12; }
                if (campo_atual == 2) { dt.dia--; if(dt.dia < 1) dt.dia = max_dias[dt.mes - 1]; }
                break;
            case 10: // Enter
                if (botao_focado == 0) {
                    mvwprintw(win, 5, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 22, "▖");
                    mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    data_confirmada = 1;
                    ed.date = dt;
                    ed.changed = 1;
                }
                else {
                    mvwprintw(win, 5, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 40, "▖");
                    mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    ed.changed = -1;
                    ed.date = dt_prev;
                    return ed;  
                }
                break;
            case 27: // ESC
                mvwprintw(win, 5, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 5, 40, "▖");
                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                ed.changed = -1;
                ed.date = dt_prev;
                return ed;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 5;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 5, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 22, "▖");
                                mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                data_confirmada = 1;
                                ed.date = dt;
                                ed.changed = 1;
                                break;
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 5, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 40, "▖");
                                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                delwin(win);
                                delwin(shadow);
                                ed.changed = -1;
                                ed.date = dt_prev;
                                return ed;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    delwin(win);
    delwin(shadow);
    return ed;
}









HoraEdition selecionar_hora() {
    Hora hn = {HH, MIN, SEC};
    Hora hr_prev = {HH, MIN, SEC};

    HoraEdition ed;
    ed.hora = hn;
    ed.changed = 0;

    int campo_atual = 0; // 0=Hora, 1=Minuto
    int key;
    int horario_confirmado = 0;

    // Captura o tamanho atual do terminal
    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    // Dimensões da janela centralizada
    int w_width = 50, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);

    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    nodelay(win, FALSE);
    keypad(win, TRUE);
    //curs_set(0); // Oculta o cursor para navegação puramente visual

    int botao_focado = 0;

    while (!horario_confirmado) {
        
        werase(win);
        wattron(win, COLOR_PAIR(22));
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Time ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
        
        mvwprintw(win, w_height - 2, 2, _("Use [←↓↑→] to ajust. [Enter] confirm."));
        mvwprintw(win, w_height - 1, 2, _("[ESC] Cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Renderização dos campos com destaque reverso no ativo
        for (int i = 0; i < 3; i++) {
            if (i == campo_atual) {
                wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            } else {
                wattron(win, COLOR_PAIR(22));
            }

            const char *ht = _("Hour");
            const char *mt = _("Min");
            const char *st = _("Sec");
            if (i == 0) mvwprintw(win, 2, 5, " %s: %02d ", ht, hn.hora);
            if (i == 1) mvwprintw(win, 2, 18, " %s: %02d ", mt, hn.min);
            if (i == 2) mvwprintw(win, 2, 29, " %s: %02d ", st, hn.sec);

            if (i == campo_atual) {
                wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            } else {
                wattroff(win, COLOR_PAIR(22));
            }

            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_confirm);
            mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
            wattroff(win, attr_confirm);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 5, 22, "▖");
            mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));

            // Botão CANCEL
            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_cancel);
            mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
            wattroff(win, attr_cancel);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 5, 40, "▖");
            mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));
        
        }

        wnoutrefresh(win);
        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
                campo_atual = (campo_atual - 1 + 3) % 3;
                break;
            case KEY_RIGHT:
                campo_atual = (campo_atual + 1) % 3;
                break;
                
            case KEY_UP:
                if (campo_atual == 0) {
                    hn.hora = (hn.hora + 1) % 24; // Vai de 00 a 23 de forma cíclica
                } else if (campo_atual == 1) {
                    hn.min = (hn.min + 1) % 60; // Vai de 00 a 59 de forma cíclica
                } else {
                    hn.sec = (hn.sec + 1) % 60;
                }
                break;
                
            case KEY_DOWN:
                if (campo_atual == 0) {
                    hn.hora = (hn.hora - 1 + 24) % 24;
                } else if (campo_atual == 1) {
                    hn.min = (hn.min - 1 + 60) % 60;
                } else {
                    hn.sec = (hn.sec - 1 + 60) % 60;
                }
                break;
                
            case 10: // Enter
                if (botao_focado == 0) {
                    mvwprintw(win, 5, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 22, "▖");
                    mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    horario_confirmado = 1;
                    ed.hora = hn;
                    ed.changed = 1;
                }
                else {
                    mvwprintw(win, 5, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 5, 40, "▖");
                    mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    ed.hora = hr_prev;
                    ed.changed = 0;
                    return ed;
                }
                break;
                
            case 27: // ESC
                mvwprintw(win, 5, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 5, 40, "▖");
                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                ed.hora = hr_prev;
                ed.changed = 0;
                return ed;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 5;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 5, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 5, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 22, "▖");
                                mvwprintw(win, 6, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                horario_confirmado = 1;
                                ed.hora = hn;
                                ed.changed = 1;
                                break;
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 5, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 5, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 5, 40, "▖");
                                mvwprintw(win, 6, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);
                                

                                delwin(win);
                                delwin(shadow);
                                ed.hora = hr_prev;
                                ed.changed = 0;
                                return ed;
                            }
                        }
                    }
                }
            }
            break;
        
        }
    }

    delwin(win);
    delwin(shadow);
    return ed;
}





GrausEdition set_lon() {   
    Grau hn = {0, 0, 0};

    GrausEdition ed;
    ed.grau = hn;
    ed.changed = 0;

    int campo_atual = 0; // 0=Grau, 1=Minuto, 2=Segundos
    int key;
    int horario_confirmado = 0;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 50, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);

    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    nodelay(win, FALSE);
    keypad(win, TRUE);

    int botao_focado = 0;

    while (!horario_confirmado) {
        
        werase(win);
        wattron(win, COLOR_PAIR(22));
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Longitude ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
        
        mvwprintw(win, w_height - 2, 2, _("Use [←↓↑→] to ajust. [Enter] confirm."));
        mvwprintw(win, w_height - 1, 2, _("[ESC] Cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Renderização dos campos com destaque reverso no ativo
        for (int i = 0; i < 3; i++) {
            if (i == campo_atual) {
                wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            } else {
                wattron(win, COLOR_PAIR(22));
            }

            const char *ht = _("Degree");
            const char *mt = _("Min");
            const char *st = _("Sec");
            if (i == 0) mvwprintw(win, 2, 5, " %s: %02d°", ht, hn.grau);
            if (i == 1) mvwprintw(win, 2, 18, " %s: %02d'", mt, hn.min);
            if (i == 2) mvwprintw(win, 2, 29, " %s: %02d\"", st, hn.sec);

            wattron(win, COLOR_PAIR(23) | A_ITALIC);
            mvwprintw(win, 4, 2, _("Positive = East (E), Negative = West (W)."));
            wattroff(win, COLOR_PAIR(23) | A_ITALIC);

            if (i == campo_atual) {
                wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            } else {
                wattroff(win, COLOR_PAIR(22));
            }

            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_confirm);
            mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
            wattroff(win, attr_confirm);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 6, 22, "▖");
            mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));

            // Botão CANCEL
            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_cancel);
            mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
            wattroff(win, attr_cancel);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 6, 40, "▖");
            mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));
        
        }

        wnoutrefresh(win);
        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
                campo_atual = (campo_atual - 1 + 3) % 3;
                break;
            case KEY_RIGHT:
                campo_atual = (campo_atual + 1) % 3;
                break;
                
            case KEY_UP:
                if (campo_atual == 0) {
                    hn.grau++;
                    if (hn.grau > 180) hn.grau = 180;

                } else if (campo_atual == 1) {
                    hn.min = (hn.min + 1) % 60; // Vai de 00 a 59 de forma cíclica

                } else {
                    hn.sec = (hn.sec + 1) % 60;
                }
                break;
                
            case KEY_DOWN:
                if (campo_atual == 0) {
                    hn.grau--;
                    if (hn.grau < -180) hn.grau = -180;

                } else if (campo_atual == 1) {
                    hn.min = (hn.min - 1 + 60) % 60;

                } else {
                    hn.sec = (hn.sec - 1 + 60) % 60;

                }
                break;
                
            case 10: // Enter
                if (botao_focado == 0) {
                    mvwprintw(win, 6, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 22, "▖");
                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    horario_confirmado = 1;
                    ed.grau = hn;
                    ed.changed = 1;
                }
                else {
                    mvwprintw(win, 6, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    ed.changed = 0;
                    return ed;
                }
                break;
                
            case 27: // ESC
                mvwprintw(win, 6, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 6, 40, "▖");
                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                ed.changed = 0;
                return ed;

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 6;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 6, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 22, "▖");
                                mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                horario_confirmado = 1;
                                ed.grau = hn;
                                ed.changed = 1;
                                break;
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 6, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 40, "▖");
                                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);
                                

                                delwin(win);
                                delwin(shadow);
                                ed.changed = 0;
                                return ed;
                            }
                        }
                    }
                }
            }
            break;
        
        }
    }

    delwin(win);
    delwin(shadow);
    return ed;
}



GrausEdition set_lat() {   
    Grau hn = {0, 0, 0};

    GrausEdition ed;
    ed.grau = hn;
    ed.changed = 0;

    int campo_atual = 0; // 0=Grau, 1=Minuto, 2=Segundos
    int key;
    int horario_confirmado = 0;

    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 50, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);

    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    nodelay(win, FALSE);
    keypad(win, TRUE);

    int botao_focado = 0;

    while (!horario_confirmado) {
        
        werase(win);
        wattron(win, COLOR_PAIR(22));
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Latitude ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
        
        mvwprintw(win, w_height - 2, 2, _("Use [←↓↑→] to ajust. [Enter] confirm."));
        mvwprintw(win, w_height - 1, 2, _("[ESC] Cancel."));
        wattroff(win, COLOR_PAIR(22));

        // Renderização dos campos com destaque reverso no ativo
        for (int i = 0; i < 3; i++) {
            if (i == campo_atual) {
                wattron(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            } else {
                wattron(win, COLOR_PAIR(22));
            }

            const char *ht = _("Degree");
            const char *mt = _("Min");
            const char *st = _("Sec");
            if (i == 0) mvwprintw(win, 2, 5, " %s: %02d°", ht, hn.grau);
            if (i == 1) mvwprintw(win, 2, 18, " %s: %02d'", mt, hn.min);
            if (i == 2) mvwprintw(win, 2, 29, " %s: %02d\"", st, hn.sec);

            wattron(win, COLOR_PAIR(23) | A_ITALIC);
            mvwprintw(win, 4, 2, _("Positive = North (N), Negative = South (S)."));
            wattroff(win, COLOR_PAIR(23) | A_ITALIC);

            if (i == campo_atual) {
                wattroff(win, COLOR_PAIR(23) | A_BOLD | A_REVERSE);
            } else {
                wattroff(win, COLOR_PAIR(22));
            }

            int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_confirm);
            mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
            wattroff(win, attr_confirm);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 6, 22, "▖");
            mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));

            // Botão CANCEL
            int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
            wattron(win, attr_cancel);
            mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
            wattroff(win, attr_cancel);

            wattron(win, COLOR_PAIR(57));
            mvwprintw(win, 6, 40, "▖");
            mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
            wattroff(win, COLOR_PAIR(57));
        
        }

        wnoutrefresh(win);
        doupdate();

        key = wgetch(win);

        switch (key) {
            case KEY_LEFT:
                campo_atual = (campo_atual - 1 + 3) % 3;
                break;
            case KEY_RIGHT:
                campo_atual = (campo_atual + 1) % 3;
                break;
                
            case KEY_UP:
                if (campo_atual == 0) {
                    hn.grau++;
                    if (hn.grau > 90) hn.grau = 90;

                } else if (campo_atual == 1) {
                    hn.min = (hn.min + 1) % 60; // Vai de 00 a 59 de forma cíclica

                } else {
                    hn.sec = (hn.sec + 1) % 60;
                }
                break;
                
            case KEY_DOWN:
                if (campo_atual == 0) {
                    hn.grau--;
                    if (hn.grau < -90) hn.grau = -90;

                } else if (campo_atual == 1) {
                    hn.min = (hn.min - 1 + 60) % 60;

                } else {
                    hn.sec = (hn.sec - 1 + 60) % 60;

                }
                break;
                
            case 10: // Enter
                if (botao_focado == 0) {
                    mvwprintw(win, 6, 9, "              ");
                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_confirm);
                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                    wattroff(win, attr_confirm);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 22, "▖");
                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    horario_confirmado = 1;
                    ed.grau = hn;
                    ed.changed = 1;
                }
                else {
                    mvwprintw(win, 6, 28, "             ");
                                
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);
        
                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    delwin(win);
                    delwin(shadow);
                    ed.changed = 0;
                    return ed;
                }
                break;
                
            case 27: // ESC
                mvwprintw(win, 6, 28, "             ");
                                    
                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wnoutrefresh(win);
                doupdate();
                napms(125);

                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                wattron(win, attr_cancel);
                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                wattroff(win, attr_cancel);

                wattron(win, COLOR_PAIR(57));
                mvwprintw(win, 6, 40, "▖");
                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                wattroff(win, COLOR_PAIR(57));

                wnoutrefresh(win);
                doupdate();
                napms(125);

                delwin(win);
                delwin(shadow);
                ed.changed = 0;
                return ed;

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                    int linha_botao = 6;
                    int col_inicio_botao_ok = 9;
                    int col_fim_botao_ok = col_inicio_botao_ok + 13;
                    
                    int col_inicio_botao_cancel = 28;
                    int col_fim_botao_cancel = col_inicio_botao_cancel + 11;

                    // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                    if (linha_clique_janela == linha_botao) {
                        
                        // 🌟 CASO 1: Clicou exatamente no YES
                        if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                            botao_focado = 0;
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                mvwprintw(win, 6, 9, "              ");
                                int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_confirm);
                                mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                wattroff(win, attr_confirm);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 22, "▖");
                                mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);

                                horario_confirmado = 1;
                                ed.grau = hn;
                                ed.changed = 1;
                                break;
                            }
                        }
                        // 🌟 CASO 2: Clicou exatamente no NO
                        else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                            if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                mvwprintw(win, 6, 28, "             ");
                                
                                int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);


                                attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                wattron(win, attr_cancel);
                                mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                wattroff(win, attr_cancel);
                    
                                wattron(win, COLOR_PAIR(57));
                                mvwprintw(win, 6, 40, "▖");
                                mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                wattroff(win, COLOR_PAIR(57));

                                wnoutrefresh(win);
                                doupdate();
                                napms(125);
                                

                                delwin(win);
                                delwin(shadow);
                                
                                ed.changed = 0;
                                return ed;
                            }
                        }
                    }
                }
            }
            break;
        
        }
    }

    delwin(win);
    delwin(shadow);
    return ed;
}


int set_location_filter(char *name, size_t max_length, const char *country) {
    
    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 70, w_height = 11;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    wchar_t w_buffer[max_length];
    size_t w_len = 0;
    int input_pos = 0;

    // Converte a string de entrada atual (se houver) de char* para wchar_t*
    if (name != NULL && get_visual_width(name) > 0) {
        w_len = mbstowcs(w_buffer, name, max_length - 1);
        if (w_len == (size_t)-1) {
            w_len = 0;
        }
        input_pos = w_len;
    }
    w_buffer[w_len] = L'\0';

    int confirmado = 0;
    wint_t key; // Variável correta para wget_wch (suporta códigos especiais e wchar_t)
    int key_type;

    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _("Search For City in");
        mvwprintw(win, 0, (w_width - get_visual_width(title) - get_visual_width(country)) / 2, " %s %s ", title, country);

        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 19, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 32, "▖");
        mvwprintw(win, 7, 20,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 38, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 50, "▖");
        mvwprintw(win, 7, 39,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
    
        wattron(win, COLOR_PAIR(23) | A_ITALIC);
        mvwprintw(win, w_height - 2, 3, _("Let it empty to return all locations."));
        wattroff(win, COLOR_PAIR(23) | A_ITALIC);

        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));

        wattron(win, COLOR_PAIR(22));
        const char *str1 = _("Enter location's name or a fragment to search for:");
        mvwprintw(win, 3, 2, "%s", str1);
        wattroff(win, COLOR_PAIR(22));

        // Exibe a string usando a função de caracteres largos do ncursesw
        wattron(win, COLOR_PAIR(28) | A_REVERSE);
        mvwprintw(win, 4, 2, ">                                                                 ");
        mvwaddwstr(win, 4, 4, w_buffer);
        wattroff(win, COLOR_PAIR(28) | A_REVERSE);
        
        // Move o cursor físico para a posição baseada no número de caracteres (e não de bytes)
        wmove(win, 4, 4 + input_pos);
        wnoutrefresh(win);

        doupdate();

               
        // wget_wch retorna se é uma tecla especial (KEY_CODE_YES) ou um caractere comum
        key_type = wget_wch(win, &key);

        if (key_type == KEY_CODE_YES) {
            switch (key) {
                case KEY_LEFT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos > 0) input_pos--;
                    }
                    break;
                case KEY_RIGHT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos < (int)w_len) input_pos++;
                    }
                    break;
                case KEY_UP:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 1;
                    }
                    break;
                case KEY_DOWN:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 0;
                    }
                    break;
                case KEY_BACKSPACE:
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                case KEY_DC: // Tecla DEL física
                    if (input_pos < (int)w_len) {
                        for (int i = input_pos; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                    }
                    break;
                case KEY_MOUSE: {
                    MEVENT event;
                    if (getmouse(&event) == OK) {
                        // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                        int linha_clique_janela = event.y - getbegy(win);
                        int col_clique_janela = event.x - getbegx(win);
                        
                        // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                        int linha_botao = 6;
                        int col_inicio_botao_ok = 19;
                        int col_fim_botao_ok = col_inicio_botao_ok + 13;
                        
                        int col_inicio_botao_cancel = 38;
                        int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                        // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                        if (linha_clique_janela == linha_botao) {
                            
                            // 🌟 CASO 1: Clicou exatamente no YES
                            if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                                botao_focado = 0;
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                    mvwprintw(win, 6, 19, "              ");
                                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 7, 20, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 6, 19, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 32, "▖");
                                    mvwprintw(win, 7, 20,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    confirmado = 1;
                                    break; 
                                }
                            }
                            // 🌟 CASO 2: Clicou exatamente no NO
                            else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                    mvwprintw(win, 6, 38, "             ");
                                    
                                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 7, 39, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);


                                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 6, 38, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 50, "▖");
                                    mvwprintw(win, 7, 39,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    w_buffer[0] = L'\0';
                                    w_len = 0;
                                    confirmado = 1;
                                    break;
                                }
                            }
                        }
                    }
                }
                break;
                
            }
        }
        else {
            switch (key) {
                case 10: // Enter (\n)
                case 13: // Carriage Return (\r)
                    if (botao_focado == 0) {
                        mvwprintw(win, 6, 19, "              ");
                        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 7, 20, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 6, 19, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 32, "▖");
                        mvwprintw(win, 7, 20,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        confirmado = 1;
                        break;
                    } else {
                        mvwprintw(win, 6, 38, "             ");
                                    
                        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 7, 39, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 6, 38, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 50, "▖");
                        mvwprintw(win, 7, 39,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        w_buffer[0] = L'\0';
                        w_len = 0;
                        confirmado = 1;
                        break;
                    }
                    break;
                    
                case 27: // ESC
                    mvwprintw(win, 6, 38, "             ");
                                        
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 39, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 38, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 50, "▖");
                    mvwprintw(win, 7, 39,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    w_buffer[0] = L'\0';
                    w_len = 0;
                    confirmado = 1;
                    break;
                    
                case 127: // Backspace emulado como DEL por terminais modernos
                case 8:   // Backspace clássico Ctrl+H
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                default:
                    // Verifica se ainda há espaço no buffer e se é um caractere imprimível válido
                    if (w_len < (max_length - 1) && iswprint(key)) {
                        // Abre espaço para inserção no meio do texto (Shift Right)
                        for (int i = (int)w_len; i >= input_pos; i--) {
                            w_buffer[i + 1] = w_buffer[i];
                        }
                        w_buffer[input_pos] = key;
                        w_len++;
                        input_pos++;
                    }
                    break;
            }
        }
    }            

    delwin(win);
    delwin(shadow);
    curs_set(0);

    // Converte o buffer largo de volta para a string char* UTF-8 de saída
    if (name != NULL) {
        if (w_len == 0) {
            strncpy(name, "", max_length);
        } else {
            wcstombs(name, w_buffer, max_length);
        }
    }

    return 1;
}




int set_location_name(char *name, size_t max_length) {
    
    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 55, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    wchar_t w_buffer[max_length];
    size_t w_len = 0;
    int input_pos = 0;

    // Converte a string de entrada atual (se houver) de char* para wchar_t*
    if (name != NULL && get_visual_width(name) > 0) {
        w_len = mbstowcs(w_buffer, name, max_length - 1);
        if (w_len == (size_t)-1) {
            w_len = 0;
        }
        input_pos = w_len;
    }
    w_buffer[w_len] = L'\0';

    int confirmado = 0;
    wint_t key; // Variável correta para wget_wch (suporta códigos especiais e wchar_t)
    int key_type;

    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Location Name ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
    
   
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));

        wattron(win, COLOR_PAIR(22));
        const char *str1 = _("Enter the Name of the Location");
        mvwprintw(win, 3, 2, "%s:", str1);
        wattroff(win, COLOR_PAIR(22));

        // Exibe a string usando a função de caracteres largos do ncursesw
        wattron(win, COLOR_PAIR(28) | A_REVERSE);
        mvwprintw(win, 4, 2, ">                                                  ");
        mvwaddwstr(win, 4, 4, w_buffer);
        wattroff(win, COLOR_PAIR(28) | A_REVERSE);
        
        // Move o cursor físico para a posição baseada no número de caracteres (e não de bytes)
        wmove(win, 4, 4 + input_pos);
        wnoutrefresh(win);

        doupdate();

               
        // wget_wch retorna se é uma tecla especial (KEY_CODE_YES) ou um caractere comum
        key_type = wget_wch(win, &key);

        if (key_type == KEY_CODE_YES) {
            switch (key) {
                case KEY_LEFT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos > 0) input_pos--;
                    }
                    break;
                case KEY_RIGHT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos < (int)w_len) input_pos++;
                    }
                    break;
                case KEY_UP:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 1;
                    }
                    break;
                case KEY_DOWN:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 0;
                    }
                    break;
                case KEY_BACKSPACE:
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                case KEY_DC: // Tecla DEL física
                    if (input_pos < (int)w_len) {
                        for (int i = input_pos; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                    }
                    break;
                case KEY_MOUSE: {
                    MEVENT event;
                    if (getmouse(&event) == OK) {
                        // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                        int linha_clique_janela = event.y - getbegy(win);
                        int col_clique_janela = event.x - getbegx(win);
                        
                        // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                        int linha_botao = 6;
                        int col_inicio_botao_ok = 9;
                        int col_fim_botao_ok = col_inicio_botao_ok + 13;
                        
                        int col_inicio_botao_cancel = 28;
                        int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                        // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                        if (linha_clique_janela == linha_botao) {
                            
                            // 🌟 CASO 1: Clicou exatamente no YES
                            if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                                botao_focado = 0;
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                    mvwprintw(win, 6, 9, "              ");
                                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 22, "▖");
                                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    confirmado = 1;
                                    break; 
                                }
                            }
                            // 🌟 CASO 2: Clicou exatamente no NO
                            else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                    mvwprintw(win, 6, 28, "             ");
                                    
                                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);


                                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 40, "▖");
                                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    w_buffer[0] = L'\0';
                                    w_len = 0;
                                    confirmado = 1;

                                    delwin(win);
                                    delwin(shadow);
                                    curs_set(0);
                
                                    return 0;

                                    break;
                                }
                            }
                        }
                    }
                }
                break;
                
            }
        }
        else {
            switch (key) {
                case 10: // Enter (\n)
                case 13: // Carriage Return (\r)
                    if (botao_focado == 0) {
                        mvwprintw(win, 6, 9, "              ");
                        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 22, "▖");
                        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        confirmado = 1;
                        break;
                    } else {
                        mvwprintw(win, 6, 28, "             ");
                                    
                        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 40, "▖");
                        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        w_buffer[0] = L'\0';
                        w_len = 0;
                        confirmado = 1;

                        delwin(win);
                        delwin(shadow);
                        curs_set(0);
    
                        return 0;

                        break;
                    }
                    break;
                    
                case 27: // ESC
                    mvwprintw(win, 6, 28, "             ");
                                        
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    w_buffer[0] = L'\0';
                    w_len = 0;
                    confirmado = 1;

                    delwin(win);
                    delwin(shadow);
                    curs_set(0);

                    return 0;

                    break;
                    
                case 127: // Backspace emulado como DEL por terminais modernos
                case 8:   // Backspace clássico Ctrl+H
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                default:
                    // Verifica se ainda há espaço no buffer e se é um caractere imprimível válido
                    if (w_len < (max_length - 1) && iswprint(key)) {
                        // Abre espaço para inserção no meio do texto (Shift Right)
                        for (int i = (int)w_len; i >= input_pos; i--) {
                            w_buffer[i + 1] = w_buffer[i];
                        }
                        w_buffer[input_pos] = key;
                        w_len++;
                        input_pos++;
                    }
                    break;
            }
        }
    }            

    delwin(win);
    delwin(shadow);
    curs_set(0);

    // Converte o buffer largo de volta para a string char* UTF-8 de saída
    if (name != NULL) {
        if (w_len == 0) {
            strncpy(name, _("Somewhere"), max_length);
        } else {
            wcstombs(name, w_buffer, max_length);
        }
    }

    return 1;
}




int set_state(char *name, size_t max_length) {    
    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 55, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    wchar_t w_buffer[max_length];
    size_t w_len = 0;
    int input_pos = 0;

    // Converte a string de entrada atual (se houver) de char* para wchar_t*
    if (name != NULL && get_visual_width(name) > 0) {
        w_len = mbstowcs(w_buffer, name, max_length - 1);
        if (w_len == (size_t)-1) {
            w_len = 0;
        }
        input_pos = w_len;
    }
    w_buffer[w_len] = L'\0';

    int confirmado = 0;
    wint_t key; // Variável correta para wget_wch (suporta códigos especiais e wchar_t)
    int key_type;

    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" State Name ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
    
    
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));

        wattron(win, COLOR_PAIR(22));
        const char *str1 = _("Enter the Name of the State");
        mvwprintw(win, 3, 2, "%s:", str1);
        wattroff(win, COLOR_PAIR(22));

        // Exibe a string usando a função de caracteres largos do ncursesw
        wattron(win, COLOR_PAIR(28) | A_REVERSE);
        mvwprintw(win, 4, 2, ">                                                  ");
        mvwaddwstr(win, 4, 4, w_buffer);
        wattroff(win, COLOR_PAIR(28) | A_REVERSE);
        
        // Move o cursor físico para a posição baseada no número de caracteres (e não de bytes)
        wmove(win, 4, 4 + input_pos);
        wnoutrefresh(win);

        doupdate();

                
        // wget_wch retorna se é uma tecla especial (KEY_CODE_YES) ou um caractere comum
        key_type = wget_wch(win, &key);

        if (key_type == KEY_CODE_YES) {
            switch (key) {
                case KEY_LEFT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos > 0) input_pos--;
                    }
                    break;
                case KEY_RIGHT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos < (int)w_len) input_pos++;
                    }
                    break;
                case KEY_UP:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 1;
                    }
                    break;
                case KEY_DOWN:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 0;
                    }
                    break;
                case KEY_BACKSPACE:
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                case KEY_DC: // Tecla DEL física
                    if (input_pos < (int)w_len) {
                        for (int i = input_pos; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                    }
                    break;
                case KEY_MOUSE: {
                    MEVENT event;
                    if (getmouse(&event) == OK) {
                        // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                        int linha_clique_janela = event.y - getbegy(win);
                        int col_clique_janela = event.x - getbegx(win);
                        
                        // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                        int linha_botao = 6;
                        int col_inicio_botao_ok = 9;
                        int col_fim_botao_ok = col_inicio_botao_ok + 13;
                        
                        int col_inicio_botao_cancel = 28;
                        int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                        // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                        if (linha_clique_janela == linha_botao) {
                            
                            // 🌟 CASO 1: Clicou exatamente no YES
                            if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                                botao_focado = 0;
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                    mvwprintw(win, 6, 9, "              ");
                                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 22, "▖");
                                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    confirmado = 1;
                                    break; 
                                }
                            }
                            // 🌟 CASO 2: Clicou exatamente no NO
                            else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                    mvwprintw(win, 6, 28, "             ");
                                    
                                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);


                                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 40, "▖");
                                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    w_buffer[0] = L'\0';
                                    w_len = 0;
                                    confirmado = 1;

                                    delwin(win);
                                    delwin(shadow);
                                    curs_set(0);

                                    return 0;
                                    break;
                                }
                            }
                        }
                    }
                }
                break;
                
            }
        }
        else {
            switch (key) {
                case 10: // Enter (\n)
                case 13: // Carriage Return (\r)
                    if (botao_focado == 0) {
                        mvwprintw(win, 6, 9, "              ");
                        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 22, "▖");
                        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        confirmado = 1;
                        break;
                    } else {
                        mvwprintw(win, 6, 28, "             ");
                                    
                        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 40, "▖");
                        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        w_buffer[0] = L'\0';
                        w_len = 0;
                        confirmado = 1;

                        delwin(win);
                        delwin(shadow);
                        curs_set(0);

                        return 0;
                        break;
                    }
                    break;
                    
                case 27: // ESC
                    mvwprintw(win, 6, 28, "             ");
                                        
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    w_buffer[0] = L'\0';
                    w_len = 0;
                    confirmado = 1;

                    delwin(win);
                    delwin(shadow);
                    curs_set(0);

                    return 0;
                    break;
                    
                case 127: // Backspace emulado como DEL por terminais modernos
                case 8:   // Backspace clássico Ctrl+H
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                default:
                    // Verifica se ainda há espaço no buffer e se é um caractere imprimível válido
                    if (w_len < (max_length - 1) && iswprint(key)) {
                        // Abre espaço para inserção no meio do texto (Shift Right)
                        for (int i = (int)w_len; i >= input_pos; i--) {
                            w_buffer[i + 1] = w_buffer[i];
                        }
                        w_buffer[input_pos] = key;
                        w_len++;
                        input_pos++;
                    }
                    break;
            }
        }
    }            

    delwin(win);
    delwin(shadow);
    curs_set(0);

    // Converte o buffer largo de volta para a string char* UTF-8 de saída
    if (name != NULL) {
        if (w_len == 0) {
            strncpy(name, _("Some State"), max_length);
        } else {
            wcstombs(name, w_buffer, max_length);
        }
    }

    return 1;
}
    



int set_country(char *name, size_t max_length) {
    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 55, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    wchar_t w_buffer[max_length];
    size_t w_len = 0;
    int input_pos = 0;

    // Converte a string de entrada atual (se houver) de char* para wchar_t*
    if (name != NULL && get_visual_width(name) > 0) {
        w_len = mbstowcs(w_buffer, name, max_length - 1);
        if (w_len == (size_t)-1) {
            w_len = 0;
        }
        input_pos = w_len;
    }
    w_buffer[w_len] = L'\0';

    int confirmado = 0;
    wint_t key; // Variável correta para wget_wch (suporta códigos especiais e wchar_t)
    int key_type;

    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Country Name ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
    
    
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));

        wattron(win, COLOR_PAIR(22));
        const char *str1 = _("Enter the Name of the Country");
        mvwprintw(win, 3, 2, "%s:", str1);
        wattroff(win, COLOR_PAIR(22));

        // Exibe a string usando a função de caracteres largos do ncursesw
        wattron(win, COLOR_PAIR(28) | A_REVERSE);
        mvwprintw(win, 4, 2, ">                                                  ");
        mvwaddwstr(win, 4, 4, w_buffer);
        wattroff(win, COLOR_PAIR(28) | A_REVERSE);
        
        // Move o cursor físico para a posição baseada no número de caracteres (e não de bytes)
        wmove(win, 4, 4 + input_pos);
        wnoutrefresh(win);

        doupdate();

                
        // wget_wch retorna se é uma tecla especial (KEY_CODE_YES) ou um caractere comum
        key_type = wget_wch(win, &key);

        if (key_type == KEY_CODE_YES) {
            switch (key) {
                case KEY_LEFT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos > 0) input_pos--;
                    }
                    break;
                case KEY_RIGHT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos < (int)w_len) input_pos++;
                    }
                    break;
                case KEY_UP:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 1;
                    }
                    break;
                case KEY_DOWN:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 0;
                    }
                    break;
                case KEY_BACKSPACE:
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                case KEY_DC: // Tecla DEL física
                    if (input_pos < (int)w_len) {
                        for (int i = input_pos; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                    }
                    break;
                case KEY_MOUSE: {
                    MEVENT event;
                    if (getmouse(&event) == OK) {
                        // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                        int linha_clique_janela = event.y - getbegy(win);
                        int col_clique_janela = event.x - getbegx(win);
                        
                        // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                        int linha_botao = 6;
                        int col_inicio_botao_ok = 9;
                        int col_fim_botao_ok = col_inicio_botao_ok + 13;
                        
                        int col_inicio_botao_cancel = 28;
                        int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                        // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                        if (linha_clique_janela == linha_botao) {
                            
                            // 🌟 CASO 1: Clicou exatamente no YES
                            if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                                botao_focado = 0;
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                    mvwprintw(win, 6, 9, "              ");
                                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 22, "▖");
                                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    confirmado = 1;
                                    break; 
                                }
                            }
                            // 🌟 CASO 2: Clicou exatamente no NO
                            else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                    mvwprintw(win, 6, 28, "             ");
                                    
                                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);


                                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 40, "▖");
                                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    w_buffer[0] = L'\0';
                                    w_len = 0;
                                    confirmado = 1;

                                    delwin(win);
                                    delwin(shadow);
                                    curs_set(0);

                                    return 0;
                                    break;
                                }
                            }
                        }
                    }
                }
                break;
                
            }
        }
        else {
            switch (key) {
                case 10: // Enter (\n)
                case 13: // Carriage Return (\r)
                    if (botao_focado == 0) {
                        mvwprintw(win, 6, 9, "              ");
                        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 22, "▖");
                        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        confirmado = 1;
                        break;
                    } else {
                        mvwprintw(win, 6, 28, "             ");
                                    
                        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 40, "▖");
                        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        w_buffer[0] = L'\0';
                        w_len = 0;
                        confirmado = 1;

                        delwin(win);
                        delwin(shadow);
                        curs_set(0);

                        return 0;
                        break;
                    }
                    break;
                    
                case 27: // ESC
                    mvwprintw(win, 6, 28, "             ");
                                        
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    w_buffer[0] = L'\0';
                    w_len = 0;
                    confirmado = 1;

                    delwin(win);
                    delwin(shadow);
                    curs_set(0);

                    return 0;

                    break;
                    
                case 127: // Backspace emulado como DEL por terminais modernos
                case 8:   // Backspace clássico Ctrl+H
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                default:
                    // Verifica se ainda há espaço no buffer e se é um caractere imprimível válido
                    if (w_len < (max_length - 1) && iswprint(key)) {
                        // Abre espaço para inserção no meio do texto (Shift Right)
                        for (int i = (int)w_len; i >= input_pos; i--) {
                            w_buffer[i + 1] = w_buffer[i];
                        }
                        w_buffer[input_pos] = key;
                        w_len++;
                        input_pos++;
                    }
                    break;
            }
        }
    }            

    delwin(win);
    delwin(shadow);
    curs_set(0);

    // Converte o buffer largo de volta para a string char* UTF-8 de saída
    if (name != NULL) {
        if (w_len == 0) {
            strncpy(name, _("Some Country"), max_length);
        } else {
            wcstombs(name, w_buffer, max_length);
        }
    }

    return 1;
}





int set_elev() {
    char input[10] = "";
    int input_pos = 0;
    int input_str_len = 0;
    int selected = 0;
    int key;

    // Inicializa o buffer com o offset atual
    snprintf(input, sizeof(input), "%.2f", ELEV);
    input_str_len = strlen(input);
    input_pos = input_str_len;

    unsigned short term_w = get_terminal_width();
    unsigned short term_h = get_terminal_height();
    
    int menu_width = 30;
    int menu_height = 10;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    WINDOW *win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    // Inicializa o ncurses para este menu
    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    int col_fechar = getmaxx(win) - 4;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(175);
    
    while (!selected) {
        
        // Limpa e desenha a janela principal
        werase(win);
        wattron(win, COLOR_PAIR(22) | A_DIM);
        box(win, 0, 0);
        wattroff(win, A_DIM);
        
        wattron(win, A_BOLD);

        const char *title = _(" Elevation ");
        mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
                
        mvwprintw(win, 0, col_fechar, "[");
        mvwprintw(win, 0, col_fechar + 2, "]");
    
        wattron(win, A_BOLD);
        mvwprintw(win, 0, col_fechar + 1, "✖");
        wattroff(win, A_BOLD);

        mvwprintw(win, 4, 1, _("Press [Enter] to save"));
        
        mvwprintw(win, 5, 1, _("Press [ESC] to cancel"));
        mvwprintw(win, 2, 1, _("Value: "));
        wattroff(win, COLOR_PAIR(22) | A_DIM);

        // Exibe o texto digitado
        wattron(win, COLOR_PAIR(23) | A_BOLD);
        mvwprintw(win, 2, 8, "%s", input);
        wattroff(win, COLOR_PAIR(23) | A_BOLD);
      
        // Move o cursor físico para a posição exata da edição gráfica
        wmove(win, 2, 8 + input_pos);
        wnoutrefresh(win);

        doupdate();
        
        key = wgetch(win);
        
        switch(key) {
            case 10: // Enter (\n)
            case 13: // Carriage Return (\r)
                {
                    double val = atof(input);
                    ELEV = val;

                    selected = 1;                    
                }
                break;
                
            case 27: // ESC
                delwin(win);
                delwin(shadow);

                curs_set(0);

                return 0;

            case KEY_LEFT:
                if (input_pos > 0) input_pos--;
                break;
                
            case KEY_RIGHT:
                if (input_pos < input_str_len) input_pos++;
                break;
                
            case KEY_BACKSPACE:
            case 127: 
            case 8:   
                if (input_pos > 0) {
                    for (int i = input_pos - 1; i < input_str_len; i++) {
                        input[i] = input[i + 1];
                    }
                    input_str_len--;
                    input_pos--;
                }
                break;
                
            case KEY_DC: // Tecla DEL
                if (input_pos < input_str_len) {
                    for (int i = input_pos; i < input_str_len; i++) {
                        input[i] = input[i + 1];
                    }
                    input_str_len--;
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'
                    
                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            delwin(win);
                            delwin(shadow);

                            curs_set(0);

                            return 0;
                        }
                    }
                }
            }
            break;
            default:
                {
                    int is_valid_char = 0;

                    if (isdigit(key)) {
                        is_valid_char = 1;
                    } 
                    // Regra do sinal de menos: posição 0 E não pode existir outro na string
                    else if (key == '-') {
                        if (input_pos == 0 && strchr(input, '-') == NULL) {
                            is_valid_char = 1;
                        }
                    } 
                    // Regra do ponto/vírgula: só um no texto todo
                    else if (key == '.' || key == ',') {
                        if (strchr(input, '.') == NULL && strchr(input, ',') == NULL) {
                            is_valid_char = 1;
                        }
                    }

                    // Se passou nas validações de caracteres, faz a inserção por deslocamento
                    if (is_valid_char) {
                        if (input_str_len < (int)(sizeof(input) - 1)) {
                            for (int i = input_str_len; i >= input_pos; i--) {
                                input[i + 1] = input[i];
                            }
                            input[input_pos] = (char)key;
                            input_str_len++;
                            input_pos++;
                        }
                    }
                }
                break;
        }
    }    
    delwin(win);
    delwin(shadow);

    curs_set(0);

    return 1;
}








int set_tz() {
    char input[10] = "";
    int input_pos = 0;
    int input_str_len = 0;
    int tz_selected = 0;
    int key;
    int show_error = 0; // Controla a exibição da mensagem de erro

    // Inicializa o buffer com o offset atual
    snprintf(input, sizeof(input), "%.2f", TZ_OFFSET);
    input_str_len = strlen(input);
    input_pos = input_str_len;

    // Obtém as dimensões do terminal
    unsigned short term_w = get_terminal_width();
    unsigned short term_h = get_terminal_height();
    
    // Calcula o tamanho da janela
    int menu_width = 25;
    int menu_height = 8;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    // Cria as janelas
    WINDOW *win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    // Inicializa o ncurses para este menu
    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    int col_fechar = getmaxx(win) - 4;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(175);
    
    while (!tz_selected) {
        
        // Limpa e desenha a janela principal
        werase(win);
        wattron(win, COLOR_PAIR(22) | A_DIM);
        box(win, 0, 0);
        wattroff(win, A_DIM);
        
        wattron(win, A_BOLD);

        const char *title = _(" Enter TZ Offset ");
        mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
                
        mvwprintw(win, 0, col_fechar, "[");
        mvwprintw(win, 0, col_fechar + 2, "]");
    
        wattron(win, A_BOLD);
        mvwprintw(win, 0, col_fechar + 1, "✖");
        wattroff(win, A_BOLD);

        // Desenha as instruções ou mensagem de erro
        if (show_error) {
            wattron(win, COLOR_PAIR(23) | A_BOLD | A_BLINK); 
            mvwprintw(win, 3, 1, _("Error: Max -12 to +14"));
            wattroff(win, COLOR_PAIR(23) | A_BOLD | A_BLINK);
            mvwprintw(win, 4, 1, _("Press [Enter] to save"));
        } else {
            mvwprintw(win, 4, 1, _("Press [Enter] to save"));
        }
        
        mvwprintw(win, 5, 1, _("Press [ESC] to cancel"));
        mvwprintw(win, 2, 1, _("Value: "));
        wattroff(win, COLOR_PAIR(22) | A_DIM);

        // Exibe o texto digitado
        wattron(win, COLOR_PAIR(23) | A_BOLD);
        mvwprintw(win, 2, 8, "%s", input);
        wattroff(win, COLOR_PAIR(23) | A_BOLD);
      
        // Move o cursor físico para a posição exata da edição gráfica
        wmove(win, 2, 8 + input_pos);
        wnoutrefresh(win);

        doupdate();
        
        key = wgetch(win);
        
        switch(key) {
            case 10: // Enter (\n)
            case 13: // Carriage Return (\r)
                {
                    double val = atof(input);
                    // Validação de intervalo matemático real do fuso horário mundial
                    if (val < -12.0 || val > 14.0) {
                        show_error = 1; // Ativa o aviso de erro na tela
                    } else {
                        TZ_OFFSET = val;
                        tz_selected = 1;
                    }
                }
                break;
                
            case 27: // ESC
                delwin(win);
                delwin(shadow);

                curs_set(0);

                return 0;

            case KEY_LEFT:
                if (input_pos > 0) input_pos--;
                break;
                
            case KEY_RIGHT:
                if (input_pos < input_str_len) input_pos++;
                break;
                
            case KEY_BACKSPACE:
            case 127: 
            case 8:   
                if (input_pos > 0) {
                    for (int i = input_pos - 1; i < input_str_len; i++) {
                        input[i] = input[i + 1];
                    }
                    input_str_len--;
                    input_pos--;
                    show_error = 0; // Reseta o aviso de erro quando o usuário edita
                }
                break;
                
            case KEY_DC: // Tecla DEL
                if (input_pos < input_str_len) {
                    for (int i = input_pos; i < input_str_len; i++) {
                        input[i] = input[i + 1];
                    }
                    input_str_len--;
                    show_error = 0;
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'
                    
                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            delwin(win);
                            delwin(shadow);

                            curs_set(0);

                            return 0;
                        }
                    }
                }
            }
            break;
            default:
                {
                    int is_valid_char = 0;

                    if (isdigit(key)) {
                        is_valid_char = 1;
                    } 
                    // Regra do sinal de menos: posição 0 E não pode existir outro na string
                    else if (key == '-') {
                        if (input_pos == 0 && strchr(input, '-') == NULL) {
                            is_valid_char = 1;
                        }
                    } 
                    // Regra do ponto/vírgula: só um no texto todo
                    else if (key == '.' || key == ',') {
                        if (strchr(input, '.') == NULL && strchr(input, ',') == NULL) {
                            is_valid_char = 1;
                        }
                    }

                    // Se passou nas validações de caracteres, faz a inserção por deslocamento
                    if (is_valid_char) {
                        if (input_str_len < (int)(sizeof(input) - 1)) {
                            for (int i = input_str_len; i >= input_pos; i--) {
                                input[i + 1] = input[i];
                            }
                            input[input_pos] = (char)key;
                            input_str_len++;
                            input_pos++;
                            show_error = 0; // Limpa o erro se o usuário estiver digitando
                        }
                    }
                }
                break;
        }
    }    
    delwin(win);
    delwin(shadow);

    curs_set(0);

    return 1;
}



int set_dst() {
    char dsts[3][10];
    int dst_count = 3;
    snprintf(dsts[0], 10, " %s ", _("Auto"));
    snprintf(dsts[1], 10, " %s ", _("No  "));
    snprintf(dsts[2], 10, " %s ", _("Yes "));
    
    // Get tersecal dimensions
    unsigned short term_w = get_terminal_width();
    unsigned short term_h = get_terminal_height();
    
    // Calculate window size for country menu
    int menu_width = 26;
    int menu_height = 8;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    // Create windows
    WINDOW *win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *dst_shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    int selected_dst_index = 0;  // This tracks the actual index in the array
    int dst_scroll_offset = 0;   // This tracks which item is at the top of the visible list
    int max_display_items = menu_height - 2;  // Adjust for title and borders

    werase(dst_shadow);
    wattron(dst_shadow, COLOR_PAIR(24));
    box(dst_shadow, 0, 0);
    wattroff(dst_shadow, COLOR_PAIR(24));
    wnoutrefresh(dst_shadow);
    
    // Initialize ncurses for this menu
    nodelay(win, FALSE);
    keypad(win, TRUE);
    //curs_set(0);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);
    
    int dst_selected = 0;
    int key;

    int col_fechar = getmaxx(win) - 4;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(175);
    
    while (!dst_selected) {
        
        // Clear and redraw main menu
        werase(win);
        wattron(win, COLOR_PAIR(22) | A_DIM);
        box(win, 0, 0);        
        wattroff(win, COLOR_PAIR(22) | A_DIM);

        wattron(win, COLOR_PAIR(22) | A_BOLD);
        const char *title = _(" Select DST ");
        mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
        wattroff(win, COLOR_PAIR(22) | A_BOLD);

        mvwprintw(win, 0, col_fechar, "[");
        mvwprintw(win, 0, col_fechar + 2, "]");
    
        wattron(win, A_BOLD);
        mvwprintw(win, 0, col_fechar + 1, "✖");
        wattroff(win, A_BOLD);

        for (int i = 0; i < max_display_items; i++) {
            int item_index = i + dst_scroll_offset;
            if (item_index < dst_count) {
                int attr = (item_index == selected_dst_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                wattron(win, attr);
                mvwprintw(win, i + 2, 0 + (menu_width - get_visual_width(dsts[item_index]) - 2) / 2, " %s ", dsts[item_index]);
                wattroff(win, attr);
            }
        }
        wnoutrefresh(win);

        doupdate();
        
        key = wgetch(win);
        
        // Handle letter jumping
        if (isalpha(key)) {
            int new_index = find_first_item_with_letter((const char**)dsts, dst_count, selected_dst_index, key);
            if (new_index != selected_dst_index) {
                selected_dst_index = new_index;
                // Adjust scroll offset to keep selected item visible
                if (selected_dst_index < dst_scroll_offset) {
                    dst_scroll_offset = selected_dst_index;
                } else if (selected_dst_index >= dst_scroll_offset + max_display_items) {
                    dst_scroll_offset = selected_dst_index - max_display_items + 1;
                }
                continue; // Skip the normal key processing
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_dst_index > 0) {
                    selected_dst_index--;
                    // Adjust scroll offset if needed
                    if (selected_dst_index < dst_scroll_offset) {
                        dst_scroll_offset = selected_dst_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_dst_index < dst_count - 1) {
                    selected_dst_index++;
                    // Adjust scroll offset if needed
                    if (selected_dst_index >= dst_scroll_offset + max_display_items) {
                        dst_scroll_offset = selected_dst_index - max_display_items + 1;
                    }
                }
                break;
            case 10: // Enter
                dst_selected = 1;
                break;
            case 27: // ESC
                // Cleanup and return
                //free_string_array(dsts, dst_count);
                delwin(win);
                delwin(dst_shadow);
                return 0;

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(win);
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'
                    
                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            delwin(win);
                            delwin(dst_shadow);
                            return 0;
                        }
                    }
                }
            }
            break;
        }
    }
    
    // Get the selected country
    char *selected_dst = dsts[selected_dst_index];

    if (strcmp(selected_dst, _("Yes ")) == 0) {
        DST = 1; 
    }
    else if (strcmp(selected_dst, _("No  ")) == 0) {
        DST = 0; 
    }
    else {
        DST = -1;
    }

    delwin(win);
    delwin(dst_shadow);

    return 1;

}



int set_file_name(char *name, size_t max_length) {
    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 55, w_height = 10;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    wchar_t w_buffer[max_length];
    size_t w_len = 0;
    int input_pos = 0;

    // Converte a string de entrada atual (se houver) de char* para wchar_t*
    if (name != NULL && get_visual_width(name) > 0) {
        w_len = mbstowcs(w_buffer, name, max_length - 1);
        if (w_len == (size_t)-1) {
            w_len = 0;
        }
        input_pos = w_len;
    }
    w_buffer[w_len] = L'\0';

    int confirmado = 0;
    wint_t key; // Variável correta para wget_wch (suporta códigos especiais e wchar_t)
    int key_type;

    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Exporting To .csv File ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 22, "▖");
        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 6, 40, "▖");
        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
    
    
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));

        wattron(win, COLOR_PAIR(22));
        const char *str1 = _("Enter the File Name");
        mvwprintw(win, 3, 2, "%s:", str1);
        wattroff(win, COLOR_PAIR(22));

        // Exibe a string usando a função de caracteres largos do ncursesw
        wattron(win, COLOR_PAIR(28) | A_REVERSE);
        mvwprintw(win, 4, 2, ">                                                  ");
        mvwaddwstr(win, 4, 4, w_buffer);
        wattroff(win, COLOR_PAIR(28) | A_REVERSE);
        
        // Move o cursor físico para a posição baseada no número de caracteres (e não de bytes)
        wmove(win, 4, 4 + input_pos);
        wnoutrefresh(win);

        doupdate();

                
        // wget_wch retorna se é uma tecla especial (KEY_CODE_YES) ou um caractere comum
        key_type = wget_wch(win, &key);

        if (key_type == KEY_CODE_YES) {
            switch (key) {
                case KEY_LEFT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos > 0) input_pos--;
                    }
                    break;
                case KEY_RIGHT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos < (int)w_len) input_pos++;
                    }
                    break;
                case KEY_UP:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 1;
                    }
                    break;
                case KEY_DOWN:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 0;
                    }
                    break;
                case KEY_BACKSPACE:
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                case KEY_DC: // Tecla DEL física
                    if (input_pos < (int)w_len) {
                        for (int i = input_pos; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                    }
                    break;
                case KEY_MOUSE: {
                    MEVENT event;
                    if (getmouse(&event) == OK) {
                        // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                        int linha_clique_janela = event.y - getbegy(win);
                        int col_clique_janela = event.x - getbegx(win);
                        
                        // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                        int linha_botao = 6;
                        int col_inicio_botao_ok = 9;
                        int col_fim_botao_ok = col_inicio_botao_ok + 13;
                        
                        int col_inicio_botao_cancel = 28;
                        int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                        // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                        if (linha_clique_janela == linha_botao) {
                            
                            // 🌟 CASO 1: Clicou exatamente no YES
                            if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                                botao_focado = 0;
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                    mvwprintw(win, 6, 9, "              ");
                                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 22, "▖");
                                    mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    confirmado = 1;
                                    break; 
                                }
                            }
                            // 🌟 CASO 2: Clicou exatamente no NO
                            else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                    mvwprintw(win, 6, 28, "             ");
                                    
                                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);


                                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 6, 40, "▖");
                                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    w_buffer[0] = L'\0';
                                    w_len = 0;
                                    confirmado = 1;
                                    break;
                                }
                            }
                        }
                    }
                }
                break;
                
            }
        }
        else {
            switch (key) {
                case 10: // Enter (\n)
                case 13: // Carriage Return (\r)
                    if (botao_focado == 0) {
                        mvwprintw(win, 6, 9, "              ");
                        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 7, 10, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 6, 9, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 22, "▖");
                        mvwprintw(win, 7, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        confirmado = 1;
                        break;
                    } else {
                        mvwprintw(win, 6, 28, "             ");
                                    
                        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 6, 40, "▖");
                        mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        w_buffer[0] = L'\0';
                        w_len = 0;
                        confirmado = 1;
                        break;
                    }
                    break;
                    
                case 27: // ESC
                    mvwprintw(win, 6, 28, "             ");
                                        
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 29, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 6, 28, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 6, 40, "▖");
                    mvwprintw(win, 7, 29,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    w_buffer[0] = L'\0';
                    w_len = 0;
                    confirmado = 1;
                    break;
                    
                case 127: // Backspace emulado como DEL por terminais modernos
                case 8:   // Backspace clássico Ctrl+H
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                default:
                    // Verifica se ainda há espaço no buffer e se é um caractere imprimível válido
                    if (w_len < (max_length - 1) && iswprint(key)) {
                        // Abre espaço para inserção no meio do texto (Shift Right)
                        for (int i = (int)w_len; i >= input_pos; i--) {
                            w_buffer[i + 1] = w_buffer[i];
                        }
                        w_buffer[input_pos] = key;
                        w_len++;
                        input_pos++;
                    }
                    break;
            }
        }
    }            

    delwin(win);
    delwin(shadow);
    curs_set(0);

    // Converte o buffer largo de volta para a string char* UTF-8 de saída
    if (name != NULL) {
        if (w_len == 0) {
            strncpy(name, _("primary_directions"), max_length);
        } else {
            wcstombs(name, w_buffer, max_length);
        }
    }

    return 1;
}






int set_chart_name(char *name, size_t max_length) {
    unsigned short term_w = 80, term_h = 24;
    getmaxyx(stdscr, term_h, term_w);
    
    int w_width = 58, w_height = 12;
    WINDOW *win = newwin(w_height, w_width, (term_h - w_height)/2, (term_w - w_width)/2);
    WINDOW *shadow = newwin(w_height, w_width, (term_h - w_height)/2 + 1, (term_w - w_width)/2 + 1);
    
    wchar_t w_buffer[max_length];
    size_t w_len = 0;
    int input_pos = 0;

    // Converte a string de entrada atual (se houver) de char* para wchar_t*
    if (name != NULL && get_visual_width(name) > 0) {
        w_len = mbstowcs(w_buffer, name, max_length - 1);
        if (w_len == (size_t)-1) {
            w_len = 0;
        }
        input_pos = w_len;
    }
    w_buffer[w_len] = L'\0';

    int confirmado = 0;
    wint_t key; // Variável correta para wget_wch (suporta códigos especiais e wchar_t)
    int key_type;

    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(1);

    int botao_focado = 0;

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    while (!confirmado) {
        werase(shadow);
        wattron(shadow, COLOR_PAIR(24)); 
        box(shadow, 0, 0);
        wattroff(shadow, COLOR_PAIR(24));
        wnoutrefresh(shadow);

        werase(win);
        wattron(win, COLOR_PAIR(22));
        wbkgd(win, COLOR_PAIR(22) | FLAGS);
        box(win, 0, 0);
        
        wattron(win, A_BOLD);
        const char *title = _(" Chart's Name ");
        mvwprintw(win, 0, (w_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);

        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_confirm);
        mvwprintw(win, 7, 9, _("[  CONFIRM  ]"));
        wattroff(win, attr_confirm);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 7, 22, "▖");
        mvwprintw(win, 8, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));

        // Botão CANCEL
        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
        wattron(win, attr_cancel);
        mvwprintw(win, 7, 30, _("[  CANCEL  ]"));
        wattroff(win, attr_cancel);

        wattron(win, COLOR_PAIR(57));
        mvwprintw(win, 7, 42, "▖");
        mvwprintw(win, 8, 31,    "▀▀▀▀▀▀▀▀▀▀▀▘");
        wattroff(win, COLOR_PAIR(57));
    
    
        mvwprintw(win, w_height - 1, 3, _("[ESC] to cancel."));

        wattron(win, COLOR_PAIR(22));
        const char *str1 = _("Enter the Name for your Chart");
        mvwprintw(win, 3, 2, "%s:", str1);
        wattroff(win, COLOR_PAIR(22));

        // Exibe a string usando a função de caracteres largos do ncursesw
        wattron(win, COLOR_PAIR(28) | A_REVERSE);
        mvwprintw(win, 4, 2, ">                                                  ");
        mvwaddwstr(win, 4, 4, w_buffer);
        wattroff(win, COLOR_PAIR(28) | A_REVERSE);
        
        // Move o cursor físico para a posição baseada no número de caracteres (e não de bytes)
        wmove(win, 4, 4 + input_pos);
        wnoutrefresh(win);

        doupdate();

                
        // wget_wch retorna se é uma tecla especial (KEY_CODE_YES) ou um caractere comum
        key_type = wget_wch(win, &key);

        if (key_type == KEY_CODE_YES) {
            switch (key) {
                case KEY_LEFT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos > 0) input_pos--;
                    }
                    break;
                case KEY_RIGHT:
                    if (botao_focado <= 1 ) {
                        // Alterna o foco entre os dois botões (0 vira 1, 1 vira 0)
                        botao_focado = 1 - botao_focado;
                    }
                    else {
                        if (input_pos < (int)w_len) input_pos++;
                    }
                    break;
                case KEY_UP:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 1;
                    }
                    break;
                case KEY_DOWN:
                    if (botao_focado <= 1 ) {
                        botao_focado = 2;
                    }
                    else {
                        botao_focado = 0;
                    }
                    break;
                case KEY_BACKSPACE:
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                case KEY_DC: // Tecla DEL física
                    if (input_pos < (int)w_len) {
                        for (int i = input_pos; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                    }
                    break;
                case KEY_MOUSE: {
                    MEVENT event;
                    if (getmouse(&event) == OK) {
                        // 1. Descobre a linha e a coluna onde o mouse clicou EM RELAÇÃO À JANELA win
                        int linha_clique_janela = event.y - getbegy(win);
                        int col_clique_janela = event.x - getbegx(win);
                        
                        // 2. Define matematicamente as coordenadas exatas onde o botão "OK" reside
                        int linha_botao = 7;
                        int col_inicio_botao_ok = 9;
                        int col_fim_botao_ok = col_inicio_botao_ok + 13;
                        
                        int col_inicio_botao_cancel = 30;
                        int col_fim_botao_cancel = col_inicio_botao_cancel + 12;

                        // 3. Verifica se o clique acertou a "caixa" (bounding box) do botão OK
                        if (linha_clique_janela == linha_botao) {
                            
                            // 🌟 CASO 1: Clicou exatamente no YES
                            if (col_clique_janela >= col_inicio_botao_ok && col_clique_janela < col_fim_botao_ok) {                        
                                botao_focado = 0;
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                                    mvwprintw(win, 7, 9, "              ");
                                    int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 8, 10, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_confirm);
                                    mvwprintw(win, 7, 9, _("[  CONFIRM  ]"));
                                    wattroff(win, attr_confirm);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 7, 22, "▖");
                                    mvwprintw(win, 8, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    confirmado = 1;
                                    break; 
                                }
                            }
                            // 🌟 CASO 2: Clicou exatamente no NO
                            else if (col_clique_janela >= col_inicio_botao_cancel && col_clique_janela < col_fim_botao_cancel) { 
                                if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) { 
                                    mvwprintw(win, 7, 30, "             ");
                                    
                                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 8, 31, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);


                                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                                    wattron(win, attr_cancel);
                                    mvwprintw(win, 7, 30, _("[  CANCEL  ]"));
                                    wattroff(win, attr_cancel);
                        
                                    wattron(win, COLOR_PAIR(57));
                                    mvwprintw(win, 7, 42, "▖");
                                    mvwprintw(win, 8, 31,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                                    wattroff(win, COLOR_PAIR(57));

                                    wnoutrefresh(win);
                                    doupdate();
                                    napms(125);

                                    w_buffer[0] = L'\0';
                                    w_len = 0;
                                    confirmado = 1;

                                    delwin(win);
                                    delwin(shadow);
                                    curs_set(0);

                                    return 0;
                                }
                            }
                        }
                    }
                }
                break;
                
            }
        }
        else {
            switch (key) {
                case 10: // Enter (\n)
                case 13: // Carriage Return (\r)
                    if (botao_focado == 0) {
                        mvwprintw(win, 7, 9, "              ");
                        int attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 8, 10, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_confirm = (botao_focado == 0) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_confirm);
                        mvwprintw(win, 7, 9, _("[  CONFIRM  ]"));
                        wattroff(win, attr_confirm);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 7, 22, "▖");
                        mvwprintw(win, 8, 10,    "▀▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        confirmado = 1;
                        break;
                    } else {
                        mvwprintw(win, 7, 30, "             ");
                                    
                        int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 8, 31, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                        wattron(win, attr_cancel);
                        mvwprintw(win, 7, 30, _("[  CANCEL  ]"));
                        wattroff(win, attr_cancel);
            
                        wattron(win, COLOR_PAIR(57));
                        mvwprintw(win, 7, 42, "▖");
                        mvwprintw(win, 8, 31,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                        wattroff(win, COLOR_PAIR(57));

                        wnoutrefresh(win);
                        doupdate();
                        napms(125);

                        w_buffer[0] = L'\0';
                        w_len = 0;
                        confirmado = 1;

                        delwin(win);
                        delwin(shadow);
                        curs_set(0);

                        return 0;
                    }
                    break;
                    
                case 27: // ESC
                    mvwprintw(win, 7, 30, "             ");
                                        
                    int attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 8, 31, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    attr_cancel = (botao_focado == 1) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(23);
                    wattron(win, attr_cancel);
                    mvwprintw(win, 7, 30, _("[  CANCEL  ]"));
                    wattroff(win, attr_cancel);

                    wattron(win, COLOR_PAIR(57));
                    mvwprintw(win, 7, 42, "▖");
                    mvwprintw(win, 8, 31,    "▀▀▀▀▀▀▀▀▀▀▀▘");
                    wattroff(win, COLOR_PAIR(57));

                    wnoutrefresh(win);
                    doupdate();
                    napms(125);

                    w_buffer[0] = L'\0';
                    w_len = 0;
                    confirmado = 1;

                    delwin(win);
                    delwin(shadow);
                    curs_set(0);

                    return 0;

                    break;
                    
                case 127: // Backspace emulado como DEL por terminais modernos
                case 8:   // Backspace clássico Ctrl+H
                    if (input_pos > 0) {
                        for (int i = input_pos - 1; i < (int)w_len; i++) {
                            w_buffer[i] = w_buffer[i + 1];
                        }
                        w_len--;
                        input_pos--;
                    }
                    break;
                    
                default:
                    // Verifica se ainda há espaço no buffer e se é um caractere imprimível válido
                    if (w_len < (max_length - 1) && iswprint(key)) {
                        // Abre espaço para inserção no meio do texto (Shift Right)
                        for (int i = (int)w_len; i >= input_pos; i--) {
                            w_buffer[i + 1] = w_buffer[i];
                        }
                        w_buffer[input_pos] = key;
                        w_len++;
                        input_pos++;
                    }
                    break;
            }
        }
    }            

    delwin(win);
    delwin(shadow);
    curs_set(0);

    // Converte o buffer largo de volta para a string char* UTF-8 de saída
    if (name != NULL) {
        if (w_len == 0) {
            strncpy(name, _("Unnamed Chart"), max_length);
        } else {
            wcstombs(name, w_buffer, max_length);
        }
    }

    return 1;
}

#define MAX_LINHA_TAM 4096

static inline bool is_topic_index_line(const char *s) {
    return (strncmp(s, "Index ", 6) == 0 &&
            isdigit((unsigned char)s[6]) &&
            isdigit((unsigned char)s[7]) &&
            s[8] == ':');
}

int *get_topics_grep(char ***lines, int *line_count, char *file) {
    if (file == NULL || strlen(file) == 0) {
        *line_count = 0;
        return NULL;
    }

    // Abre o arquivo diretamente pelo C (sem popen)
    FILE *fp = fopen(file, "r");
    if (fp == NULL) {
        fprintf(stderr, "Erro ao abrir o arquivo %s\n", file);
        *line_count = 0;
        return NULL;
    }

    // regex_t regex;
    // int re_status = regcomp(&regex, "^Index [0-9][0-9]:", REG_EXTENDED);
    // if (re_status != 0) {
    //     fclose(fp);
    //     *line_count = 0;
    //     return NULL;
    // }

    char buffer[MAX_LINHA_TAM];
    int *indices = NULL;
    int contador = 0;
    int numero_linha_atual = 0;

    // Lê o arquivo linha por linha
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        numero_linha_atual++; // Controla o número da linha nativamente
        
        // Executa a busca da regex na linha atual
        //if (regexec(&regex, buffer, 0, NULL, 0) == 0) {
        if (is_topic_index_line(buffer)) {
            // Remove o '\n' do fim da linha
            buffer[strcspn(buffer, "\n")] = '\0';

            // Aloca o índice (número da linha atual do arquivo)
            int *temp_indices = realloc(indices, (contador + 1) * sizeof(int));
            if (temp_indices == NULL) break;
            indices = temp_indices;
            indices[contador] = numero_linha_atual;

            // Aloca espaço no array de strings
            char **temp_lines = realloc(*lines, (contador + 1) * sizeof(char*));
            if (temp_lines == NULL) break;
            *lines = temp_lines;

            // Copia o conteúdo inteiro da linha encontrada
            (*lines)[contador] = malloc(strlen(buffer) + 1);
            if ((*lines)[contador] != NULL) {
                strcpy((*lines)[contador], buffer);
            }
            contador++;
        }
    }

    // Libera a memória da regex e fecha o arquivo
    //regfree(&regex);
    fclose(fp);

    *line_count = contador;
    return indices;
}


int *get_topics_grep_split(char ***lines, int *line_count, char *file, int max_width) {
    if (file == NULL || strlen(file) == 0) {
        *line_count = 0;
        return NULL;
    }

    // Abre o arquivo diretamente pelo C (sem popen)
    FILE *fp = fopen(file, "r");
    if (fp == NULL) {
        fprintf(stderr, "Erro ao abrir o arquivo %s\n", file);
        *line_count = 0;
        return NULL;
    }

    // regex_t regex;
    // int re_status = regcomp(&regex, "^Index [0-9][0-9]:", REG_EXTENDED);
    // if (re_status != 0) {
    //     fclose(fp);
    //     *line_count = 0;
    //     return NULL;
    // }

    char raw_buffer[MAX_LINHA_TAM];
    int *indices = NULL;
    int contador = 0;
    int numero_linha_atual = 0;

   

    // Lê o arquivo linha por linha
    while (fgets(raw_buffer, sizeof(raw_buffer), fp) != NULL) {
        bool sair = false;

        char** line_split;
        int num_lines = 0;
        
        line_split = split_lines_wrap(raw_buffer, &num_lines, max_width);

                       
        for (int j = 0; j < num_lines; j++) {
            numero_linha_atual++;
            
            char *buffer = line_split[j];

            // Executa a busca da regex na linha atual
            //if (regexec(&regex, buffer, 0, NULL, 0) == 0) {
            if (is_topic_index_line(buffer)) {
                // Remove o '\n' do fim da linha
                buffer[strcspn(buffer, "\n")] = '\0';

                // Aloca o índice (número da linha atual do arquivo)
                int *temp_indices = realloc(indices, (contador + 1) * sizeof(int));
                if (temp_indices == NULL) {
                    sair = true;
                    break;
                }
                indices = temp_indices;
                indices[contador] = numero_linha_atual;

                // Aloca espaço no array de strings
                char **temp_lines = realloc(*lines, (contador + 1) * sizeof(char*));
                if (temp_lines == NULL) {
                    sair = true;
                    break;
                }
                *lines = temp_lines;

                // Copia o conteúdo inteiro da linha encontrada
                (*lines)[contador] = malloc(strlen(buffer) + 1);
                if ((*lines)[contador] != NULL) {
                    strcpy((*lines)[contador], buffer);
                }
                contador++;
            }
            if (sair) break;
            
        }
        for (int i = 0; i < num_lines; i++) {
            free(line_split[i]);
        }
        free(line_split);
    }

    // Libera a memória da regex e fecha o arquivo
    //regfree(&regex);
    fclose(fp);

    *line_count = contador;
    return indices;
}




int select_topic(char *file, int max_width) {
           
    // Get list of countries
    char **topics = NULL;
    int *indices;
    int topic_count = 0;
    
    indices = get_topics_grep_split(&topics, &topic_count, file, max_width);
    
    if (topic_count == 0) {
        return -1; 
    }

    
    // Get terminal dimensions
    unsigned short term_w = get_terminal_width();
    unsigned short term_h = get_terminal_height();
    
    // Calculate window size for country menu
    int menu_width = 77;
    int menu_height = 15;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    // Create windows
    WINDOW *win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    // Country selection variables
    int selected_topic_index = 0;  // This tracks the actual index in the array
    int topic_scroll_offset = 0;   // This tracks which item is at the top of the visible list
    int max_display_items = menu_height - 2;  // Adjust for title and borders
    
    // Initialize ncurses for this menu
    nodelay(win, FALSE);
    keypad(win, TRUE);
    curs_set(0);
    
    int topic_selected = 0;
    int key;

    wbkgd(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    wbkgd(win, COLOR_PAIR(22) | FLAGS);

    int col_fechar = getmaxx(win) - 4;

    mvwprintw(win, 0, col_fechar, "[");
    mvwprintw(win, 0, col_fechar + 2, "]");

    wattron(win, A_BOLD);
    mvwprintw(win, 0, col_fechar + 1, "✖");
    wattroff(win, A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(166);

    drag_and_drop_on();
        
    while (!topic_selected) {

        werase(win);
        wattron(win, COLOR_PAIR(22) | A_DIM);
        box(win, 0, 0);        
        
        wattroff(win, COLOR_PAIR(22) | A_DIM);
        
        wattron(win, A_BOLD);
        const char *title = _(" Select a Topic ");
        mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
        
        mvwprintw(win, 0, col_fechar, "[");
        mvwprintw(win, 0, col_fechar + 2, "]");
    
        wattron(win, A_BOLD);
        mvwprintw(win, 0, col_fechar + 1, "✖");
        wattroff(win, A_BOLD);
        
        for (int i = 0; i < max_display_items; i++) {
            int item_index = i + topic_scroll_offset;
            if (item_index < topic_count) {
                int attr = (item_index == selected_topic_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                wattron(win, attr);
                mvwprintw(win, i + 1, 1, " %s%*s ", topics[item_index], (menu_width - 7) - get_visual_width(topics[item_index]), " ");
                wattroff(win, attr);
            }
        }
        int altura_barra = max_display_items - 2;

        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar3(win, topic_scroll_offset, topic_count, max_display_items, altura_barra, 1);
        wattroff(win, COLOR_PAIR(28) | flag);

        mvwaddstr(win, 1, menu_width - 2, "▲");
        mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");

        wnoutrefresh(win);

        doupdate();
        
        key = wgetch(win);
        
        // Handle letter jumping
        if (isalpha(key)) {
            int new_index = find_first_item_with_letter_offset((const char**)topics, topic_count, selected_topic_index, key, 9);
            if (new_index != selected_topic_index) {
                selected_topic_index = new_index;
                // Adjust scroll offset to keep selected item visible
                if (selected_topic_index < topic_scroll_offset) {
                    topic_scroll_offset = selected_topic_index;
                } else if (selected_topic_index >= topic_scroll_offset + max_display_items) {
                    topic_scroll_offset = selected_topic_index - max_display_items + 1;
                }
                continue; // Skip the normal key processing
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_topic_index > 0) {
                    selected_topic_index--;
                    // Adjust scroll offset if needed
                    if (selected_topic_index < topic_scroll_offset) {
                        topic_scroll_offset = selected_topic_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_topic_index < topic_count - 1) {
                    selected_topic_index++;
                    // Adjust scroll offset if needed
                    if (selected_topic_index >= topic_scroll_offset + max_display_items) {
                        topic_scroll_offset = selected_topic_index - max_display_items + 1;
                    }
                }
                break;
            case 10: // Enter
                topic_selected = 1;
                break;

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    int start_x_absoluto = getbegx(win);
                    int end_x_absoluto = start_x_absoluto + getmaxx(win) - 1;
                    
                    int linha_clique_janela = event.y - getbegy(win);
                    int offset_inicio_dados = 1; // As opções começam na linha 1 devido à borda superior
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;

                    int col_clique_janela = event.x - getbegx(win) - 1;
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(win) + (getmaxx(win) - 2);
                    
                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            if (topic_count > 0) {
                                for (int i = 0; i < topic_count; i++) {
                                    free(topics[i]);
                                }
                                free(topics);                    
                                free(indices);
                            }
                            
                            delwin(win);
                            delwin(shadow);

                            drag_and_drop_off();
                            return 0;
                        }
                        
                    }
                    else if (linha_clique_janela == 0 && col_clique_janela < col_inicio_fechar) {

                    }           
                    
                    

                    
                    // --- CLIQUE NA SETA PARA CIMA (▲) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == 1) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            // Define temporariamente a janela como não-bloqueante para checar o release
                            nodelay(win, TRUE); 
                            
                            while (1) {
                                if (topic_scroll_offset > 0) {
                                    topic_scroll_offset--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado

                                    if (selected_topic_index > 0) {
                                        selected_topic_index--;
                                        // Adjust scroll offset if needed
                                        if (selected_topic_index < topic_scroll_offset) {
                                            topic_scroll_offset = selected_topic_index;
                                        }
                                    }
                                    
                                    werase(win);
                                    wattron(win, COLOR_PAIR(22) | A_DIM);
                                    box(win, 0, 0);        
                                    
                                    wattroff(win, COLOR_PAIR(22) | A_DIM);
                                    
                                    wattron(win, A_BOLD);
                                    const char *title = _(" Select a Topic ");
                                    mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(win, A_BOLD);
                                    
                                    mvwprintw(win, 0, col_fechar, "[");
                                    mvwprintw(win, 0, col_fechar + 2, "]");
                                
                                    wattron(win, A_BOLD);
                                    mvwprintw(win, 0, col_fechar + 1, "✖");
                                    wattroff(win, A_BOLD);
                                    
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + topic_scroll_offset;
                                        if (item_index < topic_count) {
                                            int attr = (item_index == selected_topic_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", topics[item_index], (menu_width - 7) - get_visual_width(topics[item_index]), " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, topic_scroll_offset, topic_count, max_display_items, altura_barra, 1);
                                    
                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();
                                }
                                
                                // Pausa curta (em microssegundos) para controlar a velocidade da rolagem
                                napms(80); 

                                // Verifica se há um novo evento de mouse indicando o RELEASE
                                int ch_check = wgetch(win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break; // O usuário soltou o botão, para a rolagem!
                                        }
                                    }
                                }
                            }
                            nodelay(win, FALSE); // Restaura o modo bloqueante original
                        }
                    }
                    
                    // --- CLIQUE NA SETA PARA BAIXO (▼) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == menu_height - 2) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            nodelay(win, TRUE);
                            
                            while (1) {
                                if (topic_scroll_offset < topic_count - max_display_items) {
                                    topic_scroll_offset++;

                                    if (selected_topic_index < topic_count - 1) {
                                        selected_topic_index++;
                                        // Adjust scroll offset if needed
                                        if (selected_topic_index >= topic_scroll_offset + max_display_items) {
                                            topic_scroll_offset = selected_topic_index - max_display_items + 1;
                                        }
                                    }
                                    
                                    werase(win);
                                    wattron(win, COLOR_PAIR(22) | A_DIM);
                                    box(win, 0, 0);        
                                    
                                    wattroff(win, COLOR_PAIR(22) | A_DIM);
                                    
                                    wattron(win, A_BOLD);
                                    const char *title = _(" Select a Topic ");
                                    mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(win, A_BOLD);
                                    
                                    mvwprintw(win, 0, col_fechar, "[");
                                    mvwprintw(win, 0, col_fechar + 2, "]");
                                
                                    wattron(win, A_BOLD);
                                    mvwprintw(win, 0, col_fechar + 1, "✖");
                                    wattroff(win, A_BOLD);
                                    
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + topic_scroll_offset;
                                        if (item_index < topic_count) {
                                            int attr = (item_index == selected_topic_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", topics[item_index], (menu_width - 7) - get_visual_width(topics[item_index]), " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, topic_scroll_offset, topic_count, max_display_items, altura_barra, 1);
                                    
                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();
                                } else {
                                    break; // Chegou ao fim do arquivo
                                }
                                
                                napms(80); // Velocidade da rolagem (80 milissegundos)

                                int ch_check = wgetch(win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                    }
                                }
                            }
                            nodelay(win, FALSE);
                        }
                    }
                  
                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    else if (event.x == col_scrollbar_absoluta) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(win, TRUE);

                            int posicao_relativa_tela = selected_topic_index - topic_scroll_offset;
                            if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                                posicao_relativa_tela = 0; // Fallback de segurança
                            }


                            
                            // --- DETECÇÃO DO TRILHO (O SEGREDO PARA EVITAR O SALTO) ---
                            int max_scroll_y = topic_count - max_display_items;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // Calcula exatamente qual é a linha visual atual do trilho na tela
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && max_display_items > 1) {
                                linha_trilho_atual = (topic_scroll_offset * (altura_barra)) / max_scroll_y;
                            }
                            // Ajusta para a coordenada interna da janela (considerando o offset inicial 2)
                            int linha_trilho_janela = linha_trilho_atual + 1;

                            // Se o clique foi EXATAMENTE em cima do trilho, entramos no modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            
                            // Guarda a posição inicial do clique para calcular o deslocamento (delta)
                            int linha_inicial_mouse = linha_clique_janela;
                            int scroll_offset_original = topic_scroll_offset;

                            while (1) {
                                int novo_offset = topic_scroll_offset;

                                if (modo_arrasto_trilho) {
                                    // MODO ARRASTO RELATIVO: Move proporcionalmente ao movimento da mão do usuário
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if (max_display_items > 1 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (altura_barra);
                                        novo_offset = scroll_offset_original + delta_scroll;
                                    }
                                } else {
                                    // MODO CLIQUE ABSOLUTO: Mantém o comportamento de teleportar se clicar fora do trilho
                                    int offset_inicio_barra = 1; 
                                    int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_display_items) {                            
                                        if (max_display_items > 1 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (altura_barra);                                
                                        }
                                    }
                                }

                                // Limita os valores para não estourar os limites do arquivo
                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (topic_scroll_offset != novo_offset) {
                                    topic_scroll_offset = novo_offset;

                                    selected_topic_index = topic_scroll_offset + posicao_relativa_tela;

                                    // 3. Proteções para não estourar os limites do vetor de opções
                                    if (selected_topic_index >= topic_count) {
                                        selected_topic_index = topic_count - 1;
                                        
                                        // Se o ajuste forçado jogar a seleção para fora da tela, recalcula o scroll
                                        if (selected_topic_index < topic_scroll_offset) {
                                            topic_scroll_offset = selected_topic_index - max_display_items + 1;
                                            if (topic_scroll_offset < 0) topic_scroll_offset = 0;
                                        }
                                    }
                                    if (selected_topic_index < 0) {
                                        selected_topic_index = 0;
                                    }

                                    // Redesenha a interface
                                    
                                    werase(win);
                                    wattron(win, COLOR_PAIR(22) | A_DIM);
                                    box(win, 0, 0);        
                                    
                                    wattroff(win, COLOR_PAIR(22) | A_DIM);
                                    
                                    wattron(win, A_BOLD);
                                    const char *title = _(" Select a Topic ");
                                    mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(win, A_BOLD);
                                    
                                    mvwprintw(win, 0, col_fechar, "[");
                                    mvwprintw(win, 0, col_fechar + 2, "]");
                                
                                    wattron(win, A_BOLD);
                                    mvwprintw(win, 0, col_fechar + 1, "✖");
                                    wattroff(win, A_BOLD);
                                    
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + topic_scroll_offset;
                                        if (item_index < topic_count) {
                                            int attr = (item_index == selected_topic_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", topics[item_index], (menu_width - 7) - get_visual_width(topics[item_index]), " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, topic_scroll_offset, topic_count, max_display_items, altura_barra, 1);

                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();
                                }

                                // Se foi apenas um clique rápido fora do trilho, encerra imediatamente
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }

                                napms(10); 

                                int ch_check = wgetch(win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(win, FALSE);
                        }
                    }
                    
                                       
                    
                    // // 1. Descobre os limites da barra de rolagem
                    // int col_scrollbar_absoluta = getbegx(win) + (getmaxx(win) - 2);
                    
                    // // O offset_y passado na função foi 2. A área de dados começa na linha seguinte (3)
                    // offset_inicio_dados = 0; 
                    // linha_clique_dados = linha_clique_janela - offset_inicio_dados;

                    // // 2. Verifica se o clique ocorreu exatamente na coluna da barra
                    // if (event.x == col_scrollbar_absoluta) {
                        
                    //     // Guardamos qual era a posição relativa do item selecionado na tela antes do clique
                    //     // Exemplo: se o item selecionado era o 3º visível na tela, a posicao_relativa_tela será 2
                    //     int posicao_relativa_tela = selected_topic_index - topic_scroll_offset;
                    //     if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                    //         posicao_relativa_tela = 0; // Fallback caso estivesse fora da tela por algum motivo
                    //     }

                    //     // 3. Descobre a linha clicada em relação ao início da janela 'win'
                    //     int linha_clique_janela = event.y - getbegy(win);
                        
                    //     int offset_inicio_barra = 1; 
                        
                    //     // Calcula qual "degrau" da barra o usuário clicou (0 até max_display_items - 1)
                    //     int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                    //     // 4. Verifica se o clique ocorreu dentro dos limites verticais da barra
                    //     if (linha_clique_barra >= 0 && linha_clique_barra < max_display_items) {
                            
                    //         // Calcula o limite máximo que o city_scroll_offset pode atingir
                    //         int max_scroll_y = topic_count - max_display_items;
                    //         if (max_scroll_y < 0) max_scroll_y = 0;

                    //         if (max_display_items > 1 && max_scroll_y > 0) {
                    //             // Mapeia proporcionalmente a linha clicada para o novo offset de dados
                    //             int novo_offset = (linha_clique_barra * max_scroll_y) / (max_display_items - 1);
                                
                    //             // Garante que o valor respeite as barreiras de limite do offset
                    //             if (novo_offset < 0) novo_offset = 0;
                    //             if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                    //             // Atualiza o offset de rolagem
                    //             topic_scroll_offset = novo_offset;

                    //             // 5. ATUALIZA A SELEÇÃO:
                    //             // Nova seleção tenta manter o mesmo elemento relativo na tela
                    //             selected_topic_index = topic_scroll_offset + posicao_relativa_tela;

                    //             // Garante que o índice selecionado não passe do total de cidades cadastrado
                    //             if (selected_topic_index >= topic_count) {
                    //                 selected_topic_index = topic_count - 1;
                    //             }
                    //             if (selected_topic_index < 0) {
                    //                 selected_topic_index = 0;
                    //             }
                    //         }
                    //     }
                    // }


                    // 1. Verifica se o clique ocorreu dentro dos limites horizontais do menu
                    else if (event.x >= start_x_absoluto && event.x < end_x_absoluto) {
                        
                        // 2. CORREÇÃO: Verifica se a linha clicada está dentro da área VISÍVEL da tela
                        if (linha_clique_dados >= 0 && linha_clique_dados <= max_display_items) {
                            
                            // 3. CORREÇÃO: O índice real é a linha da tela + o deslocamento do scroll
                            int indice_clicado = topic_scroll_offset + linha_clique_dados;

                            // Garante que o usuário não clicou em uma linha em branco no fim da lista
                            if (indice_clicado < topic_count) {
                                selected_topic_index = indice_clicado;

                                // 4. Verifica se foi um DUPLO CLIQUE para disparar a ação
                                if (event.bstate & BUTTON1_DOUBLE_CLICKED) {

                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + topic_scroll_offset;
                                        if (item_index < topic_count) {
                                            int attr = (item_index == selected_topic_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", topics[item_index], (menu_width - 7) - get_visual_width(topics[item_index]), " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, topic_scroll_offset, topic_count, max_display_items, altura_barra, 1);
                                    
                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();

                                    napms(40);

                                    topic_selected = 1;
                                    break; 
                                }
                            }
                        }
                    }
                    else {

                    }
                }
                
            }
            break;
            case 27: // ESC
                // Cleanup and return
                if (topic_count > 0) {
                    for (int i = 0; i < topic_count; i++) {
                        free(topics[i]);
                    }
                    free(topics);                    
                    free(indices);
                }
                
                delwin(win);
                delwin(shadow);

                drag_and_drop_off();
                return 0;
        }
    }

    int resultado_linha = 0;
    if (topic_count > 0 && indices != NULL) {
        resultado_linha = indices[selected_topic_index];
    }

    if (topic_count > 0) {
        for (int i = 0; i < topic_count; i++) {
            free(topics[i]);
        }
        free(topics);
        free(indices);
    }
    
    delwin(win);
    delwin(shadow);

    touchwin(stdscr);
    refresh();
    
    drag_and_drop_off();

    return resultado_linha; 
}




int select_country(char *country_chart) {

    sqlite3 *db;
    
    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in select_country\n");
        return 0;
    }
    
    // Get list of countries
    CountryItem *countries = NULL;
    int country_count = 0;
    get_countries_from_db(&countries, &country_count);
    
    if (country_count == 0) {
        close_database(db);
        return 0;
    }
    
    // Get terminal dimensions
    unsigned short term_w = get_terminal_width();
    unsigned short term_h = get_terminal_height();
    
    // Calculate window size for country menu
    int menu_width = 88;
    int menu_height = 20;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    // Create windows
    WINDOW *country_win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *country_shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    // Country selection variables
    int selected_country_index = 0;  // This tracks the actual index in the array
    int country_scroll_offset = 0;   // This tracks which item is at the top of the visible list
    int max_display_items = menu_height - 4;  // Adjust for title and borders
    
    // Initialize ncurses for this menu
    nodelay(country_win, FALSE);
    keypad(country_win, TRUE);
    //curs_set(0);

    int col_fechar = getmaxx(country_win) - 4; // Abre espaço para 3 caracteres: '[', 'X', ']'

    wattron(country_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
    mvwprintw(country_win, 0, col_fechar, "[");
    mvwprintw(country_win, 0, col_fechar + 2, "]");
    wattroff(country_win, COLOR_PAIR(22));

    wattron(country_win, COLOR_PAIR(22) | A_BOLD);
    mvwprintw(country_win, 0, col_fechar + 1, "✖");
    wattroff(country_win, COLOR_PAIR(22) | A_BOLD);
    
    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(188);

    int country_selected = 0;
    int key;

    // Clear and draw shadow
    werase(country_shadow);
    wattron(country_shadow, COLOR_PAIR(24));
    box(country_shadow, 0, 0);
    wattroff(country_shadow, COLOR_PAIR(24));
    wnoutrefresh(country_shadow);

    wbkgd(country_win, COLOR_PAIR(22) | FLAGS);
    
    while (!country_selected) {

        // Clear and redraw main menu
        werase(country_win);
        wattron(country_win, COLOR_PAIR(22) | A_DIM);
        box(country_win, 0, 0);        
        wattroff(country_win, COLOR_PAIR(22) | A_DIM);

        wattron(country_win, A_BOLD);

        const char *title1 = _(" Select Country ");
        mvwprintw(country_win, 0, (menu_width - get_visual_width(title1)) / 2, title1);
        mvwprintw(country_win, 1, 2, _("Country"));
        wattroff(country_win, A_BOLD);

        wattron(country_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
        mvwprintw(country_win, 0, col_fechar, "[");
        mvwprintw(country_win, 0, col_fechar + 2, "]");
        wattroff(country_win, COLOR_PAIR(22));

        wattron(country_win, COLOR_PAIR(22) | A_BOLD);
        mvwprintw(country_win, 0, col_fechar + 1, "✖");
        wattroff(country_win, COLOR_PAIR(22) | A_BOLD);

        wattron(country_win, COLOR_PAIR(29) | A_DIM);
        mvwprintw(country_win, 2, 2, "────────────────────────────────────────────────────────────────────────────────────");
        wattroff(country_win, COLOR_PAIR(29) | A_DIM);
        
        //wrefresh(country_win);
        
        // Draw country items with proper scrolling
        for (int i = 0; i < max_display_items; i++) {
            int item_index = i + country_scroll_offset;
            if (item_index < country_count) {
                int attr = (item_index == selected_country_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                wattron(country_win, attr);
                mvwprintw(country_win, i + 3, 1, " %s%*s ", countries[item_index].display_name, 83 - get_visual_width(countries[item_index].display_name), "");
                wattroff(country_win, attr);
            }
        }

        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(country_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar(country_win, country_scroll_offset, country_count, max_display_items, 1);
        wattroff(country_win, COLOR_PAIR(28) | flag);

        wnoutrefresh(country_win);

        doupdate();
        
        key = wgetch(country_win);
        
        // Handle letter jumping
        if (isalpha(key)) {
            int new_index = find_first_country_with_letter(countries, country_count, selected_country_index, key);
            if (new_index != selected_country_index) {
                selected_country_index = new_index;
                // Adjust scroll offset to keep selected item visible
                if (selected_country_index < country_scroll_offset) {
                    country_scroll_offset = selected_country_index;
                } else if (selected_country_index >= country_scroll_offset + max_display_items) {
                    country_scroll_offset = selected_country_index - max_display_items + 1;
                }
                continue; // Skip the normal key processing
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_country_index > 0) {
                    selected_country_index--;
                    // Adjust scroll offset if needed
                    if (selected_country_index < country_scroll_offset) {
                        country_scroll_offset = selected_country_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_country_index < country_count - 1) {
                    selected_country_index++;
                    // Adjust scroll offset if needed
                    if (selected_country_index >= country_scroll_offset + max_display_items) {
                        country_scroll_offset = selected_country_index - max_display_items + 1;
                    }
                }
                break;
            case KEY_PPAGE:
                if (selected_country_index > 0) {
                    selected_country_index -= max_display_items;
                    // Adjust scroll offset if needed
                    if (selected_country_index < 0) {
                        selected_country_index = 0;
                    }
                    if (selected_country_index < country_scroll_offset) {
                        country_scroll_offset = selected_country_index;
                    }
                }
                break;
            case KEY_NPAGE:
                if (selected_country_index < country_count - 1) {
                    selected_country_index += max_display_items;
                    // Adjust scroll offset if needed
                    if (selected_country_index > country_count - 1) {
                        selected_country_index = country_count - 1;
                    }
                    if (selected_country_index < country_scroll_offset) {
                        country_scroll_offset = selected_country_index;
                    } else if (selected_country_index >= country_scroll_offset + max_display_items) {
                        country_scroll_offset = selected_country_index - max_display_items + 1;
                    }
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(country_win);
                    int col_clique_janela = event.x - getbegx(country_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(country_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            //free_string_array(countries, country_count);
                            free_countries(countries, country_count);
                            delwin(country_win);
                            delwin(country_shadow);
                            close_database(db);
                            return 0;
                        }
                        break;

                    }
                    // 1. Descobre os limites da barra de rolagem
                    int col_scrollbar_absoluta = getbegx(country_win) + (getmaxx(country_win) - 2);
                    
                    // O offset_y passado na função foi 2. A área de dados começa na linha seguinte (3)
                    int offset_inicio_dados = 2 + 1; 
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;


                    // 2. Verifica se o clique ocorreu exatamente na coluna da barra
                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Guardamos qual era a posição relativa do item selecionado na tela antes do clique
                        // Exemplo: se o item selecionado era o 3º visível na tela, a posicao_relativa_tela será 2
                        int posicao_relativa_tela = selected_country_index - country_scroll_offset;
                        if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                            posicao_relativa_tela = 0; // Fallback caso estivesse fora da tela por algum motivo
                        }

                        // 3. Descobre a linha clicada em relação ao início da janela 'city_win'
                        int linha_clique_janela = event.y - getbegy(country_win);
                        
                        int offset_inicio_barra = 2 + 1; 
                        
                        // Calcula qual "degrau" da barra o usuário clicou (0 até max_display_items - 1)
                        int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                        // 4. Verifica se o clique ocorreu dentro dos limites verticais da barra
                        if (linha_clique_barra >= 0 && linha_clique_barra < max_display_items) {
                            
                            // Calcula o limite máximo que o country_scroll_offset pode atingir
                            int max_scroll_y = country_count - max_display_items;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            if (max_display_items > 1 && max_scroll_y > 0) {
                                // Mapeia proporcionalmente a linha clicada para o novo offset de dados
                                int novo_offset = (linha_clique_barra * max_scroll_y) / (max_display_items - 1);
                                
                                // Garante que o valor respeite as barreiras de limite do offset
                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                // Atualiza o offset de rolagem
                                country_scroll_offset = novo_offset;

                                // 5. ATUALIZA A SELEÇÃO:
                                // Nova seleção tenta manter o mesmo elemento relativo na tela
                                selected_country_index = country_scroll_offset + posicao_relativa_tela;

                                // Garante que o índice selecionado não passe do total de cidades cadastrado
                                if (selected_country_index >= country_count) {
                                    selected_country_index = country_count - 1;
                                }
                                if (selected_country_index < 0) {
                                    selected_country_index = 0;
                                }
                            }
                        }
                    }
                    // ========================================================
                    // CASO B: O clique ocorreu no TEXTO de uma cidade
                    // ========================================================
                    else {
                        int start_x_absoluto = getbegx(country_win);
                        if (event.x >= start_x_absoluto && event.x < col_scrollbar_absoluta) {
                            
                            if (linha_clique_dados >= 0 && linha_clique_dados < max_display_items) {
                                int indice_clicado = country_scroll_offset + linha_clique_dados;
                                
                                if (indice_clicado < country_count) {
                                    // 1. Em qualquer clique (simples ou duplo), atualiza a seleção atual
                                    selected_country_index = indice_clicado;

                                    // 2. Verifica se foi um DUPLO CLIQUE
                                    if (event.bstate & BUTTON1_DOUBLE_CLICKED) {
                                        country_selected = 1;
                                        
                                        break; 
                                    }
                                }
                            }
                        }
                    }
                }
                
            }
            break;
    
            case 10: // Enter
                country_selected = 1;
                break;
            case 27: // ESC
                // Cleanup and return
                //free_string_array(countries, country_count);
                free_countries(countries, country_count);
                delwin(country_win);
                delwin(country_shadow);
                close_database(db);
                return 0;
                break;
        
        }
    }
    
    // Get the selected country
    const char *selected_country_name = countries[selected_country_index].db_name;
    
    snprintf(country_chart, 100, "%s", selected_country_name);
    
    close_database(db);
    
    //free_string_array(countries, country_count);
    free_countries(countries, country_count);
    delwin(country_win);
    delwin(country_shadow);

    return 1;
}


int load_city_coordinates(char *city_chart, char *country_chart, char *state_chart, char *county_chart, char *tz_iana_chart, double *tz_offset_chart, double *lat, double *lon, double *elev) {

    sqlite3 *db;
    int rc;
    
    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in load_city_coordinates\n");
        return 0;
    }
    
    // Get list of countries
    CountryItem *countries = NULL;
    int country_count = 0;
    get_countries_from_db(&countries, &country_count);
    
    if (country_count == 0) {
        close_database(db);
        return 0;
    }
    
    // Get terminal dimensions
    unsigned short term_w = get_terminal_width();
    unsigned short term_h = get_terminal_height();
    
    // Calculate window size for country menu
    int menu_width = term_w - 25;
    int menu_height = 20;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    // Create windows
    WINDOW *country_win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *country_shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    // Country selection variables
    int selected_country_index = 0;  // This tracks the actual index in the array
    int country_scroll_offset = 0;   // This tracks which item is at the top of the visible list
    int max_display_items = menu_height - 4;  // Adjust for title and borders
    
    // Initialize ncurses for this menu
    nodelay(country_win, FALSE);
    keypad(country_win, TRUE);
    //curs_set(0);

    int col_fechar = getmaxx(country_win) - 4; // Abre espaço para 3 caracteres: '[', 'X', ']'

    wattron(country_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
    mvwprintw(country_win, 0, col_fechar, "[");
    mvwprintw(country_win, 0, col_fechar + 2, "]");
    wattroff(country_win, COLOR_PAIR(22));

    wattron(country_win, COLOR_PAIR(22) | A_BOLD);
    mvwprintw(country_win, 0, col_fechar + 1, "✖");
    wattroff(country_win, COLOR_PAIR(22) | A_BOLD);
    
    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(166);

    drag_and_drop_on();

    int country_selected = 0;
    int key;

    // Clear and draw shadow
    werase(country_shadow);
    wattron(country_shadow, COLOR_PAIR(24));
    box(country_shadow, 0, 0);
    wattroff(country_shadow, COLOR_PAIR(24));
    wnoutrefresh(country_shadow);

    wbkgd(country_win, COLOR_PAIR(22) | FLAGS);
    
    while (!country_selected) {

        // Clear and redraw main menu
        werase(country_win);
        wattron(country_win, COLOR_PAIR(22) | A_DIM);
        box(country_win, 0, 0);        
        wattroff(country_win, COLOR_PAIR(22) | A_DIM);

        wattron(country_win, A_BOLD);

        const char *title1 = _(" Select Country ");
        mvwprintw(country_win, 0, (menu_width - get_visual_width(title1)) / 2, title1);
        mvwprintw(country_win, 1, 2, _("Country"));
        wattroff(country_win, A_BOLD);

        wattron(country_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
        mvwprintw(country_win, 0, col_fechar, "[");
        mvwprintw(country_win, 0, col_fechar + 2, "]");
        wattroff(country_win, COLOR_PAIR(22));

        wattron(country_win, COLOR_PAIR(22) | A_BOLD);
        mvwprintw(country_win, 0, col_fechar + 1, "✖");
        wattroff(country_win, COLOR_PAIR(22) | A_BOLD);

        wattron(country_win, COLOR_PAIR(29) | A_DIM);
        wmove(country_win, 2, 2);
        whline(country_win, ACS_HLINE, menu_width - 5);
        wattroff(country_win, COLOR_PAIR(29) | A_DIM);
        
        //wrefresh(country_win);
        
        // Draw country items with proper scrolling
        for (int i = 0; i < max_display_items; i++) {
            int item_index = i + country_scroll_offset;
            if (item_index < country_count) {
                int attr = (item_index == selected_country_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                wattron(country_win, attr);
                mvwprintw(country_win, i + 3, 1, " %s%*s ", countries[item_index].display_name, menu_width - 5 - get_visual_width(countries[item_index].display_name) - 1, "");
                wattroff(country_win, attr);
            }
        }

        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(country_win, COLOR_PAIR(28) | flag);
        ScrollbarStatus bar = desenhar_scrollbar(country_win, country_scroll_offset, country_count, max_display_items, 1);
        wattroff(country_win, COLOR_PAIR(28) | flag);
        
        if (bar == SCROLLBAR_YES) {
            mvwaddstr(country_win, 1, menu_width - 2, "▲");
            mvwaddstr(country_win, menu_height - 2, menu_width - 2, "▼");
        }
        
        wnoutrefresh(country_win);

        doupdate();
        
        key = wgetch(country_win);
        
        // Handle letter jumping
        if (isalpha(key)) {
            int new_index = find_first_country_with_letter(countries, country_count, selected_country_index, key);
            if (new_index != selected_country_index) {
                selected_country_index = new_index;
                // Adjust scroll offset to keep selected item visible
                if (selected_country_index < country_scroll_offset) {
                    country_scroll_offset = selected_country_index;
                } else if (selected_country_index >= country_scroll_offset + max_display_items) {
                    country_scroll_offset = selected_country_index - max_display_items + 1;
                }
                continue; // Skip the normal key processing
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_country_index > 0) {
                    selected_country_index--;
                    // Adjust scroll offset if needed
                    if (selected_country_index < country_scroll_offset) {
                        country_scroll_offset = selected_country_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_country_index < country_count - 1) {
                    selected_country_index++;
                    // Adjust scroll offset if needed
                    if (selected_country_index >= country_scroll_offset + max_display_items) {
                        country_scroll_offset = selected_country_index - max_display_items + 1;
                    }
                }
                break;
            case KEY_PPAGE:
                if (selected_country_index > 0) {
                    selected_country_index -= max_display_items;
                    // Adjust scroll offset if needed
                    if (selected_country_index < 0) {
                        selected_country_index = 0;
                    }
                    if (selected_country_index < country_scroll_offset) {
                        country_scroll_offset = selected_country_index;
                    }
                }
                break;
            case KEY_NPAGE:
                if (selected_country_index < country_count - 1) {
                    selected_country_index += max_display_items;
                    // Adjust scroll offset if needed
                    if (selected_country_index > country_count - 1) {
                        selected_country_index = country_count - 1;
                    }
                    if (selected_country_index < country_scroll_offset) {
                        country_scroll_offset = selected_country_index;
                    } else if (selected_country_index >= country_scroll_offset + max_display_items) {
                        country_scroll_offset = selected_country_index - max_display_items + 1;
                    }
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(country_win);
                    int col_clique_janela = event.x - getbegx(country_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(country_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            //free_string_array(countries, country_count);
                            free_countries(countries, country_count);
                            delwin(country_win);
                            delwin(country_shadow);
                            close_database(db);
                            return 0;
                        }
                        break;

                    }
                    // 1. Descobre os limites da barra de rolagem
                    int col_scrollbar_absoluta = getbegx(country_win) + (getmaxx(country_win) - 2);
                    
                    // O offset_y passado na função foi 2. A área de dados começa na linha seguinte (3)
                    int offset_inicio_dados = 2 + 1; 
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;





                    
                    
                    // --- CLIQUE NA SETA PARA CIMA (▲) ---
                    if (event.x == col_scrollbar_absoluta && linha_clique_janela == 1) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            // Define temporariamente a janela como não-bloqueante para checar o release
                            nodelay(country_win, TRUE); 
                            
                            while (1) {
                                if (country_scroll_offset > 0) {
                                    country_scroll_offset--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado
                                    
                                    if (selected_country_index > 0) {
                                        selected_country_index--;
                                        // Adjust scroll offset if needed
                                        if (selected_country_index < country_scroll_offset) {
                                            country_scroll_offset = selected_country_index;
                                        }
                                    }


                                    werase(country_win);
                                    wattron(country_win, COLOR_PAIR(22) | A_DIM);
                                    box(country_win, 0, 0);        
                                    wattroff(country_win, COLOR_PAIR(22) | A_DIM);

                                    wattron(country_win, A_BOLD);

                                    const char *title1 = _(" Select Country ");
                                    mvwprintw(country_win, 0, (menu_width - get_visual_width(title1)) / 2, title1);
                                    mvwprintw(country_win, 1, 2, _("Country"));
                                    wattroff(country_win, A_BOLD);

                                    wattron(country_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
                                    mvwprintw(country_win, 0, col_fechar, "[");
                                    mvwprintw(country_win, 0, col_fechar + 2, "]");
                                    wattroff(country_win, COLOR_PAIR(22));

                                    wattron(country_win, COLOR_PAIR(22) | A_BOLD);
                                    mvwprintw(country_win, 0, col_fechar + 1, "✖");
                                    wattroff(country_win, COLOR_PAIR(22) | A_BOLD);

                                    wattron(country_win, COLOR_PAIR(29) | A_DIM);
                                    wmove(country_win, 2, 2);
                                    whline(country_win, ACS_HLINE, menu_width - 5);
                                    wattroff(country_win, COLOR_PAIR(29) | A_DIM);
                                    
                                    //wrefresh(country_win);
                                    
                                    // Draw country items with proper scrolling
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + country_scroll_offset;
                                        if (item_index < country_count) {
                                            int attr = (item_index == selected_country_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(country_win, attr);
                                            mvwprintw(country_win, i + 3, 1, " %s%*s ", countries[item_index].display_name, menu_width - 5 - get_visual_width(countries[item_index].display_name) - 1, "");
                                            wattroff(country_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar(country_win, country_scroll_offset, country_count, max_display_items, 1);

                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(country_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(country_win, menu_height - 2, menu_width - 2, "▼");
                                    }
                                    
                                    wnoutrefresh(country_win);
                                    doupdate();
                                }
                                
                                // Pausa curta (em microssegundos) para controlar a velocidade da rolagem
                                napms(80); 

                                // Verifica se há um novo evento de mouse indicando o RELEASE
                                int ch_check = wgetch(country_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break; // O usuário soltou o botão, para a rolagem!
                                        }
                                    }
                                }
                            }
                            nodelay(country_win, FALSE); // Restaura o modo bloqueante original
                        }
                    }
                    
                    // --- CLIQUE NA SETA PARA BAIXO (▼) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == menu_height - 2) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            nodelay(country_win, TRUE);
                            
                            while (1) {
                                if (country_scroll_offset < country_count - max_display_items) {
                                    country_scroll_offset++;

                                    if (selected_country_index < country_count - 1) {
                                        selected_country_index++;
                                        // Adjust scroll offset if needed
                                        if (selected_country_index >= country_scroll_offset + max_display_items) {
                                            country_scroll_offset = selected_country_index - max_display_items + 1;
                                        }
                                    }
                                    
                                    werase(country_win);
                                    wattron(country_win, COLOR_PAIR(22) | A_DIM);
                                    box(country_win, 0, 0);        
                                    wattroff(country_win, COLOR_PAIR(22) | A_DIM);

                                    wattron(country_win, A_BOLD);

                                    const char *title1 = _(" Select Country ");
                                    mvwprintw(country_win, 0, (menu_width - get_visual_width(title1)) / 2, title1);
                                    mvwprintw(country_win, 1, 2, _("Country"));
                                    wattroff(country_win, A_BOLD);

                                    wattron(country_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
                                    mvwprintw(country_win, 0, col_fechar, "[");
                                    mvwprintw(country_win, 0, col_fechar + 2, "]");
                                    wattroff(country_win, COLOR_PAIR(22));

                                    wattron(country_win, COLOR_PAIR(22) | A_BOLD);
                                    mvwprintw(country_win, 0, col_fechar + 1, "✖");
                                    wattroff(country_win, COLOR_PAIR(22) | A_BOLD);

                                    wattron(country_win, COLOR_PAIR(29) | A_DIM);
                                    wmove(country_win, 2, 2);
                                    whline(country_win, ACS_HLINE, menu_width - 5);
                                    wattroff(country_win, COLOR_PAIR(29) | A_DIM);
                                    
                                    //wrefresh(country_win);
                                    
                                    // Draw country items with proper scrolling
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + country_scroll_offset;
                                        if (item_index < country_count) {
                                            int attr = (item_index == selected_country_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(country_win, attr);
                                            mvwprintw(country_win, i + 3, 1, " %s%*s ", countries[item_index].display_name, menu_width - 5 - get_visual_width(countries[item_index].display_name) - 1, "");
                                            wattroff(country_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar(country_win, country_scroll_offset, country_count, max_display_items, 1);
                                    
                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(country_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(country_win, menu_height - 2, menu_width - 2, "▼");
                                    }
                                    
                                    wnoutrefresh(country_win);
                                    doupdate();
                                } else {
                                    break; // Chegou ao fim do arquivo
                                }
                                
                                napms(80); // Velocidade da rolagem (80 milissegundos)

                                int ch_check = wgetch(country_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                    }
                                }
                            }
                            nodelay(country_win, FALSE);
                        }
                    }
                  
                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    else if (event.x == col_scrollbar_absoluta) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(country_win, TRUE);

                            int posicao_relativa_tela = selected_country_index - country_scroll_offset;
                            if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                                posicao_relativa_tela = 0; // Fallback de segurança
                            }


                            
                            // --- DETECÇÃO DO TRILHO (O SEGREDO PARA EVITAR O SALTO) ---
                            int max_scroll_y = country_count - max_display_items;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // Calcula exatamente qual é a linha visual atual do trilho na tela
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && max_display_items > 1) {
                                linha_trilho_atual = (country_scroll_offset * (max_display_items - 1)) / max_scroll_y;
                            }
                            // Ajusta para a coordenada interna da janela (considerando o offset inicial 2)
                            int linha_trilho_janela = linha_trilho_atual + 2;

                            // Se o clique foi EXATAMENTE em cima do trilho, entramos no modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            
                            // Guarda a posição inicial do clique para calcular o deslocamento (delta)
                            int linha_inicial_mouse = linha_clique_janela;
                            int scroll_offset_original = country_scroll_offset;

                            while (1) {
                                int novo_offset = country_scroll_offset;

                                if (modo_arrasto_trilho) {
                                    // MODO ARRASTO RELATIVO: Move proporcionalmente ao movimento da mão do usuário
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if (max_display_items > 1 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (max_display_items - 1);
                                        novo_offset = scroll_offset_original + delta_scroll;
                                    }
                                } else {
                                    // MODO CLIQUE ABSOLUTO: Mantém o comportamento de teleportar se clicar fora do trilho
                                    int offset_inicio_barra = 2; 
                                    int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_display_items) {                            
                                        if (max_display_items > 1 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (max_display_items - 1);                                
                                        }
                                    }
                                }

                                // Limita os valores para não estourar os limites do arquivo
                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (country_scroll_offset != novo_offset) {
                                    country_scroll_offset = novo_offset;

                                    selected_country_index = country_scroll_offset + posicao_relativa_tela;

                                    // 3. Proteções para não estourar os limites do vetor de opções
                                    if (selected_country_index >= country_count) {
                                        selected_country_index = country_count - 1;
                                        
                                        // Se o ajuste forçado jogar a seleção para fora da tela, recalcula o scroll
                                        if (selected_country_index < country_scroll_offset) {
                                            country_scroll_offset = selected_country_index - max_display_items + 1;
                                            if (country_scroll_offset < 0) country_scroll_offset = 0;
                                        }
                                    }
                                    if (selected_country_index < 0) {
                                        selected_country_index = 0;
                                    }

                                    // Redesenha a interface
                                    
                                    werase(country_win);
                                    wattron(country_win, COLOR_PAIR(22) | A_DIM);
                                    box(country_win, 0, 0);        
                                    wattroff(country_win, COLOR_PAIR(22) | A_DIM);

                                    wattron(country_win, A_BOLD);

                                    const char *title1 = _(" Select Country ");
                                    mvwprintw(country_win, 0, (menu_width - get_visual_width(title1)) / 2, title1);
                                    mvwprintw(country_win, 1, 2, _("Country"));
                                    wattroff(country_win, A_BOLD);

                                    wattron(country_win, COLOR_PAIR(22));
                                    mvwprintw(country_win, 0, col_fechar, "[");
                                    mvwprintw(country_win, 0, col_fechar + 2, "]");
                                    wattroff(country_win, COLOR_PAIR(22));

                                    wattron(country_win, COLOR_PAIR(22) | A_BOLD);
                                    mvwprintw(country_win, 0, col_fechar + 1, "✖");
                                    wattroff(country_win, COLOR_PAIR(22) | A_BOLD);

                                    wattron(country_win, COLOR_PAIR(29) | A_DIM);
                                    wmove(country_win, 2, 2);
                                    whline(country_win, ACS_HLINE, menu_width - 5);
                                    wattroff(country_win, COLOR_PAIR(29) | A_DIM);
                                    
                                    //wrefresh(country_win);
                                    
                                    // Draw country items with proper scrolling
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + country_scroll_offset;
                                        if (item_index < country_count) {
                                            int attr = (item_index == selected_country_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(country_win, attr);
                                            mvwprintw(country_win, i + 3, 1, " %s%*s ", countries[item_index].display_name, menu_width - 5 - get_visual_width(countries[item_index].display_name) - 1, "");
                                            wattroff(country_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar(country_win, country_scroll_offset, country_count, max_display_items, 1);
                                    
                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(country_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(country_win, menu_height - 2, menu_width - 2, "▼");
                                    }
                                    
                                    wnoutrefresh(country_win);
                                    doupdate();

                                }

                                // Se foi apenas um clique rápido fora do trilho, encerra imediatamente
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }

                                napms(10); 

                                int ch_check = wgetch(country_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(country_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(country_win, FALSE);
                        }
                    }
                    
                    // ========================================================
                    // CASO B: O clique ocorreu no TEXTO de uma cidade
                    // ========================================================
                    else {
                        int start_x_absoluto = getbegx(country_win);
                        if (event.x >= start_x_absoluto && event.x < col_scrollbar_absoluta) {
                            
                            if (linha_clique_dados >= 0 && linha_clique_dados < max_display_items) {
                                int indice_clicado = country_scroll_offset + linha_clique_dados;
                                
                                if (indice_clicado < country_count) {
                                    // 1. Em qualquer clique (simples ou duplo), atualiza a seleção atual
                                    selected_country_index = indice_clicado;

                                    // 2. Verifica se foi um DUPLO CLIQUE
                                    if (event.bstate & BUTTON1_DOUBLE_CLICKED) {
                                        country_selected = 1;

                                        for (int i = 0; i < max_display_items; i++) {
                                            int item_index = i + country_scroll_offset;
                                            if (item_index < country_count) {
                                                int attr = (item_index == selected_country_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                                wattron(country_win, attr);
                                                mvwprintw(country_win, i + 3, 1, " %s%*s ", countries[item_index].display_name, menu_width - 5 - get_visual_width(countries[item_index].display_name) - 1, "");
                                                wattroff(country_win, attr);
                                            }
                                        }
    
                                        desenhar_scrollbar(country_win, country_scroll_offset, country_count, max_display_items, 1);
                                        
                                        if (bar == SCROLLBAR_YES) {
                                            mvwaddstr(country_win, 1, menu_width - 2, "▲");
                                            mvwaddstr(country_win, menu_height - 2, menu_width - 2, "▼");
                                        }
                                        
                                        wnoutrefresh(country_win);
                                        doupdate();
    
                                        
                                        break; 
                                    }
                                }
                            }
                        }
                    }
                }
                
            }
            break;
    
            case 10: // Enter
                country_selected = 1;
                break;
            case 27: // ESC
                // Cleanup and return
                //free_string_array(countries, country_count);
                free_countries(countries, country_count);
                delwin(country_win);
                delwin(country_shadow);
                close_database(db);

                drag_and_drop_off();

                return 0;
                break;
        
        }
    }
    drag_and_drop_off();
    
    // Get the selected country
    const char *selected_country_name = countries[selected_country_index].db_name;
    const char *selected_country_display = countries[selected_country_index].display_name;
    
    //snprintf(country_chart, 100, "%s", selected_country_name);

    // Get cities for this country
    char **cities = NULL;
    char **states = NULL;
    char **counties = NULL;
    int city_count = 0;

    char location[100];
    memset(location, 0, 100);

    set_location_filter(location, 100, selected_country_display);
    get_cities_from_db_filter(selected_country_name, &cities, &counties, &states, &city_count, location);
    
    if (city_count == 0) {

        show_alert_popup(_("No city found for this search criterion:"), location);

        //free_string_array(countries, country_count);
        free_countries(countries, country_count);
        free_string_array(cities, city_count);
        free_string_array(states, city_count);
        free_string_array(counties, city_count);
        delwin(country_win);
        delwin(country_shadow);
        close_database(db);
        return 0;
    }
    
    // Create window for city selection
    WINDOW *city_win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *city_shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    // City selection variables
    int selected_city_index = 0;
    int city_scroll_offset = 0;
    
    int city_selected = 0;
    
    // Initialize ncurses for this menu
    nodelay(city_win, FALSE);
    keypad(city_win, TRUE);
    //curs_set(0);

    col_fechar = getmaxx(city_win) - 4; // Abre espaço para 3 caracteres: '[', 'X', ']'

    //wattron(city_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
    mvwprintw(city_win, 0, col_fechar, "[");
    mvwprintw(city_win, 0, col_fechar + 2, "]");
    //wattroff(city_win, COLOR_PAIR(22));

    //wattron(city_win, COLOR_PAIR(22) | A_BOLD);
    mvwprintw(city_win, 0, col_fechar + 1, "✖");
    //wattroff(city_win, COLOR_PAIR(22) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(166);

    drag_and_drop_on();

    // Clear and draw shadow
    werase(city_shadow);
    wattron(city_shadow, COLOR_PAIR(24));
    box(city_shadow, 0, 0);
    wattroff(city_shadow, COLOR_PAIR(24));
    wnoutrefresh(city_shadow);

    wbkgd(city_win, COLOR_PAIR(22) | FLAGS);    
    
    while (!city_selected) {
                
        // Clear and redraw main menu
        werase(city_win);
        wattron(city_win, COLOR_PAIR(22) | A_DIM);
        box(city_win, 0, 0);
        wattroff(city_win, COLOR_PAIR(22) | A_DIM);

        wattron(city_win, A_BOLD);

        const char *title2 = _("Select City in");
        mvwprintw(city_win, 0, (menu_width - get_visual_width(title2) - get_visual_width(selected_country_name)) / 2, " %s %s ", title2, selected_country_name);
        mvwprintw(city_win, 1, 2, _("City")); mvwprintw(city_win, 1, (menu_width) / 2, _("County / State/Region/Province"));
        wattroff(city_win, A_BOLD);

        wattron(city_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
        mvwprintw(city_win, 0, col_fechar, "[");
        mvwprintw(city_win, 0, col_fechar + 2, "]");
        wattroff(city_win, COLOR_PAIR(22));

        wattron(city_win, COLOR_PAIR(22) | A_BOLD);
        mvwprintw(city_win, 0, col_fechar + 1, "✖");
        wattroff(city_win, COLOR_PAIR(22) | A_BOLD);
        
        wattron(city_win, COLOR_PAIR(29) | A_DIM);
        wmove(city_win, 2, 2);
        whline(city_win, ACS_HLINE, menu_width - 4);
        wattroff(city_win, COLOR_PAIR(29) | A_DIM);

        //wrefresh(city_win);
        
        
        for (int i = 0; i < max_display_items; i++) {
            int item_index = i + city_scroll_offset;
            if (item_index < city_count) {
                int attr = (item_index == selected_city_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                wattron(city_win, attr);
                
                // Create a proper formatted string with better UTF-8 handling
                char display_line[256];
                int city_width = get_visual_width(cities[item_index]);                
                int adm_width = get_visual_width(states[item_index]) + get_visual_width(counties[item_index]) + (get_visual_width(counties[item_index]) > 0 ? 3 : 0);
                int padding = (menu_width - 5) / 2 - city_width;
                if (padding < 0) padding = 0;
                int padding2 = (menu_width - 5) / 2 - adm_width - 1;
                if (padding2 < 0) padding2 = 0;
                
                // Make sure we're handling UTF-8 properly - use mbstowcs for length calculation
                snprintf(display_line, sizeof(display_line), " %s%*s%s%s%s%*s ", 
                         cities[item_index], 
                         padding, 
                         "",
                         counties[item_index],
                         get_visual_width(counties[item_index]) > 0 ? " / " : "", 
                         states[item_index],
                         padding2,
                         "");
                
                mvwprintw(city_win, i + 3, 1, "%s", display_line);
                wattroff(city_win, attr);
            }
        }
        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(city_win, COLOR_PAIR(28) | flag);
        ScrollbarStatus bar1 = desenhar_scrollbar(city_win, city_scroll_offset, city_count, max_display_items, 1);
        wattroff(city_win, COLOR_PAIR(28) | flag);

        if (bar1 == SCROLLBAR_YES) {
            mvwaddstr(city_win, 1, menu_width - 2, "▲");
            mvwaddstr(city_win, menu_height - 2, menu_width - 2, "▼");
        }                            
        wnoutrefresh(city_win);

        doupdate();
        
        key = wgetch(city_win);
        
        // Handle letter jumping for cities
        if (isalpha(key)) {
            int new_index = find_first_item_with_letter((const char**)cities, city_count, selected_city_index, key);
            if (new_index != selected_city_index) {
                selected_city_index = new_index;
                // Adjust scroll offset to keep selected item visible
                if (selected_city_index < city_scroll_offset) {
                    city_scroll_offset = selected_city_index;
                } else if (selected_city_index >= city_scroll_offset + max_display_items) {
                    city_scroll_offset = selected_city_index - max_display_items + 1;
                }
                continue; // Skip the normal key processing
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_city_index > 0) {
                    selected_city_index--;
                    // Adjust scroll offset if needed
                    if (selected_city_index < city_scroll_offset) {
                        city_scroll_offset = selected_city_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_city_index < city_count - 1) {
                    selected_city_index++;
                    // Adjust scroll offset if needed
                    if (selected_city_index >= city_scroll_offset + max_display_items) {
                        city_scroll_offset = selected_city_index - max_display_items + 1;
                    }
                }
                break;
            case KEY_PPAGE:
                if (selected_city_index > 0) {
                    selected_city_index -= max_display_items;
                    // Adjust scroll offset if needed
                    if (selected_city_index < 0) {
                        selected_city_index = 0;
                    }
                    if (selected_city_index < city_scroll_offset) {
                        city_scroll_offset = selected_city_index;
                    }
                }
                break;
            case KEY_NPAGE:
                if (selected_city_index < city_count - 1) {
                    selected_city_index += max_display_items;
                    // Adjust scroll offset if needed
                    if (selected_city_index > city_count - 1) {
                        selected_city_index = city_count - 1;
                    }
                    if (selected_city_index < city_scroll_offset) {
                        city_scroll_offset = selected_city_index;
                    } else if (selected_city_index >= city_scroll_offset + max_display_items) {
                        city_scroll_offset = selected_city_index - max_display_items + 1;
                    }
                }
                break;

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(city_win);
                    int col_clique_janela = event.x - getbegx(city_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(city_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            //free_string_array(countries, country_count);
                            free_countries(countries, country_count);
                            free_string_array(cities, city_count);
                            free_string_array(states, city_count);
                            free_string_array(counties, city_count);
                            delwin(country_win);
                            delwin(country_shadow);
                            delwin(city_win);
                            delwin(city_shadow);
                            close_database(db);

                            drag_and_drop_off();

                            return 0;
                        }
                        break;

                    }
                    // 1. Descobre os limites da barra de rolagem
                    int col_scrollbar_absoluta = getbegx(city_win) + (getmaxx(city_win) - 2);
                    
                    // O offset_y passado na função foi 2. A área de dados começa na linha seguinte (3)
                    int offset_inicio_dados = 2 + 1; 
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;

                    
                    // --- CLIQUE NA SETA PARA CIMA (▲) ---
                    if (event.x == col_scrollbar_absoluta && linha_clique_janela == 1) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            // Define temporariamente a janela como não-bloqueante para checar o release
                            nodelay(city_win, TRUE); 
                            
                            while (1) {
                                if (city_scroll_offset > 0) {
                                    city_scroll_offset--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado

                                    if (selected_city_index < city_scroll_offset) {
                                        city_scroll_offset = selected_city_index;
                                    }
                                    
                                    if (selected_city_index > 0) {
                                        selected_city_index--;
                                        // Adjust scroll offset if needed
                                        if (selected_city_index < city_scroll_offset) {
                                            city_scroll_offset = selected_city_index;
                                        }
                                    }

                                    werase(city_win);
                                    wattron(city_win, COLOR_PAIR(22) | A_DIM);
                                    box(city_win, 0, 0);
                                    wattroff(city_win, COLOR_PAIR(22) | A_DIM);

                                    wattron(city_win, A_BOLD);

                                    const char *title2 = _("Select City in");
                                    mvwprintw(city_win, 0, (menu_width - get_visual_width(title2) - get_visual_width(selected_country_name)) / 2, " %s %s ", title2, selected_country_name);
                                    mvwprintw(city_win, 1, 2, _("City")); mvwprintw(city_win, 1, (menu_width) / 2, _("County / State/Region/Province"));
                                    wattroff(city_win, A_BOLD);

                                    wattron(city_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
                                    mvwprintw(city_win, 0, col_fechar, "[");
                                    mvwprintw(city_win, 0, col_fechar + 2, "]");
                                    wattroff(city_win, COLOR_PAIR(22));

                                    wattron(city_win, COLOR_PAIR(22) | A_BOLD);
                                    mvwprintw(city_win, 0, col_fechar + 1, "✖");
                                    wattroff(city_win, COLOR_PAIR(22) | A_BOLD);
                                    
                                    wattron(city_win, COLOR_PAIR(29) | A_DIM);
                                    wmove(city_win, 2, 2);
                                    whline(city_win, ACS_HLINE, menu_width - 4);
                                    wattroff(city_win, COLOR_PAIR(29) | A_DIM);

                                    //wrefresh(city_win);
                                    
                                    
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + city_scroll_offset;
                                        if (item_index < city_count) {
                                            int attr = (item_index == selected_city_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(city_win, attr);
                                            
                                            // Create a proper formatted string with better UTF-8 handling
                                            char display_line[256];
                                            int city_width = get_visual_width(cities[item_index]);                
                                            int adm_width = get_visual_width(states[item_index]) + get_visual_width(counties[item_index]) + (get_visual_width(counties[item_index]) > 0 ? 3 : 0);
                                            int padding = (menu_width - 5) / 2 - city_width;
                                            if (padding < 0) padding = 0;
                                            int padding2 = (menu_width - 5) / 2 - adm_width - 1;
                                            if (padding2 < 0) padding2 = 0;
                                            
                                            // Make sure we're handling UTF-8 properly - use mbstowcs for length calculation
                                            snprintf(display_line, sizeof(display_line), " %s%*s%s%s%s%*s ", 
                                                    cities[item_index], 
                                                    padding, 
                                                    "",
                                                    counties[item_index],
                                                    get_visual_width(counties[item_index]) > 0 ? " / " : "", 
                                                    states[item_index],
                                                    padding2,
                                                    "");
                                            
                                            mvwprintw(city_win, i + 3, 1, "%s", display_line);
                                            wattroff(city_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar(city_win, city_scroll_offset, city_count, max_display_items, 1);

                                    if (bar1 == SCROLLBAR_YES) {
                                        mvwaddstr(city_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(city_win, menu_height - 2, menu_width - 2, "▼");
                                    } 
                                    
                                    wnoutrefresh(city_win);
                                    doupdate();
                                }
                                
                                // Pausa curta (em microssegundos) para controlar a velocidade da rolagem
                                napms(80); 

                                // Verifica se há um novo evento de mouse indicando o RELEASE
                                int ch_check = wgetch(city_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break; // O usuário soltou o botão, para a rolagem!
                                        }
                                    }
                                }
                                
                            }
                            nodelay(city_win, FALSE); // Restaura o modo bloqueante original
                        }
                    }
                    
                    // --- CLIQUE NA SETA PARA BAIXO (▼) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == menu_height - 2) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            nodelay(city_win, TRUE);
                            
                            while (1) {
                                if (city_scroll_offset < city_count - max_display_items) {
                                    city_scroll_offset++;

                                    if (selected_city_index >= city_scroll_offset + max_display_items) {
                                        city_scroll_offset = selected_city_index - max_display_items + 1;
                                    }

                                    if (selected_city_index < city_count - 1) {
                                        selected_city_index++;
                                        // Adjust scroll offset if needed
                                        if (selected_city_index >= city_scroll_offset + max_display_items) {
                                            city_scroll_offset = selected_city_index - max_display_items + 1;
                                        }
                                    }
                                    
                                    werase(city_win);
                                    wattron(city_win, COLOR_PAIR(22) | A_DIM);
                                    box(city_win, 0, 0);
                                    wattroff(city_win, COLOR_PAIR(22) | A_DIM);

                                    wattron(city_win, A_BOLD);

                                    const char *title2 = _("Select City in");
                                    mvwprintw(city_win, 0, (menu_width - get_visual_width(title2) - get_visual_width(selected_country_name)) / 2, " %s %s ", title2, selected_country_name);
                                    mvwprintw(city_win, 1, 2, _("City")); mvwprintw(city_win, 1, (menu_width) / 2, _("County / State/Region/Province"));
                                    wattroff(city_win, A_BOLD);

                                    wattron(city_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
                                    mvwprintw(city_win, 0, col_fechar, "[");
                                    mvwprintw(city_win, 0, col_fechar + 2, "]");
                                    wattroff(city_win, COLOR_PAIR(22));

                                    wattron(city_win, COLOR_PAIR(22) | A_BOLD);
                                    mvwprintw(city_win, 0, col_fechar + 1, "✖");
                                    wattroff(city_win, COLOR_PAIR(22) | A_BOLD);
                                    
                                    wattron(city_win, COLOR_PAIR(29) | A_DIM);
                                    wmove(city_win, 2, 2);
                                    whline(city_win, ACS_HLINE, menu_width - 4);
                                    wattroff(city_win, COLOR_PAIR(29) | A_DIM);

                                    //wrefresh(city_win);
                                    
                                    
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + city_scroll_offset;
                                        if (item_index < city_count) {
                                            int attr = (item_index == selected_city_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(city_win, attr);
                                            
                                            // Create a proper formatted string with better UTF-8 handling
                                            char display_line[256];
                                            int city_width = get_visual_width(cities[item_index]);                
                                            int adm_width = get_visual_width(states[item_index]) + get_visual_width(counties[item_index]) + (get_visual_width(counties[item_index]) > 0 ? 3 : 0);
                                            int padding = (menu_width - 5) / 2 - city_width;
                                            if (padding < 0) padding = 0;
                                            int padding2 = (menu_width - 5) / 2 - adm_width - 1;
                                            if (padding2 < 0) padding2 = 0;
                                            
                                            // Make sure we're handling UTF-8 properly - use mbstowcs for length calculation
                                            snprintf(display_line, sizeof(display_line), " %s%*s%s%s%s%*s ", 
                                                    cities[item_index], 
                                                    padding, 
                                                    "",
                                                    counties[item_index],
                                                    get_visual_width(counties[item_index]) > 0 ? " / " : "", 
                                                    states[item_index],
                                                    padding2,
                                                    "");
                                            
                                            mvwprintw(city_win, i + 3, 1, "%s", display_line);
                                            wattroff(city_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar(city_win, city_scroll_offset, city_count, max_display_items, 1);
                                    
                                    if (bar1 == SCROLLBAR_YES) {
                                        mvwaddstr(city_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(city_win, menu_height - 2, menu_width - 2, "▼");
                                    } 
                                    
                                    wnoutrefresh(city_win);
                                    doupdate();
                                } else {
                                    break; // Chegou ao fim do arquivo
                                }
                                
                                napms(80); // Velocidade da rolagem (80 milissegundos)

                                int ch_check = wgetch(city_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            
                                            break;
                                        }
                                    }
                                }
                            }
                            nodelay(city_win, FALSE);
                        }
                    }
                  
                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    else if (event.x == col_scrollbar_absoluta) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(city_win, TRUE);

                            int posicao_relativa_tela = selected_city_index - city_scroll_offset;
                            if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                                posicao_relativa_tela = 0; // Fallback de segurança
                            }


                            
                            // --- DETECÇÃO DO TRILHO (O SEGREDO PARA EVITAR O SALTO) ---
                            int max_scroll_y = city_count - max_display_items;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // Calcula exatamente qual é a linha visual atual do trilho na tela
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && max_display_items > 1) {
                                linha_trilho_atual = (city_scroll_offset * (max_display_items - 1)) / max_scroll_y;
                            }
                            // Ajusta para a coordenada interna da janela (considerando o offset inicial 2)
                            int linha_trilho_janela = linha_trilho_atual + 2;

                            // Se o clique foi EXATAMENTE em cima do trilho, entramos no modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            
                            // Guarda a posição inicial do clique para calcular o deslocamento (delta)
                            int linha_inicial_mouse = linha_clique_janela;
                            int scroll_offset_original = city_scroll_offset;

                            while (1) {
                                int novo_offset = city_scroll_offset;

                                if (modo_arrasto_trilho) {
                                    // MODO ARRASTO RELATIVO: Move proporcionalmente ao movimento da mão do usuário
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if (max_display_items > 1 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (max_display_items - 1);
                                        novo_offset = scroll_offset_original + delta_scroll;
                                    }
                                } else {
                                    // MODO CLIQUE ABSOLUTO: Mantém o comportamento de teleportar se clicar fora do trilho
                                    int offset_inicio_barra = 2; 
                                    int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_display_items) {                            
                                        if (max_display_items > 1 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (max_display_items - 1);                                
                                        }
                                    }
                                }

                                // Limita os valores para não estourar os limites do arquivo
                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (city_scroll_offset != novo_offset) {
                                    city_scroll_offset = novo_offset;

                                    selected_city_index = city_scroll_offset + posicao_relativa_tela;

                                    // 3. Proteções para não estourar os limites do vetor de opções
                                    if (selected_city_index >= city_count) {
                                        selected_city_index = city_count - 1;
                                        
                                        // Se o ajuste forçado jogar a seleção para fora da tela, recalcula o scroll
                                        if (selected_city_index < city_scroll_offset) {
                                            city_scroll_offset = selected_city_index - max_display_items + 1;
                                            if (city_scroll_offset < 0) city_scroll_offset = 0;
                                        }
                                    }
                                    if (selected_city_index < 0) {
                                        selected_city_index = 0;
                                    }

                                    // Redesenha a interface
                                    
                                    werase(city_win);
                                    wattron(city_win, COLOR_PAIR(22) | A_DIM);
                                    box(city_win, 0, 0);
                                    wattroff(city_win, COLOR_PAIR(22) | A_DIM);

                                    wattron(city_win, A_BOLD);

                                    const char *title2 = _("Select City in");
                                    mvwprintw(city_win, 0, (menu_width - get_visual_width(title2) - get_visual_width(selected_country_name)) / 2, " %s %s ", title2, selected_country_name);
                                    mvwprintw(city_win, 1, 2, _("City")); mvwprintw(city_win, 1, (menu_width) / 2, _("County / State/Region/Province"));
                                    wattroff(city_win, A_BOLD);

                                    wattron(city_win, COLOR_PAIR(22)); // Cor padrão para os colchetes
                                    mvwprintw(city_win, 0, col_fechar, "[");
                                    mvwprintw(city_win, 0, col_fechar + 2, "]");
                                    wattroff(city_win, COLOR_PAIR(22));

                                    wattron(city_win, COLOR_PAIR(22) | A_BOLD);
                                    mvwprintw(city_win, 0, col_fechar + 1, "✖");
                                    wattroff(city_win, COLOR_PAIR(22) | A_BOLD);
                                    
                                    wattron(city_win, COLOR_PAIR(29) | A_DIM);
                                    wmove(city_win, 2, 2);
                                    whline(city_win, ACS_HLINE, menu_width - 4);
                                    wattroff(city_win, COLOR_PAIR(29) | A_DIM);

                                    //wrefresh(city_win);
                                    
                                    
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + city_scroll_offset;
                                        if (item_index < city_count) {
                                            int attr = (item_index == selected_city_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(city_win, attr);
                                            
                                            // Create a proper formatted string with better UTF-8 handling
                                            char display_line[256];
                                            int city_width = get_visual_width(cities[item_index]);                
                                            int adm_width = get_visual_width(states[item_index]) + get_visual_width(counties[item_index]) + (get_visual_width(counties[item_index]) > 0 ? 3 : 0);
                                            int padding = (menu_width - 5) / 2 - city_width;
                                            if (padding < 0) padding = 0;
                                            int padding2 = (menu_width - 5) / 2 - adm_width - 1;
                                            if (padding2 < 0) padding2 = 0;
                                            
                                            // Make sure we're handling UTF-8 properly - use mbstowcs for length calculation
                                            snprintf(display_line, sizeof(display_line), " %s%*s%s%s%s%*s ", 
                                                    cities[item_index], 
                                                    padding, 
                                                    "",
                                                    counties[item_index],
                                                    get_visual_width(counties[item_index]) > 0 ? " / " : "", 
                                                    states[item_index],
                                                    padding2,
                                                    "");
                                            
                                            mvwprintw(city_win, i + 3, 1, "%s", display_line);
                                            wattroff(city_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar(city_win, city_scroll_offset, city_count, max_display_items, 1);
                                    
                                    if (bar1 == SCROLLBAR_YES) {
                                        mvwaddstr(city_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(city_win, menu_height - 2, menu_width - 2, "▼");
                                    } 
                                    
                                    wnoutrefresh(city_win);
                                    doupdate();

                                }

                                // Se foi apenas um clique rápido fora do trilho, encerra imediatamente
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }

                                napms(10); 

                                int ch_check = wgetch(city_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(city_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(city_win, FALSE);
                        }
                    }
                                        
                    // ========================================================
                    // CASO B: O clique ocorreu no TEXTO de uma cidade
                    // ========================================================
                    else {
                        int start_x_absoluto = getbegx(city_win);
                        if (event.x >= start_x_absoluto && event.x < col_scrollbar_absoluta) {
                            
                            if (linha_clique_dados >= 0 && linha_clique_dados < max_display_items) {
                                int indice_clicado = city_scroll_offset + linha_clique_dados;
                                
                                if (indice_clicado < city_count) {
                                    // 1. Em qualquer clique (simples ou duplo), atualiza a seleção atual
                                    selected_city_index = indice_clicado;

                                    // 2. Verifica se foi um DUPLO CLIQUE
                                    if (event.bstate & BUTTON1_DOUBLE_CLICKED) {
                                        city_selected = 1;

                                        for (int i = 0; i < max_display_items; i++) {
                                            int item_index = i + city_scroll_offset;
                                            if (item_index < city_count) {
                                                int attr = (item_index == selected_city_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                                wattron(city_win, attr);
                                                
                                                // Create a proper formatted string with better UTF-8 handling
                                                char display_line[256];
                                                int city_width = get_visual_width(cities[item_index]);                
                                                int adm_width = get_visual_width(states[item_index]) + get_visual_width(counties[item_index]) + (get_visual_width(counties[item_index]) > 0 ? 3 : 0);
                                                int padding = (menu_width - 5) / 2 - city_width;
                                                if (padding < 0) padding = 0;
                                                int padding2 = (menu_width - 5) / 2 - adm_width - 1;
                                                if (padding2 < 0) padding2 = 0;
                                                
                                                // Make sure we're handling UTF-8 properly - use mbstowcs for length calculation
                                                snprintf(display_line, sizeof(display_line), " %s%*s%s%s%s%*s ", 
                                                        cities[item_index], 
                                                        padding, 
                                                        "",
                                                        counties[item_index],
                                                        get_visual_width(counties[item_index]) > 0 ? " / " : "", 
                                                        states[item_index],
                                                        padding2,
                                                        "");
                                                
                                                mvwprintw(city_win, i + 3, 1, "%s", display_line);
                                                wattroff(city_win, attr);
                                            }
                                        }
    
                                        desenhar_scrollbar(city_win, city_scroll_offset, city_count, max_display_items, 1);
    
                                        if (bar1 == SCROLLBAR_YES) {
                                            mvwaddstr(city_win, 1, menu_width - 2, "▲");
                                            mvwaddstr(city_win, menu_height - 2, menu_width - 2, "▼");
                                        } 
                                        
                                        wnoutrefresh(city_win);
                                        doupdate();
                                        
                                        // Se a sua estrutura usar um break externo ou return para sair da janela:
                                        break; 
                                    }
                                }
                            }
                        }
                    }
                }
                
            }
            break;

            case 10: // Enter
                city_selected = 1;
                break;
            case 27: // ESC
                // Cleanup and return                               
                //free_string_array(countries, country_count);
                free_countries(countries, country_count);
                free_string_array(cities, city_count);
                free_string_array(states, city_count);
                free_string_array(counties, city_count);
                delwin(country_win);
                delwin(country_shadow);
                delwin(city_win);
                delwin(city_shadow);
                close_database(db);

                drag_and_drop_off();

                return 0;
        }
    }
    
    // Now we have the selected city
    const char *selected_city_name = cities[selected_city_index];
    const char *selected_state = states[selected_city_index];
    const char *selected_county = counties[selected_city_index];
    
    // Get coordinates for the selected city
    sqlite3_stmt *stmt;
    const char *sql_select = 
                "SELECT a.lat, a.lon, a.elev, a.country, a.state, COALESCE(c.county, '') AS county, a.gmt_offset_secs, a.timezone "
                "FROM cities a "
                "LEFT JOIN counties c ON a.county_id = c.id "
                "WHERE a.country = ? "
                "AND a.state = ? COLLATE GLOBAL_SEM_ACENTO "
                "AND COALESCE(c.county, '') = ? "
                "AND a.city = ? COLLATE GLOBAL_SEM_ACENTO;"; 

    rc = sqlite3_prepare_v2(db, sql_select, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        //fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        show_alert_popup(_("Failed to prepare statement:"), sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        close_database(db);
        //free_string_array(countries, country_count);
        free_countries(countries, country_count);
        free_string_array(cities, city_count);
        free_string_array(states, city_count);
        free_string_array(counties, city_count);
        delwin(country_win);
        delwin(country_shadow);
        delwin(city_win);
        delwin(city_shadow);
        
        drag_and_drop_off();
        return 0;
    }
    
    sqlite3_bind_text(stmt, 1, selected_country_name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, selected_state, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, selected_county, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, selected_city_name, -1, SQLITE_TRANSIENT);

    //double lat = 0.0, lon = 0.0;
    char country[100];
    char state[100];
    char county[100];
    char tz_iana[100];
    int found = 0;
    
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        *lat = sqlite3_column_double(stmt, 0);
        *lon = sqlite3_column_double(stmt, 1);
        *elev = sqlite3_column_double(stmt, 2);
        snprintf(country, sizeof(country), "%s", sqlite3_column_text(stmt, 3));
        snprintf(state, sizeof(state), "%s", sqlite3_column_text(stmt, 4));
        snprintf(county, sizeof(county), "%s", sqlite3_column_text(stmt, 5));
        int gmt_offset_secs = sqlite3_column_int(stmt, 6);
        snprintf(tz_iana, sizeof(tz_iana), "%s", sqlite3_column_text(stmt, 7));

        snprintf(city_chart, 100, "%s", selected_city_name);
        snprintf(country_chart, 100, "%s", translate_country(country));
        //snprintf(country_chart, 100, "%s", country);
        snprintf(state_chart, 100, "%s", state);
        snprintf(county_chart, 100, "%s", county);
        snprintf(tz_iana_chart, 100, "%s", tz_iana);

        double tz_offset = -1;
        tz_offset = (double)(gmt_offset_secs / 3600);
        *tz_offset_chart = tz_offset;
        

        found = 1;
    }

    if (!found) {
        show_alert_popup(_("Warning: City not found in database."), selected_city_name);
        //free_string_array(countries, country_count);
        free_countries(countries, country_count);
        free_string_array(cities, city_count);
        free_string_array(states, city_count);
        free_string_array(counties, city_count);
        delwin(country_win);
        delwin(country_shadow);
        delwin(city_win);
        delwin(city_shadow);
        sqlite3_finalize(stmt);

        drag_and_drop_off();
        return 0;
    }
    
    sqlite3_finalize(stmt);
    close_database(db);
    
    //free_string_array(countries, country_count);
    free_countries(countries, country_count);
    free_string_array(cities, city_count);
    free_string_array(states, city_count);
    free_string_array(counties, city_count);
    delwin(country_win);
    delwin(country_shadow);
    delwin(city_win);
    delwin(city_shadow);
    
    drag_and_drop_off();

    return 1;

}


void set_default_city() {
    // char city_bkp[100] = "";
    // char country_bkp[100] = "";
    // char state_bkp[100] = "";
    // char county_bkp[100] = "";
    // char tz_iana_bkp[100] = "";
    // double tz_offset_bkp = TZ_OFFSET;
    // snprintf(city_bkp, 100, "%s", CITY);
    // snprintf(country_bkp, 100, "%s", COUNTRY);
    // snprintf(county_bkp, 100, "%s", COUNTY);
    // snprintf(state_bkp, 100, "%s", STATE);
    // snprintf(tz_iana_bkp, 100, "%s", TZ_IANA);

    double lat = 0.0, lon = 0.0, elev = 0.0;

    if (! load_city_coordinates(DEFAULT_CITY, DEFAULT_COUNTRY, DEFAULT_STATE, DEFAULT_COUNTY, DEFAULT_TZ_IANA, &DEFAULT_TZ_OFFSET, &lat, &lon, &elev)) {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Default city has not changed"));

        return;
    }
    // snprintf(DEFAULT_CITY, sizeof(DEFAULT_CITY), "%s", CITY);
    // snprintf(DEFAULT_STATE, sizeof(DEFAULT_STATE), "%s", STATE);
    // snprintf(DEFAULT_COUNTRY, sizeof(DEFAULT_COUNTRY), "%s", COUNTRY);
    // snprintf(DEFAULT_COUNTY, sizeof(DEFAULT_COUNTY), "%s", COUNTY);

    // snprintf(CITY, 100, "%s", city_bkp);
    // snprintf(COUNTRY, 100, "%s", country_bkp);
    // snprintf(STATE, 100, "%s", state_bkp);
    // snprintf(COUNTY, 100, "%s", county_bkp);
    // snprintf(TZ_IANA, 100, "%s", tz_iana_bkp);
    // TZ_OFFSET = tz_offset_bkp;

    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;

    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in set_default_city\n");
        return;
    }

    const char *sql_select_city = "SELECT a.id FROM cities a LEFT JOIN counties c ON a.county_id = c.id WHERE a.country = ? AND a.state = ? COLLATE GLOBAL_SEM_ACENTO AND COALESCE(c.county, '') = ? AND a.city = ? COLLATE GLOBAL_SEM_ACENTO;";
    rc = sqlite3_prepare_v2(db, sql_select_city, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        close_database(db);
        return;
    }
    sqlite3_bind_text(stmt, 1, DEFAULT_COUNTRY, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, DEFAULT_STATE, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, DEFAULT_COUNTY, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, DEFAULT_CITY, -1, SQLITE_STATIC);

    int found = 0;
    int city_id = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        city_id = sqlite3_column_int(stmt, 0);
        // char c_id[10];
        // snprintf(c_id, 10, "%d", city_id); 
        // show_alert_popup(c_id, "City ID:");
        found = 1;
    }
    
    sqlite3_stmt *stmt_ram = NULL;
    sqlite3_stmt *stmt_disc = NULL;

    char *sql_attach = sqlite3_mprintf("ATTACH DATABASE %Q AS disco;", DB_PATH);
    sqlite3_exec(db, sql_attach, NULL, NULL, NULL);
    sqlite3_free(sql_attach); 

    if (found) {
        const char *sql_update_ram  = "UPDATE main.profiles SET city_id = ? WHERE profile = 'default';";
        const char *sql_update_disc = "UPDATE disco.profiles SET city_id = ? WHERE profile = 'default';";

        if (sqlite3_prepare_v2(db, sql_update_ram, -1, &stmt_ram, NULL) != SQLITE_OK ||
            sqlite3_prepare_v2(db, sql_update_disc, -1, &stmt_disc, NULL) != SQLITE_OK) {
            
            show_alert_popup(sqlite3_errmsg(db), "Failed saving default location:");
            sqlite3_finalize(stmt);

            if (stmt_ram) sqlite3_finalize(stmt_ram);
            if (stmt_disc) sqlite3_finalize(stmt_disc);
            sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);
            return;
        }

        sqlite3_stmt *statements[2] = {stmt_ram, stmt_disc};

        for (int i = 0; i < 2; i++) {
            if (!statements[i]) continue;

            sqlite3_bind_int(statements[i], 1, city_id);
            //sqlite3_bind_text(statements[i], 2, "default", -1, SQLITE_STATIC);

            rc = sqlite3_step(statements[i]);
            if (rc != SQLITE_DONE) {
                show_alert_popup(sqlite3_errmsg(db), "Failed saving default location:");
                sqlite3_finalize(stmt);
                sqlite3_finalize(stmt_ram);
                sqlite3_finalize(stmt_disc);

                sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);
                return;
            }
            
        }
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Default city has changed"));
        
    } else {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("City not found! Default city has not changed."));
    }
    
    sqlite3_finalize(stmt);
    sqlite3_finalize(stmt_ram);
    sqlite3_finalize(stmt_disc);

    // 5. CORREÇÃO: Desconecta o arquivo físico liberando o arquivo em disco
    sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);
    close_database(db);

}
