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

#include <stddef.h>
#include <sqlite3.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <libintl.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#define access _access
#ifndef F_OK
#define F_OK 0
#endif
#else
#include <unistd.h> // Para access() e F_OK
#include <limits.h>
#endif

#include "zonedetect.h"
#include "fuso-horario.h"

#include "var.h"



MetodoDirecaoGlobal METODO_CALCULO_ATIVO = METODO_PLACIDUS_SEMI_ARCO;
DirZodLatitude ZOD_PD_WITH_LAT = PROM_SIG;

char LANGUAGE[8] = "en"; 

char DEFAULT_CITY[100] = "Guarulhos";
char DEFAULT_COUNTRY[100] = "Brazil";
char DEFAULT_STATE[100] = "São Paulo";
char DEFAULT_COUNTY[100] = "";
char DEFAULT_TZ_IANA[100] = "America/Sao_Paulo";
double DEFAULT_TZ_OFFSET = -3.0;
char CITY[100] = "Guarulhos";
char COUNTRY[100] = "Brazil";
char STATE[100] = "São Paulo";
char COUNTY[100] = "";
char TZ_IANA[100] = "America/Sao_Paulo";
int CITY_ID = 12070;

double LAT = -23.4628;
double LON = -46.5333;
double ELEV = 774.0;

bool USAR_COORDENADAS = false;
bool QUICK_CHART = false;
int CALENDAR_MODE = CAL_AUTO;

char CHART_NAME[100] = "NewChart";
char MESSAGE[100] = "";
double TZ_OFFSET = -3.0;
double DST_OFFSET = 0.0;

int YY = 2026, MM = 6, DD = 6, HH = 12, MIN = 0, SEC = 0, DST = -1;

int DARK_MODE = 0;
char HOUSE_SYSTEM = 'P';
bool REINDEX_DB = 0;

char CONFIG_PATH[256];
const char *DB_PATH = NULL;
const char *ZD_DATABASE_TIMEZONE_PATH = NULL;
const char *ZD_DATABASE_COUNTRY_PATH = NULL;

sqlite3 *global_db = NULL;

bool MAPA_DIURNO_GEOMETRICO = true;
bool MAPA_DIURNO_CIVIL = true;
int GENDER = 3;

bool show_modern_planets;
bool consider_modern_planets_rulling;

int terms_system = 0;

int TIME_KEY = TIME_KEY_NAIBOD;
int ANT_PROM = false;
int STAR_PROM = false;

int FLAGS = 0;

const char *planet_symbols[7] = {"☉", "☾", "☿", "♀", "♂", "♃", "♄"};

const char *planet_regent_symbols[7] = {"☉", "♀", "☿", "☾", "♄", "♃", "♂"};
const char *planet_regent_names[7] = {"Sun", "Venus", "Mercury", "Moon", "Saturn", "Jupiter", "Mars"};

const int MAX_HELP_LINE_WIDTH = 68;
const int MAX_LINE_WIDTH = 80;

const double ASP_MAJOR_EXACT = 1.0;
const double CUSP_ORB = 5.0;

const double ORB_PARAN_EXACT = 6.0;
const double MAX_ORB_PARAN = 15.0;

const double TEMPERAMENT_RANK_PROPORTION = 0.6666;

int prom_id = 0;

int NUM_OBJECTS = 19;

int THEME = 1;

// ColorTheme THEMES[3] = {
//     {224, 225},
//     {218, 182},
//     {219, 183},    
//     {194, 195}.
//     {251, 249}
// };

int COLOR_BACK_1 = 224; //THEMES.color_1;
int COLOR_BACK_2 = 225; //THEMES.color_2;


// void update_interface_language() {
//     // 1. Configura a variável LANGUAGE com fallback para o sistema
//     // Se LANGUAGE no seu .env for "pt", passamos "pt_BR:pt" para o libintl achar
//     // tanto o seu "./locale/pt" quanto o "/usr/share/locale/pt_BR/LC_MESSAGES/iso_3166-1.mo"
//     if (strcmp(LANGUAGE, "pt") == 0) {
//         setenv("LANGUAGE", "pt_BR:pt", 1);
//         setenv("LC_ALL", "pt_BR.UTF-8", 1);
//     } else if (strcmp(LANGUAGE, "es") == 0) {
//         setenv("LANGUAGE", "es_ES:es", 1);
//         setenv("LC_ALL", "es_ES.UTF-8", 1);
//     } else {
//         setenv("LANGUAGE", LANGUAGE, 1);
//         setenv("LC_ALL", LANGUAGE, 1);
//     }

//     setlocale(LC_ALL, "");

//     // Se estiver rodando da pasta de desenvolvimento (onde ./locale existe), usa ela.
//     // Caso contrário (instalado via .rpm/.deb/make install), usa o LOCALEDIR do sistema.
//     const char *active_locale_dir = (access("./locale", F_OK) == 0) ? "./locale" : LOCALEDIR;

