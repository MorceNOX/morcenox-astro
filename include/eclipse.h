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
    double jd_inicio_penumbral;
    double jd_fim_penumbral;
    // Dados de Visibilidade Local (para a coordenada do mapa)
    int visivel_no_local;        // 1 se visível no horizonte da cidade, 0 se apenas global
    double jd_maximo_local;      // Ápice do eclipse na cidade do mapa
    double magnitude;            // Magnitude do eclipse (fração do diâmetro)
    double obscurecimento;       // Fração da área do disco coberta (0.0 a 1.0)

    // Posições no ápice global
    double lon_sol;
    double lon_lua;
} DadosEclipse;


// Flags de referência para destacar a linha no scrollpad
#define REF_ECL_ANTERIOR   (1 << 0)
#define REF_ECL_FUTURO     (1 << 1)
#define REF_ECL_SAN        (1 << 2) // O eclipse ocorreu na SAN do mapa
#define REF_ECL_MAPA_ATUAL (1 << 3) // O mapa atual ocorreu sob este eclipse
#define REF_MARCADOR_MAPA  (1 << 4) // Linha informativa indicando o instante do mapa (sem eclipse)

typedef struct {
    int flags_ref;               // Combinação das flags REF_ECL_* acima
    DadosEclipse dados;          // Struct completa (para passar direto à janela de detalhes!)

    // Campos pré-calculados para exibição rápida na tabela e nos detalhes
    int signo_eclipse;           // 0 a 11 (Áries a Peixes) - Sol no Solar, Lua no Lunar
    double grau_no_signo;        // 0.0 a 29.999...
    int degree;
    int min;
    int seg;
    char sign_str[10];
    char dt_ini_parcial[32];
    char dt_fim_parcial[32];
    char dt_ini_total[32];
    char dt_fim_total[32];
    char dt_max_global[32];
    char dt_max_local[32];
    char dt_ini_penumbral[32];
    char dt_fim_penumbral[32];
    int casa_principal;          // 1 a 12 (Casa do Sol no Solar; Casa da Lua no Lunar)
    int casa_oposta;             // 1 a 12 (Usada nos Eclipses Lunares para a casa do Sol)
} LinhaTabelaEclipse;


typedef struct {
    // 1. Cronologia e Regra de Ptolomeu
    double duracao_fenomeno_horas; // Duração astronômica total (fim_parcial - inicio_parcial)
    int efeito_anos;               // Anos de duração do efeito (Solar: 1h = 1 ano)
    int efeito_meses;              // Meses de duração do efeito (Lunar: 1h = 1 mês; Solar: fração)
    int efeito_dias;               // Dias restantes da fração
    int inicio_efeito_mes_min;     // Janela de início estimada pelo ângulo (ex: 1 a 4 meses)
    int inicio_efeito_mes_max;

    // 2. Geometria Nodal e Latitude
    int nodo_norte_mais_proximo;   // 1 = Cabeça do Dragão (Norte), 0 = Cauda do Dragão (Sul)
    double distancia_nodo;         // Distância angular até o nodo mais próximo (0° a 18.5°)
    double latitude_lua;           // Latitude eclíptica da Lua no máximo (+ Norte / - Sul)
    int aplicacao_ao_nodo;         // 1 = Lua se aproximando do nodo, 0 = se afastando
} AnaliseTradicionalEclipse;






void calcular_analise_tradicional_eclipse(
    const DadosEclipse *ecl,
    int casa_eclipse,              // Casa no mapa (1..12) para estimar o início dos efeitos
    int usar_nodo_verdadeiro,      // 1 = SE_TRUE_NODE, 0 = SE_MEAN_NODE
    AnaliseTradicionalEclipse *out
);

// Função principal que monta o array ordenado
int gerar_lista_eclipses_tabela(
    double jd_mapa,
    double jd_san,
    const double geopos[3],
    double cusps[13],      // Cúspides das casas do mapa corrente (índices 1..12)
    int qtd_anteriores,          // Ex: 5 eclipses antes do mapa
    int qtd_futuros,             // Ex: 5 eclipses depois do mapa
    LinhaTabelaEclipse *lista_out,
    int max_itens,
    int corte, 
    char *tz_iana, 
    double lon
);
int obter_eclipse_mais_proximo(double tjd_ut, int backward, const double geopos[3], DadosEclipse *resultado);
int verificar_jd_e_eclipse(double jd_alvo, double tolerancia_dias, const double geopos[3], DadosEclipse *out);
void display_tabela_eclipses(LinhaTabelaEclipse *lista, int total_itens, AspectMatrix *matrix, PlotObject *plots);
void abrir_janela_detalhes_eclipse(LinhaTabelaEclipse *e, AspectMatrix *matrix, PlotObject *plots);
void exportar_eclipses_to_csv(LinhaTabelaEclipse *lista, int qtd_eclipses);
#endif
