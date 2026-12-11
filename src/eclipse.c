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


#define _XOPEN_SOURCE_EXTENDED 1
#include <string.h>
#include <math.h>
#include <ncursesw/curses.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <wchar.h>
#include <locale.h>
#include <float.h>

#include "helper.h"
#include "number_helper.h"
#include "fuso-horario.h"
#include "draw-chart.h"

#include "var.h"
#include "eclipse.h"

#ifndef WEOF
typedef unsigned int wint_t;
#endif


// Preenche visibilidade local e magnitude/obscurecimento para o geopos informado
static void calcular_detalhes_locais(DadosEclipse *out, const double geopos[3], int ifl) {
    double tret_loc[10] = {0};
    double attr[20]     = {0};
    char serr[256];
    double jd_busca = out->jd_maximo - 0.5; // Começa 12h antes do máximo global

    int ret_loc = 0;
    if (out->categoria == ECL_SOLAR) {
        ret_loc = swe_sol_eclipse_when_loc(jd_busca, ifl, (double *)geopos, tret_loc, attr, 0, serr);
    } else if (out->categoria == ECL_LUNAR) {
        ret_loc = swe_lun_eclipse_when_loc(jd_busca, ifl, (double *)geopos, tret_loc, attr, 0, serr);
    }

    // Confirma se o retorno é > 0 (visível) e se pertence ao mesmo evento (< 0.3 dias de diferença)
    if (ret_loc > 0 && fabs(tret_loc[0] - out->jd_maximo) < 0.3) {
        out->visivel_no_local = 1;
        out->jd_maximo_local  = tret_loc[0];
        
        if (out->categoria == ECL_SOLAR) {
            out->obscurecimento = attr[0];
            out->magnitude      = attr[1];
        } else {
            // Para eclipse lunar, attr[0] é magnitude umbral e attr[1] penumbral
            out->magnitude      = (attr[0] > 0.0) ? attr[0] : attr[1];
            out->obscurecimento = attr[0]; 
        }
    } else {
        out->visivel_no_local = 0;
        out->jd_maximo_local  = 0.0;
        out->magnitude        = 0.0;
        out->obscurecimento   = 0.0;
    }
}

static void preencher_struct_eclipse(DadosEclipse *out, CategoriaEclipse cat, int ret_flags, 
                                     const double tret[10], const double geopos[3], int ifl) {
    memset(out, 0, sizeof(DadosEclipse));
    if (ret_flags < 0) return;

    out->encontrado        = 1;
    out->categoria         = cat;
    out->flags_raw         = ret_flags;
    out->jd_maximo         = tret[0];
    out->jd_inicio_parcial = tret[2];
    out->jd_fim_parcial    = tret[3];
    out->jd_inicio_total   = tret[4];
    out->jd_fim_total      = tret[5];

    if (ret_flags & SE_ECL_TOTAL)              out->subtipo = SUBTIPO_TOTAL;
    else if (ret_flags & SE_ECL_ANNULAR)       out->subtipo = SUBTIPO_ANULAR;
    else if (ret_flags & SE_ECL_ANNULAR_TOTAL) out->subtipo = SUBTIPO_HIBRIDO;
    else if (ret_flags & SE_ECL_PARTIAL)       out->subtipo = SUBTIPO_PARCIAL;
    else if (ret_flags & SE_ECL_PENUMBRAL)     out->subtipo = SUBTIPO_PENUMBRAL;

    double xx[6];
    char serr[256];
    if (swe_calc_ut(out->jd_maximo, SE_SUN, ifl, xx, serr) >= 0)  out->lon_sol = xx[0];
    if (swe_calc_ut(out->jd_maximo, SE_MOON, ifl, xx, serr) >= 0) out->lon_lua = xx[0];

    // Se as coordenadas geográficas forem fornecidas, calcula a visibilidade local
    if (geopos != NULL) {
        calcular_detalhes_locais(out, geopos, ifl);
    }
}

// Busca o próximo (backward = 0) ou anterior (backward = 1) eclipse
int obter_eclipse_mais_proximo(double tjd_ut, int backward, const double geopos[3], DadosEclipse *resultado) {
    double tret_sol[10] = {0}, tret_lun[10] = {0};
    char serr[256];
    int ifl = SEFLG_SWIEPH | SEFLG_TOPOCTR;

    int ret_sol = swe_sol_eclipse_when_glob(tjd_ut, ifl, 0, tret_sol, backward, serr);
    int ret_lun = swe_lun_eclipse_when(tjd_ut, ifl, 0, tret_lun, backward, serr);

    if (ret_sol < 0 && ret_lun < 0) {
        memset(resultado, 0, sizeof(DadosEclipse));
        return 0;
    }

    int usar_solar = 0;
    if (ret_sol >= 0 && ret_lun < 0) {
        usar_solar = 1;
    } else if (ret_sol >= 0 && ret_lun >= 0) {
        usar_solar = backward ? (tret_sol[0] > tret_lun[0]) : (tret_sol[0] < tret_lun[0]);
    }

    if (usar_solar) {
        preencher_struct_eclipse(resultado, ECL_SOLAR, ret_sol, tret_sol, geopos, ifl);
    } else {
        preencher_struct_eclipse(resultado, ECL_LUNAR, ret_lun, tret_lun, geopos, ifl);
    }
    return 1;
}



