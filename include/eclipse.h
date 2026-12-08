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

#ifndef ECLIPSES_H
#define ECLIPSES_H

#include "swephexp.h"

typedef enum {
    ECL_NENHUM = 0,
    ECL_SOLAR,
    ECL_LUNAR
} CategoriaEclipse;

typedef enum {
    SUBTIPO_NENHUM = 0,
    SUBTIPO_TOTAL,
    SUBTIPO_ANULAR,
    SUBTIPO_PARCIAL,
    SUBTIPO_HIBRIDO,
    SUBTIPO_PENUMBRAL
} SubtipoEclipse;



typedef struct {
    int encontrado;              // 1 se é/encontrou um eclipse, 0 caso contrário
    CategoriaEclipse categoria;  // Solar ou Lunar
    SubtipoEclipse subtipo;      // Total, Anular, Parcial, Híbrido, Penumbral
    int flags_raw;               // Retorno bruto da Swiss Ephemeris

    // Tempos Globais em Julian Day (UT)
    double jd_maximo;            // Ápice global do eclipse
    double jd_inicio_parcial;    // Primeiro contato global
    double jd_fim_parcial;       // Último contato global
    double jd_inicio_total;      // Início da totalidade/anularidade
    double jd_fim_total;         // Fim da totalidade/anularidade

    // Dados de Visibilidade Local (para a coordenada do mapa)
    int visivel_no_local;        // 1 se visível no horizonte da cidade, 0 se apenas global
    double jd_maximo_local;      // Ápice do eclipse na cidade do mapa
    double magnitude;            // Magnitude do eclipse (fração do diâmetro)
    double obscurecimento;       // Fração da área do disco coberta (0.0 a 1.0)

    // Posições no ápice global
    double lon_sol;
    double lon_lua;
} DadosEclipse;

int obter_eclipse_mais_proximo(double tjd_ut, int backward, const double geopos[3], DadosEclipse *resultado);
int verificar_jd_e_eclipse(double jd_alvo, double tolerancia_dias, const double geopos[3], DadosEclipse *out);
#endif
