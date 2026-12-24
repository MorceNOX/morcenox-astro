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

#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ncursesw/curses.h>
#include "var.h"
#include "helper.h"
#include "draw-chart.h"
#include "planet_table.h"
#include "db-utils.h"
#include "almuten.h"




int obter_indice_matriz_dig(int id_almuten) {
    // Se for um dos 7 planetas tradicionais (IDs de 1 a 7), o índice na matriz dig é direto (ID - 1) -> 0 a 6
    if (id_almuten <= 7) {
        return id_almuten - 1;
    }

    if (show_modern_planets) {
        // Se os modernos estão ativos, o mapeamento continua linear direto:
        // ID 8, 9, 10 (Urano, Netuno, Plutão) -> índices 7, 8, 9
        // ID 11, 12 (Nodos) -> índices 10, 11
        return id_almuten - 1;
    } else {
        // Se os modernos NÃO estão ativos, Urano(8), Netuno(9) e Plutão(10) não existem na matriz dig.
        // O Nodo Norte (ID 11) vira índice 7. O Nodo Sul (ID 12) vira índice 8.
        if (id_almuten == 11) return 7;
        if (id_almuten == 12) return 8;
    }

    return -1; // Caso caia em Urano/Netuno/Plutão com a flag desativada
}



int get_dig_hyleg_points(int id_planeta, PontosHylegiacos pontos) {
    int total_dignidades = 0;
    
    // Vetor com as longitudes dos 5 pontos hylegíacos essenciais
    double longitudes[5] = {pontos.sol_lon, pontos.lua_lon, pontos.asc_lon, pontos.fortuna_lon, pontos.sizigia_lon};

    for (int p = 0; p < 5; p++) {
        double lon = longitudes[p];
        int sign = (int)floor(lon / 30.0) + 1;
        
        int n_ruler, n_exalted, n_exile, n_fall, r1, r2, r3;
        get_rulers_by_sign_id(sign, &n_ruler, &n_exalted, &n_exile, &n_fall, &r1, &r2, &r3);

        int term_ruler = get_term_ruler(lon);    
        int decan = get_decan(lon);
        int decan_ruler = get_decan_ruler(decan);    

        int n_term = converter_codigo_planeta(term_ruler);
        int n_dec = converter_codigo_planeta(decan_ruler);

        // Incrementa se o planeta possuir qualquer uma das 5 dignidades essenciais positivas neste ponto
        if (id_planeta == n_ruler) total_dignidades++;
        if (id_planeta == n_exalted) total_dignidades++;
        if (id_planeta == r1) total_dignidades++;
        if (id_planeta == r2) total_dignidades++;
        if (id_planeta == r3) total_dignidades++;
        if (id_planeta == n_term) total_dignidades++;
        if (id_planeta == n_dec) total_dignidades++;
    }

    return total_dignidades;
}


int get_governed_points_count(int id_planeta, PlotObject *plots) {
    int total_governanca = 0;
    int object_diff = show_modern_planets ? 0 : 3;

    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
        
        int n_ruler, n_exalted, n_exile, n_fall, r1, r2, r3;
        int sign = (int)floor(plots[i].longitude / 30.0) + 1;
        
        get_rulers_by_sign_id(sign, &n_ruler, &n_exalted, &n_exile, &n_fall, &r1, &r2, &r3);

        // Se o planeta que estamos testando governar este ponto por Domicílio ou Exaltacão, pontua!
        if (id_planeta == n_ruler) total_governanca++;
        if (id_planeta == n_exalted) total_governanca++;
    }

    return total_governanca;
}



// 1. FUNÇÃO INDIVIDUAL DE PONTOS HYLEGÍACOS (Retorna o Almuten de uma Longitude Única)
int get_almuten(double longitude, int *resultados, AspectMatrix *aspecto_matriz, PontosHylegiacos pontos, PlotObject *plots) {
    int n_ruler, n_exalted, n_exile, n_fall, r1, r2, r3;
    int sign = (int)floor(longitude / 30.0) + 1;
    
    get_rulers_by_sign_id(sign, &n_ruler, &n_exalted, &n_exile, &n_fall, &r1, &r2, &r3);

    int term_ruler = get_term_ruler(longitude);    
    int decan = get_decan(longitude);
    int decan_ruler = get_decan_ruler(decan);    

    int n_term = converter_codigo_planeta(term_ruler);
    int n_dec = converter_codigo_planeta(decan_ruler);

    // Vetor de tamanho 13 para usar os índices de 1 a 12 diretamente de forma segura
    int table_local[13] = {0};

    // Almuten de ponto pontua positivo
    if (n_ruler >= 1 && n_ruler <= 12)     table_local[n_ruler] += 5;
    if (n_exalted >= 1 && n_exalted <= 12) table_local[n_exalted] += 4;

    if (r1 >= 1 && r1 <= 12) table_local[r1] += 3;  
    if (r2 >= 1 && r2 <= 12) table_local[r2] += 3;  
    if (r3 >= 1 && r3 <= 12) table_local[r3] += 3;  
    
    if (n_term >= 1 && n_term <= 12) table_local[n_term] += 2;
    if (n_dec >= 1 && n_dec <= 12)   table_local[n_dec] += 1;

    int max_value = -999;
    for (int i = 1; i <= 12; i++) {
        if (table_local[i] > max_value) max_value = table_local[i];
    }

    int candidatos[12] = {0};
    int qtd_candidatos = 0;
    for (int i = 1; i <= 12; i++) {
        if (table_local[i] == max_value) {
            candidatos[qtd_candidatos] = i;
            qtd_candidatos++;
        }
    }

    if (qtd_candidatos == 1) {
        resultados[0] = candidatos[0];
        return 1;
    }

    // --- CASCATA DE DESEMPATE DO PONTO ATUALIZADA (VERSÃO COMPLETA CLÁSSICA) ---
    int max_num_aspects = -999, max_dig_hyleg = -999, max_gov_points = -999;
    int qtd_vencedores = 0;

    int object_diff = show_modern_planets ? 0 : 3;

    for (int k = 0; k < qtd_candidatos; k++) {
        int id_planeta = candidatos[k];
        int idx = obter_indice_matriz_dig(id_planeta);
        if (idx == -1) continue;

        int num_aspects_atual = 0;
        
        // 1º Critério: Dignidades nos pontos Hylegíacos
        int dig_hyleg = get_dig_hyleg_points(id_planeta, pontos);
        
        // 2º Critério: Quantidade de pontos governados por Domicílio/Exaltacão
        int gov_points = get_governed_points_count(id_planeta, plots);

        // 3º Critério: Quantidade total de aspectos em que se envolve
        for (int j = 0; j < NUM_OBJECTS - object_diff; j++) {
            if (idx != -1 && j != idx) {
                AspectCell c1 = aspecto_matriz->grid[j][idx];
                AspectCell c2 = aspecto_matriz->grid[idx][j];
    
                if (c1.has_aspect || c2.has_aspect) {
                    num_aspects_atual++;
                }
            }
        }

        bool substituir = false, empatar = false;
        if (k == 0) substituir = true;
        else {
            // 1º Filtro: Dignidades Hylegíacas
            if (dig_hyleg > max_dig_hyleg) substituir = true;
            else if (dig_hyleg == max_dig_hyleg) {
                
                // 2º Filtro: NOVO - Pontos Governados (Domicílio + Exaltacão)
                if (gov_points > max_gov_points) substituir = true;
                else if (gov_points == max_gov_points) {
                    
                    // 3º Filtro: Quantidade total de aspectos
                    if (num_aspects_atual > max_num_aspects) substituir = true;
                    else if (num_aspects_atual == max_num_aspects) {
                        empatar = true;
                        
                    }
                }
            }
        }

        if (substituir) {
            max_dig_hyleg = dig_hyleg;
            max_gov_points = gov_points; // Salva o novo recorde de governanca
            max_num_aspects = num_aspects_atual;
            
            resultados[0] = id_planeta;
            qtd_vencedores = 1;
        } else if (empatar) {
            resultados[qtd_vencedores] = id_planeta;
            qtd_vencedores++;
        }
    }
    return qtd_vencedores;
}



// 2. FUNÇÃO AUXILIAR PARA O ALMUTEN FIGURIS (Acumula APENAS Dignidades Positivas)
void acumular_dignidades_figuris(double longitude, int *tabela_figuris) {
    int n_ruler, n_exalted, n_exile, n_fall, r1, r2, r3;
    int sign = (int)floor(longitude / 30.0) + 1;
    
    get_rulers_by_sign_id(sign, &n_ruler, &n_exalted, &n_exile, &n_fall, &r1, &r2, &r3);

    int term_ruler = get_term_ruler(longitude);    
    int decan = get_decan(longitude);
    int decan_ruler = get_decan_ruler(decan);    

    int n_term = converter_codigo_planeta(term_ruler);
    int n_dec = converter_codigo_planeta(decan_ruler);

    // IMPORTANTE: Almuten Figuris acumula apenas as 5 dignidades essenciais positivas (sem subtrair exílio/queda)
    if (n_ruler >= 1 && n_ruler <= 12)     tabela_figuris[n_ruler] += 5;
    if (n_exalted >= 1 && n_exalted <= 12) tabela_figuris[n_exalted] += 4;
    
    if (r1 >= 1 && r1 <= 12) tabela_figuris[r1] += 3;
    if (r2 >= 1 && r2 <= 12) tabela_figuris[r2] += 3;
    if (r3 >= 1 && r3 <= 12) tabela_figuris[r3] += 3;

    if (n_term >= 1 && n_term <= 12)       tabela_figuris[n_term] += 2;
    if (n_dec >= 1 && n_dec <= 12)         tabela_figuris[n_dec] += 1;
}