// Verifica se 'jd_alvo' ocorre durante um eclipse.
// tolerancia_horas: use 0.0 para checar estritamente entre início e fim do eclipse,
// ou ex: 12.0 / 24.0 para considerar qualquer mapa/SAN no mesmo dia do eclipse.
int verificar_jd_e_eclipse(double jd_alvo, double tolerancia_dias, const double geopos[3], DadosEclipse *out) {
    DadosEclipse cand;
    
    // Busca o próximo eclipse a partir de 12 horas antes do jd_alvo
    if (!obter_eclipse_mais_proximo(jd_alvo - 0.5, 0, geopos, &cand)) {
        memset(out, 0, sizeof(DadosEclipse));
        return 0;
    }

    // Define os limites temporais do eclipse (se início/fim parcial existirem, usa-os; senão usa o máximo)
    double inicio = (cand.jd_inicio_parcial > 0.0) ? cand.jd_inicio_parcial : cand.jd_maximo;
    double fim    = (cand.jd_fim_parcial > 0.0)    ? cand.jd_fim_parcial    : cand.jd_maximo;

    // Verifica se jd_alvo está dentro da duração do eclipse (+ tolerância opcional)
    if (jd_alvo >= (inicio - tolerancia_dias) && jd_alvo <= (fim + tolerancia_dias)) {
        *out = cand;
        return 1;
    }

    memset(out, 0, sizeof(DadosEclipse));
    return 0;
}



// Helper: preenche signo, grau e casas a partir da longitude do eclipse
static void preencher_dados_astrologicos_linha(LinhaTabelaEclipse *item, double cusps[13]) {
    // No eclipse solar, o foco é o grau da conjunção (Sol/Lua).
    // No eclipse lunar, o foco é o grau da Lua eclipsada (em oposição ao Sol).
    double lon_foco = (item->dados.categoria == ECL_SOLAR)
                      ? item->dados.lon_sol
                      : item->dados.lon_lua;

    lon_foco = fmod(lon_foco, 360.0);
    if (lon_foco < 0.0) lon_foco += 360.0;

    item->signo_eclipse  = (int)(lon_foco / 30.0);
    item->grau_no_signo  = fmod(lon_foco, 30.0);
    item->casa_principal = get_house(lon_foco, cusps);

    if (item->dados.categoria == ECL_LUNAR) {
        item->casa_oposta = get_house(item->dados.lon_sol, cusps);
    } else {
        item->casa_oposta = item->casa_principal;
    }
}



const char *get_subtipo_ecl(int s) {
    switch(s) {
        case SUBTIPO_NENHUM: return _("None");
        case SUBTIPO_TOTAL: return _("Total");
        case SUBTIPO_ANULAR: return _("Anular");
        case SUBTIPO_PARCIAL: return _("Partial");
        case SUBTIPO_HIBRIDO: return _("Hybrid");
        case SUBTIPO_PENUMBRAL: return _("Penumbral");
        default: return "";        
    }

    return "";
}






