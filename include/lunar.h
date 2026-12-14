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

#ifndef LUNAR_H
#define LUNAR_H



#define NUM_MANSOES 28
#define TAMANHO_MANSAO (360.0 / 28.0) // ~12.857142857 graus

typedef enum {
    MANSAO_FORTUNA,
    MANSAO_INFORTUNIO,
    MANSAO_MISTA
} NaturezaMansao;

typedef struct {
    int numero;                 // 1 a 28
    const char *nome_arabe;     // Transliteração árabe
    const char *grafia_arabe;   // Grafia original em árabe (UTF-8)
    const char *significado_en; // Significado traduzido em inglês (gettext)
    const char *nome_en;        // Nome tradicional em inglês
    const char *nome_latim;     // Nome no Picatrix / Agrippa
    const char *regente_glifo;  // Glifo Unicode do planeta regente
    const char *estrela_ref;    // Estrela fixa principal associada
    double grau_inicio;         // Início no zodíaco tropical (0.0 a 360.0)
    NaturezaMansao natureza;    // Classificação tradicional
    const char *resumo_uso_en;  // Síntese eletiva em inglês (gettext)
} MansaoLunar;




typedef struct {
    double jd_entrada;
    double jd_saida;
    double duracao_dias;
    double decorrido_dias;
    double restante_dias;
    double progresso_pct;      // 0.0 a 100.0 (baseado no tempo real)
    double progresso_graus_pct;// 0.0 a 100.0 (baseado no arco eclíptico)
} ProgressoMansao;



typedef struct {
    MansaoLunar m;
    ProgressoMansao p;
    int degree;
    int min;
    int seg;
    char sign_str[10];
    char dt_entrada[32];
    char dt_saida[32];
} LinhaMansao;



const MansaoLunar *obter_mansao_lunar(double longitude_ecliptica);
void display_mansion(double moon_lon, double jd, char *tz_iana, double lon, bool progress);
void display_tabela_mansoes(LinhaMansao *lista, char *tz_iana, double lon);

#endif