int get_almuten_multiplo(double *longitudes, int qtd_longitudes, int *resultados, AspectMatrix *aspecto_matriz, PontosHylegiacos pontos, PlotObject *plots) {
    // Vetor mestre para acumular as pontuacões de todas as longitudes enviadas
    int table_global[13] = {0};

    // 1. Varre todas as longitudes e acumula as dignidades essenciais na mesma tabela
    for (int i = 0; i < qtd_longitudes; i++) {
        acumular_dignidades_figuris(longitudes[i], table_global);
    }

    // 2. Encontra a maior pontuacão essencial atingida no total combinado
    int max_value = -999;
    for (int i = 1; i <= 12; i++) {
        if (table_global[i] > max_value) max_value = table_global[i];
    }

    // 3. Isola os candidatos que atingiram o topo essencial
    int candidatos[12] = {0};
    int qtd_candidatos = 0;
    for (int i = 1; i <= 12; i++) {
        if (table_global[i] == max_value) {
            candidatos[qtd_candidatos] = i;
            qtd_candidatos++;
        }
    }

    // Se houver apenas 1 vencedor isolado nas essenciais somadas, retorna direto
    if (qtd_candidatos == 1) {
        resultados[0] = candidatos[0];
        return 1;
    }

    // --- 4. CASCATA DE DESEMPATE ORIGINAL APLICADA AO TOTAL ---
    int max_num_aspects = -999, max_dig_hyleg = -999, max_gov_points = -999;
    int qtd_vencedores = 0;

    int object_diff = show_modern_planets ? 0 : 3;

    for (int k = 0; k < qtd_candidatos; k++) {
        int id_planeta = candidatos[k];
        int idx = obter_indice_matriz_dig(id_planeta);
        if (idx == -1) continue;

        int num_aspects_atual = 0;
        int dig_hyleg = get_dig_hyleg_points(id_planeta, pontos);
        int gov_points = get_governed_points_count(id_planeta, plots);

        for (int j = 0; j < NUM_OBJECTS - object_diff; j++) {
            if (idx != -1 && j != idx) {
                AspectCell c1 = aspecto_matriz->grid[j][idx];
                AspectCell c2 = aspecto_matriz->grid[idx][j];
                if (c1.has_aspect || c2.has_aspect) {
                    num_aspects_atual++;
                }
            }
        }

        bool substituir = false, empatar = false;
        if (k == 0) substituir = true;
        else {
            if (dig_hyleg > max_dig_hyleg) substituir = true;
            else if (dig_hyleg == max_dig_hyleg) {
                if (gov_points > max_gov_points) substituir = true;
                else if (gov_points == max_gov_points) {
                    if (num_aspects_atual > max_num_aspects) substituir = true;
                    else if (num_aspects_atual == max_num_aspects) {
                        empatar = true;
                    
                    }
                }
            }
        }

        if (substituir) {
            max_dig_hyleg = dig_hyleg;
            max_gov_points = gov_points; 
            max_num_aspects = num_aspects_atual;
            
            resultados[0] = id_planeta;
            qtd_vencedores = 1;
        } else if (empatar) {
            resultados[qtd_vencedores] = id_planeta;
            qtd_vencedores++;
        }
    }
    return qtd_vencedores;
}


// Funcão auxiliar para retornar a pontuacão clássica de forca baseada na Casa Astrológica (1 a 12)
int obter_pontos_por_casa(int casa) {
    switch (casa) {
        case 1:  case 10: return 12; // Ângulos primordiais
        case 4:  case 7:  case 11: return 10; // Outros ângulos e a melhor sucedente
        case 2:  case 5:  return 8;  // Casas sucedentes normais
        case 9:           return 6;  // Cadente favorável (Deus)
        case 3:           return 5;  // Cadente moderada (Deusa)
        case 6:  case 8:  return 4;  // Casas maléficas
        case 12:          return 3;  // A pior casa cadente (Gênio Mau)
        default:          return 0;
    }
}



int calcular_almuten_figuris(PontosHylegiacos pontos, PlotObject *plots, AspectMatrix *aspecto_matriz, int regente_dia, int regente_hora, int *resultado_figuris, int *scores) {
    // Tabela global do Almuten Figuris (índices de 1 a 12 de forma segura)
    int tabela_figuris[13] = {0};

    // 1. Acumula os pesos de dignidades essenciais nos 5 lugares hylegíacos
    acumular_dignidades_figuris(pontos.sol_lon, tabela_figuris);
    acumular_dignidades_figuris(pontos.lua_lon, tabela_figuris);
    acumular_dignidades_figuris(pontos.asc_lon, tabela_figuris);
    acumular_dignidades_figuris(pontos.fortuna_lon, tabela_figuris);
    acumular_dignidades_figuris(pontos.sizigia_lon, tabela_figuris);

    // 2. NOVO: Adiciona os pontos do Regente do Dia (+7) e Regente da Hora (+6)
    tabela_figuris[regente_dia] += 7;
    tabela_figuris[regente_hora] += 6;

    // 3. NOVO: Adiciona a pontuacão clássica pela posicão física nas Casas Astrológicas
    int object_diff = show_modern_planets ? 0 : 3;
    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
        // Ignora os planetas modernos ou secundários se a flag mandar pular
        if ((show_modern_planets && (i >= 14 && i <= 17)) || 
            (!show_modern_planets && (i >= 13 && i <= 14))) {
            continue;
        }

        // Descobre o ID (1 a 12) do objeto atual sendo varrido na lista 'plots'
        int id_planeta = plots[i].id + 1;
        if (i > 6) {
            id_planeta = plots[i].id + object_diff + 1;
        } 

        if (id_planeta >= 1 && id_planeta <= 12) {
            int num_casa = 0;

            num_casa = romanToInt(plots[i].house);
                        
            if (num_casa >= 1 && num_casa <= 12) {
                tabela_figuris[id_planeta] += obter_pontos_por_casa(num_casa);
            }
        }
    }

    // 4. Encontra a maior pontuacão absoluta na tabela compendiada do Figuris
    int max_pontos = -999;
    for (int i = 1; i <= 12; i++) {
        if (tabela_figuris[i] > max_pontos) {
            max_pontos = tabela_figuris[i];
        }
    }

    // 5. Coleta os candidatos que empataram no topo
    int candidatos[12] = {0};
    int qtd_candidatos = 0;
    for (int i = 1; i <= 12; i++) {
        if (tabela_figuris[i] == max_pontos) {
            candidatos[qtd_candidatos] = i;
            qtd_candidatos++;
        }
    }

    // Se não houver empate, temos o Almuten Figuris definitivo de forma direta
    if (qtd_candidatos == 1) {
        resultado_figuris[0] = candidatos[0];
        scores[0] = max_pontos;
        return 1;
    }
    else {
        for (int i = 0; i < qtd_candidatos; i++) {
            scores[i] = max_pontos;
        }
    }

    // --- CASCATA DE DESEMPATE DO PONTO ATUALIZADA (VERSÃO COMPLETA CLÁSSICA) ---
    int max_num_aspects = -999, max_dig_hyleg = -999, max_gov_points = -999;
    int qtd_vencedores = 0;

    for (int k = 0; k < qtd_candidatos; k++) {
        int id_planeta = candidatos[k];
        int idx = obter_indice_matriz_dig(id_planeta);
        if (idx == -1) continue;

        int num_aspects_atual = 0;
        
        // 1º Critério: Dignidades nos pontos Hylegíacos
        int dig_hyleg = get_dig_hyleg_points(id_planeta, pontos);
        
        // 2º Critério: Quantidade de pontos governados por Domicílio/Exaltacão
        int gov_points = get_governed_points_count(id_planeta, plots);

        // 3º Critério: Quantidade total de aspectos em que se envolve
        for (int j = 0; j < NUM_OBJECTS - object_diff; j++) {
            if (idx != -1 && j != idx) {
                AspectCell c1 = aspecto_matriz->grid[j][idx];
                AspectCell c2 = aspecto_matriz->grid[idx][j];
    
                if (c1.has_aspect || c2.has_aspect) {
                    num_aspects_atual++;
                }
            }
        }

        bool substituir = false, empatar = false;
        if (k == 0) substituir = true;
        else {
            // 1º Filtro: Dignidades Hylegíacas
            if (dig_hyleg > max_dig_hyleg) substituir = true;
            else if (dig_hyleg == max_dig_hyleg) {
                
                // 2º Filtro: NOVO - Pontos Governados (Domicílio + Exaltacão)
                if (gov_points > max_gov_points) substituir = true;
                else if (gov_points == max_gov_points) {
                    
                    // 3º Filtro: Quantidade total de aspectos
                    if (num_aspects_atual > max_num_aspects) substituir = true;
                    else if (num_aspects_atual == max_num_aspects) {
                        empatar = true;
                        
                    }
                }
            }
        }

        if (substituir) {
            max_dig_hyleg = dig_hyleg;
            max_gov_points = gov_points; // Salva o novo recorde de governanca
            max_num_aspects = num_aspects_atual;
            
            
            resultado_figuris[0] = id_planeta;
            scores[0] = scores[0] + 1;

            qtd_vencedores = 1;
        } else if (empatar) {
            resultado_figuris[qtd_vencedores] = id_planeta;
            qtd_vencedores++;
        }
    }
    return qtd_vencedores;
}