int gerar_lista_eclipses_tabela(
    double jd_mapa,
    double jd_san,
    const double geopos[3],
    double cusps[13],
    int qtd_anteriores,
    int qtd_futuros,
    LinhaTabelaEclipse *lista_out,
    int max_itens
) {
    if (!lista_out || max_itens <= 0) return 0;

    int count = 0;
    const double TOLERANCIA_EVENTO = 0.25; // ~6 horas para casar máximo do eclipse com SAN ou Mapa

    // -------------------------------------------------------------------------
    // 1. BUSCAR ECLIPSES ANTERIORES (em ordem cronológica: do mais antigo ao mais recente)
    // -------------------------------------------------------------------------
    DadosEclipse temp_ant[32];
    if (qtd_anteriores > 32) qtd_anteriores = 32;

    int achados_ant = 0;
    // Começamos 0.5 dia após jd_mapa caso o próprio jd_mapa seja um eclipse
    double cursor = jd_mapa + 0.5;

    for (int i = 0; i < qtd_anteriores; i++) {
        DadosEclipse ecl;
        if (!obter_eclipse_mais_proximo(cursor, 1, geopos, &ecl)) break;

        // Se este eclipse for posterior ao jd_mapa + tolerância, recua o cursor e ignora
        if (ecl.jd_maximo > jd_mapa + TOLERANCIA_EVENTO) {
            cursor = ecl.jd_maximo - 1.0;
            i--;
            continue;
        }

        temp_ant[achados_ant++] = ecl;
        cursor = ecl.jd_maximo - 1.0; // Recua 1 dia para buscar o anterior
    }

    int mapa_ja_marcado = 0;

    // Insere no array final invertendo a ordem (mais antigo -> mais recente)
    for (int i = achados_ant - 1; i >= 0 && count < max_itens; i--) {
        LinhaTabelaEclipse *linha = &lista_out[count++];
        memset(linha, 0, sizeof(LinhaTabelaEclipse));
        linha->dados = temp_ant[i];

        // Verifica se este eclipse coincide com o mapa atual
        if (fabs(linha->dados.jd_maximo - jd_mapa) <= TOLERANCIA_EVENTO) {
            linha->flags_ref |= REF_ECL_MAPA_ATUAL;
            mapa_ja_marcado = 1;
        } else {
            linha->flags_ref |= REF_ECL_ANTERIOR;
        }

        // Verifica se este eclipse coincide com a SAN
        if (jd_san > 0.0 && fabs(linha->dados.jd_maximo - jd_san) <= TOLERANCIA_EVENTO) {
            linha->flags_ref |= REF_ECL_SAN;
        }

        preencher_dados_astrologicos_linha(linha, cusps);
    }

    // -------------------------------------------------------------------------
    // 2. INSERIR LINHA DE REFERÊNCIA DO MAPA ATUAL (caso não tenha caído em eclipse)
    // -------------------------------------------------------------------------
    if (!mapa_ja_marcado && count < max_itens) {
        LinhaTabelaEclipse *linha_mapa = &lista_out[count++];
        memset(linha_mapa, 0, sizeof(LinhaTabelaEclipse));
        linha_mapa->flags_ref       = REF_MARCADOR_MAPA;
        linha_mapa->dados.jd_maximo = jd_mapa; // Guarda o JD do mapa para exibir data/hora na linha
    }

    // -------------------------------------------------------------------------
    // 3. BUSCAR ECLIPSES FUTUROS (a partir de jd_mapa)
    // -------------------------------------------------------------------------
    cursor = jd_mapa + TOLERANCIA_EVENTO;

    for (int i = 0; i < qtd_futuros && count < max_itens; i++) {
        DadosEclipse ecl;
        if (!obter_eclipse_mais_proximo(cursor, 0, geopos, &ecl)) break;

        LinhaTabelaEclipse *linha = &lista_out[count++];
        memset(linha, 0, sizeof(LinhaTabelaEclipse));
        linha->dados     = ecl;
        linha->flags_ref = REF_ECL_FUTURO;

        preencher_dados_astrologicos_linha(linha, cusps);
        cursor = ecl.jd_maximo + 1.0; // Avança 1 dia para buscar o próximo
    }

    return count;
}



