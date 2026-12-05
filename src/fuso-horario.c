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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unicode/utypes.h>
#include <unicode/ucal.h>
#include <unicode/ustring.h>
#include <sqlite3.h>

#include <math.h>
#include "swephexp.h"

#include "zonedetect.h" 
#include "fuso-horario.h"
#include "db-utils.h"


/**
 * Obtém o deslocamento padrão do fuso horário (GMT Offset) em segundos para qualquer data.
 * Ignora variações de Horário de Verão (DST), mas mantém o histórico de mudanças de fuso.
 * 
 * @param tz_iana String do fuso horário (ex: "America/Sao_Paulo", "Asia/Kathmandu")
 * @return O número de segundos do fuso em relação ao GMT. Retorna -99999 em caso de erro.
 */
int obter_segundos_gmt_na_data(const char* tz_iana, int ano, int mes, int dia, int hora, int minuto) {
    UErrorCode status = U_ZERO_ERROR;
    
    int32_t tz_len = strlen(tz_iana);
    UChar tz_u[64]; 
    if (tz_len >= 64) return ERRO_OFFSET;
    
    u_charsToUChars(tz_iana, tz_u, tz_len);
    tz_u[tz_len] = 0;

    UCalendar *cal = ucal_open(tz_u, tz_len, "en_US", UCAL_GREGORIAN, &status);
    if (U_FAILURE(status)) {
        return ERRO_OFFSET; 
    }

    ucal_setDateTime(cal, ano, mes - 1, dia, hora, minuto, 0, &status);

    // UCAL_ZONE_OFFSET retorna o fuso horário base (Raw Offset) em milissegundos
    int32_t gmt_offset_ms = ucal_get(cal, UCAL_ZONE_OFFSET, &status);

    ucal_close(cal);

    if (U_FAILURE(status)) {
        return ERRO_OFFSET;
    }

    // Converte milissegundos diretamente para segundos
    return gmt_offset_ms / 1000;
}



/**
 * Obtém o deslocamento exato do Horário de Verão (DST) em segundos para qualquer data.
 * Gerencia automaticamente fusos fracionados (ex: 30 ou 45 min) e variações históricas.
 * 
 * @param tz_iana String do fuso horário (ex: "America/Sao_Paulo", "Asia/Kathmandu")
 * @return O número de segundos do DST na data (ex: 0, 30, 60, 120). Retorna -99999 em caso de erro.
 */
int obter_segundos_dst_na_data(const char* tz_iana, int ano, int mes, int dia, int hora, int minuto) {
    UErrorCode status = U_ZERO_ERROR;
    
    int32_t tz_len = strlen(tz_iana);
    UChar tz_u[64]; 
    if (tz_len >= 64) return ERRO_OFFSET;
    
    u_charsToUChars(tz_iana, tz_u, tz_len);
    tz_u[tz_len] = 0;

    UCalendar *cal = ucal_open(tz_u, tz_len, "en_US", UCAL_GREGORIAN, &status);
    if (U_FAILURE(status)) {
        return ERRO_OFFSET; 
    }

    ucal_setDateTime(cal, ano, mes - 1, dia, hora, minuto, 0, &status);

    // UCAL_DST_OFFSET retorna o valor exato do DST em milissegundos para este instante
    int32_t dst_offset_ms = ucal_get(cal, UCAL_DST_OFFSET, &status);

    ucal_close(cal);

    if (U_FAILURE(status)) {
        return ERRO_OFFSET;
    }

    // Converte milissegundos diretamente para segundos (garante compatibilidade com frações)
    return dst_offset_ms / (1000);
}