void display_almutens(PontosHylegiacos pontos, PlotObject *plots, AspectMatrix *aspecto_matriz, int week_day, int planetary_hour, bool mapa_retorno) {
    int regente_dia = converter_codigo_planeta(get_hour_regent(week_day - 1, (MAPA_DIURNO_CIVIL)?0:12));
    int regente_hora = converter_codigo_planeta(get_hour_regent(week_day - 1, planetary_hour - 1));

    // Calcular as dimensões da nova janela
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 31; 
    int table_width = max_x - 60 > 80 ? max_x - 60 : 80;
    int start_y = (max_y - table_height) / 2;
    int start_x = (max_x - table_width) / 2;
    
    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9));
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    box(table_win, 0, 0);
    wbkgd(table_win, COLOR_PAIR(13) | FLAGS);

    wattron(table_win, A_BOLD);
    const char *title = _(" Hylegiacal & Figuris Almutens ");
    // Adiciona o Título da Tela
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);


    // 2. Desenha o botão [X] no canto superior direito
    int col_fechar = getmaxx(table_win) - 4; // Abre espaco para 3 caracteres: '[', 'X', ']'

    wattron(table_win, COLOR_PAIR(13)); // Cor padrão para os colchetes
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD); // Cor de destaque (ex: Vermelho) para o X
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);
    wnoutrefresh(table_win);


    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    // Cabecalho da tabela
    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 2, 2, _("   Hylegiacal Point       Longitude       Calculated Almuten"));
    wattroff(table_win, A_BOLD);

    // Arrays para receber as respostas dos cálculos
    int qtd;
    int row = 3;

    // Definicão e processamento estático dos 5 pontos hylegíacos
    const char *nomes_pontos[5] = {_("Sol "), _("Luna"), _("Ascendant"), _("Part of Fortune"), _("Previous Syzygy")};
    double lons_pontos[5] = {pontos.sol_lon, pontos.lua_lon, pontos.asc_lon, pontos.fortuna_lon, pontos.sizigia_lon};

    int res_almuten_hyleg[6][7];
    memset(res_almuten_hyleg, 0, sizeof(res_almuten_hyleg));

    for (int i = 0; i < 6; i++) {
        memset(res_almuten_hyleg[i], 0, sizeof(res_almuten_hyleg[i]));
    }
    int qtd_vencedores_hyleg[6];
    memset(qtd_vencedores_hyleg, 0, sizeof(qtd_vencedores_hyleg));


    for (int i = 0; i < 5; i++) {
        if (i == 0) wattron(table_win, COLOR_PAIR(6));
        else wattron(table_win, COLOR_PAIR(10));
        wmove(table_win, row, 2);
        whline(table_win, ACS_HLINE, table_width - 4);
        if (i == 0) wattroff(table_win, COLOR_PAIR(6));
        else wattroff(table_win, COLOR_PAIR(10));

        // Processa graus e minutos da longitude do ponto hylegíaco
        double sign_remainder = fmod(lons_pontos[i], 30.0);
        int deg = (int)sign_remainder;        
        double min = (int)((sign_remainder - deg) * 60.0);
        const char *sign_str = get_sign((int)(lons_pontos[i] / 30));
    
        int res_almuten[12] = {0};
        qtd = get_almuten(lons_pontos[i], res_almuten, aspecto_matriz, pontos, plots);
    
        qtd_vencedores_hyleg[i+1] = qtd;

        char almuten_str[50] = "";
        if (qtd == 1) {
            snprintf(almuten_str, sizeof(almuten_str), "%s", obter_glifo_planeta_por_id(res_almuten[0]));
            res_almuten_hyleg[i+1][0] = res_almuten[0];
        } else if (qtd == 2) {
            snprintf(almuten_str, sizeof(almuten_str), "%s / %s (%s)", 
                     obter_glifo_planeta_por_id(res_almuten[0]), obter_glifo_planeta_por_id(res_almuten[1]), _("Tie"));
        
            res_almuten_hyleg[i+1][0] = res_almuten[0];
            res_almuten_hyleg[i+1][1] = res_almuten[1];
        
        } else if (qtd == 3) {
            snprintf(almuten_str, sizeof(almuten_str), "%s / %s / %s (%s)", 
                     obter_glifo_planeta_por_id(res_almuten[0]), 
                     obter_glifo_planeta_por_id(res_almuten[1]), 
                     obter_glifo_planeta_por_id(res_almuten[2]),
                     _("Tie"));
        
            res_almuten_hyleg[i+1][0] = res_almuten[0];
            res_almuten_hyleg[i+1][1] = res_almuten[1];
            res_almuten_hyleg[i+1][2] = res_almuten[2];
        } else if (qtd == 4) {
            snprintf(almuten_str, sizeof(almuten_str), "%s / %s / %s / %s (%s)", 
                     obter_glifo_planeta_por_id(res_almuten[0]), 
                     obter_glifo_planeta_por_id(res_almuten[1]), 
                     obter_glifo_planeta_por_id(res_almuten[2]),
                     obter_glifo_planeta_por_id(res_almuten[3]),
                     _("Tie"));
        
            res_almuten_hyleg[i+1][0] = res_almuten[0];
            res_almuten_hyleg[i+1][1] = res_almuten[1];
            res_almuten_hyleg[i+1][2] = res_almuten[2];
            res_almuten_hyleg[i+1][3] = res_almuten[3];
        }
    

        // Desenha a linha na janela
        mvwprintw(table_win, row + 1, 5, "%-25s %02d° %s %02.0f'      ", nomes_pontos[i], deg, sign_str, min);
        
        // Destaca o planeta vencedor aplicando o Glifo Unicode em Negrito e com a Cor Azul (Par 8)
        wattron(table_win, COLOR_PAIR(8) | A_BOLD);
        wprintw(table_win, "%s", almuten_str);
        wattroff(table_win, COLOR_PAIR(8) | A_BOLD);

        row += 2;
    }
    wattron(table_win, COLOR_PAIR(10));
    wmove(table_win, row, 2);
    whline(table_win, ACS_HLINE, table_width - 4);
    wattroff(table_win, COLOR_PAIR(10));

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, row + 2, 5, "%s %s(%d)/%s(%d): ", _("Planetary"), (MAPA_DIURNO_CIVIL)?_("Day"):_("Night"), week_day, _("Hour"), planetary_hour);
    wattroff(table_win, A_BOLD);

    wattron(table_win, COLOR_PAIR(8) | A_BOLD);
    wprintw(table_win, "%s / %s", planet_regent_symbols[get_hour_regent(week_day - 1, (MAPA_DIURNO_CIVIL)?0:12)], planet_regent_symbols[get_hour_regent(week_day - 1, planetary_hour - 1)]);
    wattroff(table_win, COLOR_PAIR(8) | A_BOLD);

    // ────────────────────────────────────────────────────────────────────────────────
    // SEÇÃO INFERIOR: Exibicão Destacada do Almuten Figuris
    // ────────────────────────────────────────────────────────────────────────────────
    wattron(table_win, COLOR_PAIR(6));
    wmove(table_win, row + 4, 2);
    whline(table_win, ACS_HLINE, table_width - 4);
    wattroff(table_win, COLOR_PAIR(6));

    row++;

    int res_figuris[12];
    int res_figuris_scores[12];
    
    int qtd_figuris = calcular_almuten_figuris(pontos, plots, aspecto_matriz, regente_dia, regente_hora, res_figuris, res_figuris_scores);

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, row + 6, 5, _("ALMUTEN FIGURIS (Lord of the Chart): "));
    if (qtd_figuris > 1) 
        mvwprintw(table_win, row + 7, 5, _("(Tie)"));
    wattroff(table_win, A_BOLD);

    // Exibe o Glifo Unicode do Almuten Figuris com destaque sublinhado
    if (qtd_figuris == 1) {
        // wattron(table_win, COLOR_PAIR(8) | A_BOLD);
        // wprintw(table_win, " %s ", obter_glifo_planeta_por_id(res_figuris[0]));
        // wattroff(table_win, COLOR_PAIR(8) | A_BOLD);

        const char **ascii_art = get_planet_ascii(res_figuris[0]);
        
        wattron(table_win, COLOR_PAIR(7) | A_BOLD);
        mvwprintw(table_win, row + 4, 44, "%s", ascii_art[0]);
        mvwprintw(table_win, row + 5, 44, "%s", ascii_art[1]);
        mvwprintw(table_win, row + 6, 44, "%s", ascii_art[2]);
        mvwprintw(table_win, row + 7, 44, "%s", ascii_art[3]);
        mvwprintw(table_win, row + 8, 44, "%s", ascii_art[4]);
        mvwprintw(table_win, row + 9, 44, "%s", ascii_art[5]);

        //mvwprintw(table_win, 8, 92, "%s", obter_nome_planeta_por_id(res_figuris[0]));
    } else {
        //wattron(table_win, COLOR_PAIR(11) | A_BOLD);
        //wprintw(table_win, " %s & %s (Tie) ", obter_glifo_planeta_por_id(res_figuris[0]), obter_glifo_planeta_por_id(res_figuris[1]));
        //wattroff(table_win, COLOR_PAIR(11) | A_BOLD);

        const char **ascii_art1 = get_planet_ascii(res_figuris[0]);
        const char **ascii_art2 = get_planet_ascii(res_figuris[1]);
        
        wattron(table_win, COLOR_PAIR(7) | A_BOLD);
        mvwprintw(table_win, row + 4, 44, "%s  %s", ascii_art1[0], ascii_art2[0]);
        mvwprintw(table_win, row + 5, 44, "%s  %s", ascii_art1[1], ascii_art2[1]);
        mvwprintw(table_win, row + 6, 44, "%s  %s", ascii_art1[2], ascii_art2[2]);
        mvwprintw(table_win, row + 7, 44, "%s  %s", ascii_art1[3], ascii_art2[3]);
        mvwprintw(table_win, row + 8, 44, "%s  %s", ascii_art1[4], ascii_art2[4]);
        mvwprintw(table_win, row + 9, 44, "%s  %s", ascii_art1[5], ascii_art2[5]);

        //mvwprintw(table_win, 8, 90, "%s & %s", obter_nome_planeta_por_id(res_figuris[0]), obter_nome_planeta_por_id(res_figuris[1]));
    }
    wattroff(table_win, COLOR_PAIR(7) | A_BOLD);

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, table_height - 4, 5, _("Score:  %d"), res_figuris_scores[0]);
    wattroff(table_win, A_BOLD);

    // Instrucões de encerramento da janela
    mvwprintw(table_win, table_height - 2, table_width - 55, _("        Press [i] to Open Interpretation Window"));
    mvwprintw(table_win, table_height - 1, 2, _("Press ESC to return to chart - [i] to open interpretation window"));
    
    wnoutrefresh(table_win);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);
    
    int ch;
    do {
        ch = wgetch(table_win);
        
        /* GATILHO: Se pressionar 'i', abre o relatório corrido */
        if (ch == 'i' || ch == 'I') {
            if (!mapa_retorno) {
                abrir_janela_interpretacao_almuten(res_figuris,  qtd_figuris, res_almuten_hyleg, qtd_vencedores_hyleg);
            } 
            else {
                abrir_janela_interpretacao_almuten_revolucao(res_figuris, qtd_figuris, res_almuten_hyleg, qtd_vencedores_hyleg);
            }
            
            /* Ao fechar o relatório, redesenha a janela do painel para limpar resíduos */
            
            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_win);
            wnoutrefresh(shadow_win);
            touchwin(table_win);
            wnoutrefresh(table_win);

            doupdate();
        }
        else if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK) {
                // Coordenadas do clique convertidas para o plano local da janela
                int linha_clique_janela = event.y - getbegy(table_win);
                int col_clique_janela = event.x - getbegx(table_win);
                
                // Define matematicamente a caixa de clique do botão fechar
                int col_inicio_fechar = getmaxx(table_win) - 4;
                int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                // ========================================================
                // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                // ========================================================
                if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                    if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                        break;
                    }
                }                                
            }

        }

    } while (ch != 27 && ch != 'q' && ch != 'Q');
    
    // Liberacão e descarte da janela (restaurando o conteúdo de fundo)
    delwin(shadow_win);
    delwin(table_win);
    touchwin(stdscr); 
    refresh();
}