void display_tabela_eclipses(LinhaTabelaEclipse *lista, int total_itens, char *tz_iana, int corte, double lon) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 28;
    int table_width = max_x - 10;
    int start_y = (max_y - table_height) / 2;
    int start_x = 5;
    
    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    keypad(table_win, TRUE);

    
    
    

    int seletor_linha_atual = 0;
    int scroll_offset = 0;
    int max_linhas_exibicao = table_height - 10;
    
    WINDOW *scroll_pad = newpad(total_itens * 6 + 100, table_width - 8);
    wbkgd(scroll_pad, COLOR_PAIR(13) | FLAGS);

    wattron(shadow_win, COLOR_PAIR(9)); 
    box(shadow_win, 0, 0); 
    wattroff(shadow_win, COLOR_PAIR(9));
    wbkgd(shadow_win, COLOR_PAIR(13));
    wnoutrefresh(shadow_win);

    wbkgd(table_win, COLOR_PAIR(13) | FLAGS);

    // 2. Desenha o botão [X] no canto superior direito
    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);
    wnoutrefresh(table_win);


    // Ative os bits do Botão 4 e Botão 5 (Scroll Wheel) na sua máscara
    // 002000000000 é o bit bruto do BUTTON5_PRESSED se ele não estiver definido
    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION | BUTTON4_PRESSED | 002000000000, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    int loop_interativo = 1;
    while (loop_interativo) {
        werase(table_win);
        werase(scroll_pad);        
        
        box(table_win, 0, 0); 
        //wbkgd(table_win, COLOR_PAIR(13) | FLAGS);
        wattron(table_win, A_BOLD);
        const char *title = _(" Eclipses ");
        mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);
        wattroff(table_win, A_BOLD);

        wattron(table_win, COLOR_PAIR(13));
        mvwprintw(table_win, 0, col_fechar, "[");
        mvwprintw(table_win, 0, col_fechar + 2, "]");
        wattroff(table_win, COLOR_PAIR(13));

        wattron(table_win, COLOR_PAIR(13) | A_BOLD);
        mvwprintw(table_win, 0, col_fechar + 1, "✖");
        wattroff(table_win, COLOR_PAIR(13) | A_BOLD);
        
        

        //wattron(table_win, COLOR_PAIR(10) | A_DIM);
        cchar_t traco_horizontal;
        setcchar(&traco_horizontal, L"─", A_NORMAL, 0, NULL);
        mvwhline_set(table_win, 4, 2, &traco_horizontal, table_width - 5);

        int col_type = 2, col_sub_type = 12, col_dt_time = 25, col_mag = 54, col_zod = 70, col_house = 86, col_local = 99, col_ref = 108;
        int line_header = 5;
        int col_pad = 4;

        wattron(table_win, A_BOLD | COLOR_PAIR(13));
        mvwprintw(table_win, line_header, col_type + col_pad, _("Type"));
        mvwprintw(table_win, line_header, col_sub_type + col_pad, _("Subtype"));
        mvwprintw(table_win, line_header, col_dt_time + col_pad, _("Date/Time (Apex)"));
        mvwprintw(table_win, line_header, col_mag + col_pad, _("Obscuration"));
        mvwprintw(table_win, line_header, col_zod + col_pad, _("Zod. Long."));
        mvwprintw(table_win, line_header, col_house + col_pad, _("House"));
        mvwprintw(table_win, line_header, col_local + col_pad, _("Local?"));
        mvwprintw(table_win, line_header, col_ref + col_pad, _("Ref"));
        
        wattroff(table_win, A_BOLD | COLOR_PAIR(13));



        // wattron(table_win, COLOR_PAIR(13));
        // wmove(table_win, 3, 2);
        // whline(table_win, ACS_HLINE, table_width - 5);
        // wattroff(table_win, COLOR_PAIR(13));

        mvwhline_set(table_win, 6, 2, &traco_horizontal, table_width - 5);

        
        
        // --- PREENCHIMENTO DO PAD VIRTUAL ---
        int row_pad = 0;
        
        // Array para guardar em qual linha física do PAD cada registro começou
        // Essencial para o cálculo matemático do scroll automático acompanhar o seletor
        int linha_inicio_registro[total_itens];
        memset(linha_inicio_registro, 0, sizeof(linha_inicio_registro));
        

        if (total_itens == 0) {
            wattron(scroll_pad, A_DIM);
            mvwprintw(scroll_pad, row_pad, col_type, _("No Eclipses found."));
            wattroff(scroll_pad, A_DIM);
        } else {
            for (int i = 0; i < total_itens; i++) {
                
                linha_inicio_registro[i] = row_pad; // Salva o marco zero visual do lote i
                bool is_linha_focada = (i == seletor_linha_atual);

                LinhaTabelaEclipse *e = &lista[i];

                struct tm t_eclipse = {0};
                t_eclipse = julian_day_para_struct_tm2(e->dados.jd_maximo, corte);

                int tipo_time_ecl = TZ_TIME;
                int gregflag_ecl = determinar_calendario_swe(t_eclipse.tm_year + 1900, t_eclipse.tm_mon + 1, t_eclipse.tm_mday, CAL_AUTO, corte);
                double offset_ecl = (double)obter_offset_total_segundos(tz_iana, lon, t_eclipse.tm_year + 1900, t_eclipse.tm_mon + 1, t_eclipse.tm_mday, t_eclipse.tm_hour, t_eclipse.tm_min, gregflag_ecl, &tipo_time_ecl) / 3600.0;
        
                char last_ecl_time[32] = "--/--/---- --:--:--";        
                format_event_date_time(e->dados.jd_maximo, offset_ecl, last_ecl_time, 32, gregflag_ecl, tipo_time_ecl);
         

                int degree = (int)e->grau_no_signo;
                double minutos_decimais = (e->grau_no_signo - degree) * 60.0;
                int min = (int)minutos_decimais;
                
                double segundos_decimais = (minutos_decimais - min) * 60.0;
                int seg = (int)round(segundos_decimais);

                if (seg >= 60) {
                    seg = 0;
                    min++;
                    if (min >= 60) {
                        min = 0;
                        degree++;
                        
                        // TRAVA EXTRA DE BORDA DO SIGNO:
                        // Se o arredondamento jogou o planeta para 30°, nós seguramos ele em 29°59'59"
                        // para não exibir "30°" na tela e não dessincronizar com a string do signo natal.
                        if (degree >= 30) {
                            degree = 29;
                            min = 59;
                            seg = 59;
                        }
                    }
                }
                char sign_str[10];
                snprintf(sign_str, sizeof(sign_str), "%s", get_sign(e->signo_eclipse));


                int color_pair = e->dados.categoria == ECL_SOLAR ? 84 : (e->dados.categoria == ECL_LUNAR ? 62 : 12);
                int attr = (e->flags_ref & REF_MARCADOR_MAPA || e->flags_ref & REF_ECL_SAN || e->flags_ref & REF_ECL_MAPA_ATUAL) ? A_BOLD | A_ITALIC : A_BOLD;

                
                
                if (is_linha_focada) {
                    wattron(scroll_pad, COLOR_PAIR(37) | A_BOLD | A_REVERSE);
                    mvwhline(scroll_pad, row_pad, 0, ' ', table_width - 7);
                }
                else {
                    wattron(scroll_pad, COLOR_PAIR(color_pair) | attr);
                }


                mvwprintw(scroll_pad, row_pad, col_type, "%s", e->dados.categoria == ECL_SOLAR ? _("Solar") : (e->dados.categoria == ECL_LUNAR ? _("Lunar") : _("None")));
                mvwprintw(scroll_pad, row_pad, col_sub_type, "%s", get_subtipo_ecl(e->dados.subtipo));
                mvwprintw(scroll_pad, row_pad, col_dt_time, "%s", last_ecl_time);
                
                if (!(e->flags_ref & REF_MARCADOR_MAPA)) {                    
                    if (e->dados.visivel_no_local && e->dados.categoria == ECL_SOLAR) {
                        mvwprintw(scroll_pad, row_pad, col_mag, "%8.4f %%", e->dados.obscurecimento * 100);
                    } else {
                        mvwprintw(scroll_pad, row_pad, col_mag, "    %s", "-");
                    }
                    mvwprintw(scroll_pad, row_pad, col_zod, "%02d°%s%02d'%02d\"", degree, sign_str, min, seg);
                    char *hc1 = intToRoman(e->casa_principal);
                    char *hc2 = intToRoman(e->casa_oposta);

                    if (e->dados.categoria == ECL_SOLAR) {
                        mvwprintw(scroll_pad, row_pad, col_house, "%s", hc1);
                    } else {
                        mvwprintw(scroll_pad, row_pad, col_house, "%s (%s)", hc1, hc2);
                    }
                    
                    mvwprintw(scroll_pad, row_pad, col_local, "%s", e->dados.visivel_no_local ? "✔️" : "");
                    free(hc1);
                    free(hc2); 
                }
                
                char ref_str[50];
                memset(ref_str, 0, sizeof(ref_str));

                if (e->flags_ref & REF_ECL_SAN)                snprintf(ref_str, 50, "%s", _("[SAN]"));
                else if (e->flags_ref & REF_ECL_ANTERIOR)      snprintf(ref_str, 50, "%s", _("Previous"));
                else if (e->flags_ref & REF_ECL_FUTURO)        snprintf(ref_str, 50, "%s", _("Future"));
                else if (e->flags_ref & REF_ECL_MAPA_ATUAL)    snprintf(ref_str, 50, "%s", _("[This Chart]"));
                else if (e->flags_ref & REF_MARCADOR_MAPA)     snprintf(ref_str, 50, "%s", _("[This Chart / No Eclipse]"));

                
                if (e->flags_ref & REF_ECL_SAN || e->flags_ref & REF_ECL_MAPA_ATUAL) wattron(scroll_pad, COLOR_PAIR(11) | A_BOLD | A_BLINK);
                mvwprintw(scroll_pad, row_pad, col_ref, "%s", ref_str);
                if (e->flags_ref & REF_ECL_SAN || e->flags_ref & REF_ECL_MAPA_ATUAL) wattroff(scroll_pad, COLOR_PAIR(11) | A_BOLD | A_BLINK);

                
                wattroff(scroll_pad, COLOR_PAIR(color_pair) | attr);                
                wattroff(scroll_pad, COLOR_PAIR(37) | COLOR_PAIR(13) | A_BOLD | A_REVERSE);

                
                wattron(scroll_pad, COLOR_PAIR(10) | A_DIM);
                mvwhline_set(scroll_pad, row_pad + 1, 2, &traco_horizontal, table_width - 7);
                wattroff(scroll_pad, COLOR_PAIR(10) | A_DIM);


                row_pad += 2; 
            }
        }

        int total_linhas_virtuais_pad = row_pad;

        if (total_itens > 0) {
            int linha_foco_fisica = linha_inicio_registro[seletor_linha_atual];
            // Se a barra subiu além do topo visível, empurra o scroll para cima
            if (linha_foco_fisica < scroll_offset) {
                scroll_offset = linha_foco_fisica;
            }
            // Se a barra desceu além do fundo visível, empurra o scroll para baixo
            if (linha_foco_fisica >= (scroll_offset + max_linhas_exibicao)) {
                scroll_offset = linha_foco_fisica - max_linhas_exibicao + 2;
            }
        }

        if (scroll_offset > total_linhas_virtuais_pad - max_linhas_exibicao) scroll_offset = total_linhas_virtuais_pad - max_linhas_exibicao;
        if (scroll_offset < 0) scroll_offset = 0;

        // Rodapé Fixo
        mvwhline_set(table_win, table_height - 4, 2, &traco_horizontal, table_width - 5);

        if (total_linhas_virtuais_pad > max_linhas_exibicao) {
            wattron(table_win, COLOR_PAIR(8) | A_BOLD);
            mvwprintw(table_win, table_height - 2, 4, "%s %03d-%03d %s %03d",
                _("Showing"),
                scroll_offset / 2 + 1, 
                ((scroll_offset + max_linhas_exibicao) > total_itens * 2) ? total_itens : (scroll_offset / 2 + max_linhas_exibicao / 2),
                _("of"),
                total_itens                
            );
            wattroff(table_win, COLOR_PAIR(8) | A_BOLD);                
        }
        wattroff(table_win, A_DIM);
        mvwprintw(table_win, table_height - 1, 2, _("Press ESC to return to chart ─ [P] Print to File"));


        int altura_barra = max_linhas_exibicao - 1;
        
        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(table_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar3(table_win, scroll_offset, total_linhas_virtuais_pad, max_linhas_exibicao, altura_barra, 6);
        wattroff(table_win, COLOR_PAIR(28) | flag);

        mvwaddstr(table_win, 6, table_width - 2, "▲");
        mvwaddstr(table_win, 6 + altura_barra + 1, table_width - 2, "▼");
        
        wnoutrefresh(table_win);

        pnoutrefresh(scroll_pad, scroll_offset, 0, start_y + 7, start_x + 4, start_y + 7 + max_linhas_exibicao - 2, start_x + table_width - 5);
        doupdate();

        int ch = wgetch(table_win);
        switch (ch) {
            case KEY_DOWN: // Seta para Baixo: move a barra de seleção para o próximo lote
                if (seletor_linha_atual < total_itens - 1) {
                    seletor_linha_atual++;
                }
                break;
            case KEY_UP: // Seta para Cima: move a barra de seleção para o lote anterior
                if (seletor_linha_atual > 0) {
                    seletor_linha_atual--;
                }
                break;
            case 10: 
            case 13:
            case KEY_ENTER:
                if (total_itens > 0) {
                    
                    if (!(lista[seletor_linha_atual].flags_ref & REF_MARCADOR_MAPA)) {
                        //abrir_janela_detalhes_eclipse(&lista_eclipses[item_selecionado]);
                    }
                                       
                    touchwin(shadow_win);
                    wnoutrefresh(shadow_win);
                    touchwin(table_win);
                    wnoutrefresh(table_win);



                    doupdate();
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(table_win);
                    int col_clique_janela = event.x - getbegx(table_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(table_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            loop_interativo = 0;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }

                    int col_scrollbar_absoluta = getbegx(table_win) + (getmaxx(table_win) - 2);

                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Definições exatas baseadas nas suas coordenadas de renderização
                        int linha_seta_cima = 6;
                        int offset_inicio_barra = 6 + 1; // Linha 7
                        int altura_canal_barra = altura_barra;
                        int linha_seta_baixo = 6 + altura_barra + 1;

                        int max_scroll_y = total_linhas_virtuais_pad - max_linhas_exibicao;
                        if (max_scroll_y < 0) max_scroll_y = 0;

                        // ========================================================
                        // A: CLIQUE NA SETA PARA CIMA (▲) - PASSO DE 2 EM 2
                        // ========================================================
                        if (linha_clique_janela == linha_seta_cima) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (scroll_offset > 1) {
                                        scroll_offset -= 2; // Pula o registro + a linha em branco

                                        if (seletor_linha_atual > 0) {
                                            seletor_linha_atual--;
                                            if (seletor_linha_atual < scroll_offset) {
                                                scroll_offset = seletor_linha_atual;
                                            }
                                        }
                                        
                                        // Sincroniza o seletor visual
                                        if (total_itens > 0) {
                                            for (int i = 0; i < total_itens; i++) {
                                                if (linha_inicio_registro[i] >= scroll_offset) {
                                                    seletor_linha_atual = i;
                                                    break;
                                                }
                                            }
                                        }

                                        // Redesenho imediato
                                        desenhar_scrollbar3(table_win, scroll_offset, total_linhas_virtuais_pad, max_linhas_exibicao, altura_barra, 6);
                                        wnoutrefresh(table_win);
                                        pnoutrefresh(scroll_pad, scroll_offset, 0, start_y + 7, start_x + 4, start_y + 7 + max_linhas_exibicao - 2, start_x + table_width - 5);
                                        doupdate();
                                    } else {
                                        scroll_offset = 0;
                                    }

                                    napms(100); // Ritmo confortável para o pulo duplo

                                    int ch_check = wgetch(table_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(table_win, FALSE);
                            }
                        }
                        
                        // ========================================================
                        // B: CLIQUE NA SETA PARA BAIXO (▼) - PASSO DE 2 EM 2
                        // ========================================================
                        else if (linha_clique_janela == linha_seta_baixo) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (scroll_offset < max_scroll_y - 1) {
                                        scroll_offset += 2; // Avança o registro + a linha em branco

                                        if (seletor_linha_atual < total_itens - 1) {
                                            seletor_linha_atual++;
                                            if (seletor_linha_atual >= scroll_offset + max_linhas_exibicao) {
                                                scroll_offset = seletor_linha_atual - max_linhas_exibicao + 1;
                                            }
                                        }
                                        
                                        // Sincroniza o seletor visual
                                        if (total_itens > 0) {
                                            for (int i = 0; i < total_itens; i++) {
                                                if (linha_inicio_registro[i] >= scroll_offset) {
                                                    seletor_linha_atual = i;
                                                    break;
                                                }
                                            }
                                        }

                                        // Redesenho imediato
                                        desenhar_scrollbar3(table_win, scroll_offset, total_linhas_virtuais_pad, max_linhas_exibicao, altura_barra, 6);
                                        wnoutrefresh(table_win);
                                        pnoutrefresh(scroll_pad, scroll_offset, 0, start_y + 7, start_x + 4, start_y + 7 + max_linhas_exibicao - 2, start_x + table_width - 5);
                                        doupdate();
                                    } else {
                                        scroll_offset = max_scroll_y;
                                    }

                                    napms(100);

                                    int ch_check = wgetch(table_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(table_win, FALSE);
                            }
                        }

                        // ========================================================
                        // C: TRILHO DINÂMICO (ARRASTO COM ALINHAMENTO PAR)
                        // ========================================================
                        else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(table_win, TRUE);

                            int posicao_relativa_tela = seletor_linha_atual - scroll_offset;
                            if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_linhas_exibicao) {
                                posicao_relativa_tela = 0; // Fallback de segurança
                            }

                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && (altura_canal_barra - 1) > 0) {
                                linha_trilho_atual = (scroll_offset * (altura_canal_barra - 1)) / max_scroll_y;
                            }
                            int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            int linha_inicial_mouse = linha_clique_janela;
                            int scroll_offset_original = scroll_offset;

                            while (1) {
                                int novo_offset = scroll_offset;
                                int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                if (modo_arrasto_trilho) {
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if ((altura_canal_barra - 1) > 0 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (altura_canal_barra - 1);
                                        novo_offset = scroll_offset_original + delta_scroll;
                                    }
                                } else {
                                    if (linha_clique_barra >= 0 && linha_clique_barra < altura_canal_barra) {
                                        if ((altura_canal_barra - 1) > 0 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (altura_canal_barra - 1);
                                        }
                                    }
                                }

                                // ALINHAMENTO PAR: Força a rolagem a respeitar o bloco (registro + linha em branco)
                                novo_offset = (novo_offset / 2) * 2;

                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (scroll_offset != novo_offset) {
                                    scroll_offset = novo_offset;

                                    seletor_linha_atual = scroll_offset + posicao_relativa_tela;
                                    
                                    if (total_itens > 0) {
                                        for (int i = 0; i < total_itens; i++) {

                                            if (linha_inicio_registro[i] >= scroll_offset) {
                                                seletor_linha_atual = i;
                                                break;
                                            }
                                        }
                                    }
                                    desenhar_scrollbar3(table_win, scroll_offset, total_linhas_virtuais_pad, max_linhas_exibicao, altura_barra, 6);
                                    wnoutrefresh(table_win);
                                    pnoutrefresh(scroll_pad, scroll_offset, 0, start_y + 7, start_x + 4, start_y + 7 + max_linhas_exibicao - 2, start_x + table_width - 5);
                                    doupdate();
                                }
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }
                                napms(80); // Amostragem equilibrada para saltos duplos
                                
                                int ch_check = wgetch(table_win);
                                
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(table_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(table_win, FALSE);
                        }
                        
                    }
                    else {
                        int pad_top_y    = start_y + 7;
                        int pad_bottom_y = start_y + 7 + max_linhas_exibicao - 2;
                        int pad_left_x   = start_x + 2;
                        int pad_right_x  = start_x + table_width - 5;

                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | BUTTON1_PRESSED)) {
                            if (event.y >= pad_top_y && event.y <= pad_bottom_y &&
                                event.x >= pad_left_x && event.x <= pad_right_x) {
                                
                                // Converte Y da tela para a linha interna do scroll_pad
                                int linha_no_pad = scroll_offset + (event.y - pad_top_y);
                                int idx_clicado  = linha_no_pad / 2;
                
                                if (idx_clicado >= 0 && idx_clicado < total_itens) {
                                    seletor_linha_atual = idx_clicado;
                
                                    // Opcional: se clicar duas vezes (ou clicar em uma linha que JÁ estava selecionada), abre os detalhes
                                    if (event.bstate & BUTTON1_DOUBLE_CLICKED) {
                                        if (!(lista[seletor_linha_atual].flags_ref & REF_MARCADOR_MAPA)) {
                                            //abrir_janela_detalhes_eclipse(&lista[seletor_linha_atual]);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                break;
            }      
            case 27:
            case 'q':
            case 'Q':
                loop_interativo = 0;
                break;
        }
    }

    delwin(scroll_pad); 
    delwin(shadow_win); 
    delwin(table_win); 
    touchwin(stdscr); 
    refresh();

    drag_and_drop_off();

}


// Calcula a menor distância angular entre duas longitudes (0.0 a 180.0)
static double diferenca_angular_minima(double lon1, double lon2) {
    double diff = fabs(fmod(lon1 - lon2, 360.0));
    if (diff > 180.0) diff = 360.0 - diff;
    return diff;
}

void calcular_analise_tradicional_eclipse(
    const DadosEclipse *ecl,
    int casa_eclipse,
    int usar_nodo_verdadeiro,
    AnaliseTradicionalEclipse *out
) {
    memset(out, 0, sizeof(AnaliseTradicionalEclipse));
    if (!ecl || !ecl->encontrado) return;

    // -------------------------------------------------------------------------
    // 1. DURAÇÃO DO FENÔMENO E REGRA DE PTOLOMEU (Tetrabiblos II.6)
    // -------------------------------------------------------------------------
    // Nota: Em eclipses muito rasos onde tret[2]/tret[3] possam vir zerados,
    // usamos um fallback seguro de 0.0.
    if (ecl->jd_fim_parcial > ecl->jd_inicio_parcial && ecl->jd_inicio_parcial > 0.0) {
        out->duracao_fenomeno_horas = (ecl->jd_fim_parcial - ecl->jd_inicio_parcial) * 24.0;
    } else {
        out->duracao_fenomeno_horas = 0.0;
    }

    if (ecl->categoria == ECL_SOLAR) {
        // Eclipse Solar: 1 hora de duração = 1 ano de efeito
        double total_anos = out->duracao_fenomeno_horas;
        out->efeito_anos  = (int)floor(total_anos);
        
        double resto_meses = (total_anos - out->efeito_anos) * 12.0;
        out->efeito_meses  = (int)floor(resto_meses);
        out->efeito_dias   = (int)round((resto_meses - out->efeito_meses) * 30.0);
    } else {
        // Eclipse Lunar: 1 hora de duração = 1 mês de efeito
        double total_meses = out->duracao_fenomeno_horas;
        out->efeito_anos   = (int)floor(total_meses / 12.0);
        
        double resto_meses = fmod(total_meses, 12.0);
        out->efeito_meses  = (int)floor(resto_meses);
        out->efeito_dias   = (int)round((resto_meses - out->efeito_meses) * 30.0);
    }

    // Ajuste de arredondamento (ex: 30 dias -> +1 mês)
    if (out->efeito_dias >= 30) {
        out->efeito_dias -= 30;
        out->efeito_meses++;
    }
    if (out->efeito_meses >= 12) {
        out->efeito_meses -= 12;
        out->efeito_anos++;
    }

    // Estimativa tradicional do início dos efeitos (Ptolomeu II.6):
    // Quadrante Oriental (Casas 1, 12, 11): 1º quadrimestre (1 a 4 meses)
    // Quadrante Meridional (Casas 10, 9, 8): 2º quadrimestre (4 a 8 meses)
    // Quadrante Ocidental (Casas 7, 6, 5) : 3º quadrimestre (8 a 12 meses)
    // Quadrante Subterrâneo (Casas 4, 3, 2): também associado ao 2º/3º quadrimestre
    if (casa_eclipse == 1 || casa_eclipse == 12 || casa_eclipse == 11) {
        out->inicio_efeito_mes_min = 1;
        out->inicio_efeito_mes_max = 4;
    } else if (casa_eclipse == 10 || casa_eclipse == 9 || casa_eclipse == 8) {
        out->inicio_efeito_mes_min = 4;
        out->inicio_efeito_mes_max = 8;
    } else {
        out->inicio_efeito_mes_min = 8;
        out->inicio_efeito_mes_max = 12;
    }

    // -------------------------------------------------------------------------
    // 2. PROXIMIDADE AOS NODOS LUNARES E LATITUDE ECLÍPTICA DA LUA
    // -------------------------------------------------------------------------
    double xx_lua[6]  = {0};
    double xx_nodo[6] = {0};
    char serr[256];
    int ifl = SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_TOPOCTR;
    int tipo_nodo = usar_nodo_verdadeiro ? SE_TRUE_NODE : SE_MEAN_NODE;

    if (swe_calc_ut(ecl->jd_maximo, SE_MOON, ifl, xx_lua, serr) >= 0 &&
        swe_calc_ut(ecl->jd_maximo, tipo_nodo, ifl, xx_nodo, serr) >= 0) {

        double lon_lua   = xx_lua[0];
        out->latitude_lua = xx_lua[1]; // Latitude eclíptica da Lua (+ Norte, - Sul)

        double lon_nodo_norte = xx_nodo[0];
        double lon_nodo_sul   = fmod(lon_nodo_norte + 180.0, 360.0);

        double dist_norte = diferenca_angular_minima(lon_lua, lon_nodo_norte);
        double dist_sul   = diferenca_angular_minima(lon_lua, lon_nodo_sul);

        if (dist_norte <= dist_sul) {
            out->nodo_norte_mais_proximo = 1; // Cabeça do Dragão (☊)
            out->distancia_nodo          = dist_norte;
        } else {
            out->nodo_norte_mais_proximo = 0; // Cauda do Dragão (☋)
            out->distancia_nodo          = dist_sul;
        }

        // Verifica se a Lua está se aproximando ou se afastando do nodo:
        // Se a distância angular daqui a 10 minutos (1/144 dia) for menor, é aplicativo.
        double xx_lua_f[6], xx_nodo_f[6];
        if (swe_calc_ut(ecl->jd_maximo + (1.0 / 144.0), SE_MOON, SEFLG_SWIEPH, xx_lua_f, serr) >= 0 &&
            swe_calc_ut(ecl->jd_maximo + (1.0 / 144.0), tipo_nodo, SEFLG_SWIEPH, xx_nodo_f, serr) >= 0) {
            
            double lon_alvo_f = out->nodo_norte_mais_proximo 
                                ? xx_nodo_f[0] 
                                : fmod(xx_nodo_f[0] + 180.0, 360.0);
            double dist_futura = diferenca_angular_minima(xx_lua_f[0], lon_alvo_f);
            out->aplicacao_ao_nodo = (dist_futura < out->distancia_nodo) ? 1 : 0;
        }
    }
}