int get_gmt_offset(char *city, char *state, char *country) {
    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;
    
    // Open database
    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in get_gmt_offset\n");
        return 0;
    }
    
    // Get list of chart names
    const char *sql_select = "SELECT gmt_offset_secs FROM cities WHERE city = ? AND country = ? AND state = ?;";
    rc = sqlite3_prepare_v2(db, sql_select, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement (get_gmt_offset): %s\n", sqlite3_errmsg(db));
        close_database(db);
        return 0;
    }

    sqlite3_bind_text(stmt, 1, city, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, country, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, state, -1, SQLITE_STATIC);

    int gmt_offset_secs = 0;
   
    int found = 0;
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        gmt_offset_secs = sqlite3_column_int(stmt, 0);
        found = 1;
    }

    if (!found) {
        fprintf(stderr, "Warning: City '%s' not found in database.\n", city);
        return 0;
    }

    sqlite3_finalize(stmt);
    close_database(db);

    return gmt_offset_secs;
}





/**
 * Define qual flag da Swiss Ephemeris usar (SE_JUL_CAL ou SE_GREG_CAL).
 * Melhoria: permite passar uma data de corte específica do país (ex: 17520914 para UK/EUA),
 * usando 15821015 como fallback padrão.
 */
int determinar_calendario_swe(int ano, int mes, int dia, int modo_usuario, int corte_gregoriano_aaaammdd) {
    if (modo_usuario == CAL_JULIANO) return SE_JUL_CAL;
    if (modo_usuario == CAL_GREGORIANO) return SE_GREG_CAL;

    int corte = (corte_gregoriano_aaaammdd > 0) ? corte_gregoriano_aaaammdd : 15821015;
    int data_atual = (ano * 10000) + (mes * 100) + dia;

    return (data_atual < corte) ? SE_JUL_CAL : SE_GREG_CAL;
}




/**
 * Retorna os segundos totais de deslocamento (GMT + DST) e indica se usou LMT.
 * Consulta a libicu para saber a data REAL em que o fuso abandonou o LMT.
 */
int obter_offset_total_segundos(const char* tz_iana, double longitude, 
                                int ano, int mes, int dia, int hora, int minuto,
                                int gregflag, int* tipo_time) {
    
    // 1. Se o calendário for Juliano, sempre usa LMT pela longitude exata
    if (gregflag == SE_JUL_CAL) {
        *tipo_time = LMT_TIME;
        return (int)round(longitude * 240.0);
    }

    UErrorCode status = U_ZERO_ERROR;
    UChar tz_id[64];
    u_uastrcpy(tz_id, tz_iana);

    UCalendar *cal = ucal_open(tz_id, -1, "en_US", UCAL_GREGORIAN, &status);
    if (U_FAILURE(status)) {
        return ERRO_OFFSET;
    }

    // Configura a data/hora alvo no calendário (mês na ICU é 0-based: mes - 1)
    ucal_setDateTime(cal, ano, mes - 1, dia, hora, minuto, 0, &status);
    UDate data_alvo = ucal_getMillis(cal, &status);

    // 2. Verifica quando esta zona específica saiu do LMT
    // Buscamos a primeira transição histórica a partir de 01/01/1800
    UCalendar *cal_check = ucal_clone(cal, &status);
    ucal_setDateTime(cal_check, 1800, UCAL_JANUARY, 1, 0, 0, 0, &status);
    
    UDate primeira_transicao_tz;
    UBool tem_transicao = ucal_getTimeZoneTransitionDate(
        cal_check, UCAL_TZ_TRANSITION_NEXT, &primeira_transicao_tz, &status
    );
    ucal_close(cal_check);

    // Se a data alvo for anterior à primeira transição de fuso daquela região,
    // significa que a região ainda operava em LMT!
    if (U_SUCCESS(status) && tem_transicao && data_alvo < primeira_transicao_tz) {
        ucal_close(cal);
        *tipo_time = LMT_TIME;
        // Usa a longitude exata do local (mais preciso que o LMT da capital da zona)
        return (int)round(longitude * 240.0);
    }

    // 3. ERA MODERNA (TZ_TIME): Extrai GMT e DST em uma única leitura atômica
    *tipo_time = TZ_TIME;
    int32_t zone_offset_ms = ucal_get(cal, UCAL_ZONE_OFFSET, &status);
    int32_t dst_offset_ms  = ucal_get(cal, UCAL_DST_OFFSET, &status);

    ucal_close(cal);

    if (U_FAILURE(status)) {
        return ERRO_OFFSET;
    }

    return (zone_offset_ms + dst_offset_ms) / 1000;
}