char *spiritual_essences[] = {
    "",
    N_("The soul seeks the expression of pure individuality, truth, and integrity. "
      "There is an intrinsic calling to become a source of light, clarity, and "
      "centrality for yourself and others.\n\n"
    ),
    N_("The spiritual path is realized through nurturing, cosmic alignment, and a "
      "deep connection to the emotional tides of the world. The soul protects.\n\n"
    ),
    N_("Evolution occurs via the intellect, the translation of reality, and the "
       "unraveling of the laws that weave and connect all structural data.\n\n"
    ),
    N_("The soul seeks beauty, balance, absolute justice, love, and the sacred "
       "reconciliation of opposites. Growth mirrors through deep relationships.\n\n"
    ),
    N_("The soul refines itself through friction, righteous combat, courage, "
       "and severing stagnant attachments. Vital force demands protection of the weak.\n\n"
    ),
    N_("The journey is bound to higher consciousness expansion, unwavering faith "
       "in natural law, philosophy, and magnifying the spirit of benevolence.\n\n"
    ),
    N_("The soul elected absolute mastery via self-discipline, heavy responsibility, "
       "the laws of time, hard boundaries, and wisdom etched directly into stone.\n\n"
    )
};

char *character_impact[] = {
    "",
    N_("Confers natural nobility, personal magnetism, generosity, and a sharp "
       "sense of destiny or mission. The native leads through dignified actions.\n\n"
    ),
    N_("Grants extreme empathy, razor-sharp intuition, a bond with ancestry, "
       "and a rich imagination. Highly adept at reading environmental atmospheres.\n\n"
    ),
    N_("Brings a brilliant mind, precise adaptability, and an elite talent for "
       "the written or spoken word. An eternal learner and master problem solver.\n\n"
    ),
    N_("Confers authentic charm, innate diplomacy, refined aesthetic taste, and "
       "magnetic attraction. You attract assets, art, and peace with comfort.\n\n"
    ),
    N_("Grants unyielding determination, executive focus, wild independence, and "
       "pioneering drives. The native actively thrives under extreme pressure.\n\n"
    ),
    N_("Brings infectious optimism, a broad structural worldview, accidental luck, "
       "and deep ethical codes. Acts as a natural, comforting counselor.\n\n"
    ),
    N_("Confers exceptional sobriety, titanic resilience, strategic patience, and "
       "pragmatism. Built to harvest true success and authority in maturity.\n\n"
    )
};

char *hurdles[] = {
    "",
    N_("Avoid the trap of excessive pride, egocentrism, vanity, or a neurotic "
       "need for constant external validation and applause.\n\n\n"
    ),
    N_("Mastering unstable mood swings, hypersensitivity, over-attachment to the "
       "past, and a natural tendency to slide into passive dependency.\n\n\n"
    ),
    N_("Guarding against nervous system exhaustion, oscillating opinions, "
       "intellectual duplicity, and a tendency to rationalize true emotions.\n\n\n"
    ),
    N_("Evading superficiality, self-indulgence, a chronic fear of confrontation "
       "(which breeds false diplomacy), and codependency.\n\n\n"
    ),
    N_("Channelling destructive wrath, chronic impatience, verbal aggression, "
       "and the base impulse to act tyrannically or purely out of self-interest.\n\n\n"
    ),
    N_("Controlling the slope toward excess (dogmatism, over-spending), naive "
       "optimism that miscalculates physical danger, and intellectual arrogance.\n\n\n"
    ),
    N_("Avoiding chronic pessimism, paralyzing melancholy, fear of material failure, "
       "mental rigidity, and crushing yourself under unearned guilt.\n\n\n"
    )
};


const char *hyleg_almuten_meaning[6] = {
    "",
    N_("Core vitality, purpose, honor, and the paternal figure. The planet that holds essential rulership over the Sun’s degree reveals how the individual seeks recognition, authority, and conscious direction, as well as the quality of their fundamental life force."),
    N_("Physical body, nutrition, emotions, habits, and the maternal figure. The Almuten of the Moon governs the somatic constitution (the humors), emotional receptivity, domestic life, the fluctuations of daily existence, and adaptability to one's environment."),
    N_("Manifest personality, appearance, bodily temperament, and manner of acting. It is the immediate filter through which the native interacts with the world; its Almuten describes one’s stance toward life, innate talents, and primary physical health."),
    N_("Material prosperity, external circumstances, and bodily assets. While the Ascendant reveals what the native does, the Almuten of Fortune indicates what happens to the native on the material and financial plane, as well as the practical opportunities brought about by their environment."),
    N_("The root of incarnation, inherited predispositions, and collective/familial destiny. As it precedes birth, the Almuten of the Syzygy indicates the foundational conditions with which the native enters the world, their deep-seated constitutional resilience, and the underlying patterns that shape the beginning of life.")
};


// Índices dos Pontos Hilegíacos:
// 1 = Sol | 2 = Lua | 3 = Ascendente | 4 = Parte da Fortuna | 5 = Sizígia Pré-Natal (SAN)
//
// Índices dos Planetas (mesma ordem do Almuten Figuris):
// 1 = Sol | 2 = Lua | 3 = Mercúrio | 4 = Vênus | 5 = Marte | 6 = Júpiter | 7 = Saturno

const char *hyleg_almuten_natal[6][8] = {
    { "", "", "", "", "", "", "", "" },

    // =========================================================================
    // 1. ALMUTEN DO SOL (Vitalidade, Propósito, Honra e Autoridade)
    // =========================================================================
    {
        "",
        N_("Vitality, personal honor, and conscious direction are strongly centralized. The native possesses natural leadership, dignity, and a clear sense of purpose, thriving when given autonomy and recognition."),
        N_("Identity and life direction are deeply tied to emotional tides, public receptivity, and care for others. Vitality fluctuates with the environment, favoring roles involving nurturing, adaptability, or community."),
        N_("Purpose and authority are expressed through intellect, eloquence, skill, and continuous study. The native builds recognition by analyzing, communicating, and solving complex problems."),
        N_("Vitality and honor flourish through harmony, artistic sensibility, diplomacy, and social grace. Success comes by building alliances, cultivating beauty, and acting as a conciliator."),
        N_("Life force is driven by courage, initiative, and direct action. The native asserts authority through pioneering effort, resilience in conflict, and the ability to execute decisive tasks."),
        N_("Purpose is guided by wisdom, ethics, generosity, and broad vision. Honor and vitality are reinforced through teaching, counseling, or upholding higher principles and justice."),
        N_("Vitality and authority are forged through discipline, patience, and enduring responsibility. Recognition arrives steadily over time via mastery, structure, and practical wisdom.")
    },

    // =========================================================================
    // 2. ALMUTEN DA LUA (Corpo Físico, Emocões, Hábitos e Vida Doméstica)
    // =========================================================================
    {
        "",
        N_("Emotional life and daily habits seek clarity, dignity, and stable structure. The native's physical constitution and domestic environment benefit from order, warmth, and conscious self-direction."),
        N_("Heightened sensitivity, strong intuition, and deep attachment to home, family, and ancestry. Emotional rhythms and somatic health are closely linked to surrounding atmospheres."),
        N_("The emotional body is filtered through curiosity, mental agility, and constant movement. Health and domestic routines improve when the mind stays engaged and nervous tension is regulated."),
        N_("Physical well-being and emotional security thrive on comfort, affection, and aesthetic harmony. The native seeks peaceful domestic surroundings and restores energy through pleasant company."),
        N_("Emotional reactions are immediate, intense, and protective. Physical constitution is active and fiery, requiring constructive physical outlets to prevent agitation or inflammatory strain."),
        N_("Emotional disposition is generous, resilient, and optimistic. The body and home life are supported by abundance, faith, and a natural inclination toward hospitality and growth."),
        N_("Emotional responses are reserved, cautious, and self-contained. Somatic constitution favors endurance over speed, benefiting from regular routines, moderation, and quiet solitude.")
    },

    // =========================================================================
    // 3. ALMUTEN DO ASCENDENTE (Personalidade Manifesta, Postura e Saúde Primária)
    // =========================================================================
    {
        "",
        N_("Projects natural presence, confidence, and nobility in personal demeanor. The native approaches the world directly, valuing integrity, visibility, and self-reliance."),
        N_("Presents an adaptable, receptive, and observant demeanor. First impressions reflect empathy and approachability, with physical energy responding closely to changes in environment."),
        N_("Characterized by alertness, versatility, and verbal or manual dexterity. The native interacts with the world primarily through inquiry, wit, and swift adaptation."),
        N_("Conveys charm, poise, and natural diplomacy. Personal style favors balance and refinement, attracting cooperation and smoothing friction in immediate encounters."),
        N_("Projects determination, boldness, and physical vigor. The native meets life head-on with competitive drive, frankness, and readiness to take the initiative."),
        N_("Emanates warmth, benevolence, and broad-mindedness. Personal demeanor inspires trust and optimism, naturally stepping into a guiding or protective role."),
        N_("Presents a serious, composed, and strategic demeanor. The native acts with prudence, self-control, and long-term focus, gaining strength and stature with age.")
    },

    // =========================================================================
    // 4. ALMUTEN DA PARTE DA FORTUNA (Prosperidade Material e Circunstâncias Externas)
    // =========================================================================
    {
        "",
        N_("Material prosperity and favorable circumstances arise through leadership, reputation, and visible achievements. Financial stability grows when the native occupies positions of trust or authority."),
        N_("Material resources flow through public fluctuations, commerce, real estate, or caregiving activities. Prosperity depends on adaptability and timing with changing external conditions."),
        N_("Financial gain and practical opportunities stem from intellectual skills, trade, writing, calculation, or negotiation. Versatility and information are the primary assets."),
        N_("Material fortune is favored by artistic pursuits, partnerships, hospitality, and social connections. Resources tend to arrive smoothly through cooperation and refined offerings."),
        N_("Prosperity is won through enterprise, technical exertion, risk-taking, and decisive action. Material gains require active effort and flourish in competitive or pioneering ventures."),
        N_("Material circumstances are supported by expansion, patronage, legal or educational affairs, and sound judgment. Fortune tends to multiply through generosity and ethical dealings."),
        N_("Wealth and material security are built slowly through persistence, land, architecture, administration, or long-term investments. Prudence protects against sudden losses.")
    },

    // =========================================================================
    // 5. ALMUTEN DA SIZÍGIA PRÉ-NATAL (Raiz Constitucional e Padrões de Fundo)
    // =========================================================================
    {
        "",
        N_("Foundational vitality is anchored in clarity of spirit, pride, and ancestral honor. The native enters life with a strong core drive to establish identity and stand out."),
        N_("Deep-seated constitutional sensitivity and strong inherited memory. Background circumstances in early life revolve around family bonds, adaptability, and emotional resilience."),
        N_("Inherited predispositions emphasize mental acuity, adaptability, and communication. The native's foundational pattern is oriented toward learning, exchange, and observation."),
        N_("Underlying life patterns favor reconciliation, sociability, and appreciation of harmony. Early environmental conditioning emphasizes relationships, taste, and mutual support."),
        N_("Constitutional roots carry strong survival instinct, vigor, and readiness to overcome obstacles. Early life patterns forge courage, independence, and resistance to adversity."),
        N_("Foundational background is marked by protective providence, moral orientation, and a drive for meaning. Inherited patterns support growth, learning, and constructive faith."),
        N_("Deep constitutional endurance paired with early lessons in duty, patience, and self-reliance. Background patterns build lasting resilience and mastery over material constraints.")
    }
};