//     bindtextdomain(LANGUAGE, active_locale_dir);
//     bind_textdomain_codeset(LANGUAGE, "UTF-8");
//     textdomain(LANGUAGE);

//     // 3. Configura o domínio ISO-3166-1 apontando sempre para o diretório do sistema
//     //bindtextdomain("iso_3166-1", "/usr/share/locale");
//     //bind_textdomain_codeset("iso_3166-1", "UTF-8");
// }


static void set_env_compat(const char *key, const char *val) {
#ifdef _WIN32
    _putenv_s(key, val);
#else
    setenv(key, val, 1);
#endif
}
    
void update_interface_language() {
    if (strcmp(LANGUAGE, "pt") == 0) {
        set_env_compat("LANGUAGE", "pt_BR:pt");
        set_env_compat("LC_ALL", "pt_BR.UTF-8");
    } else if (strcmp(LANGUAGE, "es") == 0) {
        set_env_compat("LANGUAGE", "es_ES:es");
        set_env_compat("LC_ALL", "es_ES.UTF-8");
    } else {
        set_env_compat("LANGUAGE", LANGUAGE);
        set_env_compat("LC_ALL", LANGUAGE);
    }

#ifdef _WIN32
    setlocale(LC_ALL, ".UTF-8");
#else
    setlocale(LC_ALL, "");
#endif

    // Resolve o diretório de traduções:
    // 1. ./locale (desenvolvimento / pacote portátil na pasta atual)
    // 2. <pasta_do_exe>/locale (Windows instalado / executado de outra pasta)
    // 3. LOCALEDIR (/usr/share/locale no Linux/macOS)
#ifdef _WIN32
    static char resolved_locale_dir[512];
#endif

    const char *active_locale_dir = LOCALEDIR;

    if (access("./locale", F_OK) == 0) {
        active_locale_dir = "./locale";
    }
#ifdef _WIN32
    else {
        char exe_dir[MAX_PATH];
        DWORD len = GetModuleFileNameA(NULL, exe_dir, sizeof(exe_dir));
        if (len > 0 && len < sizeof(exe_dir)) {
            char *sep = strrchr(exe_dir, '\\');
            if (!sep) sep = strrchr(exe_dir, '/');
            if (sep) {
                *sep = '\0';
                snprintf(resolved_locale_dir, sizeof(resolved_locale_dir), "%s/locale", exe_dir);
                if (access(resolved_locale_dir, F_OK) == 0) {
                    active_locale_dir = resolved_locale_dir;
                }
            }
        }
    }
#endif

    bindtextdomain(LANGUAGE, active_locale_dir);
    bind_textdomain_codeset(LANGUAGE, "UTF-8");
    textdomain(LANGUAGE);
}




// Apenas os países onde a ISO 3166-1 só possui nome oficial longo (ou não existe, como Kosovo)
static const ShortCountryMap SHORT_COUNTRIES[] = {
    { "Brunei",                                  N_("Brunei") },
    { "Congo, Democratic Republic of the",       N_("Congo DR") },
    { "Iran",                                    N_("Iran") },
    { "Kosovo",                                  N_("Kosovo") },
    { "Laos",                                    N_("Laos") },
    { "Micronesia",                              N_("Micronesia") },
    { "Palestine",                               N_("Palestine") },
    { "Russia",                                  N_("Russia") },
    { "Syria",                                   N_("Syria") },
    { NULL, NULL }
};

// const char *translate_country(const char *country_en) {
//     if (!country_en || country_en[0] == '\0') return "";

//     // 1. Verifica se é um dos poucos países mapeados para forma curta no próprio app
//     for (int i = 0; SHORT_COUNTRIES[i].db_name != NULL; i++) {
//         if (strcmp(country_en, SHORT_COUNTRIES[i].db_name) == 0) {
//             return _(SHORT_COUNTRIES[i].short_en);
//         }
//     }

//     // 2. Busca no catálogo oficial do sistema (inclui name e common_name da ISO 3166-1)
//     const char *translated = dgettext("iso_3166-1", country_en);

//     // 3. Fallback de segurança para o domínio do aplicativo
//     if (translated == country_en || strcmp(translated, country_en) == 0) {
//         return _(country_en);
//     }

//     return translated;
// }

const char *translate_country(const char *country_en) {
    if (!country_en || country_en[0] == '\0') return "";

    for (int i = 0; SHORT_COUNTRIES[i].db_name != NULL; i++) {
        if (strcmp(country_en, SHORT_COUNTRIES[i].db_name) == 0) {
            return _(SHORT_COUNTRIES[i].short_en);
        }
    }

    return _(country_en);
}