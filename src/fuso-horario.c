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
 * Converte um corte AAAAMMDD (ex: 15821015) para o Julian Day exato às 00:00.
 */
double corte_aaaammdd_para_jd(int corte_aaaammdd) {
    if (corte_aaaammdd <= 0) corte_aaaammdd = 15821015;
    
    int ano = corte_aaaammdd / 10000;
    int mes = (corte_aaaammdd / 100) % 100;
    int dia = corte_aaaammdd % 100;
    
    // Como a data do corte já é o PRIMEIRO dia do calendário Gregoriano,
    // usamos SE_GREG_CAL às 0.0 horas (meia-noite).
    return swe_julday(ano, mes, dia, 0.0, SE_GREG_CAL);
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
    {"Africa/Cairo", 18750911},
    {"Africa/Johannesburg", 17520914},
    {"Africa/Lagos", 17520914},
    {"Africa/Nairobi", 17520914},
    {"America/Adak", 18671018},
    {"America/Anchorage", 18671018},
    {"America/Barbados", 17520914},
    {"America/Belize", 17520914},
    {"America/Boise", 17520914},
    {"America/Cambridge_Bay", 17520914},
    {"America/Chicago", 17520914},
    {"America/Danmarkshavn", 17000301},
    {"America/Dawson", 17520914},
    {"America/Dawson_Creek", 17520914},
    {"America/Denver", 17520914},
    {"America/Detroit", 17520914},
    {"America/Edmonton", 17520914},
    {"America/Fort_Nelson", 17520914},
    {"America/Glace_Bay", 17520914},
    {"America/Goose_Bay", 17520914},
    {"America/Grand_Turk", 17520914},
    {"America/Guyana", 17520914},
    {"America/Halifax", 17520914},
    {"America/Indiana/Indianapolis", 17520914},
    {"America/Indiana/Knox", 17520914},
    {"America/Indiana/Marengo", 17520914},
    {"America/Indiana/Petersburg", 17520914},
    {"America/Indiana/Tell_City", 17520914},
    {"America/Indiana/Vevay", 17520914},
    {"America/Indiana/Vincennes", 17520914},
    {"America/Indiana/Winamac", 17520914},
    {"America/Inuvik", 17520914},
    {"America/Iqaluit", 17520914},
    {"America/Jamaica", 17520914},
    {"America/Juneau", 18671018},
    {"America/Kentucky/Louisville", 17520914},
    {"America/Kentucky/Monticello", 17520914},
    {"America/Los_Angeles", 17520914},
    {"America/Menominee", 17520914},
    {"America/Metlakatla", 18671018},
    {"America/Moncton", 17520914},
    {"America/New_York", 17520914},
    {"America/Nome", 18671018},
    {"America/North_Dakota/Beulah", 17520914},
    {"America/North_Dakota/Center", 17520914},
    {"America/North_Dakota/New_Salem", 17520914},
    {"America/Nuuk", 17000301},
    {"America/Phoenix", 17520914},
    {"America/Rankin_Inlet", 17520914},
    {"America/Regina", 17520914},
    {"America/Resolute", 17520914},
    {"America/Scoresbysund", 17000301},
    {"America/Sitka", 18671018},
    {"America/St_Johns", 17520914},
    {"America/Swift_Current", 17520914},
    {"America/Thule", 17000301},
    {"America/Toronto", 17520914},
    {"America/Vancouver", 17520914},
    {"America/Whitehorse", 17520914},
    {"America/Winnipeg", 17520914},
    {"America/Yakutat", 18671018},
    {"Antarctica/Casey", 17520914},
    {"Antarctica/Davis", 17520914},
    {"Antarctica/Macquarie", 17520914},
    {"Antarctica/Mawson", 17520914},
    {"Antarctica/Palmer", 17520914},
    {"Antarctica/Rothera", 17520914},
    {"Antarctica/Vostok", 19180214},
    {"Asia/Almaty", 19180214},
    {"Asia/Anadyr", 19180214},
    {"Asia/Aqtau", 19180214},
    {"Asia/Aqtobe", 19180214},
    {"Asia/Ashgabat", 19180214},
    {"Asia/Atyrau", 19180214},
    {"Asia/Baku", 19180501},
    {"Asia/Bangkok", 18890401},
    {"Asia/Barnaul", 19180214},
    {"Asia/Bishkek", 19180214},
    {"Asia/Chita", 19180214},
    {"Asia/Colombo", 17520914},
    {"Asia/Dhaka", 17520914},
    {"Asia/Dushanbe", 19180214},
    {"Asia/Gaza", 17520914},
    {"Asia/Hebron", 17520914},
    {"Asia/Hong_Kong", 17520914},
    {"Asia/Hovd", 19120101},
    {"Asia/Irkutsk", 19180214},
    {"Asia/Jerusalem", 17520914},
    {"Asia/Kamchatka", 19180214},
    {"Asia/Karachi", 17520914},
    {"Asia/Khandyga", 19180214},
    {"Asia/Kolkata", 17520914},
    {"Asia/Krasnoyarsk", 19180214},
    {"Asia/Kuching", 17520914},
    {"Asia/Magadan", 19180214},
    {"Asia/Novokuznetsk", 19180214},
    {"Asia/Novosibirsk", 19180214},
    {"Asia/Omsk", 19180214},
    {"Asia/Oral", 19180214},
    {"Asia/Pyongyang", 18960101},
    {"Asia/Qostanay", 19180214},
    {"Asia/Qyzylorda", 19180214},
    {"Asia/Riyadh", 20161001},
    {"Asia/Sakhalin", 19180214},
    {"Asia/Samarkand", 19180214},
    {"Asia/Seoul", 18960101},
    {"Asia/Shanghai", 19120101},
    {"Asia/Singapore", 17520914},
    {"Asia/Srednekolymsk", 19180214},
    {"Asia/Taipei", 18960101},
    {"Asia/Tashkent", 19180214},
    {"Asia/Tbilisi", 19180501},
    {"Asia/Tokyo", 18730101},
    {"Asia/Tomsk", 19180214},
    {"Asia/Ulaanbaatar", 19120101},
    {"Asia/Urumqi", 19120101},
    {"Asia/Ust-Nera", 19180214},
    {"Asia/Vladivostok", 19180214},
    {"Asia/Yakutsk", 19180214},
    {"Asia/Yangon", 17520914},
    {"Asia/Yekaterinburg", 19180214},
    {"Asia/Yerevan", 19180501},
    {"Atlantic/Bermuda", 17520914},
    {"Atlantic/Faroe", 17000301},
    {"Atlantic/Stanley", 17520914},
    {"Australia/Adelaide", 17520914},
    {"Australia/Brisbane", 17520914},
    {"Australia/Broken_Hill", 17520914},
    {"Australia/Darwin", 17520914},
    {"Australia/Eucla", 17520914},
    {"Australia/Hobart", 17520914},
    {"Australia/Lindeman", 17520914},
    {"Australia/Lord_Howe", 17520914},
    {"Australia/Melbourne", 17520914},
    {"Australia/Perth", 17520914},
    {"Australia/Sydney", 17520914},
    {"Europe/Astrakhan", 19180214},
    {"Europe/Athens", 19230301},
    {"Europe/Belgrade", 19190128},
    {"Europe/Berlin", 17000301},
    {"Europe/Bucharest", 19190414},
    {"Europe/Chisinau", 19180214},
    {"Europe/Dublin", 17520914},
    {"Europe/Gibraltar", 17520914},
    {"Europe/Helsinki", 17530301},
    {"Europe/Istanbul", 19270101},
    {"Europe/Kaliningrad", 19180214},
    {"Europe/Kirov", 19180214},
    {"Europe/Kyiv", 19180214},
    {"Europe/London", 17520914},
    {"Europe/Minsk", 19180214},
    {"Europe/Moscow", 19180214},
    {"Europe/Riga", 19180214},
    {"Europe/Samara", 19180214},
    {"Europe/Saratov", 19180214},
    {"Europe/Simferopol", 19180214},
    {"Europe/Sofia", 19160414},
    {"Europe/Tallinn", 19180214},
    {"Europe/Tirane", 19121201},
    {"Europe/Ulyanovsk", 19180214},
    {"Europe/Vilnius", 19151128},
    {"Europe/Volgograd", 19180214},
    {"Europe/Zurich", 17010112},
    {"Indian/Mauritius", 17520914},
    {"Pacific/Apia", 17520914},
    {"Pacific/Auckland", 17520914},
    {"Pacific/Bougainville", 17520914},
    {"Pacific/Chatham", 17520914},
    {"Pacific/Efate", 17520914},
    {"Pacific/Fiji", 17520914},
    {"Pacific/Guadalcanal", 17520914},
    {"Pacific/Honolulu", 17520914},
    {"Pacific/Kanton", 17520914},
    {"Pacific/Kiritimati", 17520914},
    {"Pacific/Nauru", 17520914},
    {"Pacific/Niue", 17520914},
    {"Pacific/Pitcairn", 17520914},
    {"Pacific/Port_Moresby", 17520914},
    {"Pacific/Rarotonga", 17520914},
    {"Pacific/Tarawa", 17520914},
    {"Pacific/Tongatapu", 17520914}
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
