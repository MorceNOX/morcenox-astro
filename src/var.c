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
#include <unistd.h>  // Para access() e F_OK

#include "zonedetect.h"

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


// void update_interface_language() {
//     setenv("LANGUAGE", LANGUAGE, 1);
//     setenv("LC_ALL", LANGUAGE, 1);

//     setlocale(LC_ALL, "");

//     bindtextdomain("astro", NULL); 
    
//     bindtextdomain("astro", LOCALEDIR); 
//     bind_textdomain_codeset("astro", "UTF-8");
    
//     textdomain("astro");
// }

// void update_interface_language() {
//     // 1. Atualiza as variáveis de ambiente para o sistema operacional
//     setenv("LANGUAGE", LANGUAGE, 1);
//     setenv("LC_ALL", LANGUAGE, 1);
//     setlocale(LC_ALL, "");

//     // 2. Limpa o cache do gettext desvinculando o domínio antigo antes de registrar o novo
//     bindtextdomain(LANGUAGE, NULL); 
    
//     // 3. Vincula o domínio (pt ou en) à pasta de traduções oficial
//     bindtextdomain(LANGUAGE, LOCALEDIR); 
//     bind_textdomain_codeset(LANGUAGE, "UTF-8");
    
//     // 4. Define o domínio ativo (faz o gettext buscar por pt.mo ou en.mo)
//     textdomain(LANGUAGE);
// }

void update_interface_language() {
    setenv("LANGUAGE", LANGUAGE, 1);
    setenv("LC_ALL", LANGUAGE, 1);
    setlocale(LC_ALL, "");

    bindtextdomain(LANGUAGE, NULL);

    // Se estiver rodando da pasta de desenvolvimento (onde ./locale existe), usa ela.
    // Caso contrário (instalado via .rpm/.deb/make install), usa o LOCALEDIR do sistema.
    const char *active_locale_dir = (access("./locale", F_OK) == 0) ? "./locale" : LOCALEDIR;

    bindtextdomain(LANGUAGE, active_locale_dir);
    bind_textdomain_codeset(LANGUAGE, "UTF-8");
    textdomain(LANGUAGE);
}