typedef struct {
    const char *canonical_tz;
    int cutoff_yyyymmdd; // Primeiro dia no calendário Gregoriano
} TzGregorianRule;



static const TzGregorianRule GREGORIAN_EXCEPTIONS[] = {
    #include "gregorian_exceptions.inc"
};



// Comparador para bsearch
static int cmp_tz_rule(const void *key, const void *elem) {
    const char *tz_name = (const char *)key;
    const TzGregorianRule *rule = (const TzGregorianRule *)elem;
    return strcmp(tz_name, rule->canonical_tz);
}

/**
 * Obtém o corte gregoriano (AAAAMMDD) a partir de qualquer TZ_IANA (incluindo aliases).
 */
int obter_corte_gregoriano_por_tz(const char *tz_iana) {
    if (!tz_iana || !*tz_iana) return 15821015;

    UErrorCode status = U_ZERO_ERROR;
    UChar u_in[64], u_canonical[64];
    char canonical_utf8[64];

    // 1. Converte entrada para UTF-16 e pede o ID canônico à libicu
    u_uastrcpy(u_in, tz_iana);
    UBool is_system_id = FALSE;
    ucal_getCanonicalTimeZoneID(u_in, -1, u_canonical, 64, &is_system_id, &status);

    if (U_SUCCESS(status) && is_system_id) {
        u_strToUTF8(canonical_utf8, sizeof(canonical_utf8), NULL, u_canonical, -1, &status);
    } else {
        // Fallback se a string não for reconhecida pela ICU
        strncpy(canonical_utf8, tz_iana, sizeof(canonical_utf8) - 1);
        canonical_utf8[sizeof(canonical_utf8) - 1] = '\0';
    }

    // 2. Busca binária na tabela ordenada
    size_t count = sizeof(GREGORIAN_EXCEPTIONS) / sizeof(GREGORIAN_EXCEPTIONS[0]);
    const TzGregorianRule *found = (const TzGregorianRule *)bsearch(
        canonical_utf8,
        GREGORIAN_EXCEPTIONS,
        count,
        sizeof(TzGregorianRule),
        cmp_tz_rule
    );

    return found ? found->cutoff_yyyymmdd : 15821015;
}






// void get_iana_timezone(char *city, char *state, char *country, char **timezone) {
//     sqlite3 *db;
//     sqlite3_stmt *stmt;
//     int rc;
    
//     // Open database
//     db = open_database();
//     if (!db) {
//         fprintf(stderr, "Failed to open database in get_iana_timezone\n");
//         return;
//     }
    
//     // Get list of chart names
//     const char *sql_select = "SELECT timezone FROM cities WHERE city = ? AND country = ? AND state = ?;";
//     rc = sqlite3_prepare_v2(db, sql_select, -1, &stmt, NULL);
    
//     if (rc != SQLITE_OK) {
//         fprintf(stderr, "Failed to prepare statement (get_iana_timezone): %s\n", sqlite3_errmsg(db));
//         close_database(db);
//         return;
//     }

//     sqlite3_bind_text(stmt, 1, city, -1, SQLITE_STATIC);
//     sqlite3_bind_text(stmt, 2, country, -1, SQLITE_STATIC);
//     sqlite3_bind_text(stmt, 3, state, -1, SQLITE_STATIC);
   
//     int found = 0;
    
//     while (sqlite3_step(stmt) == SQLITE_ROW) {
//         *timezone = strdup((char *)sqlite3_column_text(stmt, 0));
//         found = 1;
//     }

//     if (!found) {
//         fprintf(stderr, "Warning: City '%s' not found in database.\n", city);
//         return;
//     }

//     sqlite3_finalize(stmt);
//     close_database(db);

// }