void abrir_janela_interpretacao_almuten(int res_almuten[12], int qtd_vencedores, int res_almuten_hyleg[6][7], int qtd_vencedores_hyleg[5]) {
    int p_max_y, p_max_x;
    getmaxyx(stdscr, p_max_y, p_max_x); 

    // 1. DIMENSIONAMENTO RESPONSIVO DA JANELA
    int i_height = p_max_y - 6;
    if (i_height > 26) i_height = 26; 
    int i_width = p_max_x - 12;
    if (i_width > 102) i_width = 102;   

    int i_start_y = (p_max_y - i_height) / 2;
    int i_start_x = (p_max_x - i_width) / 2;

    // 2. CRIAÇÃO E RENDERIZAÇÃO DA JANELA DE SOMBRA (FUNDO)
    WINDOW *shadow_win = newwin(i_height, i_width, i_start_y + 1, i_start_x + 1);
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9)); 
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    // 3. CRIAÇÃO DA MOLDURA PRINCIPAL
    WINDOW *border_win = newwin(i_height, i_width, i_start_y, i_start_x);
    wbkgd(border_win, COLOR_PAIR(13) | FLAGS);
    box(border_win, 0, 0);
    
    wattron(border_win, A_BOLD);
    const char *title = _(" Almuten Figuris Spiritual Guide ");
    mvwprintw(border_win, 0, (i_width - get_visual_width(title)) / 2, title);
    wattroff(border_win, A_BOLD);
    
    // 2. Desenha o botão [X] no canto superior direito
    int col_fechar = getmaxx(border_win) - 4; // Abre espaco para 3 caracteres: '[', 'X', ']'

    wattron(border_win, COLOR_PAIR(13)); // Cor padrão para os colchetes
    mvwprintw(border_win, 0, col_fechar, "[");
    mvwprintw(border_win, 0, col_fechar + 2, "]");
    wattroff(border_win, COLOR_PAIR(13));

    wattron(border_win, COLOR_PAIR(13) | A_BOLD); // Cor de destaque (ex: Vermelho) para o X
    mvwprintw(border_win, 0, col_fechar + 1, "✖");
    wattroff(border_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();


    mvwprintw(border_win, i_height - 1, (i_width - 44) / 2, _(" [↓↑|JK: Scroll | Q|ESC: Return to Chart] "));
    wnoutrefresh(border_win);

    doupdate();

    // 4. CRIAÇÃO DA PAD INTERNA PARA SCROLL
    int pad_lines = 300; // Espaco vertical estendido para casos de múltiplos planetas
    int pad_cols = i_width - 6; 
    WINDOW *pad = newpad(pad_lines, pad_cols);
    wbkgd(pad, COLOR_PAIR(13) | FLAGS);
    //keypad(pad, TRUE);
    idlok(pad, TRUE);
    scrollok(pad, TRUE);

    char str[512];

    wprintw(pad, "\n");

    int line_count = 1;

    int cor_check = DARK_MODE ? 21 : 32;

    // --- PREÂMBULO ESPIRITUAL ---
    wattron(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, _(" THE LORD OF THE CHART (ALMUTEN FIGURIS) \n"));
    wattroff(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    
    line_count += 2;

    snprintf(str, 512, _("The Almuten Figuris acts as the supreme ruler of your natal chart, "
                 "representing the evolutionary helmsman of your soul. While the Ascendant "
                 "governs the physical vessel, the Almuten dictates the highest spiritual "
                 "purpose, latent talents, and the path to inner mastery.\n\n"));

    line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);
    
    // TRATAMENTO DE CO-REGÊNCIA (CASOS DE EMPATE)
    if (qtd_vencedores > 1) {
        wattron(pad, A_BOLD | COLOR_PAIR(11));
        wprintw(pad, _("CO-REGENCY DETECTED: Spiritual Conjunction\n\n"));
        wattroff(pad, A_BOLD | COLOR_PAIR(11));
        
        line_count += 2;
        
        snprintf(str, 512,  _("Your chart presents a rare cosmic occurrence: a shared throne. Multiple "
                     "archaic planetary forces balance each other perfectly, demanding that you "
                     "integrate both streams of consciousness to achieve your destiny.\n\n"));
    
        line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

    }

    // 5. LOOP DE RENDERIZAÇÃO DOS PLANETAS VENCEDORES
    for (int p = 0; p < qtd_vencedores; p++) {
        int id_planeta = res_almuten[p];
        const char *glifo = obter_glifo_planeta_por_id(id_planeta);

        wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
        
        line_count++;

        wattron(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        wprintw(pad, " %s  %s ", glifo, _("ARCHETYPAL RULER"));
        
        // Define o título nominal baseado no ID astronômico da Swiss Ephemeris
        if (id_planeta == 1) wprintw(pad, _("(THE SUN - ☉ )\n"));
        else if (id_planeta == 2) wprintw(pad, _("(THE MOON - ☾ )\n"));
        else if (id_planeta == 3) wprintw(pad, _("(MERCURY - ☿ )\n"));
        else if (id_planeta == 4) wprintw(pad, _("(VENUS - ♀ )\n"));
        else if (id_planeta == 5) wprintw(pad, _("(MARS - ♂ )\n"));
        else if (id_planeta == 6) wprintw(pad, _("(JUPITER - ♃ )\n"));
        else if (id_planeta == 7) wprintw(pad, _("(SATURN - ♄ )\n"));
        wattroff(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");

        line_count += 3;

        // IMPRESSÃO DOS TEXTOS DE ACORDO COM O ID DO PLANETA

        wattron(pad, A_BOLD); wprintw(pad, _("Spiritual Essence:\n\n")); wattroff(pad, A_BOLD);
        line_count += 2;

        snprintf(str, 512, _(spiritual_essences[id_planeta]));
        
        line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

        wattron(pad, A_BOLD); wprintw(pad, _("Character Impact:\n\n")); wattroff(pad, A_BOLD);
        line_count += 2;
        
        snprintf(str, 512,  _(character_impact[id_planeta]));
        
        line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

        wattron(pad, A_BOLD); wprintw(pad, _("Evolutionary Hurdles:\n\n")); wattroff(pad, A_BOLD);
        line_count += 2;

        snprintf(str, 512,  _(hurdles[id_planeta]));

        line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);


    }

    wprintw(pad, "\n\n\n");

    wattron(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, _(" THE ALMUTEN OF HYLEGIACAL POINTS \n"));
    wattroff(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    
    line_count += 5;

    for (int h = 1; h <= 5; h++) {
        wattron(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        if (h == 1) wprintw(pad, _("(THE SUN - ☉ )\n"));
        else if (h == 2) wprintw(pad, _("(THE MOON - ☾ )\n"));
        else if (h == 3) wprintw(pad, _("(THE ASCENDANT - AC )\n"));
        else if (h == 4) wprintw(pad, _("(THE PART OF FORTUNE - 🝴 )\n"));
        else if (h == 5) wprintw(pad, _("(THE PRENATAL SYZYGY - SAN )\n"));
        
        wattroff(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");

        line_count += 3;

        wattron(pad, A_BOLD);
        wprintw(pad, _("Meaning:\n"));
        snprintf(str, 512, _(hyleg_almuten_meaning[h]));
        wattroff(pad, A_BOLD);

        line_count++;

        line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

        for (int p = 0; p < qtd_vencedores_hyleg[h]; p++) {
            int id_planeta = res_almuten_hyleg[h][p];
            const char *glifo = obter_glifo_planeta_por_id(id_planeta);
    
            wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
            
            line_count++;
    
            wattron(pad, A_BOLD);
            wprintw(pad, " %s  %s ", glifo, _("RULER OF THE POINT"));

            // Define o título nominal baseado no ID astronômico da Swiss Ephemeris
            if (id_planeta == 1) wprintw(pad, _("(THE SUN - ☉ )\n"));
            else if (id_planeta == 2) wprintw(pad, _("(THE MOON - ☾ )\n"));
            else if (id_planeta == 3) wprintw(pad, _("(MERCURY - ☿ )\n"));
            else if (id_planeta == 4) wprintw(pad, _("(VENUS - ♀ )\n"));
            else if (id_planeta == 5) wprintw(pad, _("(MARS - ♂ )\n"));
            else if (id_planeta == 6) wprintw(pad, _("(JUPITER - ♃ )\n"));
            else if (id_planeta == 7) wprintw(pad, _("(SATURN - ♄ )\n"));
            wattroff(pad, A_BOLD);
            wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");

            line_count += 3;

            // IMPRESSÃO DOS TEXTOS DE ACORDO COM O ID DO PLANETA
            snprintf(str, 512, _(hyleg_almuten_natal[h][id_planeta]));
            
            line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

            wprintw(pad, "\n\n\n");
            line_count += 3;
        }

    }





    
    wattron(pad, A_DIM);
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    wprintw(pad, _("  [NARRATIVE END] - Press 'Q' or ESC to return to the Almuten panel.\n"));
    wattroff(pad, A_DIM);
    
    line_count += 3;

    // 6. LOOP DE INTERAÇÃO E SCROLL DA PAD
    int pad_line_pos = 0;
    //int max_scroll_y = (qtd_vencedores > 1) ? 90 : 45; // Adapta a profundidade de scroll
    int ch;
    
   
    // Altura visível real onde o texto do pad aparece na tela
    int visible_height = (i_start_y + i_height - 4) - (i_start_y + 1) + 1;
    
    // A altura física da scrollbar deve bater com o espaco vertical interno da border_win
    //int scrollbar_height = i_height - 2; 

    // Habilita as setas do teclado na janela de borda para o wgetch capturar corretamente
    keypad(border_win, TRUE);

    int running = 1;
    while (running) {
        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(border_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);
        wattroff(border_win, COLOR_PAIR(28) | flag);

        mvwaddstr(border_win, 1, i_width - 2, "▲");
        mvwaddstr(border_win, 2 + visible_height, i_width - 2, "▼");

        // --- 2. ENVIAR JANELAS PARA O BUFFER (Ordem correta de renderizacão) ---
        wnoutrefresh(border_win); 
        // prefresh envia os dados do pad diretamente para a tela virtual
        prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
        doupdate(); // Executa a pintura unificada na tela física

        // --- 3. CAPTURA DE INPUT (Na border_win, não no pad) ---
        ch = wgetch(border_win);
        if (ch == 27 || ch == 'q' || ch == 'Q') {
            break;
        }

        // --- 4. TRATAMENTO DA ROLAGEM ---
        switch (ch) {
            case KEY_UP: case 'k': case 'K': 
                if (pad_line_pos > 0) pad_line_pos--; 
                break;
            case KEY_DOWN: case 'j': case 'J': 
                // Não permite rolar além da última página de texto visível
                if (pad_line_pos < (line_count - visible_height)) pad_line_pos++; 
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(border_win);
                    int col_clique_janela = event.x - getbegx(border_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(border_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            running = 0;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(border_win) + (getmaxx(border_win) - 2);

                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Definicão das posicões verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                        int linha_seta_cima = 1;
                        int offset_inicio_barra = 2; 
                        int linha_seta_baixo = offset_inicio_barra + visible_height; // Linha logo após o canal

                        int max_scroll_y = line_count - visible_height;
                        if (max_scroll_y < 0) max_scroll_y = 0;

                        // ========================================================
                        // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                        // ========================================================
                        if (linha_clique_janela == linha_seta_cima) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(border_win, TRUE);
                                while (1) {
                                    if (pad_line_pos > 0) {
                                        pad_line_pos--;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);

                                        wnoutrefresh(border_win);
                                        prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
                                        doupdate();
                                    }

                                    napms(80); // Velocidade confortável das setas

                                    int ch_check = wgetch(border_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(border_win, FALSE);
                            }
                        }

                        // ========================================================
                        // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                        // ========================================================
                        else if (linha_clique_janela == linha_seta_baixo) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(border_win, TRUE);
                                while (1) {
                                    if (pad_line_pos < max_scroll_y) {
                                        pad_line_pos++;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);

                                        wnoutrefresh(border_win);
                                        prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
                                        doupdate();
                                    } else {
                                        break;
                                    }

                                    napms(80);

                                    int ch_check = wgetch(border_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(border_win, FALSE);
                            }
                        }

                        // ========================================================
                        // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                        // ========================================================
                        else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(border_win, TRUE);

                            // Calcula de forma reversa a posicão visual exata do indicador do trilho
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && (visible_height - 1) > 0) {
                                linha_trilho_atual = (pad_line_pos * (visible_height - 1)) / max_scroll_y;
                            }
                            int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                            // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            int linha_inicial_mouse = linha_clique_janela;
                            int pad_line_pos_original = pad_line_pos;

                            while (1) {
                                int novo_offset = pad_line_pos;
                                int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                if (modo_arrasto_trilho) {
                                    // Arrasto relativo baseado na movimentacão da mão
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if ((visible_height - 1) > 0 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (visible_height - 1);
                                        novo_offset = pad_line_pos_original + delta_scroll;
                                    }
                                } else {
                                    // Clique absoluto fora do trilho (teleporte de página)
                                    if (linha_clique_barra >= 0 && linha_clique_barra < visible_height) {
                                        if ((visible_height - 1) > 0 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (visible_height - 1);
                                        }
                                    }
                                }

                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (pad_line_pos != novo_offset) {
                                    pad_line_pos = novo_offset;
                                    
                                    // Redesenho imediato
                                    
                                    desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);

                                    wnoutrefresh(border_win);
                                    prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
                                    doupdate();
                                }
    
    
                                // Se for um clique estático fora do trilho, encerra o loop na hora
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }
                                napms(10); // Rastreamento fino de arrasto
                                int ch_check = wgetch(border_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(border_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(border_win, FALSE);
                        }
                    }
                }
                break;
            }
        }
    }

    // 7. LIMPEZA COMPLETA DA MEMÓRIA
    delwin(pad);
    delwin(border_win);
    delwin(shadow_win);

    drag_and_drop_off();
}
    


