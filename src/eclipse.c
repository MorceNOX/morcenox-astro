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

#include <string.h>
#include "helper.h"
#include "var.h"
#include "eclipse.h"
#include <math.h>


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