char *focus[] = {
    "",
    N_("This is a year of high visibility, core awakening, and personal sovereignty. "
       "Circumstances will push you to step into the center stage of your own life, "
       "demanding absolute clarity of purpose and professional recognition.\n\n"
    ),
    N_("A highly personal, internal, and emotional 12-month chapter. The focus shifts "
       "entirely toward foundations, family, domestic stability, and inner security.\n\n"
    ),
    N_("A year driven by intense mental activity, intellectual output, and networking. "
       "Your analytical skills and communication channels will be highly accelerated.\n\n"
    ),
    N_("A year designated for harmonic consolidation, financial focus, and relationship "
       "evaluations. The core theme is finding value, alignment, and social peace.\n\n"
    ),
    N_("A dynamic, highly friction-based, and action-heavy period. This year demands "
       "intense physical courage, independent initiatives, and cutting away dead weight.\n\n"
    ),
    N_("The year of expansion, philosophical growth, and providential opportunities. "
       "A benevolent energy wraps around your efforts, granting a protective buffer.\n\n"
    ),
    N_("A sobering year of evaluation, heavy duty, consolidation, and setting limits. "
       "Time demands that you build structure and account for real-world responsibilities.\n\n"
    )
};

char *practical[] = {
    "",
    N_("Expect opportunities for career promotion, leadership roles, and a surge in "
       "vital energy. Important encounters with authoritative figures are highly likely.\n\n"
    ),
    N_("Strong indicators of real estate adjustments, changes in the household or family "
       "dynamics, and events that will test and restructure your emotional resilience.\n\n"
    ),
    N_("Excellent periods for signing contracts, negotiating business deals, academic "
       "pursuits, writing, and multiple short-distance travels or structural moves.\n\n"
    ),
    N_("Favorable timelines for artistic endeavors, income enhancement, entering strategic "
       "alliances, and experiencing a profound growth in your active romantic life.\n\n"
    ),
    N_("Overcoming major obstacles through raw effort, launch of independent enterprises, "
       "but also a strong indicator of physical expenditures and competitive standoffs.\n\n"
    ),
    N_("Financial expansion, legal resolutions rolling in your favor, publishing success, "
       "and meaningful long-distance journeys that broaden your entire existential worldview.\n\n"
    ),
    N_("Hard, grinding work that yields long-term security, settling deep debts, dealing "
       "with administrative inheritances, and professional solidifications under pressure.\n\n"
    )
};

char *warnings[] = {
    "",
    N_("Guard heavily against egotism, prideful power struggles, and burning out due to "
       "a neurotic need for constant public approval and validation.\n\n\n"
    ),
    N_("Beware of volatile mood swings, hypersensitivity to external criticism, and the "
       "tendency to retreat into defensive, nostalgic isolation when friction arises.\n\n\n"
    ),
    N_("High risk of nervous system exhaustion, acute mental anxiety, split focus, and "
       "the danger of over-rationalizing critical decisions that require emotional depth.\n\n\n"
    ),
    N_("Watch out for financial extravagance, lazy self-indulgence, and avoiding necessary "
       "confrontations out of a codependent desire to keep up superficial appearances.\n\n\n"
    ),
    N_("Prone to acute accidents due to rash haste, explosive outbursts of anger, "
       "unnecessary litigations, and burnouts caused by operating in perpetual survival mode.\n\n\n"
    ),
    N_("Severe risk of over-expansion and arrogance. Blind, naive optimism that ignores "
       "material safety nets, leading to over-leveraging and ideological dogmatism.\n\n\n"
    ),
    N_("Prone to chronic fatigue, paralyzing fear of failure, bouts of deep melancholy, "
       "and feeling crushed under structural delays or burdens that are not yours to carry.\n\n\n"
    )
};



const char *hyleg_almuten_meaning_solar_return[6] = {
    "",
    N_("Central focus, visibility and vitality in the year."),
    N_("Routine, Physical Health, Emotions, and Home Throughout the Year."),
    N_("Stance, Initiatives, and Primary Health Care."),
    N_("Finances and External Circumstances."),
    N_("Underlying Tone and Foundational Conditions of the Solar Year.")
};

// Índices dos Pontos Hilegíacos Anuais (Revolucão Solar):
// 1 = Sol | 2 = Lua | 3 = Ascendente Anual | 4 = Parte da Fortuna Anual | 5 = Sizígia Pré-Retorno (SAN)
//
// Índices dos Planetas (mesma ordem do Almuten Figuris):
// 1 = Sol | 2 = Lua | 3 = Mercúrio | 4 = Vênus | 5 = Marte | 6 = Júpiter | 7 = Saturno

const char *hyleg_almuten_solar_return[6][8] = {
    { "", "", "", "", "", "", "", "" },

    // =========================================================================
    // 1. ALMUTEN DO SOL ANUAL (Foco Central, Visibilidade e Vitalidade no Ano)
    // =========================================================================
    {
        "",
        N_("This solar year emphasizes personal visibility, leadership, and clear conscious direction. Opportunities arise to step forward, assume authority, and strengthen overall vitality."),
        N_("Annual goals and public standing are closely tied to shifting circumstances, public reception, and family or community matters. Adaptability is key to maintaining momentum this year."),
        N_("The year's central focus revolves around study, communication, planning, and technical skill. Recognition comes through mental agility, writing, negotiation, or solving practical problems."),
        N_("Harmony, diplomacy, and social or artistic pursuits take center stage this year. Personal objectives advance smoothly through cooperation, alliances, and cultivating goodwill."),
        N_("A dynamic and demanding year calling for courage, decisive initiative, and direct effort. Vitality is channeled into overcoming obstacles, launching new ventures, or defending priorities."),
        N_("The year favors expansion, ethical leadership, teaching, or long-range vision. Personal standing is elevated through generosity, sound counsel, and broadening horizons."),
        N_("This year calls for sobriety, structural discipline, and patient consolidation. Authority and vitality are strengthened by fulfilling responsibilities and building lasting foundations.")
    },

    // =========================================================================
    // 2. ALMUTEN DA LUA ANUAL (Rotina, Saúde Física, Emocões e Lar no Ano)
    // =========================================================================
    {
        "",
        N_("Daily routines and domestic life seek greater order, clarity, and autonomy this year. Physical well-being improves through structured habits and conscious self-care."),
        N_("Heightened emotional sensitivity and significant developments involving home, family, or living arrangements. Physical energy fluctuates with the immediate environment, favoring rest and nourishment."),
        N_("A busy, changeable year for daily habits, short travels, and domestic communication. Regulating nervous tension and keeping the mind constructively occupied supports physical balance."),
        N_("Domestic life and emotional well-being are blessed with comfort, affection, and pleasant social gatherings. A favorable year for beautifying the home and restoring physical harmony."),
        N_("Domestic routines and emotional reactions carry extra heat and urgency this year. Constructive physical activity helps release tension and prevents inflammatory strain or household friction."),
        N_("A supportive year for home life, family growth, and emotional optimism. Physical resilience is bolstered by abundance, hospitality, and a positive outlook."),
        N_("Emotional life and daily routines trend toward quietness, moderation, and self-containment. Physical stamina benefits from steady discipline, proper rest, and simplifying commitments.")
    },

    // =========================================================================
    // 3. ALMUTEN DO ASCENDENTE ANUAL (Postura, Iniciativas e Saúde Primária)
    // =========================================================================
    {
        "",
        N_("You approach this year with heightened confidence, visibility, and desire for self-expression. Personal initiatives carry natural authority and draw attention."),
        N_("Your posture this year is receptive, observant, and responsive to changing conditions. Success comes from reading the environment accurately rather than forcing outcomes."),
        N_("Curiosity, versatility, and swift communication define your approach over the next twelve months. A strong year for learning, networking, and handling multiple tasks."),
        N_("Charm, tact, and aesthetic sensibility guide your interactions this year. You attract cooperation easily and prefer resolving challenges through diplomacy and balance."),
        N_("An active, competitive year marked by boldness, frankness, and decisive action. Physical energy is high, favoring independent initiatives and tackling direct challenges."),
        N_("Optimism, generosity, and broad perspective shape your demeanor this year. You naturally step into a supportive or advisory role, attracting trust and goodwill."),
        N_("A serious, focused year emphasizing prudence, self-control, and long-term strategy. You conserve energy carefully and prioritize tangible, durable results.")
    },

    // =========================================================================
    // 4. ALMUTEN DA PARTE DA FORTUNA ANUAL (Financas e Circunstâncias Externas)
    // =========================================================================
    {
        "",
        N_("Material gains and favorable external circumstances are linked to reputation, leadership, and visible projects. Financial standing improves through positions of responsibility."),
        N_("Material flow reflects public demand, commerce, real estate, or fluctuating external conditions. Financial stability benefits from flexibility and attentive timing."),
        N_("Financial opportunities arise through trade, intellectual work, contracts, writing, or technical services. Information and adaptability are your strongest material assets this year."),
        N_("Prosperity is favored through partnerships, artistic or social ventures, hospitality, and harmonious collaborations. Material resources tend to arrive with less friction."),
        N_("Financial gains require active enterprise, technical skill, and calculated risk this year. Competitive effort drives income, though impulsive spending should be watched."),
        N_("A fortunate year for material expansion, patronage, legal or educational ventures, and wise investments. Resources grow through ethical dealings and broad vision."),
        N_("Material security is built through steady budgeting, administration, property, or long-term commitments. Prudence and patience protect against unexpected expenses.")
    },

    // =========================================================================
    // 5. ALMUTEN DA SIZÍGIA PRÉ-RETORNO (Clima de Fundo e Condicões de Base do Ano)
    // =========================================================================
    {
        "",
        N_("The underlying current of the year emphasizes clarity of purpose, integrity, and stepping into greater visibility. Background circumstances support self-reliance."),
        N_("Background conditions revolve around family ties, emotional memory, and adapting to subtle shifts in the environment. Inner receptivity guides your adjustments throughout the year."),
        N_("The year's underlying theme centers on exchange of ideas, study, and mental reorientation. Background events encourage observation, analysis, and clear communication."),
        N_("Underlying circumstances favor reconciliation, social harmony, and strengthening key relationships. Aesthetic and relational values quietly shape the year's direction."),
        N_("Background currents carry urgency, courage, and the need to clear away stagnant situations. Deep resilience helps you navigate friction and emerge stronger."),
        N_("A protective and meaningful undercurrent supports personal growth, faith, and philosophical perspective. Background circumstances open doors for learning and renewal."),
        N_("The year rests on lessons of duty, patience, and structural endurance. Quiet perseverance in the background consolidates long-term maturity and stability.")
    }
};




void abrir_janela_interpretacao_almuten_revolucao(int res_almuten[12], int qtd_vencedores, int res_almuten_hyleg[6][7], int qtd_vencedores_hyleg[5]) {
    int p_max_y, p_max_x;
    getmaxyx(stdscr, p_max_y, p_max_x); 

    // 1. DIMENSIONAMENTO RESPONSIVO DA JANELA
    int i_height = p_max_y - 6;
    if (i_height > 26) i_height = 26; 
    int i_width = p_max_x - 12;
    if (i_width > 102) i_width = 102;   

    int i_start_y = (p_max_y - i_height) / 2;
    int i_start_x = (p_max_x - i_width) / 2;

    // 2. CRIAÇÃO E RENDERIZAÇÃO DA JANELA DE SOMBRA (FUNDO)
    WINDOW *shadow_win = newwin(i_height, i_width, i_start_y + 1, i_start_x + 1);
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9)); 
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    // 3. CRIAÇÃO DA MOLDURA PRINCIPAL
    WINDOW *border_win = newwin(i_height, i_width, i_start_y, i_start_x);
    wbkgd(border_win, COLOR_PAIR(13) | FLAGS);
    box(border_win, 0, 0);
    
    wattron(border_win, A_BOLD);
    const char *title = _(" Solar Return Almuten: Lord of the Year ");
    mvwprintw(border_win, 0, (i_width - get_visual_width(title)) / 2, title);
    wattroff(border_win, A_BOLD);

    // 2. Desenha o botão [X] no canto superior direito
    int col_fechar = getmaxx(border_win) - 4; // Abre espaco para 3 caracteres: '[', 'X', ']'

    wattron(border_win, COLOR_PAIR(13)); // Cor padrão para os colchetes
    mvwprintw(border_win, 0, col_fechar, "[");
    mvwprintw(border_win, 0, col_fechar + 2, "]");
    wattroff(border_win, COLOR_PAIR(13));

    wattron(border_win, COLOR_PAIR(13) | A_BOLD); // Cor de destaque (ex: Vermelho) para o X
    mvwprintw(border_win, 0, col_fechar + 1, "✖");
    wattroff(border_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED, NULL);
    
    mvwprintw(border_win, i_height - 1, (i_width - 44) / 2, _(" [↓↑|JK: Scroll | Q|ESC: Return to Chart] "));
    wnoutrefresh(border_win);

    doupdate();

    // 4. CRIAÇÃO DA PAD INTERNA PARA SCROLL
    int pad_lines = 180; 
    int pad_cols = i_width - 6; 
    WINDOW *pad = newpad(pad_lines, pad_cols);
    wbkgd(pad, COLOR_PAIR(13) | FLAGS);
    keypad(pad, TRUE);
    idlok(pad, TRUE);
    scrollok(pad, TRUE);

    wprintw(pad, "\n"); 
    int line_count = 1;

    // --- PREÂMBULO DA REVOLUÇÃO SOLAR ---
    wattron(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, _(" THE LORD OF THE YEAR (ALMUTEN OF SOLAR RETURN) \n"));
    line_count++;

    wattroff(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    line_count++;

    line_count += print_split_lines(pad, _("Unlike your Natal Almuten, which rules over your entire lifetime and soul blueprint, "
                 "the Almuten of the Solar Return operates as the temporal manager of your current year. "
                 "It indicates where the cosmic focus will manifest most intensely, driving events, "
                 "circumstances, and the psychological tone of these specific 12 months.\n\n"), MAX_LINE_WIDTH);


    if (qtd_vencedores > 1) {
        wattron(pad, A_BOLD | COLOR_PAIR(11));
        wprintw(pad, _("CO-REGENCY DETECTED: Shared Annual Focus\n\n"));
        line_count += 2;

        wattroff(pad, A_BOLD | COLOR_PAIR(11));
        line_count += print_split_lines(pad, _("Two or more planetary archetypes share equal operational strength this year. "
                     "Your experiences will be double-sided, forcing you to balance both planetary themes "
                     "simultaneously to navigate the year's challenges effectively.\n\n"), MAX_LINE_WIDTH);
    }

    int cor_check = DARK_MODE ? 21 : 32;

    // 5. LOOP DE RENDERIZAÇÃO DOS PLANETAS VENCEDORES DO ANO
    for (int p = 0; p < qtd_vencedores; p++) {
        int id_planeta = res_almuten[p];
        const char *glifo = obter_glifo_planeta_por_id(id_planeta);

        wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
        line_count++;

        wattron(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        wprintw(pad, " %s  %s ", glifo, _(" ANNUAL OPERATIONAL RULER "));
        
        if (id_planeta == 1) wprintw(pad, _("(THE SUN - ☉ ) \n"));
        else if (id_planeta == 2) wprintw(pad, _("(THE MOON - ☾ ) \n"));
        else if (id_planeta == 3) wprintw(pad, _("(MERCURY - ☿ ) \n"));
        else if (id_planeta == 4) wprintw(pad, _("(VENUS - ♀ ) \n"));
        else if (id_planeta == 5) wprintw(pad, _("(MARS - ♂ ) \n"));
        else if (id_planeta == 6) wprintw(pad, _("(JUPITER - ♃ ) \n"));
        else if (id_planeta == 7) wprintw(pad, _("(SATURN - ♄ ) \n"));
        line_count++;

        wattroff(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");
        line_count += 2;


        wattron(pad, A_BOLD); 
        wprintw(pad, _("The Focus of the Year:\n\n"));
        line_count += 3;

        wattroff(pad, A_BOLD);
        line_count += print_split_lines(pad, _(focus[id_planeta]), MAX_LINE_WIDTH);
        
        wattron(pad, A_BOLD); 
        wprintw(pad, _("Practical Manifestations:\n\n"));
        line_count += 3; 
        wattroff(pad, A_BOLD);
        line_count += print_split_lines(pad, _(practical[id_planeta]), MAX_LINE_WIDTH);
        
        wattron(pad, A_BOLD); 
        wprintw(pad, _("Annual Warnings:\n\n"));
        line_count += 3;

        wattroff(pad, A_BOLD);
        line_count += print_split_lines(pad, _(warnings[id_planeta]), MAX_LINE_WIDTH);
        
    }

    wprintw(pad, "\n\n\n");

    wattron(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, _(" THE ALMUTEN OF HYLEGIACAL POINTS IN SOLAR RETURN \n"));
    wattroff(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    
    line_count += 5;

    for (int h = 1; h <= 5; h++) {
        wattron(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        if (h == 1) wprintw(pad, _("(THE SUN - ☉ )\n"));
        else if (h == 2) wprintw(pad, _("(THE MOON - ☾ )\n"));
        else if (h == 3) wprintw(pad, _("(THE ASCENDANT - AC )\n"));
        else if (h == 4) wprintw(pad, _("(THE PART OF FORTUNE - 🝴 )\n"));
        else if (h == 5) wprintw(pad, _("(THE PRENATAL SYZYGY - SAN )\n"));
        
        wattroff(pad, A_BOLD | COLOR_PAIR(cor_check) | A_REVERSE);
        wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");

        line_count += 3;

        char str[512];
        memset(str, 0, sizeof(str));
        
        wattron(pad, A_BOLD);
        wprintw(pad, _("Meaning:\n"));
        snprintf(str, 512, _(hyleg_almuten_meaning_solar_return[h]));
        wattroff(pad, A_BOLD);

        line_count++;

        line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

        for (int p = 0; p < qtd_vencedores_hyleg[h]; p++) {
            int id_planeta = res_almuten_hyleg[h][p];
            const char *glifo = obter_glifo_planeta_por_id(id_planeta);
    
            wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
            
            line_count++;
    
            wattron(pad, A_BOLD);
            wprintw(pad, " %s  %s ", glifo, _("RULER OF THE POINT"));

            // Define o título nominal baseado no ID astronômico da Swiss Ephemeris
            if (id_planeta == 1) wprintw(pad, _("(THE SUN - ☉ )\n"));
            else if (id_planeta == 2) wprintw(pad, _("(THE MOON - ☾ )\n"));
            else if (id_planeta == 3) wprintw(pad, _("(MERCURY - ☿ )\n"));
            else if (id_planeta == 4) wprintw(pad, _("(VENUS - ♀ )\n"));
            else if (id_planeta == 5) wprintw(pad, _("(MARS - ♂ )\n"));
            else if (id_planeta == 6) wprintw(pad, _("(JUPITER - ♃ )\n"));
            else if (id_planeta == 7) wprintw(pad, _("(SATURN - ♄ )\n"));
            wattroff(pad, A_BOLD);
            wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");

            line_count += 3;

            // IMPRESSÃO DOS TEXTOS DE ACORDO COM O ID DO PLANETA
            snprintf(str, 512, _(hyleg_almuten_solar_return[h][id_planeta]));
            
            line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

            wprintw(pad, "\n\n\n");
            line_count += 3;
        }

    }

    wattron(pad, A_DIM);
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    wprintw(pad, _("  [NARRATIVE END] - Press 'Q' or ESC to return to the Solar Return panel.\n"));
    wattroff(pad, A_DIM);

    line_count += 3;

    // 6. LOOP DE INTERAÇÃO E SCROLL DA PAD
    int pad_line_pos = 0;
    //int max_scroll_y = (qtd_vencedores > 1) ? 90 : 45; // Adapta a profundidade de scroll
    int ch;
    
   
    // Altura visível real onde o texto do pad aparece na tela
    int visible_height = (i_start_y + i_height - 4) - (i_start_y + 1) + 1;
    
    // A altura física da scrollbar deve bater com o espaco vertical interno da border_win
    //int scrollbar_height = i_height - 2; 

    // Habilita as setas do teclado na janela de borda para o wgetch capturar corretamente
    keypad(border_win, TRUE);

    int running = 1;
    while (running) {
        // --- 1. CÁLCULO E DESENHO DA SCROLLBAR ---
        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(border_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);
        wattroff(border_win, COLOR_PAIR(28) | flag);

        mvwaddstr(border_win, 1, i_width - 2, "▲");
        mvwaddstr(border_win, 2 + visible_height, i_width - 2, "▼");

        // --- 2. ENVIAR JANELAS PARA O BUFFER (Ordem correta de renderizacão) ---
        wnoutrefresh(border_win); 
        // prefresh envia os dados do pad diretamente para a tela virtual
        prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
        doupdate(); // Executa a pintura unificada na tela física

        // --- 3. CAPTURA DE INPUT (Na border_win, não no pad) ---
        ch = wgetch(border_win);
        if (ch == 27 || ch == 'q' || ch == 'Q') {
            break;
        }

        // --- 4. TRATAMENTO DA ROLAGEM ---
        switch (ch) {
            case KEY_UP: case 'k': case 'K': 
                if (pad_line_pos > 0) pad_line_pos--; 
                break;
            case KEY_DOWN: case 'j': case 'J': 
                // Não permite rolar além da última página de texto visível
                if (pad_line_pos < (line_count - visible_height)) pad_line_pos++; 
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    // Coordenadas do clique convertidas para o plano local da janela
                    int linha_clique_janela = event.y - getbegy(border_win);
                    int col_clique_janela = event.x - getbegx(border_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(border_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            running = 0;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(border_win) + (getmaxx(border_win) - 2);

                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Definicão das posicões verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                        int linha_seta_cima = 1;
                        int offset_inicio_barra = 2; 
                        int linha_seta_baixo = offset_inicio_barra + visible_height; // Linha logo após o canal

                        int max_scroll_y = line_count - visible_height;
                        if (max_scroll_y < 0) max_scroll_y = 0;

                        // ========================================================
                        // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                        // ========================================================
                        if (linha_clique_janela == linha_seta_cima) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(border_win, TRUE);
                                while (1) {
                                    if (pad_line_pos > 0) {
                                        pad_line_pos--;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);

                                        wnoutrefresh(border_win);
                                        prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
                                        doupdate();
                                    }

                                    napms(80); // Velocidade confortável das setas

                                    int ch_check = wgetch(border_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(border_win, FALSE);
                            }
                        }

                        // ========================================================
                        // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                        // ========================================================
                        else if (linha_clique_janela == linha_seta_baixo) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(border_win, TRUE);
                                while (1) {
                                    if (pad_line_pos < max_scroll_y) {
                                        pad_line_pos++;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);

                                        wnoutrefresh(border_win);
                                        prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
                                        doupdate();
                                    } else {
                                        break;
                                    }

                                    napms(80);

                                    int ch_check = wgetch(border_win);
                                    if (ch_check == KEY_MOUSE) {
                                        MEVENT check_event;
                                        if (getmouse(&check_event) == OK && (check_event.bstate & BUTTON1_RELEASED)) {
                                            break;
                                        }
                                    }
                                }
                                nodelay(border_win, FALSE);
                            }
                        }

                        // ========================================================
                        // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                        // ========================================================
                        else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(border_win, TRUE);

                            // Calcula de forma reversa a posicão visual exata do indicador do trilho
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && (visible_height - 1) > 0) {
                                linha_trilho_atual = (pad_line_pos * (visible_height - 1)) / max_scroll_y;
                            }
                            int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                            // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            int linha_inicial_mouse = linha_clique_janela;
                            int pad_line_pos_original = pad_line_pos;

                            while (1) {
                                int novo_offset = pad_line_pos;
                                int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                if (modo_arrasto_trilho) {
                                    // Arrasto relativo baseado na movimentacão da mão
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if ((visible_height - 1) > 0 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (visible_height - 1);
                                        novo_offset = pad_line_pos_original + delta_scroll;
                                    }
                                } else {
                                    // Clique absoluto fora do trilho (teleporte de página)
                                    if (linha_clique_barra >= 0 && linha_clique_barra < visible_height) {
                                        if ((visible_height - 1) > 0 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (visible_height - 1);
                                        }
                                    }
                                }

                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (pad_line_pos != novo_offset) {
                                    pad_line_pos = novo_offset;
                                    
                                    // Redesenho imediato
                                    
                                    desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);

                                    wnoutrefresh(border_win);
                                    prefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
                                    doupdate();
                                }
    
    
                                // Se for um clique estático fora do trilho, encerra o loop na hora
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }
                                napms(10); // Rastreamento fino de arrasto
                                int ch_check = wgetch(border_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(border_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(border_win, FALSE);
                        }
                    }
                }
                break;
            }
        }
    }

    // 7. LIMPEZA COMPLETA DA MEMÓRIA
    delwin(pad);
    delwin(border_win);
    delwin(shadow_win);

    drag_and_drop_off();
}
