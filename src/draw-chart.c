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
#define NCURSES_WIDECHAR 1
#include "swephexp.h"
#include "sweph.h"

#include <ncursesw/curses.h>
#include <math.h>
#include <locale.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <stdbool.h>
#include <sqlite3.h>
#include <ctype.h>
#include "number_helper.h"
#include "db-utils.h"
#include "helper.h"
#include "aspects.h"
#include "planet_table.h"
#include "selections.h"
#include <time.h>
#include "var.h"
#include "arabic_parts.h"
#include "draw-chart.h"
#include "temperament.h"
#include "firdaria.h"
#include "directions.h"
#include "almuten.h"
#include "hyleg.h"
#include "profections.h"
#include "aspects.h"
#include "mind.h"
#include "solar_return.h"
#include "motivation.h"
#include "fixed_stars.h"
#include "fuso-horario.h"
#include "lunar.h"
#include "eclipse.h"


#ifndef SE_KEEP_GREG_CAL
#define SE_KEEP_GREG_CAL 2  /* 0 = Juliano, 1 = Gregoriano, 2 = Misto automático */
#endif

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Funções matemáticas utilitárias para conversão
//static double para_radianos(double graus) { return graus * M_PI / 180.0; }
//static double para_graus(double radianos) { return radianos * 180.0 / M_PI; }


#define X_GAP 4

#define PH_SOL 0
#define PH_VENUS 1
#define PH_MERCURY 2
#define PH_LUNA 3
#define PH_SATURN 4
#define PH_JUPITER 5
#define PH_MARS 6

char *conjunction_str = "☌";
char *sextile_str = "⚹";
char *square_str = "□";
char *trine_str = "△";
char *opposition_str = "☍";

int hour_regents[7][24] = {
    {0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2},
    {3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5},
    {6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1},
    {2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4},
    {5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0},
    {1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3},
    {4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6,0,1,2,3,4,5,6}
};

int decans_to_print[36] = {
    6, 5, 4, 3, 2, 1,
    0, 6, 5, 4, 3, 2,
    1, 0, 6, 5, 4, 3,
    2, 1, 0, 6, 5, 4,
    3, 2, 1, 0, 6, 5,
    4, 3, 2, 1, 0, 6
};

#define SOL     0
#define VENUS   1
#define MERCURIO 2
#define LUA     3
#define SATURNO 4
#define JUPITER 5
#define MARTE   6

#define A_NENHUM   0
#define A_PLANETA  1



Termo tabela_termos_egipcios[12][5] = {
    
    {{6, JUPITER}, {12, VENUS}, {20, MERCURIO}, {25, MARTE}, {30, SATURNO}}, // Áries (0)   
    {{8, VENUS}, {14, MERCURIO}, {22, JUPITER}, {27, SATURNO}, {30, MARTE}}, // Touro (1)   
    {{7, MERCURIO}, {14, JUPITER}, {21, VENUS}, {28, SATURNO}, {30, MARTE}}, // Gêmeos (2)   
    {{7, MARTE}, {13, VENUS}, {19, MERCURIO}, {26, JUPITER}, {30, SATURNO}}, // Câncer (3)   
    {{6, JUPITER}, {13, VENUS}, {19, SATURNO}, {25, MERCURIO}, {30, MARTE}}, // Leão (4)   
    {{7, MERCURIO}, {17, VENUS}, {21, JUPITER}, {28, MARTE}, {30, SATURNO}}, // Virgem (5)   
    {{6, SATURNO}, {14, MERCURIO}, {21, JUPITER}, {28, VENUS}, {30, MARTE}}, // Libra (6)   
    {{7, MARTE}, {11, VENUS}, {19, MERCURIO}, {24, JUPITER}, {30, SATURNO}}, // Escorpião (7)   
    {{12, JUPITER}, {17, VENUS}, {21, MERCURIO}, {26, SATURNO}, {30, MARTE}}, // Sagitário (8)   
    {{7, MERCURIO}, {14, JUPITER}, {22, VENUS}, {26, SATURNO}, {30, MARTE}}, // Capricórnio (9)   
    {{7, MERCURIO}, {13, VENUS}, {20, JUPITER}, {25, MARTE}, {30, SATURNO}}, // Aquário (10)   
    {{12, VENUS}, {16, JUPITER}, {19, MERCURIO}, {28, MARTE}, {30, SATURNO}} // Peixes (11)
};


Termo tabela_termos_ptolomeu[12][5] = {
    {{6, JUPITER}, {14, VENUS}, {21, MERCURIO}, {26, MARTE}, {30, SATURNO}}, // Áries (0)
    {{8, VENUS}, {14, MERCURIO}, {22, JUPITER}, {27, SATURNO}, {30, MARTE}}, // Touro (1)
    {{7, MERCURIO}, {13, JUPITER}, {20, VENUS}, {26, MARTE}, {30, SATURNO}}, // Gêmeos (2)
    {{6, MARTE}, {13, JUPITER}, {20, MERCURIO}, {27, VENUS}, {30, SATURNO}}, // Câncer (3)
    {{6, JUPITER}, {11, VENUS}, {18, SATURNO}, {24, MERCURIO}, {30, MARTE}}, // Leão (4)
    {{7, MERCURIO}, {13, VENUS}, {18, JUPITER}, {24, MARTE}, {30, SATURNO}}, // Virgem (5)
    {{6, SATURNO}, {11, VENUS}, {19, JUPITER}, {24, MERCURIO}, {30, MARTE}}, // Libra (6)
    {{6, MARTE}, {13, JUPITER}, {21, VENUS}, {27, MERCURIO}, {30, SATURNO}}, // Escorpião (7)
    {{8, JUPITER}, {14, VENUS}, {19, MERCURIO}, {25, SATURNO}, {30, MARTE}}, // Sagitário (8)
    {{6, MERCURIO}, {12, JUPITER}, {19, VENUS}, {26, SATURNO}, {30, MARTE}}, // Capricórnio (9)
    {{6, SATURNO}, {12, MERCURIO}, {20, VENUS}, {25, JUPITER}, {30, MARTE}}, // Aquário (10)
    {{6, VENUS}, {12, JUPITER}, {19, MERCURIO}, {26, MARTE}, {30, SATURNO}}  // Peixes (11)
};


const char *sagittarius[] = {
    "   ",
    "▗▚ ",
    "▘▌▘",
    "▄▙▖",
    " ▌ "
};

const char *taurus[] = {
    "     ",
    "▝▖  ▞",
    " ▞▀▀▖",
    "▐   ▐",
    " ▚▄▄▘"
};


const char *aries[] = {
    "      ",
    "▞▀▖▞▀▖",
    "  ▐   ",
    "  ▐   ",
    "      "
};

const char *gemini[] = {
    "     ",
    "▄▄▄▄▖",
    " ▌ ▌ ",
    " ▌ ▌ ",
    "▄▙▄▙▖"
};

const char *leo[] = {
    "     ",
    " ▞▀▀▖",
    "▞▚  ▞",
    "▚▞ ▐ ",
    "    ▚"
};


const char *pisces[] = {
    "     ",
    "▝▖  ▞",
    "▗▟▄▟▄",
    " ▞ ▝▖",
    "▝   ▝"
};


const char *aquarius[] = {
    "     ",
    "▞▚▞▚▞",
    "     ",
    "▞▚▞▚▞",
    "     "
};

const char *cancer[] = {
    "     ",
    "▞▜▀▀ ",
    "▚▞ ▞▚",
    " ▄▄▙▞",
    "     "
};

const char *libra[] = {
    "    ",
    " ▞▚ ",
    "▀▀▀▀",
    "▀▀▀▀",
    "     "
};

const char *scorpio[] = {
    "    ",
    "▛▚▀▖",
    "▌▐ ▌",
    "▘▝ ▚",
    "    "
};

const char *virgo[] = {
    "     ",
    "▛▚▀▞▚",
    "▌▐ ▌▞",
    "▘▝ ▜ ",
    "     "
};

const char *capricorn__[] = {
    "     ",
    "▚▗▜▞▚",
    " ▘ ▚▞",
    "   ▞ ",
    "     "
};

const char *capricorn[] = {
    "      ",
    "▚▗▜▞▚ ",
    " ▌ ▚▞ ",
    "   ▞  ",
    "      ",
};


const char *sol_ascii[] = {
    "      ",
    " ▞▀▀▖ ",
    "▐ ▗ ▐ ",
    "▝▖  ▞ ",
    " ▝▀▀  ",
    "      "
};

const char *lua_ascii[] = {
    "  ▗ ",
    " ▞▌ ",
    "▐▐  ",
    " ▚▌ ",
    "  ▝ ",
    "    "
};

const char *mercury_ascii[] = {
    "▖ ▖ ",
    "▞▀▖ ",
    "▌ ▌ ",
    "▝▛  ",
    "▄▙▖ ",
    " ▌  "
};
   
const char *venus_ascii[] = {
    "    ",
    "▞▀▖ ",
    "▌ ▌ ",
    "▝▛  ",
    "▄▙▖ ",
    " ▌  "
};

const char *jupiter_ascii[] = {
    "      ",
    "▞▀▖   ",
    " ▗▘   ",
    "▗▘ ▌  ",
    "▀▀▀▛▀ ",
    "   ▘  "
};

const char *saturno_ascii[] = {
    "     ",
    " ▌   ",
    "▀▛▘  ",
    " ▀▀▖ ",
    "  ▗▘ ",
    "  ▘  "
};

const char *marte_ascii[] = {
    "▗▚  ",
    "▘▌▘ ",
    "▞▀▖ ",
    "▌ ▌ ",
    "▝▀  ",
    "    "
};

const char *pluto_ascii[] = {
    " ▗▄   ",
    "▖▚▄▘▖ ",
    "▝▄▄▞  ",
    " ▄▙▖  ",
    "  ▌   ",
    "      "
};

const char *Pluto_ascii[] = {
    "    ",
    "▛▀▖ ",
    "▙▄▘ ",
    "▌   ",
    "▀▀▘ ",
    "    "
};

const char *netuno_ascii[] = {
    "      ",
    "▌ ▌ ▌ ",
    "▝▄▙▞  ",
    " ▄▙▖  ",
    "  ▌   ",
    "      "
};
    
const char *urano_ascii[] = {
    "▖ ▗  ▖ ",
    "▐▄▟▄▟  ",
    "▞▗▟▄▝▖ ",
    " ▌  ▌  ",
    " ▝▀▀   ",
    "       "
};

const char *cauda_draconis_ascii[] = {
    "      ",    
    "▞▚ ▞▚ ",
    " ▞ ▝▖ ",
    "▐   ▐ ",
    " ▚▄▄▘ ",
    "      "
};

const char *caput_draconis_ascii[] = {
    "      ",
    " ▞▀▀▖ ",
    "▝▖  ▞ ",
    " ▐ ▞  ",
    "▚▞ ▚▞ ",
    "      "
};


const char *fortuna_ascii[] = {
    "       ",
    " ▟▀▀▀▄ ",
    "▐ ▀▄▀ ▌",
    "▝▄▀ ▀▄▘",
    " ▝▀▀▀  ",
    "       "
};


const char * const * planet_ascii[] = { 
    sol_ascii, 
    lua_ascii, 
    mercury_ascii, 
    venus_ascii, 
    marte_ascii, 
    jupiter_ascii, 
    saturno_ascii, 
    urano_ascii, 
    netuno_ascii, 
    pluto_ascii, 
    caput_draconis_ascii, 
    cauda_draconis_ascii,
    fortuna_ascii
};


bool bButtonPressed = false;

const char **get_planet_ascii(int planet_id) {
    return (const char **)planet_ascii[planet_id - 1];
}


const char **get_planet_ascii_by_name(char *planet_name) {
    
    if (strcmp(planet_name, _("Sun")) == 0 || strcmp(planet_name, _("Sol")) == 0) {
        return (const char **)planet_ascii[0];
    }
    else if (strcmp(planet_name, _("Luna")) == 0 || strcmp(planet_name, _("Moon")) == 0) {
        return (const char **)planet_ascii[1];
    }
    else if (strcmp(planet_name, _("Mercury")) == 0) {
        return (const char **)planet_ascii[2];
    }
    else if (strcmp(planet_name, _("Venus")) == 0) {
        return (const char **)planet_ascii[3];
    }
    else if (strcmp(planet_name, _("Mars")) == 0) {
        return (const char **)planet_ascii[4];
    }
    else if (strcmp(planet_name, _("Jupiter")) == 0) {
        return (const char **)planet_ascii[5];
    }
    else if (strcmp(planet_name, _("Saturn")) == 0) {
        return (const char **)planet_ascii[6];
    }
    else if (strcmp(planet_name, _("Uranus")) == 0) {
        return (const char **)planet_ascii[7];
    }
    else if (strcmp(planet_name, _("Neptune")) == 0) {
        return (const char **)planet_ascii[8];
    }
    else if (strcmp(planet_name, _("Pluto")) == 0) {
        return (const char **)planet_ascii[9];
    }
    else if (strcmp(planet_name, _("North Node")) == 0 || strcmp(planet_name, _("Caput Draconis")) == 0) {
        return (const char **)planet_ascii[10];
    }
    else if (strcmp(planet_name, _("South Node")) == 0 || strcmp(planet_name, _("Cauda Draconis")) == 0) {
        return (const char **)planet_ascii[11];
    }
    else if (strcmp(planet_name, _("Part of Fortune")) == 0) {
        return (const char **)planet_ascii[12];
    }

    return NULL;   
}


const char **get_planet_ascii_by_gliph(char *planet) {
    
    if (strcmp(planet, "☉") == 0) {
        return (const char **)planet_ascii[0];
    }
    else if (strcmp(planet, "☾") == 0) {
        return (const char **)planet_ascii[1];
    }
    else if (strcmp(planet, "☿") == 0) {
        return (const char **)planet_ascii[2];
    }
    else if (strcmp(planet, "♀") == 0) {
        return (const char **)planet_ascii[3];
    }
    else if (strcmp(planet, "♂") == 0) {
        return (const char **)planet_ascii[4];
    }
    else if (strcmp(planet, "♃") == 0) {
        return (const char **)planet_ascii[5];
    }
    else if (strcmp(planet, "♄") == 0) {
        return (const char **)planet_ascii[6];
    }
    else if (strcmp(planet, "♅") == 0) {
        return (const char **)planet_ascii[7];
    }
    else if (strcmp(planet, "♆") == 0) {
        return (const char **)planet_ascii[8];
    }
    else if (strcmp(planet, "⯓") == 0) {
        return (const char **)planet_ascii[9];
    }
    else if (strcmp(planet, "☊") == 0) {
        return (const char **)planet_ascii[10];
    }
    else if (strcmp(planet, "☋") == 0) {
        return (const char **)planet_ascii[11];
    }
    else if (strcmp(planet, "🝴") == 0) {
        return (const char **)planet_ascii[12];
    }

    return NULL;
    
}



void get_terms_longitude_to_print(Termo tabela_termos[12][5], Termo termos_lon[12][5]) {

    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 5; j++) {
            termos_lon[i][j].regente = tabela_termos[i][j].regente;
            if (j == 0) {
                termos_lon[i][j].grau_limite = i * 30 + 1;
            }
            else {
                termos_lon[i][j].grau_limite = (i * 30) + (tabela_termos[i][j - 1].grau_limite);
            }
        }
    }
}




long long obter_tempo_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}


long long obter_tempo_ns() {
    struct timespec ts;
    // CLOCK_MONOTONIC garante que o tempo sempre avança e é imune a ajustes de relógio do sistema
    clock_gettime(CLOCK_MONOTONIC, &ts); 
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}



int obter_idade_padrao_mapa() {
    // 1. Captura o tempo atual do sistema
    time_t tempo_bruto = time(NULL);
    struct tm *tempo_local = localtime(&tempo_bruto);
    
    // 2. Extrai o ano atual (Nota: O SQLite/C armazena os anos desde 1900, 
    // então tempo_local->tm_year retorna (Ano Atual - 1900). Somamos 1900 para ter o ano cheio)
    int ano_atual = tempo_local->tm_year + 1900;
    
    // 3. Calcula a idade base subtraindo do ano do mapa (YY)
    int idade_calculada = ano_atual - YY;
    
    // Validação de segurança simples (caso o mês/dia atual ainda não tenha chegado ao aniversário)
    // Se o mês atual for menor que o mês do mapa, ou se for o mesmo mês mas o dia atual for menor:
    int mes_atual = tempo_local->tm_mon + 1; // tm_mon vai de 0 a 11
    int dia_atual = tempo_local->tm_mday;
    
    if (mes_atual < MM || (mes_atual == MM && dia_atual < DD)) {
        idade_calculada--; // Ainda não fez aniversário no ano corrente
    }
    
    // Proteção contra mapas futuros ou idades negativas
    if (idade_calculada < 0) {
        idade_calculada = 0;
    }
    
    return idade_calculada;
}



double obter_idade_padrao_mapa_double() {
    /* 1. Captura o tempo atual do sistema */
    time_t tempo_bruto = time(NULL);
    struct tm *tempo_local = localtime(&tempo_bruto);
    
    int ano_atual = tempo_local->tm_year + 1900;
    int mes_atual = tempo_local->tm_mon + 1; /* tm_mon vai de 0 a 11 */
    int dia_atual = tempo_local->tm_mday;
    
    /* 2. Calcula a idade base inteira */
    int idade_inteira = ano_atual - YY;
    
    /* 3. Validação clássica para saber se o aniversário deste ano já passou */
    if (mes_atual < MM || (mes_atual == MM && dia_atual < DD)) {
        idade_inteira--; 
    }
    
    /* Proteção contra mapas futuros */
    if (idade_inteira < 0) {
        return 0.0;
    }

    /* 4. CÁLCULO CIENTÍFICO DA FRAÇÃO DECIMAL DO ANO
          Descobrimos quantos meses e dias se passaram desde o último aniversário. */
    double meses_decorridos = (double)(mes_atual - MM);
    double dias_decorridos  = (double)(dia_atual - DD);

    /* Se o dia atual for menor que o dia de nascimento, ajustamos a fração dos meses */
    if (dias_decorridos < 0) {
        meses_decorridos -= 1.0;
        /* Adiciona os dias proporcionais baseados em um mês padrão de 30 dias */
        dias_decorridos += 30.0; 
    }

    /* Se os meses decorridos ficarem negativos, significa que o aniversário foi no ano passado */
    if (meses_decorridos < 0) {
        meses_decorridos += 12.0;
    }

    /* Converte o saldo de meses e dias em uma fração decimal pura de 1 ano completo */
    double fracao_do_ano = (meses_decorridos / 12.0) + (dias_decorridos / 365.25);

    /* 5. RETORNO CONSOLIDADO
          Idade Inteira + Fração exata vivida após o aniversário */
    return (double)idade_inteira + fracao_do_ano;
}



const char* obter_glifo_planeta_por_id(int id_planeta) {
    switch (id_planeta) {
        case 1:  return "☉";  // Sun (Sol)
        case 2:  return "☾";  // Luna (Lua)
        case 3:  return "☿";  // Mercury (Mercúrio)
        case 4:  return "♀";  // Venus (Vênus)
        case 5:  return "♂";  // Mars (Marte)
        case 6:  return "♃";  // Jupiter (Júpiter)
        case 7:  return "♄";  // Saturn (Saturno)
        case 8:  return "♅";  // Uranus (Urano)
        case 9:  return "♆";  // Neptune (Netuno)
        case 10: return "⯓";  // Pluto (Plutão)
        case 11: return "☊";  // North Node (Nodo Norte)
        case 12: return "☋";  // South Node (Nodo Sul)
        default: return "?";
    }
}


int obter_id_planeta_por_nome(const char *nome_planeta) {
    if (strcmp(nome_planeta, _("Sol")) == 0) return 1;
    else if (strcmp(nome_planeta, _("Luna")) == 0) return 2;
    else if (strcmp(nome_planeta, _("Mercury")) == 0) return 3;
    else if (strcmp(nome_planeta, _("Venus")) == 0) return 4;
    else if (strcmp(nome_planeta, _("Mars")) == 0) return 5;
    else if (strcmp(nome_planeta, _("Jupiter")) == 0) return 6;
    else if (strcmp(nome_planeta, _("Saturn")) == 0) return 7;
    else if (strcmp(nome_planeta, _("Uranus")) == 0) return 8;
    else if (strcmp(nome_planeta, _("Neptune")) == 0) return 9;
    else if (strcmp(nome_planeta, _("Pluto")) == 0) return 10;
    else if (strcmp(nome_planeta, _("North Node")) == 0) return 11;
    else if (strcmp(nome_planeta, _("South Node")) == 0) return 12;
    else return -1;
}

const char* obter_nome_planeta_por_id(int id_planeta) {
    switch (id_planeta) {
        case 1:  return _("Sol");
        case 2:  return _("Luna");
        case 3:  return _("Mercury");
        case 4:  return _("Venus");
        case 5:  return _("Mars");
        case 6:  return _("Jupiter");
        case 7:  return _("Saturn");
        case 8:  return _("Uranus");
        case 9:  return _("Neptune");
        case 10: return _("Pluto");
        case 11: return _("North Node");
        case 12: return _("South Node");
        default: return _("?");
    }
}

int converter_codigo_planeta(int codigo_antigo) {
    switch (codigo_antigo) {
        case SOL:       return 1;  // Sol
        case LUA:       return 2;  // Luna
        case MERCURIO:  return 3;  // Mercury
        case VENUS:     return 4;  // Venus
        case MARTE:     return 5;  // Mars
        case JUPITER:   return 6;  // Jupiter
        case SATURNO:   return 7;  // Saturn
        default:        return -1; // Código inválido ou não mapeado
    }
}


const char* get_house_roman(double longitude, double *cusps) {
    static const char* roman_houses[] = {
        "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"
    };

    // Uma tolerância infinitesimal para engolir imprecisões do double (1e-9 graus)
    const double EPSILON = 1e-9; 

    for (int i = 1; i <= 12; i++) {
        double current_cusp = cusps[i];
        double next_cusp = (i == 12) ? cusps[1] : cusps[i + 1];

        if (current_cusp < next_cusp) {
            // Caso Normal: adicionamos o EPSILON para garantir que limites exatos entrem na casa correta
            if (longitude >= (current_cusp - EPSILON) && longitude < (next_cusp - EPSILON)) {
                return roman_houses[i - 1];
            }
        } else {
            // Caso de cruzamento de 360°/0° Áries
            if (longitude >= (current_cusp - EPSILON) || longitude < (next_cusp - EPSILON)) {
                return roman_houses[i - 1];
            }
        }
    }

    // Se houver uma imprecisão bizarra na borda superior da Casa XII, 
    // o fallback mais seguro astrologicamente é a Casa XII, e não a Casa I.
    return "XII"; 
}



int get_hour_regent(int week_day, int planetary_hour) {
    return hour_regents[week_day][planetary_hour];
}



int get_term_ruler(double longitude_total) {
    // 1. Extrair o número do signo (0 = Áries, 1 = Touro...)
        int signo = (int)(longitude_total / 30.0);
        if (signo >= 12) signo = 11; // Proteção para 360.0°
        
        // 2. Extrair a posição exata em graus dentro do signo (0.0 a 29.99)
        double grau_no_signo = fmod(longitude_total, 30.0);
        
        // 3. Encontrar em qual termo o planeta caiu
        int regente_do_termo = -1;

                    
        if (terms_system == 1) {
            for (int t = 0; t < 5; t++) {
                // Como a tabela armazena onde o termo TERMINA, checamos se o planeta está antes desse limite
                if (grau_no_signo < (double)tabela_termos_egipcios[signo][t].grau_limite) {
                    regente_do_termo = tabela_termos_egipcios[signo][t].regente;
                    break; // Encontrou a fatia correta, interrompe o laço de busca
                }
            }
        }
        else {
            for (int t = 0; t < 5; t++) {
                // Como a tabela armazena onde o termo TERMINA, checamos se o planeta está antes desse limite
                if (grau_no_signo < (double)tabela_termos_ptolomeu[signo][t].grau_limite) {
                    regente_do_termo = tabela_termos_ptolomeu[signo][t].regente;
                    break; // Encontrou a fatia correta, interrompe o laço de busca
                }
            }
        }

        return regente_do_termo;
}


int get_decan(double longitude_total) {
    return (int)longitude_total / 10;
}

int get_decan_ruler(int ndec) {
    int decans[36] = {
        6, 0, 1, 2, 3, 4,
        5, 6, 0, 1, 2, 3,
        4, 5, 6, 0, 1, 2,
        3, 4, 5, 6, 0, 1,
        2, 3, 4, 5, 6, 0,
        1, 2, 3, 4, 5, 6
    };

    return decans[ndec];
}



int get_planetary_joy(int id_planet) {
    switch (id_planet) {
        case 1: return 9;  // Sol = casa 9
        case 2: return 3;  // Lua = casa 3
        case 3: return 1;  // Mercúrio = casa 1
        case 4: return 5;  // Vênus = casa 5
        case 5: return 6;  // Marte = casa 6
        case 6: return 11; // Júpiter = casa 11
        case 7: return 12; // Saturno = casa 12
        default: return 0;
    }
}

int get_sign_joy(int id_planet) {
    switch (id_planet) {
        case 1: return 5;  // Sol = Leo
        case 2: return 4;  // Lua = Cancer
        case 3: return 6;  // Mercúrio = Virgo
        case 4: return 2;  // Vênus = Touro5
        case 5: return 8;  // Marte = Scorpio
        case 6: return 9;  // Júpiter = Sagittarius
        case 7: return 11; // Saturno = Aquarius
        default: return 0;
    }
}


const char* get_moon_phase_name(double elongation) {
    if (elongation < 12.0) return _("🌑 New Moon"); // Nova
    else if (elongation < 89.99) return _("🌘 Waxing Crescent"); // Crescente
    else if (elongation < 102.0) return _("🌗 First Quarter"); // Quarto Crescente
    else if (elongation < 179.99) return _("🌖 Waxing Gibbous"); // Crescente Gibosa
    else if (elongation < 192.0) return _("🌕 Full Moon"); // Cheia
    else if (elongation < 269.99) return _("🌔 Waning Gibbous"); // Minguante Gibosa
    else if (elongation < 282.0) return _("🌓 Last Quarter"); // Quarto Minguante
    else if (elongation < 359.99) return _("🌒 Waning Crescent"); // Minguante
    else return "🌑 New Moon"; // Nova
}

const char* get_moon_phase_name_by_id(int id) {
    switch (id) {
        case 1: return _("🌑 New Moon");
        case 2: return _("🌘 Waxing Crescent");
        case 3: return _("🌗 First Quarter");
        case 4: return _("🌖 Waxing Gibbous");
        case 5: return _("🌕 Full Moon");
        case 6: return _("🌔 Waning Gibbous");
        case 7: return _("🌓 Last Quarter");
        case 8: return _("🌒 Waning Crescent");
        default: return _("🌑 New Moon");
    }

    return " ";    
}



int get_moon_phase_id(double elongation) {
    if (elongation < 12.0) return 1; // Nova
    else if (elongation < 89.99) return 2; // Crescente
    else if (elongation < 102.0) return 3; // Quarto Crescente
    else if (elongation < 179.99) return 4; // Crescente Gibosa
    else if (elongation < 192.0) return 5; // Cheia
    else if (elongation < 269.99) return 6; // Minguante Gibosa
    else if (elongation < 282.0) return 7; // Quarto Minguante
    else if (elongation < 359.99) return 8; // Minguante
    else return 1; // Nova
}


int get_moon_quarter(double elongation) {
    if (elongation <= 89.99) return 1; // Nova
    else if (elongation <= 179.99) return 2; // Crescente
    else if (elongation <= 269.99) return 3; // Cheia
    else if (elongation <= 359.99) return 4; // Minguante
    else return 1; // Nova
}


int get_moon_quarte_by_phase_id(int id) {
    switch (id) {
        case 1: return 1;
        case 2: return 1;
        case 3: return 2;
        case 4: return 2;
        case 5: return 3;
        case 6: return 3;
        case 7: return 4;
        case 8: return 4;
        default: return 1;
    }

    return 1;    
}


// Calculate phase based on Moon's ecliptic longitude difference
double get_moon_phase_by_longitude(double julian_day) {
    double earth_pos[6], moon_pos[6];
    
    // Get positions
    swe_calc(julian_day, SE_SUN, SEFLG_SPEED | SEFLG_TOPOCTR, earth_pos, 0);
    swe_calc(julian_day, SE_MOON, SEFLG_SPEED | SEFLG_TOPOCTR, moon_pos, 0);
    
    // Get ecliptic longitudes (position[0])
    double earth_lon = earth_pos[0];
    double moon_lon = moon_pos[0];
    
    // Calculate the angular difference
    double diff = moon_lon - earth_lon;
    
    // Normalize to 0-360 range
    while (diff < 0) diff += 360.0;
    while (diff >= 360.0) diff -= 360.0;
    
    return diff;
}




void calcular_atmosfera_por_altitude(double elev_metros, double *pressao_mbar, double *temperatura_celsius) {
    // Se a elevação for negativa (abaixo do nível do mar) ou nula, assume o padrão estável
    if (elev_metros <= 0.0) {
        *pressao_mbar = 1013.25;
        *temperatura_celsius = 15.0;
        return;
    }

    // 1. Cálculo da Temperatura Média Estimada (Cai 6.5°C a cada 1000 metros)
    *temperatura_celsius = 15.0 - (0.0065 * elev_metros);
    
    // Proteção para altitudes extremas (Evita temperaturas absurdamente frias abaixo do limite da troposfera)
    if (*temperatura_celsius < -56.5) *temperatura_celsius = -56.5;

    // 2. Aplicação da Fórmula Barométrica Padrão da Troposfera (IAU / ISA)
    // 1013.25 * (1.0 - 0.0065 * h / 288.15) ^ 5.25588
    double base = 1.0 - (0.0065 * elev_metros / 288.15);
    *pressao_mbar = 1013.25 * pow(base, 5.25588);
}


#define EARTH_RADIUS_M 6371000.0
#define SUN_RADIUS_AU  0.004652417  // Raio físico do Sol em Unidades Astronômicas (~696.000 km)
#define RAD2DEG        (180.0 / M_PI)

// Retorna a diferença entre a altitude aparente do limbo superior e o horizonte real (0 = evento exato)
double get_sun_limb_margin(double tjd_ut, double lat, double lon, double elev) {
    double xx[6], xequ[3], xaz[3];
    char serr[256];
    double geopos[3] = {lon, lat, elev};

    double tjd_et = tjd_ut + swe_deltat(tjd_ut);
    int flag = SEFLG_SWIEPH | SEFLG_EQUATORIAL | SEFLG_TOPOCTR;

    if (swe_calc(tjd_et, SE_SUN, flag, xx, serr) < 0) {
        return -999.0;
    }

    xequ[0] = xx[0]; // RA
    xequ[1] = xx[1]; // DEC
    xequ[2] = xx[2]; // Distância real em UA (varia ~3% entre periélio e afélio)

    double pressao_local = 1013.25;
    double temp_local = 15.0;
    calcular_atmosfera_por_altitude(elev, &pressao_local, &temp_local);
       
    swe_azalt(tjd_ut, SE_EQU2HOR, geopos, pressao_local, temp_local, xequ, xaz);

    // 1. Semidiâmetro aparente exato do Sol no instante tjd_ut (varia de 15'45" a 16'18")
    double sun_semidiameter = asin(SUN_RADIUS_AU / xequ[2]) * RAD2DEG;

    double dret[4];
    // Calcula a altura aparente real considerando altitude (elev), pressão, temperatura e lapse rate (0.0065)
    double app_alt = swe_refrac_extended(xaz[1], elev, pressao_local, temp_local, 0.0065, SE_TRUE_TO_APP, dret);
    double target_alt = -sun_semidiameter; // O dip já está embutido em dret / app_alt da swe_refrac_extended
    return app_alt - target_alt;

}




// Helper to get the Sun's altitude at a specific Julian Day
double get_sun_altitude(double tjd_ut, double lat, double lon, double elev) {
    double xx[6];          // Armazena os resultados de swe_calc
    double xequ[3];        // Armazena as coordenadas equatoriais (RA e DEC)
    double xaz[3];         // Armazena os resultados horizontais
    char serr[256];        // Buffer para mensagens de erro
    
    double geopos[3] = {lon, lat, elev};

    // 1. Converter UT para Ephemeris Time
    double delta_t = swe_deltat(tjd_ut);
    double tjd_et = tjd_ut + delta_t;

    int flag = SEFLG_SWIEPH | SEFLG_EQUATORIAL | SEFLG_TOPOCTR;

    // 2. Calcular a posição do Sol usando o tempo orbital exato (tjd_et)
    if (swe_calc(tjd_et, SE_SUN, flag, xx, serr) < 0) {
        printf("Erro no swe_calc: %s\n", serr);
        return -1;
    }

    xequ[0] = xx[0]; // Ascensão Reta (RA)
    xequ[1] = xx[1]; // Declinação (DEC)
    xequ[2] = xx[2]; // Distância


    // 3. CALCULO DINÂMICO DA ATMOSFERA PARA REFRAÇÃO
    double pressao_local = 1013.25;
    double temp_local = 15.0;
    calcular_atmosfera_por_altitude(elev, &pressao_local, &temp_local);

    // 4. Converter para o horizonte local passando a pressão e temperatura reais!
    // Importante: swe_azalt exige explicitamente o tempo em UT (tjd_ut) na entrada
    swe_azalt(tjd_ut, SE_EQU2HOR, geopos, pressao_local, temp_local, xequ, xaz);
    
    return xaz[1]; // Retorna a altitude real corrigida atmosfericamente
}


double find_sun_event(double jd_start_midnight_ut, double lat, double lon, double elev, bool is_sunrise) {
    double geopos[3] = {lon, lat, elev};
    double pressao_local = 1013.25;
    double temp_local = 15.0;
    calcular_atmosfera_por_altitude(elev, &pressao_local, &temp_local);

    int iflag = SEFLG_SWIEPH | SEFLG_TOPOCTR;
    int rsmi  = is_sunrise ? SE_CALC_RISE : SE_CALC_SET;
    double tret = 0.0;
    char serr[256];

    // swe_rise_trans já busca o próximo evento a partir de jd_start_midnight_ut
    int ret = swe_rise_trans(
        jd_start_midnight_ut, SE_SUN, NULL, iflag, rsmi,
        geopos, pressao_local, temp_local, &tret, serr
    );

    return (ret < 0) ? -1.0 : tret;
}


// double find_sun_event(double jd_start_midnight_ut, double lat, double lon, double elev, bool is_sunrise) {
//     double step = 1.0 / 24.0; // Passo de 1 hora (3600 segundos)
    
//     // Varre as 24 horas do dia UT (de 0.0 a 1.0)
//     for (double t = jd_start_midnight_ut; t < jd_start_midnight_ut + 1.0; t += step) {
//         double margin_now  = get_sun_limb_margin(t, lat, lon, elev);
//         double margin_next = get_sun_limb_margin(t + step, lat, lon, elev);

//         // Verifica se ocorreu erro no swe_calc
//         if (margin_now < -900.0 || margin_next < -900.0) {
//             return -1.0;
//         }

//         // O evento exato ocorre quando a margem cruza o zero (0.0)
//         bool crossed = false;
//         if (is_sunrise) {
//             if (margin_now < 0.0 && margin_next >= 0.0) crossed = true;
//         } else {
//             if (margin_now >= 0.0 && margin_next < 0.0) crossed = true;
//         }

//         if (crossed) {
//             double low = t;
//             double high = t + step;
            
//             // 30 iterações reduzem o intervalo de 3600s para ~0.0000033s
//             for (int i = 0; i < 60; i++) {
//                 double mid = (low + high) / 2.0;
//                 double mid_margin = get_sun_limb_margin(mid, lat, lon, elev);
                
//                 if (is_sunrise) {
//                     if (mid_margin < 0.0) {
//                         low = mid;
//                     } else {
//                         high = mid;
//                     }
//                 } else {
//                     if (mid_margin > 0.0) {
//                         low = mid;
//                     } else {
//                         high = mid;
//                     }
//                 }
//             }
//             return (low + high) / 2.0;
//         }
//     }
//     return -1.0; // Evento não ocorre (ex: regiões polares)
// }


// double find_sun_event(double jd_start_midnight_ut, double lat, double lon, double elev, bool is_sunrise) {
//     double target_alt = -50.0 / 60.0; // -0.8333333... exato da efeméride
//     double step = 1.0 / 24.0;        // Passo de 1 hora
    
//     // Varre as 24 horas do dia UT (de 0.0 a 1.0)
//     for (double t = jd_start_midnight_ut; t < jd_start_midnight_ut + 1.0; t += step) {
//         double alt_now = get_sun_limb_margin(t, lat, lon, elev);
//         double alt_next = get_sun_limb_margin(t + step, lat, lon, elev);

//         bool crossed = false;
//         if (is_sunrise) {
//             if (alt_now < target_alt && alt_next >= target_alt) crossed = true;
//         } else {
//             if (alt_now >= target_alt && alt_next < target_alt) crossed = true;
//         }

//         if (crossed) {
//             // Refinamento por Bisseção Numérica Estrita
//             double low = t;
//             double high = t + step;
            
//             for (int i = 0; i < 30; i++) {
//                 double mid = (low + high) / 2.0;
//                 double mid_alt = get_sun_limb_margin(mid, lat, lon, elev);
                
//                 // Se estamos no Sunrise, a altitude cresce com o tempo
//                 if (is_sunrise) {
//                     if (mid_alt < target_alt) {
//                         low = mid;
//                     } else {
//                         high = mid;
//                     }
//                 } 
//                 // Se estamos no Sunset, a altitude decresce com o tempo
//                 else {
//                     if (mid_alt > target_alt) {
//                         low = mid; // Ainda não caiu o suficiente
//                     } else {
//                         high = mid; // Caiu demais, o ponto está para trás
//                     }
//                 }
//             }
//             return (low + high) / 2.0; // Retorna o centro do intervalo refinado
//         }
//     }
//     return -1.0; // Evento não ocorre (ex: regiões polares)
// }


// Função auxiliar para normalizar valores entre 0 e 360 graus
double normalize360(double val) {
    val = fmod(val, 360.0);
    if (val < 0) val += 360.0;
    return val;
}


// Helper to normalize angles to [-180, 180]
double normalize_angle(double angle) {
    while (angle > 180.0) angle -= 360.0;
    while (angle < -180.0) angle += 360.0;
    return angle;
}


// Helper to get the difference between Sun and Moon longitudes
double get_sun_moon_diff(double jd) {
    double x2[6];
    char err[256];
    // We need the longitudes of both Sun and Moon
    swe_calc_ut(jd, SE_SUN, SEFLG_SPEED | SEFLG_TOPOCTR, x2, err);
    double sun_long = x2[0];
    
    swe_calc_ut(jd, SE_MOON, SEFLG_SPEED | SEFLG_TOPOCTR, x2, err);
    double moon_long = x2[0];
    
    return normalize_angle(sun_long - moon_long);
}


/**
* Finds the last occurrence of a specific event.
* @param start_jd The Julian Day to start searching backward from.
* @param is_opposition Set to true for 180 deg, false for 0 deg (conjunction).
* @return The Julian Day of the last event, or -1 if not found within search limit.
*/
double find_last_astrological_event(double start_jd, bool is_opposition) {
    double target = is_opposition ? 180.0 : 0.0;
    double jd = start_jd;
    double step = 1.0; // Search in 1-day increments
    int max_search_days = 60; // Limit search to avoid infinite loops
    
    double current_diff = get_sun_moon_diff(jd);
    double prev_diff = get_sun_moon_diff(jd - step);

    // Check if the target was crossed between (jd - step) and (jd)
    // We normalize the difference relative to the target
    double val_now = normalize_angle(current_diff - target);
    double val_prev = normalize_angle(prev_diff - target);

    // If the sign changed, the event happened in this window
    if (((val_now >= 0 && val_prev < 0) || (val_now < 0 && val_prev >= 0)) 
        && fabs(val_now - val_prev) < 180.0) {
        // Refinement: Bisection Method
        double low = jd - step;
        double high = jd;
        
        for (int i = 0; i < 25; i++) { // 25 iterations provides sub-second precision
            double mid = (low + high) / 2.0;
            double mid_diff = normalize_angle(get_sun_moon_diff(mid) - target);
            
            // Check if the sign change is between 'low' and 'mid'
            double low_diff = normalize_angle(get_sun_moon_diff(low) - target);
            
            if ((mid_diff >= 0 && low_diff >= 0) || (mid_diff < 0 && low_diff < 0)) {
                low = mid;
            } else {
                high = mid;
            }
        }
        return low;
    }

    // If not found in the first day, keep stepping back
    for (int i = 1; i < max_search_days; i++) {
        jd -= step;
        double next_diff = get_sun_moon_diff(jd);
        double next_prev = get_sun_moon_diff(jd - step);
        
        double v_now = normalize_angle(next_diff - target);
        double v_prev = normalize_angle(next_prev - target);

        if (((v_now >= 0 && v_prev < 0) || (v_now < 0 && v_prev >= 0))
        && fabs(v_now - v_prev) < 180.0) {
            // Found the window, now perform bisection (same logic as above)
            double low = jd - step;
            double high = jd;
            for (int b_iter = 0; b_iter < 25; b_iter++) {
                double mid = (low + high) / 2.0;
                double m_diff = normalize_angle(get_sun_moon_diff(mid) - target);
                double l_diff = normalize_angle(get_sun_moon_diff(low) - target);
                if ((m_diff >= 0 && l_diff >= 0) || (m_diff < 0 && l_diff < 0)) low = mid;
                else high = mid;
            }
            return low;
        }
    }

    return -1.0; // Event not found in recent history
}


float get_x_width(float r, float y_offset, float aspect_ratio) {
    float inner_val = (r * r) - (y_offset * y_offset);
    float x_width = sqrt(fmax(0, inner_val));
    return x_width * aspect_ratio;
}

void draw_circle_filled(int center_y, int center_x, float radius, 
                       float aspect_ratio, float current_scale, 
                        const wchar_t* character) {
    float r = radius * current_scale;
    
    for (float y_offset = -r * current_scale; y_offset <= r * current_scale; y_offset += 0.25) {
        int y = center_y + y_offset;
        if (y >= 0 && y < LINES) {
            float x_offset_max = get_x_width(r, (float)y_offset, aspect_ratio);
            int x_offset_limit = (int)x_offset_max;
            
            for (float x_offset = -x_offset_limit; x_offset <= x_offset_limit; x_offset += 0.25) {
                int x = center_x + x_offset;
                if (y >= 0 && y < LINES && x >= 0 && x < COLS - X_GAP) {
                //if (x >= 0 && x < COLS) {
                    if (y >= center_y - radius * current_scale && y <= center_y + radius * current_scale) {
                        mvaddwstr(y, x, character);
                    }
                }
            }
        }
    }
}

void draw_circle_outline(int center_y, int center_x, float radius, 
                         float aspect_ratio, float current_scale, 
                         const wchar_t* character) {
    float r = radius * current_scale;
    
    for (int y_offset = (int)-r; y_offset <= (int)r; y_offset++) {
        int y = center_y + y_offset;
        if (y >= 0 && y < LINES) {
            float x_offset_max = get_x_width(r, (float)y_offset, aspect_ratio);
            int x_offset_limit = (int)x_offset_max;
            
            int x_left = center_x - x_offset_limit;
            int x_right = center_x + x_offset_limit;
            
            // To prevent gaps, we draw the edge pixel AND the pixel immediately next to it.
            // This ensures that if the x-coordinate jumps by 2, the "thickness" covers the jump.
            for (int thickness = 0; thickness <= 2; thickness++) {
                // Check left edge
                int lx = x_left + thickness;
                if (lx >= 0 && lx < COLS - X_GAP) {
                    mvaddwstr(y, lx, character);
                }
                
                // Check right edge
                int rx = x_right - thickness;
                if (rx >= 0 && rx < COLS - X_GAP) {
                    mvaddwstr(y, rx, character);
                }
            }
        }
    }
}


// Helper function to draw circle points
void draw_circle_points(int center_y, int center_x, float radius, 
                       float aspect_ratio, float current_scale, 
                       const wchar_t* character) {
    float steps = 360.0;  // More precise circle
    float r = radius * current_scale;
    
    for (float i = 0.0; i < steps; i += 0.25) {
        float angle = i * PI / 180.0;
        int y = (int)(center_y + r * sin(angle));
        int x = (int)(center_x + aspect_ratio * r * cos(angle));

        if (y >= 0 && y < LINES && x >= 0 && x < COLS - X_GAP) {
            mvaddwstr(y, x, character);
        }
    }
}


/**
 * Desenha um círculo com suporte a animação de traçado em tempo real.
 * 
 * @param delay_ms Tempo de pausa em milisegundos a cada ponto (0 para instantâneo).
 */
void draw_circle_points_delay(int center_y, int center_x, float radius, 
                       float aspect_ratio, float current_scale, 
                       const wchar_t* character, int delay_ms, bool clockwise) {
    int steps = 360;  // Círculo preciso
    float r = radius * current_scale;
    
    for (int i = 0; i < steps; i++) {
        float angle = i * M_PI / 180.0; // Usando M_PI padrão ou PI definido

        float my = 0.0, mx = 0.0;
        if (clockwise) {
            my = sin(angle);
            mx = cos(angle);
        }
        else {
            mx = sin(angle);
            my = cos(angle);
        }
        int y = (int)(center_y + r * my);
        int x = (int)(center_x + aspect_ratio * r * mx);
        
        if (y >= 0 && y < LINES && x >= 0 && x < COLS - X_GAP) {
            mvaddwstr(y, x, character);
            
            // Se houver um delay configurado, força a renderização do ponto e pausa
            if (delay_ms > 0) {
                refresh();        // Força o ncurses a jogar o ponto atual na tela física
                napms(delay_ms);  // Pausa nativa do ncurses em milisegundos
            }
        }
    }
    
    // Se desenhou instantaneamente (delay == 0), dá um único refresh no final de tudo
    //if (delay_ms == 0) {
    //    refresh();
    //}
}





// Calcula a menor distância angular em um círculo (trata a virada de 360°)
double diferenca_angular_minima(double a, double b) {
    double diff = b - a;
    diff = fmod(diff, 360.0);
    if (diff > 180.0) diff -= 360.0;
    if (diff < -180.0) diff += 360.0;
    return diff;
}

int normalizar_grau_int(int angulo) {
    // Adiciona 360 antes do módulo para garantir que o dividendo seja sempre positivo,
    // mesmo que o ângulo seja ligeiramente negativo (como -1, -5, etc).
    int n = (angulo % 360 + 360) % 360;
    return n;
}

// void resolver_sobreposicao_planetas(PlotObject *plots, int object_count, int *longitude_saida, double *cusps) {
//     // 1. Inicializa o array de saída (já assumindo que plots está ordenado por qsort)
//     (void)cusps;

//     for (int i = 0; i < object_count; i++) {
//         longitude_saida[i] = (int)round(plots[i].longitude);
//     }

//     // AuxOrdenacao *fila = malloc(object_count * sizeof(AuxOrdenacao));
//     //     double longitude_ref = plots[0].longitude;

//     // for (int i = 0; i < object_count; i++) {
//     //     fila[i].index_original = i;
        
//     //     if (strcmp(plots[i].object, "IC") == 0 || strcmp(plots[i].object, "MC") == 0 ||
//     //         strcmp(plots[i].object, "AC") == 0 || strcmp(plots[i].object, "DC") == 0)
//     //     {
//     //         fila[i].type = Z_ANGLE;
//     //     }
//     //     else {
//     //         fila[i].type = Z_PLANET;
//     //     }
        
//     //     double diff = plots[i].longitude - longitude_ref;
//     //     diff = fmod(diff, 360.0);
//     //     if (diff < 0) diff += 360.0;
//     //     fila[i].dist_relativa = diff;
//     // }

//     //qsort(fila, object_count, sizeof(AuxOrdenacao), comparar_distantes);

//     const int DISTANCIA_MINIMA = 7; // Distância mínima desejada em graus
//     const int MAX_TENTATIVAS = 200; // Mais passadas para acomodar restrições rígidas
//     int houve_modificacao;

//     // int *casas_originais = malloc(object_count * sizeof(int));
//     // for (int i = 0; i < object_count; i++) {
//     //     casas_originais[i] = get_house(plots[i].longitude, cusps);
//     // }

//     // 2. Laço de Relaxamento com Restrição de Ordem
//     for (int tentativa = 0; tentativa < MAX_TENTATIVAS; tentativa++) {
//         houve_modificacao = 0;

//         // Varre os planetas vizinhos par a par
//         for (int i = 0; i < object_count - 1; i++) {
//             int j = (i == object_count - 1) ? 0 : ((i == 0) ? object_count - 1 : i + 1);

//             double diff = diferenca_angular_minima(longitude_saida[i], longitude_saida[j]);

//             // Se a distância for menor que o mínimo, precisamos afastar
//             if (fabs(diff) < DISTANCIA_MINIMA) {
                
//                 // Como o array é ordenado, o esperado é que j esteja na frente de i (diff > 0)
//                 // Se por erro de arredondamento inicial ou empurrão severo eles colidirem:
                
//                 // Tenta empurrar o planeta 'i' para trás, mas APENAS se não colidir/ultrapassar o planeta anterior (i-1)
//                 if (i > 0) {
//                     double dist_ant = diferenca_angular_minima(longitude_saida[i-1], longitude_saida[i]);
                                       
//                     if (fabs(dist_ant) > 1.0) { // Tem espaço atrás?
//                         longitude_saida[i]--;
//                         houve_modificacao = 1;
//                     }
//                 } else {
//                     double dist_ant = diferenca_angular_minima(longitude_saida[object_count - 1] - 360, longitude_saida[i]);
//                     if (fabs(dist_ant) > 1.0) { // Tem espaço atrás?
//                         longitude_saida[i]--;
//                         houve_modificacao = 1;
//                     }
//                 }

//                 // Tenta empurrar o planeta 'j' para frente, mas APENAS se não colidir/ultrapassar o próximo planeta (j+1)
//                 if (j < object_count - 1) {
//                     double dist_prox = diferenca_angular_minima(longitude_saida[j], longitude_saida[j+1]);
//                     if (fabs(dist_prox) > 1.0) { // Tem espaço à frente?
//                         longitude_saida[j]++;
//                         houve_modificacao = 1;
//                     }
//                 } else {
//                     double dist_prox = diferenca_angular_minima(longitude_saida[j], longitude_saida[0] + 360);
//                     if (fabs(dist_prox) > 1.0) { // Tem espaço à frente?
//                         longitude_saida[j]++;
//                         houve_modificacao = 1;
//                     }
//                 }

//                 // Normaliza os valores alterados imediatamente
//                 longitude_saida[i] = normalizar_grau_int(longitude_saida[i]);
//                 longitude_saida[j] = normalizar_grau_int(longitude_saida[j]);
//             }
//         }

//         // Se o laço rodar sem precisar mover mais ninguém, o mapa estabilizou perfeitamente
//         if (!houve_modificacao) {
//             break;
//         }
//     }
// }


void resolver_sobreposicao_planetas(PlotObject *plots, int object_count, int *longitude_saida, double *cusps) {
    if (object_count <= 0) return;

    int *casas = malloc(object_count * sizeof(int));
    int *signs = malloc(object_count * sizeof(int));

    // 1. Inicializa a saída e mapeia as casas originais
    for (int i = 0; i < object_count; i++) {
        longitude_saida[i] = (int)round(plots[i].longitude);
        casas[i] = get_house(plots[i].longitude, cusps);
        signs[i] = (int)floor(plots[i].longitude / 30);
    }
    if (object_count == 1) {
        free(signs);
        free(casas);
        return;
    }

    // 2. ORDENAÇÃO CIRCULAR
    AuxOrdenacao *fila = malloc(object_count * sizeof(AuxOrdenacao));
    double longitude_ref = plots[0].longitude;

    for (int i = 0; i < object_count; i++) {
        fila[i].index_original = i;
        
        if (strcmp(plots[i].object, "IC") == 0 || strcmp(plots[i].object, "MC") == 0 ||
            strcmp(plots[i].object, "AC") == 0 || strcmp(plots[i].object, "DC") == 0)
        {
            fila[i].type = Z_ANGLE;
        }
        else if (strcmp(plots[i].object_name, "II") == 0 || strcmp(plots[i].object_name, "III") == 0 ||
                 strcmp(plots[i].object_name, "V") == 0 || strcmp(plots[i].object_name, "VI") == 0 ||
                 strcmp(plots[i].object_name, "VIII") == 0 || strcmp(plots[i].object_name, "IX") == 0 ||
                 strcmp(plots[i].object_name, "XI") == 0 || strcmp(plots[i].object_name, "XII") == 0)
        {
            fila[i].type = Z_HOUSE_CUSP;
        }
        else if (atoi(plots[i].object_name) >= 1 && atoi(plots[i].object_name) <= 12) {
            fila[i].type = Z_SIGN_LIMIT;
        } 
        else {
            fila[i].type = Z_PLANET;
        }
        
        double diff = plots[i].longitude - longitude_ref;
        diff = fmod(diff, 360.0);
        if (diff < 0) diff += 360.0;
        fila[i].dist_relativa = diff;
    }

    qsort(fila, object_count, sizeof(AuxOrdenacao), comparar_distantes);

    int DISTANCIA_MINIMA = 7;
    const int MAX_TENTATIVAS = 256;
    int houve_modificacao;

    // 3. Laço de Relaxamento Circular Ponderado
    for (int tentativa = 0; tentativa < MAX_TENTATIVAS; tentativa++) {
        if ((double)tentativa / (double)MAX_TENTATIVAS > 0.5) {
            DISTANCIA_MINIMA = (int)round((double)DISTANCIA_MINIMA / 4.0) * 2.0;
        }
        //DISTANCIA_MINIMA = DISTANCIA_MINIMA - (tentativa / 100);
        houve_modificacao = 0;

        for (int i = 0; i < object_count; i++) {
            int ant_i = (i == 0) ? object_count - 1 : i - 1;
            int proximo_i = (i == object_count - 1) ? 0 : i + 1;
            int proximo_ii = (proximo_i == object_count - 1) ? 0 : proximo_i + 1;
           
            int idx_ant = fila[ant_i].index_original;
            int idx_atual = fila[i].index_original;
            int idx_prox  = fila[proximo_i].index_original;
            int idx_prox_prox  = fila[proximo_ii].index_original;
            
            double diff = diferenca_angular_minima(longitude_saida[idx_atual], longitude_saida[idx_prox]);
            double diff_ant = diferenca_angular_minima(longitude_saida[idx_ant], longitude_saida[idx_atual]);
            double diff_prox = diferenca_angular_minima(longitude_saida[idx_prox], longitude_saida[idx_prox_prox]);
            
            // Caso 1: Ordem normal na roda, mas estão espremidos
            if (diff >= 0.0 && diff < (DISTANCIA_MINIMA)) {
                                               
                // Regra do objeto ATUAL ir para TRÁS (diminuir longitude):
                // Se for ÂNGULO, ele pode ir livremente. Se for PLANETA, só vai se continuar na mesma casa.
                int pode_mover_atual = (fila[idx_atual].type == Z_ANGLE)  || 
                    ((casas[idx_atual] == get_house(normalizar_grau_int(longitude_saida[idx_atual] - 1), cusps)) &&
                     (diff_ant >= ((double)DISTANCIA_MINIMA / 4.0) * 2.0 || (fila[idx_ant].type == Z_ANGLE || fila[idx_ant].type == Z_HOUSE_CUSP || fila[idx_ant].type == Z_SIGN_LIMIT)) &&
                     (signs[idx_atual] == (int)((longitude_saida[idx_atual] - 1) / 30)));

                //int pode_mover_prox_prox = (fila[idx_prox_prox].type == Z_ANGLE) || 
                //    (casas[idx_prox_prox] == get_house(normalizar_grau_int(longitude_saida[idx_prox_prox] + 1), cusps) && fila[idx_prox_prox].type != Z_HOUSE_CUSP);
                
                    // Regra do objeto PRÓXIMO ir para FRENTE (aumentar longitude):
                // Se for ÂNGULO, pode ir livremente. Se for PLANETA, só se continuar na mesma casa.
                int pode_mover_prox = (fila[idx_prox].type == Z_ANGLE) || 
                    ((casas[idx_prox] == get_house(normalizar_grau_int(longitude_saida[idx_prox] + 1), cusps)) &&
                     (diff_prox >= ((double)DISTANCIA_MINIMA / 4.0) * 2.0 || (fila[idx_prox_prox].type == Z_ANGLE || fila[idx_prox_prox].type == Z_HOUSE_CUSP || fila[idx_prox_prox].type == Z_SIGN_LIMIT)) &&
                     ((double)signs[idx_prox] <= (double)((longitude_saida[idx_prox] + 1.0) / 30.0)));

                
                if (pode_mover_atual && pode_mover_prox) {
                    // Cenário Ideal: Ambos se afastam 1 grau
                    longitude_saida[idx_atual] = normalizar_grau_int(longitude_saida[idx_atual] - 1);
                    longitude_saida[idx_prox]  = normalizar_grau_int(longitude_saida[idx_prox] + 1);
                    houve_modificacao = 1;
                } 
                else if (pode_mover_atual && !pode_mover_prox) {
                    // O próximo (planeta) travou na cúspide. O atual absorve o impacto duplo sozinho!

                    if (signs[idx_atual] == (int)(normalizar_grau_int(longitude_saida[idx_atual] - 2) / 30)) {
                        longitude_saida[idx_atual] = normalizar_grau_int(longitude_saida[idx_atual] - 2);
                        houve_modificacao = 1;
                    }
                    else if (signs[idx_atual] == (int)(normalizar_grau_int(longitude_saida[idx_atual] - 1) / 30)) {
                       longitude_saida[idx_atual] = normalizar_grau_int(longitude_saida[idx_atual] - 1);
                       houve_modificacao = 1;
                    }                    
                } 
                else if (!pode_mover_atual && pode_mover_prox) {
                    // O atual (planeta) travou na cúspide. O próximo absorve o avanço duplo sozinho!
                    if (signs[idx_prox] == (int)(normalizar_grau_int(longitude_saida[idx_prox] + 2) / 30)) {
                        longitude_saida[idx_prox]  = normalizar_grau_int(longitude_saida[idx_prox] + 2);
                        houve_modificacao = 1;
                    }
                    else if (signs[idx_prox] == (int)(normalizar_grau_int(longitude_saida[idx_prox] + 1) / 30)) {
                        longitude_saida[idx_prox]  = normalizar_grau_int(longitude_saida[idx_prox] + 1);
                        houve_modificacao = 1;
                    }
                    
                }                
            }
            // Caso 2: Atropelo (Inversão geométrica de ordem na roda)
            else if (diff < 0.0 && diff > (-DISTANCIA_MINIMA)) {
                
                //int pode_mover_ant = (fila[idx_ant].type == Z_ANGLE)  || 
                //    (casas[idx_ant] == get_house(normalizar_grau_int(longitude_saida[idx_ant] - 2), cusps) && fila[idx_ant].type != Z_HOUSE_CUSP);
                
                int pode_mover_atual =  (fila[idx_atual].type == Z_ANGLE) || 
                    ((casas[idx_atual] == get_house(normalizar_grau_int(longitude_saida[idx_atual] - 2), cusps)) && 
                     (diff_ant > ((double)(-DISTANCIA_MINIMA) / 4.0) * 2.0 || (fila[idx_ant].type == Z_ANGLE || fila[idx_ant].type == Z_HOUSE_CUSP || fila[idx_ant].type == Z_SIGN_LIMIT)) &&
                     (signs[idx_atual] == (int)((longitude_saida[idx_atual] - 2) / 30)));

                //int pode_mover_prox_prox = (fila[idx_prox_prox].type == Z_ANGLE) || 
                //    (casas[idx_prox_prox] == get_house(normalizar_grau_int(longitude_saida[idx_prox_prox] + 2), cusps) && fila[idx_prox_prox].type != Z_HOUSE_CUSP);
                

                int pode_mover_prox = (fila[idx_prox].type == Z_ANGLE) || 
                    ((casas[idx_prox] == get_house(normalizar_grau_int(longitude_saida[idx_prox] + 2), cusps)) &&
                     (diff_prox > ((double)(-DISTANCIA_MINIMA) / 4.0) * 2.0 || (fila[idx_prox_prox].type == Z_ANGLE || fila[idx_prox_prox].type == Z_HOUSE_CUSP || fila[idx_prox_prox].type == Z_SIGN_LIMIT)) &&
                     (signs[idx_atual] == (int)((longitude_saida[idx_atual] + 2) / 30)));

                if (pode_mover_atual && pode_mover_prox) {
                    if (signs[idx_atual] == (int)(normalizar_grau_int(longitude_saida[idx_atual] - 2) / 30)) {
                        longitude_saida[idx_atual] = normalizar_grau_int(longitude_saida[idx_atual] - 2);
                    }
                    else {
                        longitude_saida[idx_atual] = normalizar_grau_int(longitude_saida[idx_atual] - 1);
                    }
                    
                    if (signs[idx_prox] == (int)(normalizar_grau_int(longitude_saida[idx_prox] + 2) / 30)) {
                        longitude_saida[idx_prox]  = normalizar_grau_int(longitude_saida[idx_prox] + 2);
                    }
                    else {
                        longitude_saida[idx_prox]  = normalizar_grau_int(longitude_saida[idx_prox] + 1);
                    }
                    houve_modificacao = 1;
                }
                else if (pode_mover_atual && !pode_mover_prox) {
                    if (signs[idx_atual] == (int)(normalizar_grau_int(longitude_saida[idx_atual] - 2) / 30)) {
                        longitude_saida[idx_atual] = normalizar_grau_int(longitude_saida[idx_atual] - 2);
                    }
                    else {
                        longitude_saida[idx_atual] = normalizar_grau_int(longitude_saida[idx_atual] - 1);
                    }
                    houve_modificacao = 1;
                }
                else if (!pode_mover_atual && pode_mover_prox) {
                    if (signs[idx_prox] == (int)(normalizar_grau_int(longitude_saida[idx_prox] + 2) / 30)) {
                        longitude_saida[idx_prox]  = normalizar_grau_int(longitude_saida[idx_prox] + 2);
                    }
                    else {
                        longitude_saida[idx_prox]  = normalizar_grau_int(longitude_saida[idx_prox] + 1);
                    }
                    houve_modificacao = 1;
                }
            }
            
        }

        if (!houve_modificacao) {
            break;
        }
    }

    free(fila);
    free(casas);
    free(signs);
}


// Função auxiliar para encontrar em qual casa um planeta original está (Retorna 1 a 12)
int get_house(double longitude, double *cusps) {
    const double EPSILON = 1e-9;
    for (int i = 1; i <= 12; i++) {
        double current_cusp = cusps[i];
        double next_cusp = (i == 12) ? cusps[1] : cusps[i + 1];

        if (current_cusp < next_cusp) {
            if (longitude >= (current_cusp - EPSILON) && longitude < (next_cusp - EPSILON)) return i;
        } else {
            if (longitude >= (current_cusp - EPSILON) || longitude < (next_cusp - EPSILON)) return i;
        }
    }
    return 12;
}


void safe_mvprintw_clip(int y, int x, const char *str) {
    // 1. Se a linha estiver totalmente fora da tela, ignora
    if (y < 0 || y >= LINES) return;

    int len = strlen(str);

    // 2. CORTE PELA ESQUERDA (Se x for negativo)
    if (x < 0) {
        int invisivel = -x; // Quantos caracteres já saíram pela esquerda
        if (invisivel >= len) return; // A string inteira saiu da tela

        // Movemos o ponteiro da string para frente e ajustamos o X para 0
        str += invisivel;
        len -= invisivel;
        x = 0;
    }

    // 3. CORTE PELA DIREITA (Se a string estourar o COLS)
    if (x + len > COLS) {
        len = COLS - x; // Limita o tamanho ao espaço que sobra na tela
    }

    // Se após os cortes ainda sobrar algo para desenhar
    if (len > 0) {
        // mvaddnstr(y, x, string, max_caracteres)
        // Imprime apenas a quantidade 'len' de caracteres, cortando o resto de forma limpa
        mvaddnstr(y, x, str, len);
    }
}


// Helper function to draw objects at specific radius
void draw_objects_at_radius(int radius_multiplier, int object_count, 
                           PlotObject *plots, int n, 
                           int display_center_y, int display_center_x, 
                           float current_scale, float aspect_ratio, int asc, double *cusps) {
    
    
    float radius = radius_multiplier * current_scale;
    int steps = 330;
    (void)n;

    // This block is to separate objects hidden by proximity. Unhide and display hidden objects.
    int longitude[object_count];



    qsort(plots, object_count, sizeof(PlotObject), comparar_plots_por_longitude);
     
    for (int z = 0; z < object_count; z++) {
        int degree = (int)round(plots[z].longitude);
        longitude[z] = degree;
    }

    resolver_sobreposicao_planetas(plots, object_count, longitude, cusps);
               
    for (int i = -30; i < steps; i++) {
        float angle = i * PI / 180.0;
        int y = (int)(display_center_y + radius * sin(angle));
        int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
        
        if (y >= 0 && y < LINES && x >= 0 && x < COLS - X_GAP) {    
            for (int j = 0; j < object_count; j++) {
                if (i == (180 - (longitude[j] - asc) % 360) || 
                    i == (180 - (longitude[j] - asc) % 360) + 360|| 
                    i == (180 - (longitude[j] - asc) % 360) - 360) {
                    
                    // Set color based on object type
                    if (strcmp(plots[j].object, " ") == 0) continue;

                    if (strcmp(plots[j].object_name, _("Ascendant")) == 0 ||
                        strcmp(plots[j].object_name, _("Midheaven")) == 0 ||
                        strcmp(plots[j].object_name, _("Nadir")) == 0 ||
                        strcmp(plots[j].object_name, _("Descendant")) == 0 ||
                        strcmp(plots[j].object_name, _("Part of Fortune")) == 0 ||
                        strcmp(plots[j].object_name, _("SAN")) == 0 )
                    {

                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(16) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(47) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("Pluto")) == 0) {
                        if (show_modern_planets) {
                            if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                                attron(COLOR_PAIR(17) | A_BOLD);
                            }
                            else {
                                attron(COLOR_PAIR(48) | A_BOLD);
                            }
                        }
                        else {
                            //attron(COLOR_PAIR(10) | A_BOLD);
                            continue;
                        }
                        
                    }
                    else if (strcmp(plots[j].object_name, _("Neptune")) == 0) {
                        if (show_modern_planets) {
                            if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                                attron(COLOR_PAIR(80) | A_BOLD);
                            }
                            else {
                                attron(COLOR_PAIR(81) | A_BOLD);
                            }
                        }
                        else {
                            //attron(COLOR_PAIR(10) | A_BOLD);
                            continue;
                        }
                        
                    }
                    else if (strcmp(plots[j].object_name, _("Uranus")) == 0) {
                        if (show_modern_planets) {
                            if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                                attron(COLOR_PAIR(82) | A_BOLD);
                            }
                            else {
                                attron(COLOR_PAIR(83) | A_BOLD);
                            }
                        }
                        else {
                            //attron(COLOR_PAIR(10) | A_BOLD);
                            continue;
                        }
                        
                    }
                    else if (strcmp(plots[j].object_name, _("Vertex")) == 0) {
                        if (show_modern_planets) {
                            if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                                attron(COLOR_PAIR(16) | A_BOLD);
                            }
                            else {
                                attron(COLOR_PAIR(47) | A_BOLD);
                            }
                        }
                        else {
                            //attron(COLOR_PAIR(10) | A_BOLD);
                            continue;
                        }
                        
                    }
                    else if (strcmp(plots[j].object_name, _("Venus")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(18) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(49) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("Luna")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(68) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(69) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("Sol")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(72) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(73) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("Mars")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(70) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(71) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("Jupiter")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(74) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(75) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("Saturn")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(76) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(77) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("Mercury")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(78) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(79) | A_BOLD);
                        }
                    }
                    else if (strcmp(plots[j].object_name, _("South Node")) == 0 || strcmp(plots[j].object_name, _("North Node")) == 0) {
                        if (get_house(plots[j].longitude, cusps) % 2 == 0) {
                            attron(COLOR_PAIR(85) | A_BOLD);
                        }
                        else {
                            attron(COLOR_PAIR(86) | A_BOLD);
                        }
                    }
                    
                    // Draw the appropriate text
                    const char* text_to_draw = NULL;
                    switch(radius_multiplier) {
                        case 14: text_to_draw = plots[j].object; break;
                        case 12: text_to_draw = plots[j].degree; break;
                        case 11: text_to_draw = plots[j].sign; break;
                        case 10: text_to_draw = plots[j].min; break;
                        case 8: text_to_draw = plots[j].retrograde; break;
                        default: text_to_draw = " "; break;
                        //case 7: text_to_draw = plots[j].house; break;
                    }
                    
                    if (text_to_draw) {
                        //mvaddstr(y, x , text_to_draw);
                        safe_mvprintw_clip(y, x, text_to_draw);
                    }
                    
                    attroff(COLOR_PAIR(16) | A_BOLD);
                    attroff(COLOR_PAIR(17) | A_BOLD);
                    attroff(COLOR_PAIR(18) | A_BOLD);
                    attroff(COLOR_PAIR(47) | A_BOLD);
                    attroff(COLOR_PAIR(48) | A_BOLD);
                    attroff(COLOR_PAIR(49) | A_BOLD);
                }
            }
        }
    }
    qsort(plots, object_count, sizeof(PlotObject), comparar_plots_por_id);
}



void draw_cusps(int radius_multiplier, int object_count, 
                double *cusps, int n, 
                int display_center_y, int display_center_x, 
                float current_scale, float aspect_ratio) {
    float radius = radius_multiplier * current_scale;
    
    int asc = (int)cusps[1];
    (void)n;

    int imin;
    int imax;
    if (fmod(cusps[1], 30) < 15 ) {
        imin = -75;
        imax = 285;
    }
    else {
        imin = -105;
        imax = 255; 
    }

    attron(COLOR_PAIR(14) | A_BOLD);
    for (int i = imin; i < imax; i++) {
        float angle = i * PI / 180.0;
        int y = (int)(display_center_y + radius * sin(angle));
        int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
        
        if (y >= 0 && y < LINES && x >= 0 && x < COLS) {    
            for (int j = 1; j <= object_count; j++) {
                if (i == (180 - ((int)(cusps[j]) - asc) % 360) || 
                    i == (180 - ((int)(cusps[j]) - asc) % 360) + 360 ||
                    i == (180 - ((int)(cusps[j]) - asc) % 360) - 360) {
                                                
                    // Draw the appropriate text
                    char text_to_draw[12];
                    snprintf(text_to_draw, 12, "%d", j);
                    
                    //if (text_to_draw) {
                        //mvaddstr(y, x, text_to_draw);
                        safe_mvprintw_clip(y, x, text_to_draw);
                    //}
                }
            }
        }
    }
    attroff(COLOR_PAIR(14) | A_BOLD);
    
}

void draw_houses_shaded(float radius_start_multiplier, float radius_end_multiplier, 
                        double *cusps, int house_count, 
                        int display_center_y, int display_center_x, 
                        float current_scale, float aspect_ratio,
                        int color_pair_even, int color_pair_odd) {
    (void)house_count;
    
    // Converte os multiplicadores em raios reais baseados na escala atual
    float r_start = radius_start_multiplier * current_scale;
    float r_end = radius_end_multiplier * current_scale;
    
    // A rotação do mapa baseia-se no Ascendente (Cúspide 1)
    double asc = cusps[1];

    // Iterar por todas as 12 casas astrológicas
    for (int h = 1; h <= 12; h++) {
        double cusp_start = cusps[h];
        double cusp_end = (h == 12) ? cusps[1] : cusps[h + 1];
        
        // 1. Calcula a distância real em graus zodiacais entre o início e o fim da casa
        // Isso elimina qualquer problema na transição de 360° para 0° na Casa 12
        double diff_zodiacal = normalize_angle(cusp_end - cusp_start - 1.0);
        if (diff_zodiacal < 0.0) {
            diff_zodiacal += 360.0;
        }

        // 2. Converte a cúspide inicial para o ângulo de tela (em graus)
        double angle_start_deg = 180 - (cusp_start - asc);
        
        // 3. O ângulo final na tela será exatamente o inicial menos a diferença zodiacal
        // (Subtraímos porque o sentido horário da tela é o oposto do zodíaco anti-horário)
        double angle_end_deg = angle_start_deg - diff_zodiacal;

        // Garante que o loop funcione ordenando corretamente o menor ângulo antes do maior
        double min_angle = (angle_start_deg < angle_end_deg) ? angle_start_deg : angle_end_deg;
        double max_angle = (angle_start_deg < angle_end_deg) ? angle_end_deg : angle_start_deg;

        // Alterna o par de cores dependendo se a casa é par ou ímpar
        int par_cor_atual = (h % 2 == 0) ? color_pair_even : color_pair_odd;
        
        // Ativa a cor correspondente com A_REVERSE para preencher o fundo do caractere de espaço
        attron(COLOR_PAIR(par_cor_atual));

        // Varre todos os ângulos contidos dentro desta casa específica
        // Incremento de 0.25 para garantir densidade máxima sem "gaps" mesmo em escalas grandes
        for (double a = min_angle; a <= max_angle; a += 0.5) {
            double angle_rad = normalize_angle(a) * M_PI / 180.0;
            
            // Varre do Raio Inicial ao Raio Final para preencher a fatia
            for (double r = r_start; r <= r_end; r += 0.25) {
                int y = (int)(display_center_y + r * sin(angle_rad));
                int x = (int)(display_center_x + aspect_ratio * r * cos(angle_rad));
                
                // Validação de limites da tela do ncurses
                if (y >= 0 && y < LINES && x >= 0 && x < COLS) {
                    safe_mvprintw_clip(y, x, " ");
                }
            }
        }

        // Desativa a cor da casa atual antes de ir para a próxima
        attroff(COLOR_PAIR(par_cor_atual));
    }
}






void draw_cusps_div(int object_count, 
                double *cusps, int n, 
                int display_center_y, int display_center_x, 
                float current_scale, float aspect_ratio) {
    
    int asc = (int)cusps[1];
    (void)n;
    
    for (float radius = 6.5 * current_scale; radius <= 20.0 * current_scale; radius++) {   
        
        int imin;
        int imax;
        if (fmod(cusps[1], 30) < 15 ) {
            imin = -75;
            imax = 285;
        }
        else {
            imin = -105;
            imax = 255; 
        }

        int regiao_interna = (radius >= 6.0f * current_scale && radius <= 15.0f * current_scale) ? 1 : 0;
        
        for (int i = imin; i < imax; i++) {
            float angle = i * PI / 180.0;
            int y = (int)(display_center_y + radius * sin(angle));
            int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
            
            if (y >= 0 && y < LINES && x >= 0 && x < COLS) {    
                for (int j = 1; j <= object_count; j++) {
                    if (i == (180 - ((int)(cusps[j]) - asc) % 360) || 
                        i == (180 - ((int)(cusps[j]) - asc) % 360) + 360 ||
                        i == (180 - ((int)(cusps[j]) - asc) % 360) - 360) {
                                                   
                        if (regiao_interna) {
                            attroff(A_DIM);
                            if (j % 2 == 0) {
                                attron(COLOR_PAIR(51));                            
                            }
                            else {
                                attron(COLOR_PAIR(52));                            
                            }
                        } else {
                            int sign = (int)(cusps[j] / 30);
                            int degree = (int)fmod(cusps[j], 30);
                            if (sign % 2 == 1 && degree > 0) {
                                attron(COLOR_PAIR(99));                            
                            }
                            else if (sign % 2 == 1 && degree == 0) {
                                attron(COLOR_PAIR(99));                            
                            }
                            else if (sign % 2 == 0 && degree > 0) {
                                attron(COLOR_PAIR(100));                            
                            }
                            else {
                                attron(COLOR_PAIR(100));
                            }
                        }
                        // Draw the appropriate text
                        if (j != 1 && j != 4 && j != 7 && j != 10) {
                            //char str[10] = "";
                            //snprintf(str, 10, "%s", "▮▮");

                            if (angle <= -1.79) {
                                safe_mvprintw_clip(y, x, "▚");  // casa 11
                            } else if (angle <= -1.35 || (angle >= 4.5 && angle < 4.93)) {
                                safe_mvprintw_clip(y, x, " ▐"); // casa 10
                            } else if (angle <= -0.8 || angle >= 4.93) {
                                safe_mvprintw_clip(y, x, "▞");  // casa 9 
                            } else if (angle <= -0.2) {
                                safe_mvprintw_clip(y, x, "▄▀");  // casa 8
                            } else if (angle <= 0.2) {
                                safe_mvprintw_clip(y-1, x, "▁▁");
                                safe_mvprintw_clip(y,   x, "▔▔");  // casa 7
                            } else if (angle <= 0.95) {
                                safe_mvprintw_clip(y, x, "▀▄");  // casa 6
                            } else if (angle < 1.35) {
                                safe_mvprintw_clip(y, x, "▚"); // casa 5
                            } else if (angle < 1.79) {
                                safe_mvprintw_clip(y, x, "▍");  // casa 4
                            } else if (angle < 2.30) {
                                safe_mvprintw_clip(y, x, "▞");  // casa 3
                            } else if (angle < 2.99) {
                                safe_mvprintw_clip(y, x, "▄▀");  // casa 2
                            } else if (angle <= 3.25) {
                                safe_mvprintw_clip(y,   x, "▁▁"); // casa 1
                                safe_mvprintw_clip(y+1, x, "▔▔");
                            } else if (angle <= 4.1) {
                                safe_mvprintw_clip(y, x, "▀▄");  // casa 12
                            } else {
                                safe_mvprintw_clip(y, x, "▚"); // casa 11
                            }
                        }
                        attroff(COLOR_PAIR(51) | COLOR_PAIR(52));

                    //mvprintw(y, x, "%.2f ", angle);
                    }
                }
            }
        }
    }
}

void draw_cusps_div_shade(int object_count, 
                double *cusps, int n, 
                int display_center_y, int display_center_x, 
                float current_scale, float aspect_ratio) {
    
    int asc = (int)cusps[1];
    (void)n;
    
    for (double radius = 6.5 * current_scale; radius <= 20 * current_scale; radius += 0.25) {   
        
        double imin;
        double imax;
        //if (fmod(cusps[1], 30) < 15 ) {
            imin = -75;
            imax = 285;
        //}
        //else {
        //    imin = -105;
        //    imax = 255; 
        //}

        int regiao_interna = (radius >= 6.0f * current_scale && radius <= 15.25f * current_scale) ? 1 : 0;
        
        for (double i = imin; i < imax; i += 0.125) {
            float angle = i * PI / 180.0;
            int y = (int)(display_center_y + radius * sin(angle));
            int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
            
            if (y >= 0 && y < LINES && x >= 0 && x < COLS) {    
                for (int j = 1; j <= object_count; j++) {
                    if (i == (180 - ((int)(cusps[j]) - asc) % 360) || 
                        i == (180 - ((int)(cusps[j]) - asc) % 360) + 360 ||
                        i == (180 - ((int)(cusps[j]) - asc) % 360) - 360) {
                                                   
                        if (regiao_interna) {
                            attroff(A_DIM);
                            if (j % 2 == 0) {
                                attron(COLOR_PAIR(51));                            
                            }
                            else {
                                attron(COLOR_PAIR(52));                            
                            }
                        } else {
                            int sign = (int)(cusps[j] / 30);
                            int degree = (int)fmod(cusps[j], 30);
                            if (sign % 2 == 1 && degree > 0) {
                                attron(COLOR_PAIR(99));                            
                            }
                            else if (sign % 2 == 1 && degree == 0) {
                                attron(COLOR_PAIR(99));                            
                            }
                            else if (sign % 2 == 0 && degree > 0) {
                                attron(COLOR_PAIR(100));                            
                            }
                            else {
                                attron(COLOR_PAIR(100));
                            }
                        }
                        // Draw the appropriate text
                        if (j != 1 && j != 4 && j != 7 && j != 10) {
                            //char str[10] = "";
                            //snprintf(str, 10, "%s", "▮▮");

                            if (angle <= -1.79) {
                                safe_mvprintw_clip(y, x, " ");  // casa 11
                            } else if (angle <= -1.35 || (angle >= 4.5 && angle < 4.93)) {
                                safe_mvprintw_clip(y, x, " "); // casa 10
                            } else if (angle <= -0.8 || angle >= 4.93) {
                                safe_mvprintw_clip(y, x, " ");  // casa 9 
                            } else if (angle <= -0.2) {
                                safe_mvprintw_clip(y, x, " ");  // casa 8
                            } else if (angle <= 0.2) {
                                safe_mvprintw_clip(y-1, x, " ");
                                safe_mvprintw_clip(y,   x, " ");  // casa 7
                            } else if (angle <= 0.95) {
                                safe_mvprintw_clip(y, x, " ");  // casa 6
                            } else if (angle < 1.35) {
                                safe_mvprintw_clip(y, x, " "); // casa 5
                            } else if (angle < 1.79) {
                                safe_mvprintw_clip(y, x, " ");  // casa 4
                            } else if (angle < 2.30) {
                                safe_mvprintw_clip(y, x, " ");  // casa 3
                            } else if (angle < 2.99) {
                                safe_mvprintw_clip(y, x, " ");  // casa 2
                            } else if (angle <= 3.25) {
                                safe_mvprintw_clip(y,   x, " "); // casa 1
                                safe_mvprintw_clip(y+1, x, " ");
                            } else if (angle <= 4.1) {
                                safe_mvprintw_clip(y, x, " ");  // casa 12
                            } else {
                                safe_mvprintw_clip(y, x, " "); // casa 11
                            }
                        }
                        attroff(COLOR_PAIR(51) | COLOR_PAIR(52));

                    //mvprintw(y, x, "%.2f ", angle);
                    }
                }
            }
        }
    }
}


void draw_cusps_div_space(int object_count, 
                double *cusps, int n, 
                int display_center_y, int display_center_x, 
                float current_scale, float aspect_ratio) {
    
    int asc = (int)cusps[1];
    (void)n;
    
    for (double radius = 6.0 * current_scale; radius < 15.0 * current_scale; radius += 0.25) {   
        
        double imin;
        double imax;
        if (fmod(cusps[1], 30) < 15 ) {
            imin = -75.0;
            imax = 285.0;
        }
        else {
            imin = -105.0;
            imax = 255.0; 
        }
        
        for (double i = imin; i < imax; i += 0.25) {
            double angle = i * PI / 180.0;
            int y = (int)(display_center_y + radius * sin(angle));
            int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
            
            if (y >= 0 && y < LINES && x >= 0 && x < COLS) {    
                for (int j = 1; j <= object_count; j++) {

                    if (i == (180 - ((int)(cusps[j]) - asc) % 360) || 
                        i == (180 - ((int)(cusps[j]) - asc) % 360) + 360 ||
                        i == (180 - ((int)(cusps[j]) - asc) % 360) - 360) {
                                                   
                        int sign = (int)(cusps[j] / 30);

                        attroff(A_DIM);
                        if (sign % 2 == 1) {
                            attron(COLOR_PAIR(51));                            
                        }
                        else {
                            attron(COLOR_PAIR(52));                            
                        }

                        // Draw the appropriate text
                        if (j != 1 && j != 4 && j != 7 && j != 10) {
                            safe_mvprintw_clip(y, x, " ");
                        }
                        attroff(COLOR_PAIR(51) | COLOR_PAIR(52));
                    
                    }
                }
            }
        }
    }
}


void draw_cusps_space(int object_count, 
                double *cusps, int n, 
                int display_center_y, int display_center_x, 
                float current_scale, float aspect_ratio) {
    
    double asc = cusps[1];
    (void)n;

    double imin = 0.0; //(fmod(cusps[1], 30.0) < 15.0) ? -75.0 : -105.0;
    double imax = imin + 360.0;

    for (double radius = 5.5 * current_scale; radius < 15.0 * current_scale; radius += 0.25) {   
        for (double i = imin; i < imax; i += 0.125) {
            double angle = (180.0 - i + asc) * PI / 180.0;
            int y = (int)(display_center_y + radius * sin(angle));
            int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
            
            if (y < 0 || y >= LINES || x < 0 || x >= COLS) {
                continue;
            }

            // Converte o ângulo de desenho 'i' de volta para a longitude zodiacal [0, 360)
            double lon = fmod(i, 360.0);
            if (lon < 0.0) lon += 360.0;

            for (int j = 1; j <= object_count; j++) {
                int next_j = (j == object_count) ? 1 : j + 1;
                int c_start = (int)round(fmod(cusps[j], 360.0));
                int c_end   = (int)round(fmod(cusps[next_j], 360.0)) - 1;
                if (c_start < 0) c_start += 360;
                if (c_end < 0)   c_end += 360;

                // Verifica se 'lon' está dentro do setor [c_start, c_end),
                // tratando também a virada de 360° -> 0° de Áries
                bool dentro_casa = (c_start <= c_end)
                    ? (lon >= c_start && lon <= c_end)
                    : (lon >= c_start || lon <= c_end);

                if (dentro_casa) {
                    attroff(A_DIM);
                    if (j % 2 == 0) {
                        attron(COLOR_PAIR(51));
                    } else {
                        attron(COLOR_PAIR(52));
                    }

                    safe_mvprintw_clip(y, x, " ");
                    attroff(COLOR_PAIR(51) | COLOR_PAIR(52));
                    break;
                }
            }
        }
    }
}



void draw_cusps_div_axis(int object_count, 
                double *cusps, int n, 
                int display_center_y, int display_center_x, 
                float current_scale, float aspect_ratio,
                int color_pair_even, int color_pair_odd) {
    
    int asc = (int)cusps[1];
    (void)n;

    attron(A_BOLD);

    // O loop agora inicia em 7.0 para cobrir toda a faixa interna solicitada
    for (float radius = 6.0f * current_scale; radius <= 20.0f * current_scale; radius++) {    
        
        int imin;
        int imax;
        if (fmod(cusps[1], 30) < 15) {
            imin = -75;
            imax = 285;
        }
        else {
            imin = -105;
            imax = 255; 
        }

        // Determina em qual região de raio o traço atual se encontra
        int regiao_interna = (radius >= 6.0f * current_scale && radius <= 15.0f * current_scale) ? 1 : 0;

        for (int i = imin; i < imax; i++) {
            float angle = i * PI / 180.0;
            int y = (int)(display_center_y + radius * sin(angle));
            int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
            
            if (y >= 0 && y < LINES && x >= 0 && x < COLS) {    
                for (int j = 1; j <= object_count; j += 3) {
                    if (i == (180 - ((int)(cusps[j]) - asc) % 360) || 
                        i == (180 - ((int)(cusps[j]) - asc) % 360) + 360 ||
                        i == (180 - ((int)(cusps[j]) - asc) % 360) - 360) {
                                                    
                        // 1. GERENCIAMENTO DINÂMICO DE CORES POR REGIAO DE RAIO
                        if (regiao_interna) {
                            // Do raio 7 ao 15: Respeita a cor alternada das casas (j indica o número da casa/cúspide)
                            if (j % 2 == 0) {
                                attron(COLOR_PAIR(color_pair_even));
                            } else {
                                attron(COLOR_PAIR(color_pair_odd));
                            }
                        } else {
                            // Do raio 16 ao 20: Mantém a lógica original baseada nas cores dos signos
                            int sign = (int)(cusps[j] / 30);
                            int degree = (int)fmod(cusps[j], 30);
                            if (sign % 2 == 1 && degree > 0) {
                                attron(COLOR_PAIR(1));                            
                            }
                            else if (sign % 2 == 1 && degree == 0) {
                                attron(COLOR_PAIR(1));                            
                            }
                            else if (sign % 2 == 0 && degree > 0) {
                                attron(COLOR_PAIR(46));                            
                            }
                            else {
                                attron(COLOR_PAIR(46));
                            }
                        }
                        
                        // 2. DESENHO DOS CARACTERES DOS EIXOS
                        if (j == 1 || j == 4 || j == 7 || j == 10) {            
                            if (angle <= -1.79) {
                                safe_mvprintw_clip(y, x, "⧹");  
                            } else if (angle <= -1.35 || (angle >= 4.5 && angle < 4.93)) {
                                safe_mvprintw_clip(y, x-1, "▕▎");  
                            // } else if (angle < -1.0 || angle >= -1.1) {
                            //     safe_mvprintw_clip(y, x, "⧸");
                            } else if (angle <= -0.8 || angle >= 4.93) {
                                safe_mvprintw_clip(y, x, "⧸");  
                            } else if (angle <= -0.2) {
                                safe_mvprintw_clip(y, x, "▄▀");  
                            } else if (angle <= 0.2) {
                                safe_mvprintw_clip(y-1, x, "▁▁");
                                if (regiao_interna) {
                                    if (j % 2 == 0) {
                                        attroff(COLOR_PAIR(color_pair_even));
                                        attron(COLOR_PAIR(color_pair_odd));
                                    } else {
                                        attroff(COLOR_PAIR(color_pair_odd));
                                        attron(COLOR_PAIR(color_pair_even));
                                    }
                                } else {
                                    int sign = (int)(cusps[j] / 30);
                                    int degree = (int)fmod(cusps[j], 30);
                                    if (sign % 2 == 1 && degree > 0) {
                                        attroff(COLOR_PAIR(46)); 
                                        attron(COLOR_PAIR(1));                            
                                    }
                                    else if (sign % 2 == 1 && degree == 0) {
                                        attroff(COLOR_PAIR(1)); 
                                        attron(COLOR_PAIR(46));                            
                                    }
                                    else if (sign % 2 == 0 && degree > 0) {
                                        attroff(COLOR_PAIR(1)); 
                                        attron(COLOR_PAIR(46));                            
                                    }
                                    else {
                                        attroff(COLOR_PAIR(46)); 
                                        attron(COLOR_PAIR(1));
                                    }
                                }
                                safe_mvprintw_clip(y,   x, "▔▔");
                            } else if (angle <= 0.95) {
                                safe_mvprintw_clip(y, x, "▀▄"); 
                            // } else if (angle < 1.35) {
                            //     safe_mvprintw_clip(y, x, "⧹");  
                            } else if (angle < 1.35) {
                                safe_mvprintw_clip(y, x, "⧹"); 
                            } else if (angle < 1.79) {
                                safe_mvprintw_clip(y, x, "▕▎");                            
                            } else if (angle < 2.30) {
                                safe_mvprintw_clip(y, x, "⧸");  
                            } else if (angle < 2.99) {
                                safe_mvprintw_clip(y, x, "▄▀");  
                            } else if (angle <= 3.25) {
                                if (regiao_interna) {
                                    if (j % 2 == 0) {
                                        attroff(COLOR_PAIR(color_pair_even));
                                        attron(COLOR_PAIR(color_pair_odd));
                                    } else {
                                        attroff(COLOR_PAIR(color_pair_odd));
                                        attron(COLOR_PAIR(color_pair_even));
                                    }
                                } else {
                                    int sign = (int)(cusps[j] / 30);
                                    int degree = (int)fmod(cusps[j], 30);
                                    if (sign % 2 == 1 && degree > 0) {
                                        attroff(COLOR_PAIR(46)); 
                                        attron(COLOR_PAIR(1));                            
                                    }
                                    else if (sign % 2 == 1 && degree == 0) {
                                        attroff(COLOR_PAIR(1)); 
                                        attron(COLOR_PAIR(46));                            
                                    }
                                    else if (sign % 2 == 0 && degree > 0) {
                                        attroff(COLOR_PAIR(1)); 
                                        attron(COLOR_PAIR(46));                            
                                    }
                                    else {
                                        attroff(COLOR_PAIR(46)); 
                                        attron(COLOR_PAIR(1));
                                    }
                                }
                                safe_mvprintw_clip(y,   x, "▁▁");
                                if (regiao_interna) {
                                    if (j % 2 == 0) {
                                        attroff(COLOR_PAIR(color_pair_odd));
                                        attron(COLOR_PAIR(color_pair_even));
                                    } else {
                                        attroff(COLOR_PAIR(color_pair_even));
                                        attron(COLOR_PAIR(color_pair_odd));                                        
                                    }
                                }
                                else {
                                    int sign = (int)(cusps[j] / 30);
                                    int degree = (int)fmod(cusps[j], 30);
                                    if (sign % 2 == 1 && degree > 0) {
                                        attroff(COLOR_PAIR(46));  
                                        attron(COLOR_PAIR(1));                              
                                    }
                                    else if (sign % 2 == 1 && degree == 0) {
                                        attroff(COLOR_PAIR(46)); 
                                        attron(COLOR_PAIR(1));                            
                                    }
                                    else if (sign % 2 == 0 && degree > 0) {
                                        attroff(COLOR_PAIR(1)); 
                                        attron(COLOR_PAIR(46));                            
                                    }
                                    else {
                                        attroff(COLOR_PAIR(1)); 
                                        attron(COLOR_PAIR(46));
                                    }
                                }
                                safe_mvprintw_clip(y+1, x, "▔▔");
                            } else if (angle <= 4.1) {
                                safe_mvprintw_clip(y, x, "▀▄");  
                            } else {
                                safe_mvprintw_clip(y, x, "⧹"); 
                            }
                        }

                        // Desativa todos os possíveis pares de cores utilizados para evitar vazamento de atributos
                        attroff(COLOR_PAIR(1) | COLOR_PAIR(46) | COLOR_PAIR(color_pair_even) | COLOR_PAIR(color_pair_odd));
                    }                
                }
            }
        }
    }
    attroff(A_BOLD);     
}


void draw_day_hour_regents(int week_day, int planetary_hour, int display_center_y, int display_center_x, 
                           float current_scale, float aspect_ratio) {

    float radius = 4.0 * current_scale;

    float angle = -150 * PI / 180.0;
    int y = (int)(display_center_y + radius * sin(angle));
    int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));

    if (y >= 0 && y < LINES && x >= 0 && x < COLS) {    
        int day_regent = get_hour_regent(week_day, (MAPA_DIURNO_CIVIL)?0:12);
        int hour_regent = get_hour_regent(week_day, planetary_hour);

        for (int j = 0; j < 6; j++) {
            if (y >= 0 && y < LINES && x >= 0 && x < COLS) {   
                if (day_regent == PH_SOL) {
                    safe_mvprintw_clip(y + j - 1, x + 2, sol_ascii[j]);
                }
                else if (day_regent == PH_LUNA) {
                    safe_mvprintw_clip(y + j - 1, x + 2, lua_ascii[j]);
                }
                else if (day_regent == PH_MERCURY) {
                    safe_mvprintw_clip(y + j - 1, x + 2, mercury_ascii[j]);
                }
                else if (day_regent == PH_VENUS) {
                    safe_mvprintw_clip(y + j - 1, x + 2, venus_ascii[j]);
                }
                else if (day_regent == PH_MARS) {
                    safe_mvprintw_clip(y + j - 1, x + 2, marte_ascii[j]);
                }
                else if (day_regent == PH_JUPITER) {
                    safe_mvprintw_clip(y + j - 1, x + 2, jupiter_ascii[j]);
                }
                else if (day_regent == PH_SATURN) {
                    safe_mvprintw_clip(y + j - 1, x + 2, saturno_ascii[j]);
                }

                if (hour_regent == PH_SOL) {
                    safe_mvprintw_clip(y + j - 1, x + 8, sol_ascii[j]);
                }
                else if (hour_regent == PH_LUNA) {
                    safe_mvprintw_clip(y + j - 1, x + 8, lua_ascii[j]);
                }
                else if (hour_regent == PH_MERCURY) {
                    safe_mvprintw_clip(y + j - 1, x + 8, mercury_ascii[j]);
                }
                else if (hour_regent == PH_VENUS) {
                    safe_mvprintw_clip(y + j - 1, x + 8, venus_ascii[j]);
                }
                else if (hour_regent == PH_MARS) {
                    safe_mvprintw_clip(y + j - 1, x + 8, marte_ascii[j]);
                }
                else if (hour_regent == PH_JUPITER) {
                    safe_mvprintw_clip(y + j - 1, x + 8, jupiter_ascii[j]);
                }
                else if (hour_regent == PH_SATURN) {
                    safe_mvprintw_clip(y + j - 1, x + 8, saturno_ascii[j]);
                }
            }
        }
    }
}


// Helper function to draw zodiac signs
void draw_zodiac_signs(int display_center_y, int display_center_x, 
                      float current_scale, float aspect_ratio, int n, int asc) {
    
    
    double radius = 17.0 * current_scale;
    int offset = 0 * n;    
    
    for (int i = 75 + 270 + asc, k = 0; i < 435 + 270 + asc; i += 30, k++) {
        double angle = i * PI / 180.0;
        int y = (int)(display_center_y + radius * sin(angle));
        int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
        
        int ang_nc = normalize360(i);
        int y_pad = (ang_nc >= 30 && ang_nc <= 150) ? 0 : ((ang_nc >= 205 && ang_nc <= 335) ? 1 : 0);
        int x_pad = (ang_nc >= 30 && ang_nc <= 150) ? 0 : ((ang_nc >= 285 || (ang_nc >= 0 && ang_nc <= 80)) ? 1 : 0);

        for (int j = 1; j < 5; j++) {
            if (y >= 0 && y < LINES && x >= 0 && x < COLS) {
                if ( (k + offset) % 12 == 0 ) {
                    
                    //if (j == 0) continue;

                    attroff(A_DIM);
                    attron(COLOR_PAIR(44) | A_NORMAL);
                    safe_mvprintw_clip(y - 2 + j, x - 2, libra[j]);
                    attroff(COLOR_PAIR(44) | A_NORMAL);
                }
                else if ( (k + offset) % 12 == 1 ) {

                    //if (j == 0) continue;

                    attron(COLOR_PAIR(3));
                    safe_mvprintw_clip(y - 2 + j, x - 2, virgo[j]);
                    attroff(COLOR_PAIR(3));
                }
                else if ( (k + offset) % 12 == 2 ) {
                    attron(COLOR_PAIR(42) | A_BOLD);
                    safe_mvprintw_clip(y - 3 + y_pad + j, x - 2, leo[j]);
                    attroff(COLOR_PAIR(42) | A_BOLD);
                }
                else if ( (k + offset) % 12 == 3 ) {

                    //if (j == 0) continue;

                    attron(COLOR_PAIR(5) | A_NORMAL);
                    safe_mvprintw_clip(y - 2 + j, x - 2, cancer[j]);
                    attroff(COLOR_PAIR(5) | A_NORMAL);
                }
                else if ( (k + offset) % 12 == 4 ) {
                    attroff(A_DIM);
                    attron(COLOR_PAIR(44) | A_NORMAL);
                    safe_mvprintw_clip(y - 3 + y_pad + j, x - 2, gemini[j]);
                    attroff(COLOR_PAIR(44) | A_NORMAL);
                }
                else if ( (k + offset) % 12 == 5 ) {
                    attron(COLOR_PAIR(3));
                    safe_mvprintw_clip(y - 3 + y_pad + j, x - 2, taurus[j]);
                    attroff(COLOR_PAIR(3));
                }
                else if ( (k + offset) % 12 == 6 ) {

                    //if (j == 0) continue;

                    attron(COLOR_PAIR(42) | A_BOLD);
                    safe_mvprintw_clip(y - 2 + j, x - 2, aries[j]);
                    attroff(COLOR_PAIR(42) | A_BOLD);
                }
                else if ( (k + offset) % 12 == 7 ) {
                    attron(COLOR_PAIR(5) | A_NORMAL);
                    safe_mvprintw_clip(y - 3 + y_pad + j, x - 2, pisces[j]);
                    attroff(COLOR_PAIR(5) | A_NORMAL);
                }
                else if ( (k + offset) % 12 == 8 ) {

                    //if (j == 0) continue;

                    attroff(A_DIM);
                    attron(COLOR_PAIR(44) | A_NORMAL);
                    safe_mvprintw_clip(y - 2 + j, x - 2, aquarius[j]);
                    attroff(COLOR_PAIR(44) | A_NORMAL);
                }
                else if ( (k + offset) % 12 == 9 ) {

                    //if (j == 0) continue;

                    attron(COLOR_PAIR(3));
                    safe_mvprintw_clip(y - 2 + j, x - 2, capricorn[j]);
                    attroff(COLOR_PAIR(3));
                }
                else if ( (k + offset) % 12 == 10 ) {
                    attron(COLOR_PAIR(42) | A_BOLD);
                    safe_mvprintw_clip(y - 3 + y_pad + j, x - 2 + x_pad, sagittarius[j]);
                    attroff(COLOR_PAIR(42) | A_BOLD);
                }
                else if ( (k + offset) % 12 == 11 ) {

                    //if (j == 0) continue;

                    attron(COLOR_PAIR(5) | A_NORMAL);
                    safe_mvprintw_clip(y - 2 + j, x - 2, scorpio[j]);
                    attroff(COLOR_PAIR(5) | A_NORMAL);
                }
            }
        }
    }
}

void draw_decans(int display_center_y, int display_center_x, 
                 float current_scale, float aspect_ratio, int n, int asc) {
    
    float radius = 19.0 * current_scale;
    (void)n;    
    
    for (int i = -175 + asc, k = 0; i < 185 + asc; i += 10, k++) {
        
        float angle = i * PI / 180.0;
        int y = (int)(display_center_y + radius * sin(angle));
        int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
                
        if (y >= 0 && y < LINES && x >= 0 && x < COLS) {
            int sign = k / 3;

            if (sign % 2 == 0) attron(COLOR_PAIR(65) | FLAGS | A_BOLD);
            else attron(COLOR_PAIR(66) | FLAGS | A_BOLD);
            
            safe_mvprintw_clip(y, x, planet_regent_symbols[decans_to_print[(k) % 36]]);

            if (sign % 2 == 0) attroff(COLOR_PAIR(65) | FLAGS | A_BOLD);
            else attroff(COLOR_PAIR(66) | FLAGS | A_BOLD);
        }        
    }
}


void draw_terms(int radius_multiplier, int object_count, 
                Termo t[12][5], 
                int display_center_y, int display_center_x, 
                float current_scale, float aspect_ratio, int asc) {
    
    
    float radius = radius_multiplier * current_scale;
    int steps = 360;

    int longitudes[object_count];
    int counter = 0;

    char text[object_count][10];

    for (int k = 0; k < 12; k++) {
        for (int l = 0; l < 5; l++) {
            longitudes[counter] = t[k][l].grau_limite;
            snprintf(text[counter], 10, "%s", planet_regent_symbols[t[k][l].regente]);
            counter++;
        }
    }

    for (int i = 0; i < steps; i++) {
        float angle = i * PI / 180.0;
        int y = (int)(display_center_y + radius * sin(angle));
        int x = (int)(display_center_x + aspect_ratio * radius * cos(angle));
        
        if (y >= 0 && y < LINES && x >= 0 && x < COLS) {    
            for (int j = 0; j < object_count; j++) {
                if (i == (180 - (longitudes[j] - asc) % 360) || 
                    i == (180 - (longitudes[j] - asc) % 360) + 360|| 
                    i == (180 - (longitudes[j] - asc) % 360) - 360) {

                    int sign = (longitudes[j]) / 30 + 1;
                    if (sign % 2 == 0) attron(COLOR_PAIR(65) | FLAGS | A_BOLD);
                    else attron(COLOR_PAIR(66) | FLAGS | A_BOLD);
                    
                    safe_mvprintw_clip(y, x , text[j]);

                    if (sign % 2 == 0) attroff(COLOR_PAIR(65) | FLAGS | A_BOLD);
                    else attroff(COLOR_PAIR(66) | FLAGS | A_BOLD);
                                    
                }
            }
        }
    }
}



void draw_chart(int center_y, int center_x, int max_y, int max_x, float aspect_ratio, float zoom_factor, float pan_x, float pan_y, 
                int n, struct tm *local_time, int tipo_time, double lat, double lon, double elev, double tz_offset,
                PlotObject *plots, double *cusps, int sanYear, int sanMon, int sanDay, double sanHour, 
                char *sunrise_time, char *sunset_time, char *next_sunrise_time, char *city, const char *country, 
                double daytime_hour, double nighttime_hour, int week_day, int planetary_hour, 
                const char* phase, bool dark_mode, bool animated, int anim_interval, bool mapa_retorno, TipoChart tipo_chart,
                char *chart_name, char house_system, int gender_id, bool house_div, int last_hr, int last_min, double last_sec, bool show_dec, Termo terms[12][5], bool show_terms, int gregflag, char *eclipse_mapa_string) {
    
    int object_diff = 0;
    if (show_modern_planets) {
        object_diff = 0;
    }
    else {
        object_diff = 3;
    }
    


    erase();


   
        
    // Determine the maximum possible radius that fits in the terminal
    float max_r_y = (max_y / 2.0) - 0.0;
    float max_r_x = (max_x / 2.0) / aspect_ratio;
    
    float base_radius = (max_r_y < max_r_x) ? max_r_y : max_r_x;

    //Radius 20 as the reference for scaling
    float scale = base_radius / 20.0;
    
    // Apply zoom to the scale
    float current_scale = scale * zoom_factor;
    
    // Apply panning to center coordinates
    int display_center_y = center_y + (int)(pan_y * current_scale);
    int display_center_x = center_x + (int)(pan_x * current_scale);

    char *house_system_name;    
    get_house_system_name(house_system, &house_system_name);

    
    attron(A_BOLD | A_REVERSE);
    mvprintw(0, 1, "%s ", chart_name);
    attroff(A_BOLD);
    
    wprintw(stdscr, "(%s)", (gender_id == 1)?_("Masculine"):((gender_id == 2)?_("Feminine"):_("Neuter")));

    attroff(A_REVERSE);

    int col_fechar = getmaxx(stdscr) - 3;

    mvwprintw(stdscr, 0, col_fechar, "[");
    mvwprintw(stdscr, 0, col_fechar + 2, "]");

    wattron(stdscr, A_BOLD);
    mvwprintw(stdscr, 0, col_fechar + 1, "✖");
    wattroff(stdscr, A_BOLD);

    if (tipo_chart == RADIX) {
        wattron(stdscr, COLOR_PAIR(60) | A_ITALIC);
    } else if (tipo_chart == SOLAR_RETURN) {
        wattron(stdscr, COLOR_PAIR(61) | A_ITALIC);
    } else if (tipo_chart == SYZYGY) {
        wattron(stdscr, COLOR_PAIR(96) | A_ITALIC);
    }
    mvwprintw(stdscr, 0, col_fechar - 19, "MorceNOX™ ASTRO");
    wattroff(stdscr, COLOR_PAIR(60) | COLOR_PAIR(61) | COLOR_PAIR(96) | A_ITALIC);
    
    
    if (zoom_factor <= 1.5) {
        attron(A_BOLD);
        mvprintw(1, 1, "%02d/%02d/%04d %02d:%02d:%02d %s%s, %s", local_time->tm_mday, local_time->tm_mon + 1, local_time->tm_year + 1900, (local_time->tm_hour), local_time->tm_min, local_time->tm_sec, (gregflag == SE_JUL_CAL)?_("(Jul) "):"", (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")), str_dow(local_time->tm_wday));
        attroff(A_BOLD);

        if (tipo_chart == RADIX) {
            attron(A_BLINK | COLOR_PAIR(88));
        } else if (tipo_chart == SOLAR_RETURN) {
            attron(A_BLINK | COLOR_PAIR(89));
        } else if (tipo_chart == SYZYGY) {
            attron(A_BLINK | COLOR_PAIR(98));
        }        
        mvprintw(2, 1, " %s ", eclipse_mapa_string);
        
        attroff(A_BLINK | COLOR_PAIR(88) | COLOR_PAIR(98) | COLOR_PAIR(89));
        

        // attron(A_ITALIC);
        // mvprintw(2, 1, "%s", (gregflag == SE_JUL_CAL)?_("(Julian Calendar)"):"");
        // attroff(A_ITALIC);

        mvprintw(3, 1, "%s / %s (%.4f)", city, country, tz_offset);
        mvprintw(4, 1, _("Lat: %.4f / Lon: %.4f / Elev: %.1f"), lat, lon, elev);

        attron(A_BOLD);
        mvprintw(6, 1, "%s: %s ", _("Sunrise"), sunrise_time);
        mvprintw(7, 1, "%s: %s ", _(" Sunset"), sunset_time);
        mvprintw(8, 1, "%s: %s ", _("Next Sunrise"), next_sunrise_time);
        attroff(A_BOLD);

        Hora hd = get_fmt_hour(daytime_hour);
        Hora hn = get_fmt_hour(nighttime_hour);

        mvprintw(9, 1,  "%s: %.4f (%02d:%02d:%02d)", _("  Hour (Day)"), daytime_hour, hd.hora, hd.min, hd.sec);
        mvprintw(10, 1, "%s: %.4f (%02d:%02d:%02d)", _("Hour (Night)"), nighttime_hour, hn.hora, hn.min, hn.sec);
        mvprintw(12, 1, "%s: %s", _("Houses"), house_system_name);

        Hora hs = get_fmt_hour(sanHour);
        
        mvprintw(2, max_x - 42, "%s %s %02d/%02d/%04d %02d:%02d:%02d %s%s", _("Syzygy"), plots[P_SAN - object_diff].object, sanDay, sanMon, sanYear, hs.hora, hs.min, hs.sec, (gregflag == SE_JUL_CAL)?_("(Jul) "):"", (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));
        mvprintw(3, max_x - 35, "%s: %s", _("Moon Phase"), phase);
        mvprintw(5, max_x - 35, "%s %s(%d)/%s(%d): %s / %s", _("Planetary"), (MAPA_DIURNO_CIVIL)?_("Day"):_("Night"), week_day, _("Hour"), planetary_hour, planet_regent_symbols[get_hour_regent(week_day - 1, (MAPA_DIURNO_CIVIL)?0:12)], planet_regent_symbols[get_hour_regent(week_day - 1, planetary_hour - 1)]);
        
        mvprintw(7, max_x - 24, "%s: %02d:%02d:%02.0f", _("Sun Clock"), last_hr, last_min, last_sec);
        

        if (mapa_retorno) {
            mvprintw(LINES - 4, 1, _("Radix Confrontation: C | Annual Transits: T "));
            mvprintw(LINES - 3, 1, _("Anim: A | Parts SR/Radix: P | Stars Activ: O ")); 
        }
        else {
            mvprintw(LINES - 3, 1, _("Anim: A ␣  | Menu: M "));
        }
        mvprintw(LINES - 2, 1,       "Zoom: + -  | Pan: ←↓→↑ 🖰| Reset: R ");
        mvprintw(LINES - 1, 1, _("Aspect: / *| Speed: ]/[ | Quit: Q "));
        
        attron(COLOR_PAIR(26) | A_BOLD);
        mvprintw(LINES - 6, max_x - 17, _("[    MENU    ]"));
        attroff(COLOR_PAIR(26) | A_BOLD);


        if (tipo_chart == RADIX) {
            attron(COLOR_PAIR(55));
        } else if (tipo_chart == SOLAR_RETURN) {
            attron(COLOR_PAIR(56));
        } else if (tipo_chart == SYZYGY) {
            attron(COLOR_PAIR(97));
        }
        
        mvprintw(LINES - 6, max_x - 3, "▖");
        mvprintw(LINES - 5, max_x - 16,    "▀▀▀▀▀▀▀▀▀▀▀▀▀▘");
        
        wattroff(stdscr, COLOR_PAIR(55) | COLOR_PAIR(56) | COLOR_PAIR(97));
        
        if (tipo_chart == RADIX) {
            attron(COLOR_PAIR(60));
        } else if (tipo_chart == SOLAR_RETURN) {
            attron(COLOR_PAIR(61));
        } else if (tipo_chart == SYZYGY) {
            attron(COLOR_PAIR(96));
        }
        
        mvwprintw(stdscr, 0, col_fechar - 19, "MorceNOX™ ASTRO");
        wattroff(stdscr, COLOR_PAIR(60) | COLOR_PAIR(61) | COLOR_PAIR(96) | A_ITALIC);

        mvprintw(LINES - 4, max_x - 42, _(" Action: F1..F12, 0..9, I,X,L,V,S,F,Y,E,Z "));
        mvprintw(LINES - 3, max_x - 38, _(" Houses: H | Terms: B | Decans: D "));
        mvprintw(LINES - 2, max_x - 32, "%s%.4f",_("      Aspect Ratio: "), aspect_ratio);

        if (animated) {
            attron(A_BLINK);
        }
        mvprintw(LINES - 1, max_x - 48, "%s", (animated) ? _("▶️  Running") : _("⏸️  Stopped"));

        if (animated) {
            attroff(A_BLINK);
        }
    }
    else {
        attron(A_BOLD);
        mvprintw(LINES - 1, 1, "%02d/%02d/%04d %02d:%02d:%02d %s%s, %s", local_time->tm_mday, local_time->tm_mon + 1, local_time->tm_year + 1900, (local_time->tm_hour), local_time->tm_min, local_time->tm_sec, (gregflag == SE_JUL_CAL)?_("(Jul) "):"", (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")), str_dow(local_time->tm_wday));
        attroff(A_BOLD);
    }
    mvprintw(LINES - 1, max_x - 31, "%s: %5d s", _("Speed Animation"), anim_interval);

    if (zoom_factor <= 1.5) {
        attron(A_BOLD);
        for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
            int sign = (int)floor(plots[i].longitude / 30);
            int degree = (int)fmod(plots[i].longitude, 30);
            int min = (int)round((plots[i].longitude - (int)plots[i].longitude) * 60);

            if (min >= 60) {
                min = 0;
                degree++;
                if (degree >= 30) {
                    degree = 29;
                    min = 59;
                }
            }

            const char *sign_str = get_sign(sign);
            
            if (get_visual_width(plots[i].object) == 1) {
                mvprintw(12 + i, COLS - 21, "%2s → %2d°%s%02d' %1s %s", plots[i].object, degree, sign_str, min, plots[i].retrograde, plots[i].house);
            }
            else if (get_visual_width(plots[i].object) == 2) {
                mvprintw(12 + i, COLS - 22, "%2s → %2d°%s%02d' %1s %s", plots[i].object, degree, sign_str, min, plots[i].retrograde, plots[i].house);
            }
            else {
                mvprintw(12 + i, COLS - 21, "%2s → %2d°%s%02d' %1s %s", plots[i].object, degree, sign_str, min, plots[i].retrograde, plots[i].house);
            }
        }
        attroff(A_BOLD);
    }
    wnoutrefresh(stdscr);
    
    if (zoom_factor <= 1.5) {
        attron(A_BOLD);
        for (int j = 1; j <= 12; j++) {
            int sign = (int)floor(cusps[j] / 30);
            int degree = (int)fmod(cusps[j], 30);
            int min = (int)round((cusps[j] - (int)cusps[j]) * 60);

            if (min >= 60) {
                min = 0;
                degree++;
                if (degree >= 30) {
                    degree = 29;
                    min = 59;
                }
            }

            const char *sign_str = get_sign(sign);

            mvprintw(13 + j, 2, "%s %2d: %2d°%s%02d'", _("House"), j, degree, sign_str, min);
        }

        attroff(A_BOLD);

        int add_n = 0;
        if (mapa_retorno) add_n = 0;

        for (int i = 0; i < 5; i++) {
            if (MAPA_DIURNO_CIVIL) {
                mvprintw(LINES - (10 + add_n) + i, 7, "%s", sol_ascii[i]);
            } else {
                mvprintw(LINES - (10 + add_n) + i, 7, "%s", lua_ascii[i]);
            }
        }
        
    }
    wnoutrefresh(stdscr);

    // attron(COLOR_PAIR(9));
    // draw_circle_outline(display_center_y, display_center_x + 2, 20, aspect_ratio, current_scale, L"   ");
    // attroff(COLOR_PAIR(9));
    
    
    // shadow
    if (mapa_retorno) attron(COLOR_PAIR(56));
    else attron(COLOR_PAIR(55));
    draw_circle_filled(display_center_y + 2, display_center_x + 2 * current_scale, 20, aspect_ratio, current_scale, L"▒▒");
    draw_circle_points(display_center_y + 3, display_center_x + 2 * current_scale, 18, aspect_ratio, current_scale, L"▒▒▒▒▒");
    draw_circle_points(display_center_y + 2, display_center_x + 2 * current_scale, 19, aspect_ratio, current_scale, L"▒▒▒▒");
    draw_circle_points(display_center_y + 1, display_center_x + 1 * current_scale, 20, aspect_ratio, current_scale, L"▒▒▒▒");
    if (mapa_retorno) attroff(COLOR_PAIR(56));
    else attroff(COLOR_PAIR(55));
    wnoutrefresh(stdscr);

    // Draw the outer circle filled
    //attron(COLOR_PAIR(19) | FLAGS);
    //draw_circle_filled(display_center_y, display_center_x, 6, aspect_ratio, current_scale, L" ");
    //draw_circle_points(display_center_y, display_center_x, 7, aspect_ratio, current_scale, L" ");
    //draw_circle_points(display_center_y, display_center_x, 6, aspect_ratio, current_scale, L" ");
    //attroff(COLOR_PAIR(19) | FLAGS);
       
    
    if (dark_mode) attron(COLOR_PAIR(52) | FLAGS); else attron(COLOR_PAIR(1));
    draw_circle_points(display_center_y, display_center_x, 20, aspect_ratio, current_scale, L"▒");  // ▓
    if (dark_mode) attroff(COLOR_PAIR(52) | FLAGS);
    wnoutrefresh(stdscr);

    //Draw the outer boundary using a light shade block
    // int asc = (int)cusps[1];
    // if (dark_mode) attron(COLOR_PAIR(19) | FLAGS); else attron(COLOR_PAIR(34) | FLAGS);
    // for (float r = 8.0 * current_scale; r <= 19.5 * current_scale; r += current_scale) {
    //     for (int i = -60 + asc; i < 300 + asc; i += 30) {
    //         float angle = i * PI / 180.0;
    //         int y = (int)(display_center_y + r * sin(angle));
    //         int x = (int)(display_center_x + aspect_ratio * r * cos(angle));
            
    //         if (y >= 0 && y < LINES && x >= 0 && x < COLS) {                
    //             mvaddwstr(y, x, L"░");
    //         }
    //     }
    // }
    // if (dark_mode) attroff(COLOR_PAIR(19) | FLAGS); else attroff(COLOR_PAIR(34) | FLAGS);
    
    double asc = cusps[1];
   
    int par_tom_A = dark_mode ? 1 : 1; 
    int par_tom_B = dark_mode ? 46 : 46; 

    // Camada de Fundo: Desenha as fatias primeiro
    
    for (double i = 0.0; i < 360.0; i += 0.25) {
        for (double r = 15.0 * current_scale; r <= 19.95 * current_scale; r += 0.25) {        
            int indice_relativo = (int)floor(i);
            int numero_da_fatia = indice_relativo / 30; 

            if (numero_da_fatia % 2 == 1) {
                attroff(COLOR_PAIR(par_tom_B));
                attron(COLOR_PAIR(par_tom_A));
            } else {
                attroff(COLOR_PAIR(par_tom_A));
                attron(COLOR_PAIR(par_tom_B));
            }

            double angle = normalize360(180.0 - i + asc) * PI / 180.0;
            int y = (int)(display_center_y + r * sin(angle));
            int x = (int)(display_center_x + aspect_ratio * r * cos(angle));
            
            if (y >= 0 && y < LINES && x >= 0 && x < COLS) {                
                //if (((normalize360(i) >= 255.0 && normalize360(i) <= 285.0) || (normalize360(i) >= 75.0 && normalize360(i) <= 105.0)) && r >= 17.0) {
                //    mvaddwstr(y, x, L"  ");
                //} else {
                    mvaddwstr(y, x, L" ");
                //}
            }
        }
    }

    attroff(COLOR_PAIR(par_tom_A) | COLOR_PAIR(par_tom_B) | FLAGS);
    wnoutrefresh(stdscr);
    //draw_houses_shaded(6.0, 15, cusps, 12, display_center_y, display_center_x, current_scale, aspect_ratio, 16, 47);
    draw_cusps_space(12, cusps, n, display_center_y, display_center_x, current_scale, aspect_ratio);



    draw_cusps_div_axis(12, cusps, n, display_center_y, display_center_x, current_scale, aspect_ratio, 16, 47);
    draw_cusps_div_shade(12, cusps, n, display_center_y, display_center_x, current_scale, aspect_ratio);
    wnoutrefresh(stdscr);
    
    if (house_div) {
        draw_cusps_div(12, cusps, n, display_center_y, display_center_x, current_scale, aspect_ratio);        
    }

    
                     

    // Draw zodiac signs
    draw_zodiac_signs(display_center_y, display_center_x, current_scale, aspect_ratio, n, (int)cusps[1]);
    
    if (show_dec) {
        draw_decans(display_center_y, display_center_x, current_scale, aspect_ratio, n, (int)cusps[1]);
    }

    if (show_terms) {
        Termo t[12][5];
        get_terms_longitude_to_print(terms, t);
        draw_terms(19, 60, t, display_center_y, display_center_x, current_scale, aspect_ratio, asc);
    }

    
    attron(COLOR_PAIR(53));
    draw_circle_filled(display_center_y, display_center_x, 6, aspect_ratio, current_scale, L" ");
    draw_day_hour_regents(week_day - 1, planetary_hour - 1, display_center_y, display_center_x, current_scale, aspect_ratio);
    attroff(COLOR_PAIR(53));

    if (dark_mode) attron(COLOR_PAIR(52) | FLAGS); else attron(COLOR_PAIR(1));
    draw_circle_points(display_center_y, display_center_x, 6, aspect_ratio, current_scale, L"▒");
    if (dark_mode) attroff(COLOR_PAIR(52) | FLAGS);
    wnoutrefresh(stdscr);

    // Draw house numbers
    draw_cusps(6, 12, cusps, n, display_center_y, display_center_x, current_scale, aspect_ratio);
    draw_cusps(20, 12, cusps, n, display_center_y, display_center_x, current_scale, aspect_ratio);
    
    
    // Draw all objects at different radii
    draw_objects_at_radius(14, NUM_OBJECTS - object_diff, plots, n, display_center_y, display_center_x, current_scale, aspect_ratio, asc, cusps);
    draw_objects_at_radius(12, NUM_OBJECTS - object_diff, plots, n, display_center_y, display_center_x, current_scale, aspect_ratio, asc, cusps);
    if (zoom_factor > 1.25) {
        draw_objects_at_radius(11, NUM_OBJECTS - object_diff, plots, n, display_center_y, display_center_x, current_scale, aspect_ratio, asc, cusps);
    }
    draw_objects_at_radius(10, NUM_OBJECTS - object_diff, plots, n, display_center_y, display_center_x, current_scale, aspect_ratio, asc, cusps);
    //draw_objects_at_radius(9, NUM_OBJECTS - object_diff, plots, n, display_center_y, display_center_x, current_scale, aspect_ratio, asc, cusps);
    draw_objects_at_radius(8, NUM_OBJECTS - object_diff, plots, n, display_center_y, display_center_x, current_scale, aspect_ratio, asc, cusps);
    
    free(house_system_name);
       
    wnoutrefresh(stdscr);
    doupdate();
    
}


int get_opposite_sign(int sign) {
    switch(sign) {
        case 0: return 6;
        case 1: return 7;
        case 2: return 8;
        case 3: return 9;
        case 4: return 10;
        case 5: return 11;
        case 6: return 0;
        case 7: return 1;
        case 8: return 2;
        case 9: return 3;
        case 10: return 4;
        case 11: return 5;
    }
    return -1;  
}


int get_sign_antiscium(int sign) {
    switch(sign) {
        case 0: return 5;
        case 1: return 4;
        case 2: return 3;
        case 3: return 2;
        case 4: return 1;
        case 5: return 0;
        case 6: return 11;
        case 7: return 10;
        case 8: return 9;
        case 9: return 8;
        case 10: return 7;
        case 11: return 6;
    }
    return -1;  
}


double get_antiscium_degree(double degree) {
    return 30.0 - degree;
}


char *get_sign(int n) {
    switch(n) {
        case 0: return "♈";
        case 1: return "♉";
        case 2: return "♊";
        case 3: return "♋";
        case 4: return "♌";
        case 5: return "♍";
        case 6: return "♎";
        case 7: return "♏";
        case 8: return "♐";
        case 9: return "♑";
        case 10: return "♒";
        case 11: return "♓";
    }
    return "";
}

char *get_sign_name(int n) {
    switch(n) {
        case 0: return _("Aries");
        case 1: return _("Taurus");
        case 2: return _("Gemini");
        case 3: return _("Cancer");
        case 4: return _("Leo");
        case 5: return _("Virgo");
        case 6: return _("Libra");
        case 7: return _("Scorpio");
        case 8: return _("Sagittarius");
        case 9: return _("Capricorn");
        case 10: return _("Aquarius");
        case 11: return _("Pisces");
    }
    return "";
}


// [CORRIGIDO] Calcula a Antíssia na Eclíptica (Eixo dos Solstícios)
double calcular_antiscia(double longitude_natal) {
    // A regra universal correta é 180 - Longitude Natal
    double antiscia = 180.0 - longitude_natal;
    
    // Normalização estrita para o círculo de 0 a 360 graus
    while (antiscia < 0.0)   antiscia += 360.0;
    while (antiscia >= 360.0) antiscia -= 360.0;
    
    return antiscia;
}

// [CORRIGIDO] Calcula a Contra-Antíssia na Eclíptica (Oposição da Antíssia)
double calcular_contra_antiscia(double longitude_natal) {
    // Como a Contra-Antíssia é a oposição (Antíssia + 180°), 
    // a fórmula direta simplificada é: 180 - Longitude + 180 = 360 - Longitude
    double contra_antiscia = 360.0 - longitude_natal;
    
    while (contra_antiscia < 0.0)   contra_antiscia += 360.0;
    while (contra_antiscia >= 360.0) contra_antiscia -= 360.0;
    
    return contra_antiscia;
}



char *get_sign_element(int n) {
    switch(n) {
        case 0: return "🜂";
        case 1: return "🜃";
        case 2: return "🜁";
        case 3: return "🜄";
        case 4: return "🜂";
        case 5: return "🜃";
        case 6: return "🜁";
        case 7: return "🜄";
        case 8: return "🜂";
        case 9: return "🜃";
        case 10: return "🜁";
        case 11: return "🜄";
    }
    return "";
}


char *get_sign_element_name(int n) {
    switch(n) {
        case 0: return _("Fire");
        case 1: return _("Earth");
        case 2: return _("Air");
        case 3: return _("Water");
        case 4: return _("Fire");
        case 5: return _("Earth");
        case 6: return _("Air");
        case 7: return _("Water");
        case 8: return _("Fire");
        case 9: return _("Earth");
        case 10: return _("Air");
        case 11: return _("Water");
    }
    return "";
}


bool mapa_diurno_civil() {
    return MAPA_DIURNO_CIVIL;
}

bool mapa_diurno_geometrico() {
    return MAPA_DIURNO_GEOMETRICO;
}

int diff_sign(int signA, int signB) {
    int diff = abs(signA - signB);

    if (diff > 6) {
        if (signB > signA) {
            diff = abs(signA + 12 - signB);
        }
        else {
            diff = abs(signB + 12 - signA);
        }
    }

    return diff;
}

double get_total_ponderado(double essential, double accidental) {
    double peso_essencial = 7.0;
    double peso_acidental = 3.0;

    double score_bruto = (essential * peso_essencial + accidental * peso_acidental) / (peso_essencial + peso_acidental);
    return score_bruto;
}

double get_total_normalized(double essential, double accidental) {
    
    double MIN_FIXO = -4.0;
    double MAX_FIXO = 10.0;

    double score_bruto = get_total_ponderado(essential, accidental);

    // Clampa os valores caso algum mapa extraordinário estoure os limites práticos
    if (score_bruto < MIN_FIXO) score_bruto = MIN_FIXO;
    if (score_bruto > MAX_FIXO) score_bruto = MAX_FIXO;

    // A régua de divisão agora tem SEMPRE o tamanho fixo de 14.0 pontos (10.0 - (-4.0))
    double nota_positiva = ((score_bruto - MIN_FIXO) / (MAX_FIXO - MIN_FIXO)) * 100.0;

    return (nota_positiva > 0.0) ? nota_positiva : 0.0;
}


double get_planet_force(int id, double total_normalized, double *weights) {
    return total_normalized * weights[id];
}



void calcular_forca_planetas(PlanetDignities *dig, int *resultado_strength, bool com_modernos) {
    int object_diff = com_modernos ? 0 : 3;

    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
        // if ((com_modernos && (i >= 14 && i <= 17)) || 
        //     (!com_modernos && (i >= 13 && i <= 14))) {
        //     resultado_strength[i] = 0; 
        //     continue;
        // }

        // SALVA A NOTA PURA (0 a 100) DIRETO NO ARRAY!
        double total_normalized = get_total_normalized(dig[i].essential, dig[i].accidental);
        resultado_strength[i] = (int)round(total_normalized); // Guarda a porcentagem (ex: 84 para Mercúrio)
    }
}





void display_planetary_energy_profile(PlotObject *plots, int *strength_planets) {
    
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 26;
    if (table_height > max_y - 2) table_height = max_y - 2; 
    int table_width = max_x - 40 > 90 ? max_x - 40 : 90;
    int start_y = (max_y - table_height) / 2;
    int start_x = (max_x - table_width) / 2;

    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    // Renderização da sombra padrão
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9));
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    box(table_win, 0, 0);
    wbkgd(table_win, COLOR_PAIR(13) | FLAGS);

    // Cabeçalho Fixo do Formulário
    wattron(table_win, A_BOLD);
    const char *title = _(" Planetary Energy Profile ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);



    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();
    
    // Colunas reposicionadas: Nome ganhou mais espaço (coluna 4 a 22)
    wattron(table_win, A_BOLD);

    mvwprintw(table_win, 2, 4, _("Planet               Bar Chart Representation                              Points"));
    //mvwprintw(table_win, 3, 2, "────────────────────────────────────────────────────────────────────────────────────────────────"); 
    
    wattron(table_win, COLOR_PAIR(6));
    wmove(table_win, 3, 2);
    whline(table_win, ACS_HLINE, table_width - 7);
    wattroff(table_win, COLOR_PAIR(6));
    
    wattroff(table_win, A_BOLD);

    wnoutrefresh(table_win);

    // 2. CRIAÇÃO DA PAD VIRTUAL DE ROLAGEM
    int max_linhas_dados_visiveis = table_height - 6; // Espaço útil físico na tela para as barras
    WINDOW *pad = newpad(40, table_width - 4); // Buffer abundante de 40 linhas verticais
    wbkgd(pad, COLOR_PAIR(13) | FLAGS);

    int object_diff = show_modern_planets ? 0 : 3;
    int row_pad = 0;

    // 3. PREENCHIMENTO DO CONTEÚDO DENTRO DA PAD
    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
        
        int aproveitamento_puro = strength_planets[i]; // Agora isso é a porcentagem pura (ex: 84)

        // 1. Definição de cores justa e democratizada (Mercúrio fica verde!)

        int cor = 90;

        if (aproveitamento_puro >= 65)      { wattron(pad, COLOR_PAIR(12) | A_BOLD); cor = 93;} // Verde
        else if (aproveitamento_puro >= 35) { wattron(pad, COLOR_PAIR(8) | A_BOLD); cor = 91;}  // Azul
        else                                { wattron(pad, COLOR_PAIR(11) | A_BOLD); cor = 92;} // Vermelho

        //if (aproveitamento_puro >= 65)      wattron(pad, COLOR_PAIR(12) | A_REVERSE);
        mvwprintw(pad, row_pad, 2, "  %s %-14s", plots[i].object, plots[i].object_name);
        //if (aproveitamento_puro >= 65)      wattroff(pad, A_REVERSE);

        // 2. O tamanho da barra continua respeitando o peso arquetípico do planeta!
        double weights[100];
        get_weights(weights, show_modern_planets);
        
        // Multiplica a nota pelo peso e divide por 10.0 para achar a força ponderada
        double forca_ponderada = ((double)aproveitamento_puro * weights[i]) / 10.0;
        int strength_pontos = (int)ceil(forca_ponderada);

        // Mapeia o tamanho visual da barra de blocos na tela
        // int num_blocos = (int)(forca_ponderada / 1.5);
        // if (num_blocos > 40) num_blocos = 40;
        // if (num_blocos < 1 && strength_pontos > 0) num_blocos = 1;

        //wmove(pad, row_pad, 23);
        // wattron(pad, A_UNDERLINE);
        // for (int b = 0; b < num_blocos; b++) wprintw(pad, "█");
        // wattroff(pad, COLOR_PAIR(12) | COLOR_PAIR(8) | COLOR_PAIR(11) | A_BOLD);

        // wattron(pad, COLOR_PAIR(10));
        // for (int c = 0; c < 40 - num_blocos; c++) wprintw(pad, "░");
        // wattroff(pad, COLOR_PAIR(10) | A_UNDERLINE);
        desenhar_barra_porcentagem(pad, row_pad, 23, (aproveitamento_puro), cor, 40);


        // Exibe os pontos ponderados reais na direita (Sol/Lua chegam a 50+, Mercúrio a 34)
        mvwprintw(pad, row_pad, 74, "[ %3d pts ]", strength_pontos);

        //if (row_pad > 0) {
            wattron(pad, COLOR_PAIR(10));
            //mvwprintw(pad, row_pad, 2, "────────────────────────────────────────────────────────────────────────────────────────────"); 
            wmove(pad, row_pad + 1, 2);
            whline(pad, ACS_HLINE, table_width - 10);
            wattroff(pad, COLOR_PAIR(10));        
        //    row_pad++;
        //}

        row_pad += 2;
    }

    // Rodapé fixo na janela principal
    mvwprintw(table_win, table_height - 1, 4, _("Press Q or ESC to return - Use [↓↑ / JK] to scroll"));

    // 5. MOTOR DE CONTROLE E TRAVAMENTO DE SCROLL AUTOMÁTICO
    int offset_y = 0;
    int max_scroll_y = row_pad - max_linhas_dados_visiveis;
    if (max_scroll_y < 0) max_scroll_y = 0;

    int altura_barra = max_linhas_dados_visiveis - 1;

    int flag = 0;
    if (DARK_MODE) flag |= A_DIM | A_REVERSE;
    wattron(table_win, COLOR_PAIR(28) | flag);
    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
    wattroff(table_win, COLOR_PAIR(28) | flag);
    wnoutrefresh(table_win);

    mvwaddstr(table_win, 3, table_width - 2, "▲");
    mvwaddstr(table_win, 4 + altura_barra, table_width - 2, "▼");
    
    pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);

    doupdate();

    keypad(table_win, TRUE);
    int ch;
    int running = 1;
    while ((ch = wgetch(table_win)) != 27 && ch != 'q' && ch != 'Q' && running) {
        switch (ch) {
            case KEY_UP: case 'k': case 'K':
                if (offset_y > 0) offset_y -= 2;
                break;
            case KEY_DOWN: case 'j': case 'J':
                if (offset_y < max_scroll_y) offset_y += 2;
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
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            running = 0;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(table_win) + (getmaxx(table_win) - 2);

                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Definição das posições verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                        int linha_seta_cima = 3;
                        int offset_inicio_barra = 3; 
                        int linha_seta_baixo = offset_inicio_barra + altura_barra + 1; // Linha logo após o canal

                        int max_scroll_y = row_pad - max_linhas_dados_visiveis;
                        if (max_scroll_y < 0) max_scroll_y = 0;

                        // ========================================================
                        // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                        // ========================================================
                        if (linha_clique_janela == linha_seta_cima) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (offset_y > 1) {
                                        offset_y -= 2;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                        wnoutrefresh(table_win);
                                        pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                        doupdate();
                                    }

                                    napms(80); // Velocidade confortável das setas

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
                        // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                        // ========================================================
                        else if (linha_clique_janela == linha_seta_baixo) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (offset_y < max_scroll_y - 1) {
                                        offset_y += 2;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                        wnoutrefresh(table_win);
                                        pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                        doupdate();
                                    } else {
                                        break;
                                    }

                                    napms(80);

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
                        // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                        // ========================================================
                        else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(table_win, TRUE);
                                                       
                            // Calcula de forma reversa a posição visual exata do indicador do trilho
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && (max_linhas_dados_visiveis) > 1) {
                                linha_trilho_atual = (offset_y * (altura_barra)) / max_scroll_y;
                            }
                            int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                            // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            int linha_inicial_mouse = linha_clique_janela;
                            int pad_line_pos_original = offset_y;

                            while (1) {
                                int novo_offset = offset_y;
                                int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                if (modo_arrasto_trilho) {
                                    // Arrasto relativo baseado na movimentação da mão
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if ((max_linhas_dados_visiveis - 1) > 0 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (altura_barra);
                                        novo_offset = pad_line_pos_original + delta_scroll;
                                    }
                                } else {
                                    // Clique absoluto fora do trilho (teleporte de página)
                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_linhas_dados_visiveis) {
                                        if ((max_linhas_dados_visiveis) > 1 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (altura_barra);
                                        }
                                    }
                                }

                                novo_offset = (novo_offset / 2) * 2;

                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (offset_y != novo_offset) {
                                    offset_y = novo_offset;
                                    
                                    // Redesenho imediato
                                    
                                    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                    wnoutrefresh(table_win);
                                    pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                    doupdate();
                                }
    
    
                                // Se for um clique estático fora do trilho, encerra o loop na hora
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }
                                napms(10); // Rastreamento fino de arrasto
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
                }
                break;
            }
            break;
        }
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(table_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
        wattroff(table_win, COLOR_PAIR(28) | flag);
        wnoutrefresh(table_win);
    
        // Atualiza os frames da PAD na tela após o movimento de subida/descida
        pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
        doupdate();
    }
        
    delwin(pad);
    delwin(shadow_win);
    delwin(table_win);
    
    touchwin(stdscr); 
    refresh();

    drag_and_drop_off();
}

void display_force(PlotObject *plots, PlanetDignities *dig, int *strength_planets) {
        
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 26;
    if (table_height > max_y - 2) table_height = max_y - 2; 
    int table_width = max_x - 40 > 90 ? max_x - 40 : 90;
    int start_y = (max_y - table_height) / 2;
    int start_x = (max_x - table_width) / 2;

    int object_diff = show_modern_planets ? 0 : 3;
    
    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9));
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    box(table_win, 0, 0);
    wbkgd(table_win, COLOR_PAIR(13) | FLAGS);
    
    const char *title = _(" Planetary Strength ");
    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);

    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 2, 4, _("Planet    Essential    Accidental        Score          Weight        Strength"));
    //mvwprintw(table_win, 3, 2, "──────────────────────────────────────────────────────────────────────────────────────────────────────"); 
    wattron(table_win, COLOR_PAIR(6));
    wmove(table_win, 3, 2);
    whline(table_win, ACS_HLINE, table_width - 7);
    wattroff(table_win, COLOR_PAIR(6));
    wattroff(table_win, A_BOLD);

    double weights[100];
    get_weights(weights, show_modern_planets);

    int max_linhas_dados_visiveis = table_height - 6;
    WINDOW *pad = newpad(40, table_width - 5);
    wbkgd(pad, COLOR_PAIR(13) | FLAGS);

    int row_pad = 0;
    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
                       
        /* CORREÇÃO 1: Captura o aproveitamento (0 a 100) direto do array reformulado */
        int aproveitamento_puro = strength_planets[i];

        /* CORREÇÃO 2: Aplica os mesmos filtros de cores tripartidos das barras (65% e 35%) */
        if (aproveitamento_puro >= 65) {
            wattron(pad, COLOR_PAIR(12) | A_BOLD);  // VERDE: Excelente! (Mercúrio brilha aqui)
        } else if (aproveitamento_puro >= 35) {
            wattron(pad, COLOR_PAIR(8) | A_BOLD);   // AZUL: Moderado
        } else {
            wattron(pad, COLOR_PAIR(11) | A_BOLD);  // VERMELHO: Crítico
        }

        /* CORREÇÃO 3: Calcula a força ponderada final em pontos para exibir na última coluna */
        double forca_ponderada = ((double)aproveitamento_puro * weights[i]) / 10.0;
        int strength_pontos = (int)ceil(forca_ponderada);

        // Impressão limpa alinhada por colunas fixas na PAD
        mvwprintw(pad, row_pad, 2, "  %s", plots[i].object);
        mvwprintw(pad, row_pad, 14, "%3d", dig[i].essential);
        mvwprintw(pad, row_pad, 27, "%3d", dig[i].accidental);
        
        /* Exibe a porcentagem pura (ex: 83.00) coletada do array */
        mvwprintw(pad, row_pad, 41, "%8.2f", (double)aproveitamento_puro);
        
        mvwprintw(pad, row_pad, 56, "%8.2f", weights[i]);
        
        /* Exibe a força ponderada calculada localmente (ex: 34 pontos para Mercúrio, 54 para Lua) */
        mvwprintw(pad, row_pad, 72, "%3d points", strength_pontos);
        
        wattroff(pad, COLOR_PAIR(12) | COLOR_PAIR(8) | COLOR_PAIR(11) | A_BOLD | A_REVERSE);

        //if (row_pad > 0) {
            wattron(pad, COLOR_PAIR(10));
            //mvwprintw(pad, row_pad, 2, "────────────────────────────────────────────────────────────────────────────────────────────────"); 
            wmove(pad, row_pad + 1, 2);
            whline(pad, ACS_HLINE, table_width - 10);
            wattroff(pad, COLOR_PAIR(10));        
        //}

        row_pad += 2;
    }

    mvwprintw(table_win, table_height - 1, 2, _("Press Q or ESC to return - [↓↑] to scroll"));

    int offset_y = 0;
    int max_scroll_y = row_pad - max_linhas_dados_visiveis;
    if (max_scroll_y < 0) max_scroll_y = 0;

    int altura_barra = max_linhas_dados_visiveis - 1;

    int flag = 0;
    if (DARK_MODE) flag |= A_DIM | A_REVERSE;
    wattron(table_win, COLOR_PAIR(28) | flag);
    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
    wattroff(table_win, COLOR_PAIR(28) | flag);
    wnoutrefresh(table_win);

    mvwaddstr(table_win, 3, table_width - 2, "▲");
    mvwaddstr(table_win, 4 + altura_barra, table_width - 2, "▼");
    
    pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);

    doupdate();

    keypad(table_win, TRUE);
    int ch;
    int running = 1;
    while ((ch = wgetch(table_win)) != 27 && ch != 'q' && ch != 'Q' && running) {
        switch (ch) {
            case KEY_UP: case 'k': case 'K':
                if (offset_y > 0) offset_y -= 2;
                break;
            case KEY_DOWN: case 'j': case 'J':
                if (offset_y < max_scroll_y) offset_y += 2;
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
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            running = 0;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(table_win) + (getmaxx(table_win) - 2);

                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Definição das posições verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                        int linha_seta_cima = 3;
                        int offset_inicio_barra = 3; 
                        int linha_seta_baixo = offset_inicio_barra + altura_barra + 1; // Linha logo após o canal

                        int max_scroll_y = row_pad - max_linhas_dados_visiveis;
                        if (max_scroll_y < 0) max_scroll_y = 0;

                        // ========================================================
                        // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                        // ========================================================
                        if (linha_clique_janela == linha_seta_cima) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (offset_y > 1) {
                                        offset_y -= 2;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                        wnoutrefresh(table_win);
                                        pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                        doupdate();
                                    }

                                    napms(80); // Velocidade confortável das setas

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
                        // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                        // ========================================================
                        else if (linha_clique_janela == linha_seta_baixo) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (offset_y < max_scroll_y - 1) {
                                        offset_y += 2;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                        wnoutrefresh(table_win);
                                        pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                        doupdate();
                                    } else {
                                        break;
                                    }

                                    napms(80);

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
                        // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                        // ========================================================
                        else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(table_win, TRUE);
                                                       
                            // Calcula de forma reversa a posição visual exata do indicador do trilho
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && (max_linhas_dados_visiveis) > 1) {
                                linha_trilho_atual = (offset_y * (altura_barra)) / max_scroll_y;
                            }
                            int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                            // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            int linha_inicial_mouse = linha_clique_janela;
                            int pad_line_pos_original = offset_y;

                            while (1) {
                                int novo_offset = offset_y;
                                int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                if (modo_arrasto_trilho) {
                                    // Arrasto relativo baseado na movimentação da mão
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if ((max_linhas_dados_visiveis - 1) > 0 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (altura_barra);
                                        novo_offset = pad_line_pos_original + delta_scroll;
                                    }
                                } else {
                                    // Clique absoluto fora do trilho (teleporte de página)
                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_linhas_dados_visiveis) {
                                        if ((max_linhas_dados_visiveis) > 1 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (altura_barra);
                                        }
                                    }
                                }

                                novo_offset = (novo_offset / 2) * 2;

                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (offset_y != novo_offset) {
                                    offset_y = novo_offset;
                                    
                                    // Redesenho imediato
                                    
                                    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                    wnoutrefresh(table_win);
                                    pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                    doupdate();
                                }
    
    
                                // Se for um clique estático fora do trilho, encerra o loop na hora
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }
                                napms(10); // Rastreamento fino de arrasto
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
                }
                break;
            }
            break;
        }
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(table_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
        wattroff(table_win, COLOR_PAIR(28) | flag);
        wnoutrefresh(table_win);
    
        // Atualiza os frames da PAD na tela após o movimento de subida/descida
        pnoutrefresh(pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
        doupdate();
    }
        
    delwin(pad);
    delwin(shadow_win);
    delwin(table_win);
    
    touchwin(stdscr); 
    refresh();

    drag_and_drop_off();
}



void display_dignities(PlotObject *plots, PlanetDignities *dig, int *strength_planets) {   

    // Create a new window for the table
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    // Calculate window size and position
    int table_height = 24;
    int table_width = max_x - 5;
    int start_y = (max_y - table_height) / 2;
    int start_x = 2;

    int object_diff;
    if (show_modern_planets) {
        object_diff = 0;
    } else {
        object_diff = 3;
    }
    
    // Create window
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
    const char *title = _(" Accidental Dignities ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);


    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    wattron(table_win, A_BOLD);

    mvwprintw(table_win, 2, 2, _("Object"));
    mvwprintw(table_win, 2, 10, _("Position"));
    mvwprintw(table_win, 2, 25, _("Ess"));
    mvwprintw(table_win, 2, 30, _("Acc"));
    mvwprintw(table_win, 2, 36, _("Mov"));
    mvwprintw(table_win, 2, 41, _("Speed"));
    mvwprintw(table_win, 2, 48, _("House"));
    mvwprintw(table_win, 2, 55, _("State / Conditions"));
    mvwprintw(table_win, 2, 102, _("Aspects (B/M)"));
    mvwprintw(table_win, 2, 127, "Hayz");
    //mvwprintw(table_win, 2, 120, _("Mut.Rec"));
    wattroff(table_win, A_BOLD);

    wattron(table_win, COLOR_PAIR(13));
    wmove(table_win, 3, 2);
    whline(table_win, ACS_HLINE, table_width - 5);
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);
    wnoutrefresh(table_win);


    wnoutrefresh(table_win);

    // 1. CRIAÇÃO DA PAD VIRTUAL DE ROLAGEM
    // Definimos uma largura horizontal abundante (145 colunas) para acomodar os dados na horizontal
    int max_linhas_dados_visiveis = table_height - 6; 
    WINDOW *scroll_pad = newpad(40, 145); 
    wbkgd(scroll_pad, COLOR_PAIR(13) | FLAGS);

    int row_pad = 0;

    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
        // if ((show_modern_planets && (i >= 14 && i <= 17)) || 
        //     (!show_modern_planets && (i >= 13 && i <= 14))) {
        //     continue;
        // }
        
        // 1. Objeto / Planeta
        wattron(scroll_pad, A_BOLD);
        mvwprintw(scroll_pad, row_pad, 2, "%s", plots[i].object);
        //wattroff(scroll_pad, A_BOLD);
        
        int degree = (int)fmod(plots[i].longitude, 30.0);

        // 1. Pega apenas a fração decimal do grau
        double graus_decimais = plots[i].longitude;
        double fracao_grau = graus_decimais - (int)graus_decimais;

        // 2. Calcula minutos decimais e extrai os segundos com arredondamento
        double minutos_decimais = fracao_grau * 60.0;
        int min = (int)minutos_decimais;
        
        double segundos_decimais = (minutos_decimais - min) * 60.0;
        int seg = (int)round(segundos_decimais);

        // 3. TRATAMENTO CRÍTICO DE ESTOURO (O Efeito Cascata de Arredondamento)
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

        // 4. Coordenadas Básicas
        mvwprintw(scroll_pad, row_pad, 8, "%2d°", degree);
        mvwprintw(scroll_pad, row_pad, 8 + 3, "%s", plots[i].sign);

        // 5. Imprime minutos e segundos com zeros à esquerda com segurança absoluta
        mvwprintw(scroll_pad, row_pad, 8 + 5, "%02d'%02d\"", min, seg);
        
        // 3. Pontuações de Dignidade (Essencial e Acidental)
        if (dig[i].essential >= 0) {
            wattron(scroll_pad, COLOR_PAIR(8));
        } else if (dig[i].essential < 0) {
            wattron(scroll_pad, COLOR_PAIR(11));
        }        
        mvwprintw(scroll_pad, row_pad, 24, "%+2d", dig[i].essential);
        wattroff(scroll_pad, COLOR_PAIR(8) | COLOR_PAIR(11));

        if (dig[i].accidental >= 0) {
            wattron(scroll_pad, COLOR_PAIR(8));
        } else if (dig[i].accidental < 0) {
            wattron(scroll_pad, COLOR_PAIR(11));
        } 
        mvwprintw(scroll_pad, row_pad, 28, "%+3d", dig[i].accidental);
        wattroff(scroll_pad, COLOR_PAIR(8) | COLOR_PAIR(11));

        // 4. Movimento (1 = Direto, 0 = Estacionário, -1 = Retrógrado)
        if (i < 12 - object_diff && i > 1) {
            if (dig[i].row.movement == -1) {
                wattron(scroll_pad, COLOR_PAIR(11));
            }
            else if (dig[i].row.movement == 1) {
                wattron(scroll_pad, COLOR_PAIR(8));
            }
            else {
                wattron(scroll_pad, COLOR_PAIR(7));
            }

            mvwprintw(scroll_pad, row_pad, 34, (dig[i].row.movement == 1) ? "Dir" : (dig[i].row.movement == 0) ? _("Sta") : "Ret");
            
            wattroff(scroll_pad, COLOR_PAIR(8) | COLOR_PAIR(11) | COLOR_PAIR(7));
        }
        
        // 5. Velocidade (1 = Fast, 0 = Mean, -1 = Slow)
        if (plots[i].id < P_FORTUNA - object_diff) {
            if (dig[i].row.fast == 1) wattron(scroll_pad, COLOR_PAIR(8));
            else if (dig[i].row.fast == -1) wattron(scroll_pad, COLOR_PAIR(11));

            mvwprintw(scroll_pad, row_pad, 39, (dig[i].row.fast == 1) ? _("Fast") : (dig[i].row.fast == 0) ? _("Mean") : _("Slow"));
            wattroff(scroll_pad, COLOR_PAIR(8) | COLOR_PAIR(11));
        }
        
        
        
        // 6. Casa Astrológica
        if (strcmp(plots[i].house, "VI") == 0 || strcmp(plots[i].house, "VIII") == 0 || strcmp(plots[i].house, "XII") == 0) {
            wattron(scroll_pad, COLOR_PAIR(11));            
        }
        else if (strcmp(plots[i].house, "I") == 0 || strcmp(plots[i].house, "II") == 0 || strcmp(plots[i].house, "III") == 0 || 
                strcmp(plots[i].house, "V") == 0 || strcmp(plots[i].house, "IX") == 0 || strcmp(plots[i].house, "X") == 0 || strcmp(plots[i].house, "XI") == 0) {
                    wattron(scroll_pad, COLOR_PAIR(8));
        }
        else if (strcmp(plots[i].house, "IV") == 0 || strcmp(plots[i].house, "VII") == 0) {
            wattron(scroll_pad, COLOR_PAIR(7));
        }
        
        mvwprintw(scroll_pad, row_pad, 47, "%s", plots[i].house);
        wattroff(scroll_pad, COLOR_PAIR(8) | COLOR_PAIR(11) | COLOR_PAIR(7));

        // 7. Condições Especiais
        int cond_x = 53;
        if (dig[i].row.cazimi) { 
            wattron(scroll_pad, COLOR_PAIR(8)); 
            mvwprintw(scroll_pad, row_pad, cond_x, "Cazimi "); 
            cond_x += 7; 
            wattroff(scroll_pad, COLOR_PAIR(8));
        } else if (dig[i].row.combust) { 
            wattron(scroll_pad, COLOR_PAIR(11)); 
            mvwprintw(scroll_pad, row_pad, cond_x, "Combust "); 
            cond_x += 8; 
            wattroff(scroll_pad, COLOR_PAIR(11));
        }
        
        if (dig[i].row.under_rays == 1) { 
            wattron(scroll_pad, COLOR_PAIR(11)); 
            mvwprintw(scroll_pad, row_pad, cond_x, "SubRays "); 
            cond_x += 8; 
            wattroff(scroll_pad, COLOR_PAIR(11));
        } else if (dig[i].row.under_rays == -1) { 
            wattron(scroll_pad, COLOR_PAIR(8)); 
            mvwprintw(scroll_pad, row_pad, cond_x, "FreeRays "); 
            cond_x += 9; 
            wattroff(scroll_pad, COLOR_PAIR(8));
        }
        
        if (dig[i].row.feral) { 
            wattron(scroll_pad, COLOR_PAIR(11)); 
            mvwprintw(scroll_pad, row_pad, cond_x, "Feral ");
            wattroff(scroll_pad, COLOR_PAIR(11));
            cond_x += 6; 
        }
        if (dig[i].row.void_of_course) {
            wattron(scroll_pad, COLOR_PAIR(11)); 
            mvwprintw(scroll_pad, row_pad, cond_x, _("VoC "));
            wattroff(scroll_pad, COLOR_PAIR(11));
            cond_x += 4; 
        }
        
        if (dig[i].row.under_siege) { 
            wattron(scroll_pad, COLOR_PAIR(11)); 
            mvwprintw(scroll_pad, row_pad, cond_x, _("Siege ")); cond_x += get_visual_width(_("Siege ")); 
            wattroff(scroll_pad, COLOR_PAIR(11));
        }
        if (dig[i].row.under_assistance) { 
            wattron(scroll_pad, COLOR_PAIR(8)); 
            mvwprintw(scroll_pad, row_pad, cond_x, _("Assist ")); cond_x += get_visual_width(_("Assist ")); 
            wattroff(scroll_pad, COLOR_PAIR(8));
        }
        if (i < 7) {
            if (dig[i].row.joy) {
                wattron(scroll_pad, COLOR_PAIR(8)); 
                mvwprintw(scroll_pad, row_pad, cond_x, _("Joy ")); cond_x += get_visual_width(_("Joy ")); 
                wattroff(scroll_pad, COLOR_PAIR(8));
            }
            if (dig[i].row.sign_joy) {
                wattron(scroll_pad, COLOR_PAIR(8)); 
                mvwprintw(scroll_pad, row_pad, cond_x, _("JoyS ")); cond_x += get_visual_width(_("JoyS ")); 
                wattroff(scroll_pad, COLOR_PAIR(8));
            }

            if (i == 1) {
                if (dig[1].row.via_comb) {
                    wattron(scroll_pad, COLOR_PAIR(11)); 
                    mvwprintw(scroll_pad, row_pad, cond_x, _("ViaCb ")); cond_x += get_visual_width(_("ViaCb ")); 
                    wattroff(scroll_pad, COLOR_PAIR(11));
                }
            }
        }
        if (i < 7 && i > 0) {
            char *planet_orientality = " ";
            int found = get_planet_orientality(plots[i].object, &planet_orientality);
       
            if (dig[i].row.orientality) { 
                wattron(scroll_pad, COLOR_PAIR(8));
                if (strcmp(planet_orientality, "Oriental") == 0) {
                    mvwprintw(scroll_pad, row_pad, cond_x, "Orient "); cond_x += 7; 
                }
                else {
                    mvwprintw(scroll_pad, row_pad, cond_x, _("Occid ")); cond_x += get_visual_width(_("Occid ")); 
                }                
                wattroff(scroll_pad, COLOR_PAIR(8));
            }
            else {
                wattron(scroll_pad, COLOR_PAIR(11));
                if (strcmp(planet_orientality, "Oriental") == 0) {
                    mvwprintw(scroll_pad, row_pad, cond_x, _("Occid ")); cond_x += get_visual_width(_("Occid ")); 
                }
                else {
                    mvwprintw(scroll_pad, row_pad, cond_x, "Orient "); cond_x += 7; 
                }                
                wattroff(scroll_pad, COLOR_PAIR(11));
            }
            if (found) free(planet_orientality);
        }

        // 8. Aspectos com Benéficos / Maléficos e Nodos
        int asp_x = 100;
        wattron(scroll_pad, COLOR_PAIR(8));
        if (dig[i].row.asp_benef_conj)    { mvwprintw(scroll_pad, row_pad, asp_x, "BN_☌ "); asp_x += 5; }
        if (dig[i].row.asp_benef_trine)   { mvwprintw(scroll_pad, row_pad, asp_x, "BN_△ "); asp_x += 5; }
        if (dig[i].row.asp_benef_sextile) { mvwprintw(scroll_pad, row_pad, asp_x, "BN_⚹ "); asp_x += 5; }
        if (dig[i].row.north_node_conj)   { mvwprintw(scroll_pad, row_pad, asp_x, "☊_☌ "); asp_x += 4; }
        wattroff(scroll_pad, COLOR_PAIR(8));

        wattron(scroll_pad, COLOR_PAIR(11));
        if (dig[i].row.asp_malef_conj)    { mvwprintw(scroll_pad, row_pad, asp_x, "ML_☌ "); asp_x += 5; }
        if (dig[i].row.asp_malef_opp)     { mvwprintw(scroll_pad, row_pad, asp_x, "ML_☍ "); asp_x += 5; }
        if (dig[i].row.asp_malef_square)  { mvwprintw(scroll_pad, row_pad, asp_x, "ML_□ "); asp_x += 5; }
        if (dig[i].row.south_node_conj)   { mvwprintw(scroll_pad, row_pad, asp_x, "☋_☌ "); asp_x += 4; }
        wattroff(scroll_pad, COLOR_PAIR(11));

        // 9. Condição de Hayz / Haym
        if (dig[i].row.hayz == 1) {
            wattron(scroll_pad, COLOR_PAIR(8)); 
            mvwprintw(scroll_pad, row_pad, 125, "Hayz  "); 
            wattroff(scroll_pad, COLOR_PAIR(8));
        } else if (dig[i].row.hayz == -1) {
            wattron(scroll_pad, COLOR_PAIR(11)); 
            mvwprintw(scroll_pad, row_pad, 125, "AntiHz"); 
            wattroff(scroll_pad, COLOR_PAIR(11));
        } else if (dig[i].row.haym) {
            wattron(scroll_pad, COLOR_PAIR(8)); 
            mvwprintw(scroll_pad, row_pad, 125, "Haym  "); 
            wattroff(scroll_pad, COLOR_PAIR(8));
        }

        // 10. Recepção Mútua
        // if (dig[i].row.mut_reception) {
        //     wattron(scroll_pad, COLOR_PAIR(8));
        //     mvwprintw(scroll_pad, row_pad, 118, "✅");
        //     if (dig[i].row.mut_reception_asp) {
        //         mvwprintw(scroll_pad, row_pad, 121, "(Asp)");
        //     }
        //     wattroff(scroll_pad, COLOR_PAIR(8));
        // }
        wattroff(scroll_pad, A_BOLD);

        wattron(scroll_pad, COLOR_PAIR(10));
        wmove(scroll_pad, row_pad + 1, 0);
        whline(scroll_pad, ACS_HLINE, table_width - 4);
        wattroff(scroll_pad, COLOR_PAIR(10));
        row_pad += 2;
    }
    
    // Add instructions
    mvwprintw(table_win, table_height - 1, 2, _("Press ESC/Q to close - F3 Strength - F4 Energy Profile - [↓↑/JK] Scroll"));
    
    // MOTOR DE CONTROLE, TRAVAMENTO E ROLAGEM VERTICAL
    int offset_y = 0;
    int max_scroll_y = row_pad - max_linhas_dados_visiveis;
    if (max_scroll_y < 0) max_scroll_y = 0;

    int altura_barra = max_linhas_dados_visiveis - 1;

    int flag = 0;
    if (DARK_MODE) flag |= A_DIM | A_REVERSE;
    wattron(table_win, COLOR_PAIR(28) | flag);
    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
    wattroff(table_win, COLOR_PAIR(28) | flag);
    wnoutrefresh(table_win);

    mvwaddstr(table_win, 3, table_width - 2, "▲");
    mvwaddstr(table_win, 4 + altura_barra, table_width - 2, "▼");
    
    pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);

    int ch;
    int running = 1;
    while ((ch = wgetch(table_win)) != 27 && ch != 'q' && ch != 'Q' && running) {

                
        if (ch == KEY_F(3)) {
            display_force(plots, dig, strength_planets);
            
            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_win); 
            wnoutrefresh(shadow_win);
            touchwin(table_win);  
            wnoutrefresh(table_win);
                       
            // REDESENHO CRÍTICO DA PAD
            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
            drag_and_drop_on();
        }
        else if (ch == KEY_F(4)) {
            display_planetary_energy_profile(plots, strength_planets);

            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_win); 
            wnoutrefresh(shadow_win);
            touchwin(table_win);  
            wnoutrefresh(table_win);
                      
            // REDESENHO CRÍTICO DA PAD
            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
            drag_and_drop_on();
        }
        else {
            // Se não foi nenhuma tecla de função, processa a rolagem vertical do texto
            switch (ch) {
                case KEY_UP: 
                case 'k': 
                case 'K':
                    if (offset_y > 0) offset_y -= 2;
                    break;
                    
                case KEY_DOWN: 
                case 'j': 
                case 'J':
                    if (offset_y < max_scroll_y) offset_y += 2;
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
                        // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                        // ========================================================
                        if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                            if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                                running = 0;
                                break; // Sai do switch do mouse e fecha a janela
                            }
                        }

                        // 1. Descobre a coluna onde a barra é desenhada
                        int col_scrollbar_absoluta = getbegx(table_win) + (getmaxx(table_win) - 2);

                        // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                        if (event.x == col_scrollbar_absoluta) {
                            
                            // Definição das posições verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                            int linha_seta_cima = 3;
                            int offset_inicio_barra = 3; 
                            int linha_seta_baixo = offset_inicio_barra + altura_barra + 1; // Linha logo após o canal

                            int max_scroll_y = row_pad - max_linhas_dados_visiveis;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // ========================================================
                            // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                            // ========================================================
                            if (linha_clique_janela == linha_seta_cima) {
                                if (event.bstate & BUTTON1_PRESSED) {
                                    nodelay(table_win, TRUE);
                                    while (1) {
                                        if (offset_y > 1) {
                                            offset_y -= 2;

                                            // Redesenho imediato do Pad e da Scrollbar
                                            desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                            wnoutrefresh(table_win);
                                            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                            doupdate();
                                        }

                                        napms(80); // Velocidade confortável das setas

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
                            // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                            // ========================================================
                            else if (linha_clique_janela == linha_seta_baixo) {
                                if (event.bstate & BUTTON1_PRESSED) {
                                    nodelay(table_win, TRUE);
                                    while (1) {
                                        if (offset_y < max_scroll_y - 1) {
                                            offset_y += 2;

                                            // Redesenho imediato do Pad e da Scrollbar
                                            desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
                                            
                                            wnoutrefresh(table_win);
                                            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                            doupdate();
                                        } else {
                                            break;
                                        }

                                        napms(80);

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
                            // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                            // ========================================================
                            else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                                nodelay(table_win, TRUE);

                                // Calcula de forma reversa a posição visual exata do indicador do trilho
                                int linha_trilho_atual = 0;
                                if (max_scroll_y > 0 && (max_linhas_dados_visiveis) > 1) {
                                    linha_trilho_atual = (offset_y * (altura_barra)) / max_scroll_y;
                                }
                                int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                                // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                                int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                                int linha_inicial_mouse = linha_clique_janela;
                                int pad_line_pos_original = offset_y;

                                while (1) {
                                    int novo_offset = offset_y;
                                    int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                    if (modo_arrasto_trilho) {
                                        // Arrasto relativo baseado na movimentação da mão
                                        int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                        if ((max_linhas_dados_visiveis) > 1 && max_scroll_y > 0) {
                                            int delta_scroll = (delta_mouse * max_scroll_y) / (altura_barra);
                                            novo_offset = pad_line_pos_original + delta_scroll;
                                        }
                                    } else {
                                        // Clique absoluto fora do trilho (teleporte de página)
                                        if (linha_clique_barra >= 0 && linha_clique_barra < max_linhas_dados_visiveis) {
                                            if ((max_linhas_dados_visiveis - 1) > 0 && max_scroll_y > 0) {
                                                novo_offset = (linha_clique_barra * max_scroll_y) / (altura_barra);
                                            }
                                        }
                                    }

                                    novo_offset = (novo_offset / 2) * 2;

                                    if (novo_offset < 0) novo_offset = 0;
                                    if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                    if (offset_y != novo_offset) {
                                        offset_y = novo_offset;
                                        
                                        // Redesenho imediato
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
                                            
                                        wnoutrefresh(table_win);
                                        pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                        doupdate();
                                    }
        
        
                                    // Se for um clique estático fora do trilho, encerra o loop na hora
                                    if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                        break;
                                    }
                                    napms(10); // Rastreamento fino de arrasto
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
                    }
                    break;
                }
                break;
            }
            int flag = 0;
            if (DARK_MODE) flag |= A_DIM | A_REVERSE;
            wattron(table_win, COLOR_PAIR(28) | flag);
            desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
                                            
            wattroff(table_win, COLOR_PAIR(28) | flag);
            wnoutrefresh(table_win);
            
            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
        }
    }
    delwin(scroll_pad);
    delwin(shadow_win);
    delwin(table_win);

    drag_and_drop_off();
}



void display_table_data(TipoChart tipo_chart, double jd, struct tm *local_time, int tipo_time, char *tz_iana, double lat, double lon, double elev, PlotObject *plots, char *season,
    double jdSAN, int sanYear, int sanMon, int sanDay, double sanHour, char *sunrise_time, char *sunset_time, char *next_sunrise_time,
    char *city, const char *country, const char* phase, char *temperament, double ramc, double vertex, double east_point,
    int last_hr, int last_min, double last_sec, char *chart_name, int gender_id, double idade, int gregflag, char *last_ecl_time, CategoriaEclipse cat_eclipse_ant, char *eclipse_mapa_string, char *eclipse_san_string) {
    
    //(void)next_sunrise_time;
    
    // Create a new window for the table
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    // Calculate window size and position
    int table_height = 26;
    int table_width = max_x - 5;
    int start_y = (max_y - table_height) / 2;
    int start_x = 2;

    int object_diff = 0;
    if (show_modern_planets) {
        object_diff = 0;
    }
    else {
        object_diff = 3;
    }    
    
    // Create window
    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9));
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    // Create a border around the table
    box(table_win, 0, 0);
    wbkgd(table_win, COLOR_PAIR(13) | FLAGS);

    
    
    // Add title
    wattron(table_win, A_BOLD);
    const char *title = _(" Chart Data ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);


    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED, NULL);
    mouseinterval(100);


    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 2, 2, "%s", chart_name);

    wattron(table_win, A_BLINK | COLOR_PAIR(11));
    wprintw(table_win, " %s ", eclipse_mapa_string);
    wattroff(table_win, A_BLINK | COLOR_PAIR(11));
    wattroff(table_win, A_BOLD);

    wattron(table_win, A_DIM);
    mvwprintw(table_win, 3, 2, "─────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────"); 
    wattroff(table_win, A_DIM);

    if (tipo_chart == SOLAR_RETURN) {
        wattron(table_win, COLOR_PAIR(11) | A_BOLD);
        mvwprintw(table_win, 4, 2, _("%s (Age: %8.4f)"), _("Solar Revolution Chart"), idade);
        wattroff(table_win, COLOR_PAIR(11) | A_BOLD);
    }
    else if (tipo_chart == RADIX) {
        wattroff(table_win, A_BOLD);
        mvwprintw(table_win, 4, 2, _("Radix Chart")); 
        wattron(table_win, A_BOLD);
    }
    else if (tipo_chart == SYZYGY) {
        wattroff(table_win, A_BOLD);
        mvwprintw(table_win, 4, 2, _("Previous Syzygy Chart")); 
        wattron(table_win, A_BOLD);
    }
    char lon_str[20], lat_str[20];
    formatar_latitude(lat, lat_str);
    formatar_longitude(lon, lon_str);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 6, 14, _("Location:"));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, " %s, %s", city, country);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 8, 14, _("Latitude:"));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, " %9.4f │ %s", lat, lat_str);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 9, 14, _("Longitude:"));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, " %9.4f │ %s", lon, lon_str);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 10, 14, _("Elevation:")); // "Elevação:" e "Elevación:" alinham perfeitamente!
    wattroff(table_win, A_BOLD);   
    
    wprintw(table_win, " %7.2f m", elev);

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 12, 2, _("Timezone:")); 
    wattroff(table_win, A_BOLD);
    mvwprintw(table_win, 13, 2, "%s", tz_iana);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 15, 15, _("Date/Time: "));
    //mvwprintw(table_win, 15, 2, _("Time: "));
    wattroff(table_win, A_BOLD);
    wprintw(table_win, "%02d/%02d/%04d %02d:%02d:%02d %s%s, %s", local_time->tm_mday, local_time->tm_mon + 1, local_time->tm_year + 1900, (local_time->tm_hour), local_time->tm_min, local_time->tm_sec, (gregflag == SE_JUL_CAL)?_("(Jul) "):"", (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")), str_dow(local_time->tm_wday));
    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 16, 15, _("Julian Day: "));
    //mvwprintw(table_win, 16, 2, _("Julian Day: "));
    wattroff(table_win, A_BOLD);
    wprintw(table_win, "%.15f", jd);

    char st[20] = "--:--:--";
    formatar_tempo_sideral(ramc, st);

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 18, 2, _("Sidereal Time: "));
    wattroff(table_win, A_BOLD);
    wprintw(table_win, "%s", st);

    char ob[20];
    formatar_dms(get_obliquidade(jd), ob);

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 20, 2, _("Obliquity of Ecliptic:"));
    wattroff(table_win, A_BOLD);
    wprintw(table_win, " %s", ob);
    
    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 7, 82, _("Sunrise:"));
    //mvwprintw(table_win, 7, 55, _("Sunrise:"));
    wattroff(table_win, A_BOLD);
    mvwprintw(table_win, 7, 83, "%s %s", sunrise_time, (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));
    
    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 8, 82, _("Sunset:"));
    //mvwprintw(table_win, 8, 55, _("Sunset:"));
    wattroff(table_win, A_BOLD);
    mvwprintw(table_win, 8, 83, "%s %s", sunset_time, (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));
   
    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 9, 82, _("Next Sunrise:"));
    //mvwprintw(table_win, 9, 55, _("Next Sunrise:"));
    wattroff(table_win, A_BOLD);
    mvwprintw(table_win, 9, 83, "%s %s", next_sunrise_time, (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 10, 82, _("Local Apparent Solar Time:"));
    //mvwprintw(table_win, 10, 55, _("Local Apparent Solar Time:"));
    wattroff(table_win, A_BOLD);    
    mvwprintw(table_win, 10, 83, "%02d:%02d:%07.4f", last_hr, last_min, last_sec);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 12, 82, _("Moon Phase:"));
    //mvwprintw(table_win, 12, 55, _("Moon Phase:"));
    wattroff(table_win, A_BOLD);
    mvwprintw(table_win, 12, 83, "%s (%s)", phase, temperament);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 14, 82, _("Syzygy Ante-Nativitatem:"));
    //mvwprintw(table_win, 14, 55, _("Syzygy Ante-Nativitatem:"));
    wattroff(table_win, A_BOLD);

    mvwprintw(table_win, 14, 83, "%s%s%s'", plots[P_SAN - object_diff].degree, plots[P_SAN - object_diff].sign, plots[P_SAN - object_diff].min);
    wattron(table_win, A_BLINK | A_BOLD | COLOR_PAIR(11));
    wprintw(table_win, " %s ", eclipse_san_string);
    wattroff(table_win, A_BLINK | A_BOLD | COLOR_PAIR(11));


    int san_h = (int)sanHour;
    int san_min = (int)((sanHour - san_h) * 60.0);
    double san_sec_decimal = (((sanHour - san_h) * 60.0) - san_min) * 60.0;
    int san_seconds = (int)san_sec_decimal;
    
    
    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 15, 83, _("Syzygy Date/Time: "));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, "%s %02d/%02d/%04d %02d:%02d:%02d %s%s", plots[P_SAN - object_diff].object, sanDay, sanMon, sanYear, san_h, san_min, san_seconds, (gregflag == SE_JUL_CAL)?_("(Jul) "):"", (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));
    
    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 16, 83, _("Syzygy Julian Day: "));
    wattroff(table_win, A_BOLD);
    
    wprintw(table_win, "%.15f", jdSAN);
        
    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 17, 83, _("Syzygy Type: "));
    wattroff(table_win, A_BOLD);
    
    if (strcmp(plots[P_SAN - object_diff].object, "🌑") == 0) {
        wprintw(table_win, _("Conjunctional pre-natal syzygy - New Moon"));
    }
    else {
        wprintw(table_win, _("Preventional pre-natal syzygy - Full Moon"));
    }

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 19, 83, _("Astrological Season: "));
    wattroff(table_win, A_BOLD);
    wprintw(table_win, _("%s (North Hemisphere)"), season);

    char vertex_str[16];
    snprintf(vertex_str, sizeof(vertex_str), "%2d°%s%02d'", (int)vertex % 30, get_sign((int)vertex / 30), (int)((vertex - ((int)vertex)) * 60.0));
    char ep_str[16];
    snprintf(ep_str, sizeof(ep_str), "%2d°%s%02d'", (int)east_point % 30, get_sign((int)east_point / 30), (int)((east_point - ((int)east_point)) * 60.0));

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 20, 83, _("Vertex: "));
    //mvwprintw(table_win, 20, 55, _("Vertex: "));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, "%s", vertex_str);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 21, 83, _("East Point: "));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, "%s", ep_str);

    wattron(table_win, A_BOLD);
    mvwprintw_direita(table_win, 23, 83, _("Last Eclipse: "));
    //mvwprintw(table_win, 23, 55, _("Last Eclipse: "));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, "%s %s", last_ecl_time, cat_eclipse_ant == ECL_SOLAR ? _("Solar") : _("Lunar"));

    //char *hsol = plots[0].house;
    wattron(table_win, A_BOLD);
    //if (mapa_diurno(hsol)) {
    
    if (MAPA_DIURNO_CIVIL != MAPA_DIURNO_GEOMETRICO) {
        if (MAPA_DIURNO_CIVIL) {
            mvwprintw(table_win, 4, 55, "%s / ", _("Diurnal chart (Civil time)"));    
        }
        else {
            mvwprintw(table_win, 4, 55, "%s / ", _("Nocturnal chart (Civil time)"));    
        }

        if (MAPA_DIURNO_GEOMETRICO) {
            wprintw(table_win, "%s", _("Diurnal chart (Astronomical time)"));    
        }
        else {
            wprintw(table_win, "%s", _("Nocturnal chart (Astronomical time)"));    
        }
    } else {
        if (MAPA_DIURNO_CIVIL) {
            mvwprintw(table_win, 4, 55, "%s", _("Diurnal chart"));    
        } else {
            mvwprintw(table_win, 4, 55, "%s", _("Nocturnal chart"));
        }
    }
    mvwprintw(table_win, 5, 55, "%s", (gender_id == 1)?_("Masculine chart"):((gender_id == 2)?_("Feminine chart"):_("Neuter gender chart")));    
    wattroff(table_win, A_BOLD);
    
    mvwprintw(table_win, table_height - 1, 2, _("Press ESC to return to chart"));
    
    wnoutrefresh(table_win);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);
    
    int ch;
    do {
        ch = wgetch(table_win);

        if (ch == KEY_MOUSE) {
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

    } while (ch != 27 && ch != 'q');
    
    delwin(shadow_win);
    delwin(table_win);
    touchwin(stdscr); 
    refresh();
}

 

void display_table(PlotObject *plots, PlanetTableMatrix *matrix, PlanetDignities *dig, int *strength_planets, double ramc, double lat, double jd, Promissor *fortuna_m) {

    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    // Dimensionamento responsivo da janela física externa
    int table_height = 24;
    if (table_height > max_y - 2) table_height = max_y - 2;
    int table_width = max_x - 5;

    int start_y = (max_y - table_height) / 2;
    int start_x = (max_x - table_width) / 2;

    int object_diff = show_modern_planets ? 0 : 3;
    
    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9));
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    box(table_win, 0, 0);
    wbkgd(table_win, COLOR_PAIR(13) | FLAGS);

    // Cabeçalho Fixo na Janela de Borda (Não rola)
    wattron(table_win, A_BOLD);
    const char *title = _(" Dignities & Rulership ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);

    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 2, 2, _("Object"));
    mvwprintw(table_win, 2, 10, _("Position"));
    mvwprintw(table_win, 2, 24, _("House"));
    mvwprintw(table_win, 2, 30, _("Mov"));
    mvwprintw(table_win, 2, 35, _("Speed"));
    mvwprintw(table_win, 2, 42, _("Dignity"));
    mvwprintw(table_win, 2, 66, _("Gen/Sect/Quad"));
    mvwprintw(table_win, 2, 81, _("Orient"));

    wattron(table_win, COLOR_PAIR(62) | A_BOLD);
    mvwprintw(table_win, 2, 89, _("Dec"));
    wattroff(table_win, COLOR_PAIR(62) | A_BOLD);

    wattron(table_win, COLOR_PAIR(12) | A_BOLD);
    mvwprintw(table_win, 2, 93, _("Term"));
    wattroff(table_win, COLOR_PAIR(12) | A_BOLD);

    wattron(table_win, COLOR_PAIR(84) | A_BOLD);
    mvwprintw(table_win, 2, 101, _("Trip"));
    wattroff(table_win, COLOR_PAIR(84) | A_BOLD);

    wattron(table_win, COLOR_PAIR(8) | A_BOLD);        
    mvwprintw(table_win, 2, 109, _("Dom/Ex"));
    wattroff(table_win, COLOR_PAIR(8) | A_BOLD);        

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 2, 117, _("Mut.Rec"));
    wattroff(table_win, A_BOLD);

    wattron(table_win, COLOR_PAIR(13));
    wmove(table_win, 3, 2);
    whline(table_win, ACS_HLINE, table_width - 5);
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);
    wnoutrefresh(table_win);

    // 1. CRIAÇÃO DA PAD VIRTUAL DE ROLAGEM
    // Definimos uma largura horizontal abundante (145 colunas) para acomodar os dados na horizontal
    int max_linhas_dados_visiveis = table_height - 6; 
    WINDOW *scroll_pad = newpad(40, 145); 
    wbkgd(scroll_pad, COLOR_PAIR(13) | FLAGS);

    int row_pad = 0;
    // Ajustamos as coordenadas horizontais para casar com a PAD a partir do zero
    int c_obj = 0, c_pos = 8, c_hse = 21, c_mov = 28, c_spd = 31, c_dig = 40;
    int c_sq = 65, c_ori = 79, c_dec_t = 87, c_trm = 92, c_tri = 97, c_rul = 107, c_mut = 113;

    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {

        PlanetRowData data = matrix->rows[i];

        // 1. Objeto / Planeta
        wattron(scroll_pad, A_BOLD);
        mvwprintw(scroll_pad, row_pad, c_obj + 2, "%s", plots[i].object);
        //wattroff(scroll_pad, A_BOLD);
        
        int degree = (int)fmod(plots[i].longitude, 30.0);

        // 1. Pega apenas a fração decimal do grau
        double graus_decimais = plots[i].longitude;
        double fracao_grau = graus_decimais - (int)graus_decimais;

        // 2. Calcula minutos decimais e extrai os segundos com arredondamento
        double minutos_decimais = fracao_grau * 60.0;
        int min = (int)minutos_decimais;
        
        double segundos_decimais = (minutos_decimais - min) * 60.0;
        int seg = (int)round(segundos_decimais);

        // 3. TRATAMENTO CRÍTICO DE ESTOURO (O Efeito Cascata de Arredondamento)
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

        // 4. Coordenadas Básicas
        mvwprintw(scroll_pad, row_pad, c_pos, "%2d°", degree);
        mvwprintw(scroll_pad, row_pad, c_pos + 3, "%s", plots[i].sign);

        // 5. Imprime minutos e segundos com zeros à esquerda com segurança absoluta
        mvwprintw(scroll_pad, row_pad, c_pos + 5, "%02d'%02d\"", min, seg);
                       
        // 4. Casa com cor condicional
        if (data.house_color_pair > 0) {
            wattron(scroll_pad, COLOR_PAIR(data.house_color_pair));
        }
        mvwprintw(scroll_pad, row_pad, c_hse + 1, "%s", plots[i].house);
        if (data.house_color_pair > 0) {
            wattroff(scroll_pad, COLOR_PAIR(data.house_color_pair));
        }
        
        // 5. Movimento (Retrogrado)
        wattron(scroll_pad, COLOR_PAIR(11));
        mvwprintw(scroll_pad, row_pad, c_mov, "%s", plots[i].retrograde);
        wattroff(scroll_pad, COLOR_PAIR(11));

        if (i < 12 - object_diff) {
            // 3. Velocidade com cor condicional
            if (data.speed_color_pair > 0) {
                wattron(scroll_pad, COLOR_PAIR(data.speed_color_pair));
            }
            mvwprintw(scroll_pad, row_pad, c_spd, "%7.3f", plots[i].speed);
            if (data.speed_color_pair > 0) {
                wattroff(scroll_pad, COLOR_PAIR(data.speed_color_pair));
            }
        }
            
        // 6. Dignidades Essenciais
        wattron(scroll_pad, COLOR_PAIR(data.dignity_color_pair));
        mvwprintw(scroll_pad, row_pad, c_dig, "%s", data.dignity_str);
        wattroff(scroll_pad, COLOR_PAIR(data.dignity_color_pair));

        // 7. Conformidade de Gênero / Seita / Quadrante
        if (data.gender_match)   mvwprintw(scroll_pad, row_pad, c_sq, "✔");
        if (data.sect_match)     mvwprintw(scroll_pad, row_pad, c_sq + 5, "✔");
        if (data.quadrant_match) mvwprintw(scroll_pad, row_pad, c_sq + 10, "✔");

        // 8. Orientalidade
        if (i > 0 && i < 12 - object_diff) {
            wattron(scroll_pad, COLOR_PAIR(data.orientality_color_pair));
            mvwprintw(scroll_pad, row_pad, c_ori, "%s", data.orientality_str);
            wattroff(scroll_pad, COLOR_PAIR(data.orientality_color_pair));
        }

        // 9. Sub-Regências
        wattron(scroll_pad, COLOR_PAIR(62) | A_BOLD);
        mvwprintw(scroll_pad, row_pad, c_dec_t + 1, "%s", data.decan);
        wattroff(scroll_pad, COLOR_PAIR(62) | A_BOLD);

        wattron(scroll_pad, COLOR_PAIR(12) | A_BOLD);
        mvwprintw(scroll_pad, row_pad, c_trm + 2, "%s", data.term);
        wattroff(scroll_pad, COLOR_PAIR(12) | A_BOLD);

        wattron(scroll_pad, COLOR_PAIR(84) | A_BOLD);
        mvwprintw(scroll_pad, row_pad, c_tri + 2, "%s", data.tri);
        wattroff(scroll_pad, COLOR_PAIR(84) | A_BOLD);

        wattron(scroll_pad, COLOR_PAIR(8) | A_BOLD);
        mvwprintw(scroll_pad, row_pad, c_rul + 2, "%s", data.rulers_str);
        wattroff(scroll_pad, COLOR_PAIR(8) | A_BOLD);

        mvwprintw(scroll_pad, row_pad, c_mut + 1, "%s", data.mutual_reception);
        
        wattroff(scroll_pad, A_BOLD);

        wattron(scroll_pad, COLOR_PAIR(10));
        wmove(scroll_pad, row_pad + 1, c_obj);
        whline(scroll_pad, ACS_HLINE, table_width - 4);
        wattroff(scroll_pad, COLOR_PAIR(10));

        row_pad += 2;
    }

    // Adiciona as instruções fixas no rodapé da janela externa (table_win)
    mvwprintw(table_win, table_height - 1, 2, _("Press ESC/Q to close ─ F2 Speculum ─ F3 Dignities ─ F4 Strength ─ F5 Energy Profile ─ [↓↑/JK] Scroll"));
    

    // MOTOR DE CONTROLE, TRAVAMENTO E ROLAGEM VERTICAL
    int offset_y = 0;
    int max_scroll_y = row_pad - max_linhas_dados_visiveis;
    if (max_scroll_y < 0) max_scroll_y = 0;

    int altura_barra = max_linhas_dados_visiveis - 1;

    int flag = 0;
    if (DARK_MODE) flag |= A_DIM | A_REVERSE;
    wattron(table_win, COLOR_PAIR(28) | flag);
    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
    wattroff(table_win, COLOR_PAIR(28) | flag);
    wnoutrefresh(table_win);

    mvwaddstr(table_win, 3, table_width - 2, "▲");
    mvwaddstr(table_win, 4 + altura_barra, table_width - 2, "▼");
    
    pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);

    int ch;
    int running = 1;
    while ((ch = wgetch(table_win)) != 27 && ch != 'q' && ch != 'Q' && running) {
        
        if (ch == KEY_F(2)) {
            display_positions(plots, matrix, ramc, lat, jd, fortuna_m);
            
            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_win); 
            wnoutrefresh(shadow_win);
            touchwin(table_win);  
            wnoutrefresh(table_win);

            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
            drag_and_drop_on();
        }
        else if (ch == KEY_F(3)) {
            display_dignities(plots, dig, strength_planets);
            
            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_win); 
            wnoutrefresh(shadow_win);
            touchwin(table_win);  
            wnoutrefresh(table_win);

            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
            drag_and_drop_on();
        }
        else if (ch == KEY_F(4)) {
            display_force(plots, dig, strength_planets);
            
            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_win); 
            wnoutrefresh(shadow_win);
            touchwin(table_win);  
            wnoutrefresh(table_win);
                      
            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
            drag_and_drop_on();
        }
        else if (ch == KEY_F(5)) {
            display_planetary_energy_profile(plots, strength_planets);

            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_win); 
            wnoutrefresh(shadow_win);
            touchwin(table_win);  
            wnoutrefresh(table_win);
                       
            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
            drag_and_drop_on();
        }
        else {
            // Se não foi nenhuma tecla de função, processa a rolagem vertical do texto
            switch (ch) {
                case KEY_UP: 
                case 'k': 
                case 'K':
                    if (offset_y > 0) offset_y -= 2;
                    break;
                    
                case KEY_DOWN: 
                case 'j': 
                case 'J':
                    if (offset_y < max_scroll_y) offset_y += 2;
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
                        // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                        // ========================================================
                        if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                            if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                                running = 0;
                                break; // Sai do switch do mouse e fecha a janela
                            }
                        }

                        // 1. Descobre a coluna onde a barra é desenhada
                        int col_scrollbar_absoluta = getbegx(table_win) + (getmaxx(table_win) - 2);

                        // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                        if (event.x == col_scrollbar_absoluta) {
                            
                            // Definição das posições verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                            int linha_seta_cima = 3;
                            int offset_inicio_barra = 3; 
                            int linha_seta_baixo = offset_inicio_barra + altura_barra + 1; // Linha logo após o canal

                            int max_scroll_y = row_pad - max_linhas_dados_visiveis;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // ========================================================
                            // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                            // ========================================================
                            if (linha_clique_janela == linha_seta_cima) {
                                if (event.bstate & BUTTON1_PRESSED) {
                                    nodelay(table_win, TRUE);
                                    while (1) {
                                        if (offset_y > 1) {
                                            offset_y -= 2;

                                            // Redesenho imediato do Pad e da Scrollbar
                                            desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                            wnoutrefresh(table_win);
                                            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                            doupdate();
                                        }

                                        napms(80); // Velocidade confortável das setas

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
                            // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                            // ========================================================
                            else if (linha_clique_janela == linha_seta_baixo) {
                                if (event.bstate & BUTTON1_PRESSED) {
                                    nodelay(table_win, TRUE);
                                    while (1) {
                                        if (offset_y < max_scroll_y - 1) {
                                            offset_y += 2;

                                            // Redesenho imediato do Pad e da Scrollbar
                                            desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
                                            
                                            wnoutrefresh(table_win);
                                            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                            doupdate();
                                        } else {
                                            break;
                                        }

                                        napms(80);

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
                            // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                            // ========================================================
                            else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                                nodelay(table_win, TRUE);

                                // Calcula de forma reversa a posição visual exata do indicador do trilho
                                int linha_trilho_atual = 0;
                                if (max_scroll_y > 0 && (max_linhas_dados_visiveis) > 1) {
                                    linha_trilho_atual = (offset_y * (altura_barra)) / max_scroll_y;
                                }
                                int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                                // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                                int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                                int linha_inicial_mouse = linha_clique_janela;
                                int pad_line_pos_original = offset_y;

                                while (1) {
                                    int novo_offset = offset_y;
                                    int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                    if (modo_arrasto_trilho) {
                                        // Arrasto relativo baseado na movimentação da mão
                                        int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                        if ((max_linhas_dados_visiveis) > 1 && max_scroll_y > 0) {
                                            int delta_scroll = (delta_mouse * max_scroll_y) / (altura_barra);
                                            novo_offset = pad_line_pos_original + delta_scroll;
                                        }
                                    } else {
                                        // Clique absoluto fora do trilho (teleporte de página)
                                        if (linha_clique_barra >= 0 && linha_clique_barra < max_linhas_dados_visiveis) {
                                            if ((max_linhas_dados_visiveis - 1) > 0 && max_scroll_y > 0) {
                                                novo_offset = (linha_clique_barra * max_scroll_y) / (altura_barra);
                                            }
                                        }
                                    }

                                    novo_offset = (novo_offset / 2) * 2;

                                    if (novo_offset < 0) novo_offset = 0;
                                    if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                    if (offset_y != novo_offset) {
                                        offset_y = novo_offset;
                                        
                                        // Redesenho imediato
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
                                            
                                        wnoutrefresh(table_win);
                                        pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
                                        doupdate();
                                    }
        
        
                                    // Se for um clique estático fora do trilho, encerra o loop na hora
                                    if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                        break;
                                    }
                                    napms(10); // Rastreamento fino de arrasto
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
                    }
                    break;
                }
                break;
            }
            int flag = 0;
            if (DARK_MODE) flag |= A_DIM | A_REVERSE;
            wattron(table_win, COLOR_PAIR(28) | flag);
            desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
            wattroff(table_win, COLOR_PAIR(28) | flag);
            wnoutrefresh(table_win);
                    
            // Atualiza os frames da PAD na tela após o movimento de subida/descida
            pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 3, start_x + table_width - 3);
            doupdate();
        }
    }
    
    delwin(scroll_pad);
    delwin(shadow_win);
    delwin(table_win);
    
    touchwin(stdscr); 
    refresh();

    drag_and_drop_off();
}







void display_positions(PlotObject *plots, PlanetTableMatrix *matrix, double ramc, double lat, double jd, Promissor *fortuna_m) {
    (void)ramc;
    (void)lat;
    (void)jd;
    
    int object_diff = show_modern_planets ? 0 : 3;

    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 26;
    if (table_height > max_y - 2) table_height = max_y - 2;
    int table_width = max_x - 5;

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
    const char *title = _(" Speculum ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);

    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 2, 2, _("Object"));
    mvwprintw(table_win, 2, 10, _("Zod. Long."));
    mvwprintw(table_win, 2, 23, _("House Pos."));
    mvwprintw(table_win, 2, 34, _("Longitude"));
    mvwprintw(table_win, 2, 46, _("Latitude"));
    mvwprintw(table_win, 2, 57, _("Declination"));
    mvwprintw(table_win, 2, 70, _("Right Ascension"));
    mvwprintw(table_win, 2, 87, _("Semi-Arc (Day)"));
    mvwprintw(table_win, 2, 105, _("Mund. Pos."));
    mvwprintw(table_win, 2, 117, _("Hourly Dist."));
           
    wattron(table_win, COLOR_PAIR(13));
    wmove(table_win, 3, 2);
    whline(table_win, ACS_HLINE, table_width - 5);
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);
    wnoutrefresh(table_win);

    // 1. CRIAÇÃO DA PAD VIRTUAL DE ROLAGEM
    // Definimos uma largura horizontal abundante (145 colunas) para acomodar os dados na horizontal
    int max_linhas_dados_visiveis = table_height - 8; 
    WINDOW *scroll_pad = newpad(40, 145); 
    wbkgd(scroll_pad, COLOR_PAIR(13) | FLAGS);

    int row_pad = 0;
    // Ajustamos as coordenadas horizontais para casar com a PAD a partir do zero
    int c_obj = 0, c_pos = 8, c_hse = 20, c_lon = 33, c_lat = 43, c_dec = 56, c_ra = 72, c_sad = 87, c_pm = 105, c_ph = 116;

    for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
        
        PlanetRowData data = matrix->rows[i];

        // 1. Objeto / Planeta
        wattron(scroll_pad, A_BOLD);
        mvwprintw(scroll_pad, row_pad, c_obj + 2, "%s", plots[i].object);
                
        int degree = (int)fmod(plots[i].longitude, 30.0);

        // 1. Pega apenas a fração decimal do grau
        double graus_decimais = plots[i].longitude;
        double fracao_grau = graus_decimais - (int)graus_decimais;

        // 2. Calcula minutos decimais e extrai os segundos com arredondamento
        double minutos_decimais = fracao_grau * 60.0;
        int min = (int)minutos_decimais;
        
        double segundos_decimais = (minutos_decimais - min) * 60.0;
        int seg = (int)round(segundos_decimais);

        // 3. TRATAMENTO CRÍTICO DE ESTOURO (O Efeito Cascata de Arredondamento)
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

        // 4. Coordenadas Básicas
        mvwprintw(scroll_pad, row_pad, c_pos, "%2d°", degree);
        mvwprintw(scroll_pad, row_pad, c_pos + 3, "%s", plots[i].sign);

        // 5. Imprime minutos e segundos com zeros à esquerda com segurança absoluta
        mvwprintw(scroll_pad, row_pad, c_pos + 5, "%02d'%02d\"", min, seg);
        
        // 4. Casa com cor condicional
        if (data.house_color_pair > 0) {
            wattron(scroll_pad, COLOR_PAIR(data.house_color_pair));
        }
        mvwprintw(scroll_pad, row_pad, c_hse + 1, "%8.4f", plots[i].house_pos);
        if (data.house_color_pair > 0) {
            wattroff(scroll_pad, COLOR_PAIR(data.house_color_pair));
        }
        
        // 3. Velocidade com cor condicional
        // if (data.speed_color_pair > 0) {
        //     wattron(scroll_pad, COLOR_PAIR(data.speed_color_pair));
        // }
        // mvwprintw(scroll_pad, row_pad, c_spd, "%s", data.speed_str);
        // if (data.speed_color_pair > 0) {
        //     wattroff(scroll_pad, COLOR_PAIR(data.speed_color_pair));
        // }

        wattron(scroll_pad, COLOR_PAIR(62));
        mvwprintw(scroll_pad, row_pad, c_lon, "%8.4f", plots[i].longitude);

        if (isnan(plots[i].latitude)) {
            mvwprintw(scroll_pad, row_pad, c_lat, " ");
        } else {
            mvwprintw(scroll_pad, row_pad, c_lat, "%8.4f", plots[i].latitude);
        }

        if (isnan(plots[i].declination)) {
            mvwprintw(scroll_pad, row_pad, c_dec, " ");
        } else {
            mvwprintw(scroll_pad, row_pad, c_dec, "%8.4f", plots[i].declination);
        }
        
        if (isnan(plots[i].ra)) {
            mvwprintw(scroll_pad, row_pad, c_ra, " ");
        } else {
            mvwprintw(scroll_pad, row_pad, c_ra, "%8.4f", plots[i].ra);
        }

        SemiArcos sa = {0};
        if (i == P_ASC - object_diff || i == P_DC - object_diff) {
            sa.sad = 90.0;
            sa.san = 90.0;
        }
        else if (i == P_MC - object_diff || i == P_IC - object_diff) {
            sa.sad = 0.0;
            sa.san = 0.0;
        }
        else {
            sa = calcular_semi_arcos(lat, plots[i].declination);
        }

       
        mvwprintw(scroll_pad, row_pad, c_sad, "%8.4f", sa.sad);

        double pm = 0.0;
        double md = 0.0, hd = 0.0;
        if (i == P_ASC - object_diff || i == P_DC - object_diff || i == P_MC - object_diff || i == P_IC - object_diff) {     
            switch ((int)plots[i].house_pos) {
                case 1:  // Casa 1 / Ascendente (Horizonte Oriental)
                    pm = 0.0;   hd = 1.0;       md = 90.0; break;
                case 2:  // Casa 2
                    pm = 30.0;  hd = 2.0 / 3.0; md = 60.0; break;
                case 3:  // Casa 3
                    pm = 60.0;  hd = 1.0 / 3.0; md = 30.0; break;
                case 4:  // Casa 4 / Fundo do Céu (Meridiano Inferior)
                    pm = 90.0;  hd = 0.0;       md = 0.0;  break;
                case 5:  // Casa 5
                    pm = 120.0; hd = 1.0 / 3.0; md = 30.0; break;
                case 6:  // Casa 6
                    pm = 150.0; hd = 2.0 / 3.0; md = 60.0; break;
                case 7:  // Casa 7 / Descendente (Horizonte Ocidental)
                    pm = 180.0; hd = 1.0;       md = 90.0; break;
                case 8:  // Casa 8
                    pm = 210.0; hd = 2.0 / 3.0; md = 60.0; break;
                case 9:  // Casa 9
                    pm = 240.0; hd = 1.0 / 3.0; md = 30.0; break;
                case 10: // Casa 10 / Meio do Céu (Meridiano Superior)
                    pm = 270.0; hd = 0.0;       md = 0.0;  break;
                case 11: // Casa 11
                    pm = 300.0; hd = 1.0 / 3.0; md = 30.0; break;
                case 12: // Casa 12
                    pm = 330.0; hd = 2.0 / 3.0; md = 60.0; break;                
            }               
        }
        else {
            if (METODO_CALCULO_ATIVO == METODO_PLACIDUS_SEMI_ARCO) {
                pm = calcular_posicao_mundana_placidus(plots[i].ra, ramc, sa, &md, &hd);
            }
            else if (METODO_CALCULO_ATIVO == METODO_TOPOCENTRICO) {
                pm = calcular_posicao_mundana_topocentrica(plots[i].ra, plots[i].declination, ramc, lat, &md, &hd);
            }
            else if (METODO_CALCULO_ATIVO == METODO_REGIOMONTANUS) {
                pm = calcular_posicao_mundana_regiomontanus(plots[i].ra, plots[i].declination, ramc, lat, &md, &hd);
            }
        }   
        wattroff(scroll_pad, COLOR_PAIR(62));
        wattron(scroll_pad, COLOR_PAIR(67)); 
        
        mvwprintw(scroll_pad, row_pad, c_pm, "%8.4f", pm);
        mvwprintw(scroll_pad, row_pad, c_ph, "%8.4f", hd);
       
        wattroff(scroll_pad, A_BOLD);
        wattroff(scroll_pad, COLOR_PAIR(67));

        wattron(scroll_pad, COLOR_PAIR(10));
        wmove(scroll_pad, row_pad + 1, c_obj);
        whline(scroll_pad, ACS_HLINE, table_width - 4);
        wattroff(scroll_pad, COLOR_PAIR(10));

        row_pad += 2;
    }

    int degree = (int)fmod(fortuna_m->longitude, 30.0);

    // 1. Pega apenas a fração decimal do grau
    double graus_decimais = fortuna_m->longitude;
    double fracao_grau = graus_decimais - (int)graus_decimais;

    // 2. Calcula minutos decimais e extrai os segundos com arredondamento
    double minutos_decimais = fracao_grau * 60.0;
    int min = (int)minutos_decimais;
    
    double segundos_decimais = (minutos_decimais - min) * 60.0;
    int seg = (int)round(segundos_decimais);

    // 3. TRATAMENTO CRÍTICO DE ESTOURO (O Efeito Cascata de Arredondamento)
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

    wattron(scroll_pad, COLOR_PAIR(62));
    mvwprintw(scroll_pad, row_pad, c_obj + 2, "%s", fortuna_m->object);
    mvwprintw(scroll_pad, row_pad, c_pos, "%2d°", degree);
    mvwprintw(scroll_pad, row_pad, c_pos + 3, "%s", get_sign((int)(fortuna_m->longitude / 30)));
    mvwprintw(scroll_pad, row_pad, c_pos + 5, "%02d'%02d", min, seg);
    mvwprintw(scroll_pad, row_pad, c_hse + 1, "%8.4f", fortuna_m->house_pos);
    mvwprintw(scroll_pad, row_pad, c_lon, "%8.4f", fortuna_m->longitude);
    mvwprintw(scroll_pad, row_pad, c_lat, "%8.4f", fortuna_m->latitude);
    mvwprintw(scroll_pad, row_pad, c_dec, "%8.4f", fortuna_m->declination);
    mvwprintw(scroll_pad, row_pad, c_ra, "%8.4f", fortuna_m->ra);

    mvwprintw(scroll_pad, row_pad, c_sad, "%8.4f", fortuna_m->sa.sad);

    double pm = 0.0;
    double md = 0.0, hd = 0.0;
    if (METODO_CALCULO_ATIVO == METODO_PLACIDUS_SEMI_ARCO) {
        pm = calcular_posicao_mundana_placidus(fortuna_m->ra, ramc, fortuna_m->sa, &md, &hd);
    }
    else if (METODO_CALCULO_ATIVO == METODO_TOPOCENTRICO) {
        pm = calcular_posicao_mundana_topocentrica(fortuna_m->ra, fortuna_m->declination, ramc, lat, &md, &hd);
    }
    else if (METODO_CALCULO_ATIVO == METODO_REGIOMONTANUS) {
        pm = calcular_posicao_mundana_regiomontanus(fortuna_m->ra, fortuna_m->declination, ramc, lat, &md, &hd);
    }

    mvwprintw(scroll_pad, row_pad, c_pm, "%8.4f", pm);
    mvwprintw(scroll_pad, row_pad, c_ph, "%8.4f", hd);

    wattroff(scroll_pad, COLOR_PAIR(62));

    wattron(scroll_pad, COLOR_PAIR(10));
    wmove(scroll_pad, row_pad + 1, c_obj);
    whline(scroll_pad, ACS_HLINE, table_width - 4);
    wattroff(scroll_pad, COLOR_PAIR(10));

    if (!show_modern_planets) row_pad += 2;

    mvwprintw(table_win, table_height - 3, 2, "(*)%s = %s (%s).", fortuna_m->object, fortuna_m->object_name, METODO_CALCULO_ATIVO == METODO_PLACIDUS_SEMI_ARCO ? _("Placidus") : _("Regiomontanus"));
    mvwprintw(table_win, table_height - 3, table_width - 54, _("(**)PM & HD according to %s."), (METODO_CALCULO_ATIVO == METODO_PLACIDUS_SEMI_ARCO ? _("Method Placidus") : (METODO_CALCULO_ATIVO == METODO_REGIOMONTANUS ? _("Method Regiomontanus") : _("Method Topocentric"))));

    mvwprintw(table_win, table_height - 1, 2, _("Press ESC/Q to return - [↓↑/JK] Scroll"));
    

    // MOTOR DE CONTROLE, TRAVAMENTO E ROLAGEM VERTICAL
    int offset_y = 0;
    int max_scroll_y = row_pad - max_linhas_dados_visiveis;
    if (max_scroll_y < 0) max_scroll_y = 0;

    int altura_barra = max_linhas_dados_visiveis - 1;

    int flag = 0;
    if (DARK_MODE) flag |= A_DIM | A_REVERSE;
    wattron(table_win, COLOR_PAIR(28) | flag);
    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
    wattroff(table_win, COLOR_PAIR(28) | flag);
    wnoutrefresh(table_win);

    mvwaddstr(table_win, 3, table_width - 2, "▲");
    mvwaddstr(table_win, 4 + altura_barra, table_width - 2, "▼");
    
    pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 5, start_x + table_width - 3);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);

    int ch;
    int running = 1;
    while ((ch = wgetch(table_win)) != 27 && ch != 'q' && ch != 'Q' && running) {
        switch (ch) {
            case KEY_UP: 
            case 'k': 
            case 'K':
                if (offset_y > 0) offset_y -= 2;
                break;
                
            case KEY_DOWN: 
            case 'j': 
            case 'J':
                if (offset_y < max_scroll_y) offset_y += 2;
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
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            running = 0;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(table_win) + (getmaxx(table_win) - 2);

                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    if (event.x == col_scrollbar_absoluta) {
                        
                        // Definição das posições verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
                        int linha_seta_cima = 3;
                        int offset_inicio_barra = 3; 
                        int linha_seta_baixo = offset_inicio_barra + altura_barra + 1; // Linha logo após o canal

                        int max_scroll_y = row_pad - max_linhas_dados_visiveis;
                        if (max_scroll_y < 0) max_scroll_y = 0;

                        // ========================================================
                        // A: CLIQUE NA SETA PARA CIMA (▲) - ROLAGEM CONTÍNUA
                        // ========================================================
                        if (linha_clique_janela == linha_seta_cima) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (offset_y > 1) {
                                        offset_y -= 2;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);

                                        wnoutrefresh(table_win);
                                        pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 5, start_x + table_width - 3);
                                        doupdate();
                                    }

                                    napms(80); // Velocidade confortável das setas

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
                        // B: CLIQUE NA SETA PARA BAIXO (▼) - ROLAGEM CONTÍNUA
                        // ========================================================
                        else if (linha_clique_janela == linha_seta_baixo) {
                            if (event.bstate & BUTTON1_PRESSED) {
                                nodelay(table_win, TRUE);
                                while (1) {
                                    if (offset_y < max_scroll_y - 1) {
                                        offset_y += 2;

                                        // Redesenho imediato do Pad e da Scrollbar
                                        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
                                        
                                        wnoutrefresh(table_win);
                                        pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 5, start_x + table_width - 3);
                                        doupdate();
                                    } else {
                                        break;
                                    }

                                    napms(80);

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
                        // C: TRILHO DO PAD (CLIQUE E ARRASTO SEM SALTO)
                        // ========================================================
                        else if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(table_win, TRUE);

                            // Calcula de forma reversa a posição visual exata do indicador do trilho
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && (max_linhas_dados_visiveis) > 1) {
                                linha_trilho_atual = (offset_y * (altura_barra)) / max_scroll_y;
                            }
                            int linha_trilho_janela = linha_trilho_atual + offset_inicio_barra;

                            // Se clicou sobre o trilho existente, ativa o modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            int linha_inicial_mouse = linha_clique_janela;
                            int pad_line_pos_original = offset_y;

                            while (1) {
                                int novo_offset = offset_y;
                                int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                if (modo_arrasto_trilho) {
                                    // Arrasto relativo baseado na movimentação da mão
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if ((max_linhas_dados_visiveis) > 1 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (altura_barra);
                                        novo_offset = pad_line_pos_original + delta_scroll;
                                    }
                                } else {
                                    // Clique absoluto fora do trilho (teleporte de página)
                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_linhas_dados_visiveis) {
                                        if ((max_linhas_dados_visiveis - 1) > 0 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (altura_barra);
                                        }
                                    }
                                }

                                novo_offset = (novo_offset / 2) * 2;

                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (offset_y != novo_offset) {
                                    offset_y = novo_offset;
                                    
                                    // Redesenho imediato
                                    desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
                                        
                                    wnoutrefresh(table_win);
                                    pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 5, start_x + table_width - 3);
                                    doupdate();
                                }
    
    
                                // Se for um clique estático fora do trilho, encerra o loop na hora
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }
                                napms(10); // Rastreamento fino de arrasto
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
                }
                break;
            }
            break;
        }
        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(table_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar3(table_win, offset_y, row_pad, max_linhas_dados_visiveis, altura_barra, 3);
        wattroff(table_win, COLOR_PAIR(28) | flag);
        wnoutrefresh(table_win);

        pnoutrefresh(scroll_pad, offset_y, 0, start_y + 4, start_x + 2, start_y + table_height - 5, start_x + table_width - 3);
        doupdate();
    }
    
    delwin(scroll_pad);
    delwin(shadow_win);
    delwin(table_win);

    drag_and_drop_off();
}




void display_houses(PlotObject *plots, double *cusps, char pHouse[12][100], char **house_ruler, char *house_system) {
    
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 33;
    int table_width = max_x - 60 > 90 ? max_x - 60 : 90;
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
    const char *title = _(" Houses ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);

    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED, NULL);
    mouseinterval(100);


    wattron(table_win, A_BOLD);
    mvwprintw(table_win, 2, 2, _("   House    Cusp         Rulers(Dom/Exalt)  Objects in the House "));
    wattroff(table_win, A_BOLD);

    int row = 4;
    for (int i = 1; i <= 12; i++) {

        if (i > 1) wattron(table_win, COLOR_PAIR(10));
        wmove(table_win, row - 1, 2);
        whline(table_win, ACS_HLINE, table_width - 4);
        if (i > 1) wattroff(table_win, COLOR_PAIR(10));

        char house_num[4];
        snprintf(house_num, sizeof(house_num), "%02d", i);

        char sign_str[10];




        int degree = (int)fmod(cusps[i], 30.0);

        // 1. Pega apenas a fração decimal do grau
        double graus_decimais = cusps[i];
        double fracao_grau = graus_decimais - (int)graus_decimais;

        // 2. Calcula minutos decimais e extrai os segundos com arredondamento
        double minutos_decimais = fracao_grau * 60.0;
        int min = (int)minutos_decimais;
        
        double segundos_decimais = (minutos_decimais - min) * 60.0;
        int seg = (int)round(segundos_decimais);

        // 3. TRATAMENTO CRÍTICO DE ESTOURO (O Efeito Cascata de Arredondamento)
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

        

        snprintf(sign_str, sizeof(sign_str), "%s", get_sign((int)(cusps[i] / 30)));
        
        if (i == 1 || i == 4 || i == 7 || i == 10) {
            wattron(table_win, A_BOLD);
        }

        char angle[10] = "  ";
        switch(i) {
            case 1: 
                snprintf(angle, 10, "%s", "AC"); 
                break;
            case 4:
                snprintf(angle, 10, "%s", "IC"); 
                break;
            case 7: 
                snprintf(angle, 10, "%s", "DC"); 
                break;
            case 10: 
                snprintf(angle, 10, "%s", "MC"); 
                break;
            default: 
                snprintf(angle, 10, "%s", "  "); 
                break;
        }
                
        mvwprintw(table_win, row, 3, "%s %s      %02d°%s%02d'%02d\"      %s\t\t%s", angle, house_num, degree, sign_str, min, seg, house_ruler[i], pHouse[i - 1]);
        wattroff(table_win, A_BOLD);

        row += 2;

    }
    wmove(table_win, row - 1, 2);
    whline(table_win, ACS_HLINE, table_width - 4);

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, table_height - 4, 2, _("House System: "));
    wattroff(table_win, A_BOLD);

    wprintw(table_win, "%s", house_system);


    // Add instructions
    mvwprintw(table_win, table_height - 2, table_width - 47, _("           Press F3 or [x]: Aspects with Cusps"));
    mvwprintw(table_win, table_height - 1, 2, _("Press ESC to return to chart"));
    
    // Refresh the window
    wnoutrefresh(table_win);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);
    
    int ch;

    do {
        ch = wgetch(table_win);
        
        if (ch == KEY_F(3) || ch == 'x' || ch == 'X') {
            AspectHouseMatrix matrix = {0}; 
            matrix = calculate_aspects_with_cusps(plots, cusps);

            display_aspects_with_cusps(plots, cusps, &matrix);
            
            touchwin(shadow_win);
            wrefresh(shadow_win);
            touchwin(table_win);
            wrefresh(table_win);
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

    } while (ch != 27 && ch != 'q');
    
    // Clean up
    delwin(shadow_win);
    delwin(table_win);
    touchwin(stdscr); 
    refresh();
}


static void format_hour(char *buffer, size_t size, double total_hours) {
        
    int h = (int)total_hours;

    if (h < 0) {
        snprintf(buffer, size, "--:--:--");
        return; 
    }
    
    // Extrai os minutos da parte fracionária das horas
    double total_minutes = (total_hours - h) * 60.0;
    int m = (int)total_minutes;
    
    // Extrai os segundos da parte fracionária dos minutos
    // O +0.5 serve para arredondar corretamente em vez de truncar
    int s = (int)((total_minutes - m) * 60.0 + 0.5 / 3600000.0);
    
    // Ajuste opcional para o caso do arredondamento dar 60 segundos
    if (s >= 60) { s = 0; m++; }
    if (m >= 60) { m = 0; h++; }

    snprintf(buffer, size, "%02d:%02d:%02d", h, m, s);
}


void display_hours(int week_day, double *hours, int planetary_hour, double daytime_hour, double nighttime_hour, int *strength_planets, PlanetDignities *dig) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 30;
    int table_width = 90;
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
    wbkgd(table_win, COLOR_PAIR(6) | FLAGS);

    wattron(table_win, A_BOLD);
    const char *title = _(" Planetary Hours ");
    mvwprintw(table_win, 0, (table_width - 17) / 2, title);

    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED, NULL);
    mouseinterval(100);

    int row = 4;
    
    mvwprintw(table_win, 2, 4, _("Day:"));
    mvwprintw(table_win, 2, 42, _("Night:"));
    wattroff(table_win, A_BOLD);

    for (int i = 0; i < 6; i++) {
        // Aumentado para 12 para caber "HH:MM:SS\0" com segurança
        char p_hour[12];
        char p_hour2[12];
        char p_hour3[12];
        char p_hour4[12];
        
        // Chamadas simples da função auxiliar
        
        format_hour(p_hour, sizeof(p_hour), hours[i]);
        format_hour(p_hour2, sizeof(p_hour2), hours[i+6]);
        format_hour(p_hour3, sizeof(p_hour3), hours[i+12]);
        format_hour(p_hour4, sizeof(p_hour4), hours[i+18]);
    
        int flag_mod = A_REVERSE;
        int night_color_pair = 54;
        int highlight_day_color = 15;
        int highlight_night_color = 54;

        if (DARK_MODE) {
            flag_mod |= A_NORMAL;
            night_color_pair = 32;
            highlight_day_color = 21;
            highlight_night_color = 31;
        }

        
        if (i + 1 == planetary_hour) wattron(table_win, COLOR_PAIR(highlight_day_color) | flag_mod); else wattron(table_win, COLOR_PAIR(15));
        mvwprintw(table_win, row, 4, "%2d) %s  %s  ", i + 1, p_hour, planet_regent_symbols[get_hour_regent(week_day - 1, i)]);
        if (i + 1 == planetary_hour) wattroff(table_win, COLOR_PAIR(highlight_day_color) | flag_mod); else wattroff(table_win, COLOR_PAIR(15));

        if (i + 1 + 6 == planetary_hour) wattron(table_win, COLOR_PAIR(highlight_day_color) | flag_mod); else wattron(table_win, COLOR_PAIR(15));
        mvwprintw(table_win, row, 24, "%2d) %s  %s  ", i + 1 + 6, p_hour2, planet_regent_symbols[get_hour_regent(week_day - 1, i + 6)]);
        if (i + 1 + 6 == planetary_hour) wattroff(table_win, COLOR_PAIR(highlight_day_color) | flag_mod); else wattroff(table_win, COLOR_PAIR(15) );

        
        if (i + 1 + 12 == planetary_hour) wattron(table_win, COLOR_PAIR(highlight_night_color) | flag_mod); else wattron(table_win, COLOR_PAIR(night_color_pair));
        mvwprintw(table_win, row, 44, "%2d) %s  %s  ", i + 1 + 12, p_hour3, planet_regent_symbols[get_hour_regent(week_day - 1, i + 12)]);
        if (i + 1 + 12 == planetary_hour) wattroff(table_win, COLOR_PAIR(highlight_night_color) | flag_mod);else wattroff(table_win, COLOR_PAIR(night_color_pair));
        
        if (i + 1 + 18 == planetary_hour) wattron(table_win, COLOR_PAIR(highlight_night_color) | flag_mod); else wattron(table_win, COLOR_PAIR(night_color_pair));
        mvwprintw(table_win, row, 64, "%2d) %s  %s  ", i + 1 + 18, p_hour4, planet_regent_symbols[get_hour_regent(week_day - 1, i + 18)]);
        if (i + 1 + 18 == planetary_hour) wattroff(table_win, COLOR_PAIR(highlight_night_color) | flag_mod); else wattroff(table_win, COLOR_PAIR(night_color_pair));
        row += 2;
    }

    wattron(table_win, A_BOLD);
    mvwprintw(table_win, row + 1, 40, _("Next day (hour 1):"));
    
    char p_next_rise[12];
    format_hour(p_next_rise, sizeof(p_next_rise), hours[24]); // 25º elemento do array é o next sunrise    
    wattron(table_win, COLOR_PAIR(15));
    mvwprintw(table_win, row + 1, 64, "%2d) %s  %s  ", 1, p_next_rise, planet_regent_symbols[get_hour_regent((week_day % 7), 0)]);
    wattroff(table_win, COLOR_PAIR(15));

    char hour_len1[12];
    char hour_len2[12];

    format_hour(hour_len1, sizeof(hour_len1), daytime_hour);
    format_hour(hour_len2, sizeof(hour_len2), nighttime_hour);

    mvwprintw(table_win, row + 4, 4, "%s: %.4f (%s)", _("  Hour length (Day)"), daytime_hour, hour_len1);
    mvwprintw(table_win, row + 5, 4, "%s: %.4f (%s)", _("Hour length (Night)"), nighttime_hour, hour_len2);

    const char *regent_day_str = planet_regent_symbols[get_hour_regent(week_day - 1, (MAPA_DIURNO_CIVIL)?0:12)];
    const char *regent_hour_str = planet_regent_symbols[get_hour_regent(week_day - 1, planetary_hour - 1)];

    mvwprintw(table_win, row + 9, 4, "%s %s(%d)/%s(%d): %s / %s", _("Chart's Planetary"), (MAPA_DIURNO_CIVIL)?_("Day"):_("Night"), week_day, _("Hour"), planetary_hour, regent_day_str, regent_hour_str);
    
    
    const char **ascii_art = get_planet_ascii_by_gliph((char *)regent_day_str);
            
    if (MAPA_DIURNO_CIVIL ) {
       wattron(table_win, COLOR_PAIR(8));
    }
    else {
        wattron(table_win, COLOR_PAIR(7));
    } 

    mvwprintw(table_win, row + 4, 64, "%s", ascii_art[0]);
    mvwprintw(table_win, row + 5, 64, "%s", ascii_art[1]);
    mvwprintw(table_win, row + 6, 64, "%s", ascii_art[2]);
    mvwprintw(table_win, row + 7, 64, "%s", ascii_art[3]);
    mvwprintw(table_win, row + 8, 64, "%s", ascii_art[4]);
    mvwprintw(table_win, row + 9, 64, "%s", ascii_art[5]);
       
    const char **ascii_art1 = get_planet_ascii_by_gliph((char *)regent_hour_str);
            
    mvwprintw(table_win, row + 4, 72, "%s", ascii_art1[0]);
    mvwprintw(table_win, row + 5, 72, "%s", ascii_art1[1]);
    mvwprintw(table_win, row + 6, 72, "%s", ascii_art1[2]);
    mvwprintw(table_win, row + 7, 72, "%s", ascii_art1[3]);
    mvwprintw(table_win, row + 8, 72, "%s", ascii_art1[4]);
    mvwprintw(table_win, row + 9, 72, "%s", ascii_art1[5]);

    mvwprintw(table_win, row + 10, 63, "%s   %s", (MAPA_DIURNO_CIVIL)?_(" Day"):_("Night"), (MAPA_DIURNO_CIVIL)?_("  Hour"):_("Hour"));
       
    if (MAPA_DIURNO_CIVIL) {
        wattroff(table_win, COLOR_PAIR(8) | A_BOLD);
    }
    else {
        wattroff(table_win, COLOR_PAIR(7) | A_BOLD);
    }
    
    mvwprintw(table_win, table_height - 2, table_width - 55, _("        Press [i] to Open Interpretation Window"));
    mvwprintw(table_win, table_height - 1, 2, _("Press ESC to return to chart | [i] for interpretation."));
    
    // Refresh the window
    wnoutrefresh(table_win);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);
    
    // Wait for ESC key press
    int ch;
    do {
        ch = wgetch(table_win);
        
        /* GATILHO: Se pressionar 'i', abre o relatório corrido */
        if (ch == 'i' || ch == 'I') {
            int regente_dia = converter_codigo_planeta(get_hour_regent(week_day - 1, (MAPA_DIURNO_CIVIL)?0:12));
            int regente_hora = converter_codigo_planeta(get_hour_regent(week_day - 1, planetary_hour - 1));

            int strength_reg_day = strength_planets[regente_dia - 1];
            int strength_reg_hour = strength_planets[regente_hora - 1];

            int dig_reg_day = dig[regente_dia - 1].essential + dig[regente_dia - 1].accidental;
            int dig_reg_hour = dig[regente_hora - 1].essential + dig[regente_hora - 1].accidental;


            abrir_janela_interpretacao_horas(regente_dia, 
                                             regente_hora, 
                                             regent_day_str, 
                                             regent_hour_str,
                                             strength_reg_day,
                                             strength_reg_hour,
                                             dig_reg_day,
                                             dig_reg_hour);
            
            /* Ao fechar o relatório, redesenha a janela do painel para limpar resíduos */
            touchwin(stdscr);
            touchwin(shadow_win);
            touchwin(table_win);
            wnoutrefresh(stdscr);
            wnoutrefresh(shadow_win);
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
    
    // Clean up
    delwin(shadow_win);
    delwin(table_win);
    touchwin(stdscr); 
    refresh();
}



void abrir_janela_interpretacao_horas(int regente_dia, int regente_hora, const char *regent_day_str, const char *regent_hour_str, int strength_reg_day, int strength_reg_hour, int dig_reg_day, int dig_reg_hour) {
    int p_max_y, p_max_x;
    getmaxyx(stdscr, p_max_y, p_max_x); 

    // 1. DIMENSIONAMENTO RESPONSIVO DA JANELA
    int i_height = p_max_y - 6;
    if (i_height > 24) i_height = 24; 
    int i_width = p_max_x - 12;
    if (i_width > 102) i_width = 102;   

    int i_start_y = (p_max_y - i_height) / 2;
    int i_start_x = (p_max_x - i_width) / 2;

    // 2. CRIAÇÃO E RENDERIZAÇÃO DA JANELA DE SOMBRA (FUNDO)
    WINDOW *shadow_win = newwin(i_height, i_width, i_start_y + 1, i_start_x + 1);
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9)); // Par de cor preta/escura para a sombra
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    // 3. CRIAÇÃO DA MOLDURA PRINCIPAL
    WINDOW *border_win = newwin(i_height, i_width, i_start_y, i_start_x);
    wbkgd(border_win, COLOR_PAIR(13) | FLAGS);
    box(border_win, 0, 0);
    
    wattron(border_win, A_BOLD);
    const char *title = _(" Planetary Hours Analysis ");
    mvwprintw(border_win, 0, (i_width - get_visual_width(title)) / 2, title);
    wattroff(border_win, A_BOLD);

    int col_fechar = getmaxx(border_win) - 4;

    wattron(border_win, COLOR_PAIR(13));
    mvwprintw(border_win, 0, col_fechar, "[");
    mvwprintw(border_win, 0, col_fechar + 2, "]");
    wattroff(border_win, COLOR_PAIR(13));

    wattron(border_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(border_win, 0, col_fechar + 1, "✖");
    wattroff(border_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED, NULL);
    mouseinterval(100);
    
    mvwprintw(border_win, i_height - 1, (i_width - 44) / 2, _(" [↓↑|JK: Scroll | Q|ESC: Return] "));
    wnoutrefresh(border_win);

    doupdate();

    // 4. CRIAÇÃO DA PAD INTERNA COM MAIS ESPAÇO HORIZONTAL
    int pad_lines = 150; // Aumentado para suportar os novos espaços em branco
    int pad_cols = i_width - 6; // Margem lateral ligeiramente maior para o texto respirar
    WINDOW *pad = newpad(pad_lines, pad_cols);
    wbkgd(pad, COLOR_PAIR(13) | FLAGS);
    //keypad(pad, TRUE);
    idlok(pad, TRUE);
    scrollok(pad, TRUE);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(100);

    drag_and_drop_on();

    char str[512];
    char str2[512];

    // 5. ESCRITA DOS TEXTOS NA PAD (COM ESPAÇAMENTO E MARGENS REFORÇADAS)
    wprintw(pad, "\n");

    int line_count = 1;

    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    wattron(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, _("  1. REGENT OF THE %s: %s  \n"), (MAPA_DIURNO_CIVIL) ? _("DAY") : _("NIGHT"), regent_day_str);
    wattroff(pad, A_BOLD | COLOR_PAIR(15));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");
    
    line_count += 4;

    switch(regente_dia) {
        case 1: // Sol
            wprintw(pad, _("Leadership and visibility."));
            break;
        case 2: // Lua
            wprintw(pad, _("A day marked by a certain restlessness and heightened sensitivity."));
            break;
        case 3: // Mercúrio
            wprintw(pad, _("A day for communications, studies, business, and partnerships."));
            break;
        case 4: // Vênus
            wprintw(pad, _("A day associated with pleasure and comfort."));
            break;
        case 5: // Marte
            wprintw(pad, _("Beginnings, action, competition, achievements, and discipline."));
            break;
        case 6: // Júpiter
            wprintw(pad, _("A favorable day for any undertaking."));
            break;
        case 7: // Saturno
            wprintw(pad, _("Discipline, patience, and deep reflection."));
            break;
    }
    wprintw(pad, "\n\n"); 

    line_count += 3;

    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    wattron(pad, A_BOLD | COLOR_PAIR(54));
    wprintw(pad, _("  2. REGENT OF THE HOUR: %s  \n"), regent_hour_str);
    wattroff(pad, A_BOLD | COLOR_PAIR(54));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");
    
    line_count += 4;

    switch(regente_hora) {
        case 1: // Sol
            snprintf(str, 512, _("This is a favorable time for energetic activities or those involving leadership. "
                           "It is a suitable time for public actions and activities requiring visibility; therefore, "
                           "it is a good moment to speak with influential people.\n"
                           "It is a neutral time for business dealings, weddings, and construction projects.\n\n"));
            snprintf(str2, 512, _("Time to shine. It favors activities requiring energy or matters related to strength, power, "
                           "and leadership. This is a moment when your energy will be in full swing. It is a good time "
                           "to deal with matters concerning money, prosperity, and business, as well as to look for a "
                           "job, make plans for the future, and buy new things.\n"));
            break;
        case 2: // Lua
            snprintf(str, 512, _("A favorable time for all domestic activities (especially buying food) and for anything "
                           "requiring imagination (ranging from useful inventions to activities that are not recommended, "
                           "such as fraud and acts of betrayal). \n"
                           "A beneficial time for tasks requiring rapid execution. \n"
                           "Unfavorable for tasks requiring stability.\n\n"));
            snprintf(str2, 512, _("Ideal for routine tasks. It is a good time to review and re-evaluate your feelings and emotions. "
                           "Your sensitivity will be heightened, making you more emotionally volatile than usual. "
                           "It is a favorable time for making quick decisions, cleaning and organizing your home or business, "
                           "and traveling to visit relatives. However, it is not a good time to move house.\n"));
            break;
        case 3: // Mercúrio
            snprintf(str, 512, _("Mercury is suitable for communication, as well as for sending, signing, and renewing documents. "
                           "It is favorable for study, writing, teaching, and general learning activities, as well as for "
                           "business, commerce, and all forms of communication and partnerships. "
                           "It favors requests of all kinds (including prayers and marriage proposals).\n"
                           "It is a good time for medical treatments and travel, especially for business purposes.\n\n"));
            snprintf(str2, 512, _("Time for communication. It is an excellent time for sending documents and signing contracts, "
                           "closing profitable deals, sending letters, and consulting with lawyers. "
                           "You will find success in signing paperwork during this period. "
                           "It is also a good time to obtain or renew official documents, engage in study-related "
                           "activities or teaching in general, and memorize texts.\n"));
            break;
        case 4: // Vênus
            snprintf(str, 512, _("A suitable time for harmony and beauty, and ideal for pleasure, social contacts, and "
                           "relationships. "
                           "A good moment to purchase ornaments and items related to beauty, as well as things associated "
                           "with pleasure and entertainment. "
                           "An excellent time for weddings and partnerships, as well as for speaking with superiors, "
                           "authorities, and women in general. "
                           "Given the playful and carefree nature of Venus, activities requiring great seriousness, "
                           "concentration, or effort are not recommended.\n\n"));
            snprintf(str2, 512, _("A time for harmony and matters related to beauty. It is ideal for activities centered on "
                           "pleasure, as well as for intimate encounters, social interactions, and relationships. "
                           "It is an excellent time to boost your social life. "
                           "Do you want to buy something beautiful that will last a lifetime? This is the perfect moment to "
                           "purchase items for your home, refresh your wardrobe, or set a date for your engagement or a "
                           "happy wedding.\n"));
            break;
        case 5: // Marte
            snprintf(str, 512,  _("A time for action, achievements, and new beginnings. Ideal for starting treatments and "
                           "medication. It favors any work involving fire.\n"
                           "A suitable time for assertive, competitive, and bold endeavors, though caution regarding "
                           "conflicts and disagreements is necessary.\n"
                           "Not a recommended time for negotiations, travel, construction activities, dealing with "
                           "superiors and authorities, or forming partnerships.\n\n"));
            snprintf(str2, 512, _("A time for action, achievements, and picking up where you left off. "
                           "It is ideal for tasks requiring discipline, assertiveness, and a competitive spirit. "
                           "Caution is advised regarding arguments, accidents, and fires, given the powerful energy of "
                           "this hour.\n"));
            break;
        case 6: // Júpiter
            snprintf(str, 512, _("An auspicious time to launch any type of venture or project. An ideal moment for broadening "
                           "horizons and finding inspiration.\n"
                           "It is a balanced, tranquil period, favorable for changes and financial matters, as well as for "
                           "business, travel, medical treatments, and construction.\n"
                           "A good time to address matters of peace and harmony, friendship, and governance.\n\n"));
            snprintf(str2, 512, _("It is time to expand toward new horizons and find happiness. It brings inspiration. "
                           "This is the ideal moment for shopping, making visits, and handling matters related to money, "
                           "abundance, and prosperity, as well as for expediting legal issues.\n"));
            break;
        case 7: // Saturno
            snprintf(str, 512, _("A suitable time for deep reflection, organizing ideas, and carrying out tasks that "
                           "require patience and discipline.\n"
                           "It may bring moments of mild depression due to the planet's melancholic nature; therefore, "
                           "one should be wary of thoughts centered on sadness.\n"
                           "A good time to devise strategies against adversaries.\n"
                           "Not a recommended time for medical treatments, taking medication, or speaking with authorities "
                           "and superiors. It is also ill-advised for construction activities or forming partnerships "
                           "(such as business ventures or marriages).\n\n"));
            snprintf(str2, 512, _("It is time to resolve matters. This period calls for deep reflection, a restructuring of ideas, "
                           "and the execution of tasks requiring patience and discipline. It is a more tense time that "
                           "demands attention and care, as conditions tend to be unfavorable for almost everything. "
                           "It is a good time to attend to your health and pay close attention to any proposals made to you. "
                           "It is excellent for wrapping up affairs but terrible for starting new things.\n"));
            break;
    }

    line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);
    line_count += print_split_lines(pad, str2, MAX_LINE_WIDTH);
    
    wprintw(pad, "\n\n");

    line_count += 2;


    // SYNTHESIS
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    wattron(pad, A_BOLD | COLOR_PAIR(32));
    wprintw(pad, _("  3. PLANETARY ALIGNMENT SYNTHESIS:  \n"));
    wattroff(pad, A_BOLD | COLOR_PAIR(32));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");

    line_count += 4;

    // To keep it readable, we check the Day first, then the Hour.
    wattron(pad, A_DIM);       
               
    switch(regente_dia) {
        case 1: // Sun
            switch(regente_hora) {
                case 1: wprintw(pad, _("A moment of peak vitality and visible leadership.")); break;
                case 2: wprintw(pad, _("Emotional sensitivity meets outward energy.")); break;
                case 3: wprintw(pad, _("Communicative leadership; a time to speak with authority.")); break;
                case 4: wprintw(pad, _("A beautiful moment for public displays of affection or art.")); break;
                case 5: wprintw(pad, _("Aggressive leadership; use your power with caution.")); break;
                case 6: wprintw(pad, _("Expanding your influence through visible action.")); break;
                case 7: wprintw(pad, _("Structured success; leading with discipline.")); break;
            }
            break;
        case 2: // Moon
            switch(regente_hora) {
                case 1: wprintw(pad, _("Action driven by intuition.")); break;
                case 2: wprintw(pad, _("A quiet, reflective moment of domestic peace.")); break;
                case 3: wprintw(pad, _("Quick changes in moods; perfect for writing or chatting.")); break;
                case 4: wprintw(pad, _("A day of aesthetic beauty and emotional comfort.")); break;
                case 5: wprintw(pad, _("A turbulent day; emotions may fuel physical conflicts.")); break;
                case 6: wprintw(pad, _("An expansive time for emotional growth and travel.")); break;
                case 7: wprintw(pad, _("A day of emotional boundaries and serious reflection.")); break;
            }
            break;
        case 3: // Mercury
            switch(regente_hora) {
                case 1: wprintw(pad, _("A sharp, communicative start to a powerful day.")); break;
                case 2: wprintw(pad, _("Fluid communication influenced by deep emotions.")); break;
                case 3: wprintw(pad, _("The peak of intellectual and commercial activity.")); break;
                case 4: wprintw(pad, _("Artistic expression through words and design.")); break;
                case 5: wprintw(pad, _("A sharp, potentially argumentative energy.")); break;
                case 6: wprintw(pad, _("A great time for business expansion and ideas.")); break;
                case 7: wprintw(pad, _("Logical, structured, and disciplined communication.")); break;
            }
            break;
        case 4: // Venus
            switch(regente_hora) {
                case 1: wprintw(pad, _("Radiant beauty meets solar visibility.")); break;
                case 2: wprintw(pad, _("A soft, romantic, and emotionally harmonious moment.")); break;
                case 3: wprintw(pad, _("Charming words and attractive social connections.")); break;
                case 4: wprintw(pad, _("Maximum pleasure, harmony, and aesthetic joy.")); break;
                case 5: wprintw(pad, _("Passionate energy meeting artistic grace.")); break;
                case 6: wprintw(pad, _("Luxurious and abundant social encounters.")); break;
                case 7: wprintw(pad, _("Classic, disciplined elegance and refined taste.")); break;
            }
            break;
        case 5: // Mars
            switch(regente_hora) {
                case 1: wprintw(pad, _("Heroic action and bold, visible leadership.")); break;
                case 2: wprintw(pad, _("Sudden, impulsive movements driven by passion.")); break;
                case 3: wprintw(pad, _("Decisive, sharp, and energetic communication.")); break;
                case 4: wprintw(pad, _("Intense passion and physical attraction.")); break;
                case 5: wprintw(pad, _("Unbridled energy and pure, competitive drive.")); break;
                case 6: wprintw(pad, _("Bold, expansive, and courageous new undertakings.")); break;
                case 7: wprintw(pad, _("Hard-fought victories through endurance and strength.")); break;
            }
    
            break;
        case 6: // Jupiter
            switch(regente_hora) {
                case 1: wprintw(pad, _("Great prosperity and public recognition.")); break;
                case 2: wprintw(pad, _("Expansive moods and fortunate travels.")); break;
                case 3: wprintw(pad, _("Profitable deals and wise negotiations.")); break;
                case 4: wprintw(pad, _("Joyful abundance in your social life.")); break;
                case 5: wprintw(pad, _("Large-scale, energetic, and prosperous projects.")); break;
                case 6: wprintw(pad, _("Maximum expansion and unparalleled luck.")); break;
                case 7: wprintw(pad, _("Wise, structured growth and long-term gains.")); break;
            }
            break;
        case 7: // Saturn
            switch(regente_hora) {
                case 1: wprintw(pad, _("Serious leadership and heavy responsibility.")); break;
                case 2: wprintw(pad, _("Somber reflection and emotional restraint.")); break;
                case 3: wprintw(pad, _("Careful, methodical, and slow communication.")); break;
                case 4: wprintw(pad, _("Tasteful restraint and classic, structured beauty.")); break;
                case 5: wprintw(pad, _("Intense discipline and defensive strength.")); break;
                case 6: wprintw(pad, _("Expanding through careful, structured planning.")); break;
                case 7: wprintw(pad, _("The peak of discipline, duty, and endurance.")); break;
            }
            break;
    }
    
    line_count++;

    wprintw(pad, "\n\n");

    line_count += 2;

    // SYNTHESIS
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    wattron(pad, A_BOLD | COLOR_PAIR(27));
    wprintw(pad, _("  4. REGENTS' STRENGTH:  \n"));
    wattroff(pad, A_BOLD | COLOR_PAIR(27));
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n\n");
    
    line_count += 4;

    wattroff(pad, A_DIM);


    /* Calcula os pontos ponderados reais apenas para a string informativa do texto */
    double weights[100];
    get_weights(weights, show_modern_planets);
    int pontos_finais_exibicao_day = (int)ceil(((double)strength_reg_day * weights[regente_dia]) / 10.0);

    wattron(pad, A_BOLD); 
    wprintw(pad, _(" • REGENT OF %s: ( %s )\n\n"), (MAPA_DIURNO_CIVIL)?_("THE DAY"):_("THE NIGHT"), regent_day_str);
    wattroff(pad, A_BOLD);

    line_count += 2;

    snprintf(str, 512, _("The base dignity score of the Regent of %s is: %d.\n"
                    "Its relative cosmic efficiency is: %d%% (Resulting in %d Net Strength Points).\n\n"), 
            (MAPA_DIURNO_CIVIL)?_("the Day"):_("the Night"), dig_reg_day, strength_reg_day, pontos_finais_exibicao_day);
    
    line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);
    wattron(pad, A_BOLD); 
    wprintw(pad, _("Structural Efficiency Verdict:\n\n"));
    wattroff(pad, A_BOLD);

    line_count += 2;

    // Julgamento por porcentagem pura e justa: Mercúrio com 83% fica verde!
    if (strength_reg_day >= 65) {
        wattron(pad, A_BOLD | A_REVERSE | COLOR_PAIR(54)); // Excelente / Verde
        wprintw(pad, _(" • HIGH OPERATIONAL CAPACITY (EXCELLENT CHAPTER):\n\n"));
        wattroff(pad, A_BOLD | A_REVERSE | COLOR_PAIR(54));

        line_count += 2;

        snprintf(str, 512, _("This planet commands %s with magnificent backing.\n"
                        "Because its cosmic efficiency is highly abundant (%d%%), it acts as an honored\n"
                        "and powerful executive. The promises of this planet will manifest with clarity,\n"
                        "bringing structural progress, sudden expansion, and minimal friction.\n\n\n"), (MAPA_DIURNO_CIVIL)?_("the day"):_("the night"), strength_reg_day);
    } 
    else if (strength_reg_day >= 35) {
        wattron(pad, A_BOLD | COLOR_PAIR(8)); // Moderado / Azul
        wprintw(pad, _(" • MODERATE OPERATIONAL CAPACITY (BALANCED CHAPTER):\n\n"));
        wattroff(pad, A_BOLD | COLOR_PAIR(8));

        line_count += 2;

        snprintf(str, 512, _("This planet holds average, stable ground in your baseline blueprint (%d%%).\n"
                        "It possesses the standard authority to execute its functions, but will demand steady\n"
                        "discipline and continuous focus from you. Events will unfold normally, tracking your\n"
                        "real-world daily effort without extraordinary windfalls or sudden structural collapses.\n\n\n"), strength_reg_day);
    } 
    else {
        wattron(pad, A_BOLD | COLOR_PAIR(11)); // Crítico / Vermelho
        wprintw(pad, _(" • CRITICAL CAPACITY DRAIN (MUTED OR IMPEDED CHAPTER):\n\n"));
        wattroff(pad, A_BOLD | COLOR_PAIR(11));

        line_count += 2;

        snprintf(str, 512, _("WARNING: The Lord of %s operates under extreme systemic debility (%d%%).\n"
                        "Even though it governs this time stream, it lacks the raw vital\n"
                        "resources to fulfill its promises easily. The sectors it triggers this day will demand\n"
                        "intense adjustments, manifesting through chronic delays, heavy exhaustion,\n"
                        "administrative blocks, or the feeling of working against a locked door.\n\n\n"), (MAPA_DIURNO_CIVIL)?_("the Day"):_("the Night"), strength_reg_day);
    }

    line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

    wprintw(pad, "\n\n");
    line_count += 2;

    int pontos_finais_exibicao_hour = (int)ceil(((double)strength_reg_hour * weights[regente_hora]) / 10.0);

    wattron(pad, A_BOLD); 
    wprintw(pad, _(" • REGENT OF THE HOUR: ( %s )\n\n"), regent_hour_str);
    wattroff(pad, A_BOLD);

    line_count += 2;

    snprintf(str, 512, _("The base dignity score of the Regent of the hour is: %d.\n"
                    "Its relative cosmic efficiency is: %d%% (Resulting in %d Net Strength Points).\n\n"), 
            dig_reg_hour, strength_reg_hour, pontos_finais_exibicao_hour);
    
    line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);
    wattron(pad, A_BOLD); 
    wprintw(pad, _("Structural Efficiency Verdict:\n\n"));
    wattroff(pad, A_BOLD);

    line_count += 2;

    // Julgamento por porcentagem pura e justa: Mercúrio com 83% fica verde!
    if (strength_reg_hour >= 65) {
        wattron(pad, A_BOLD | A_REVERSE | COLOR_PAIR(54)); // Excelente / Verde
        wprintw(pad, _(" • HIGH OPERATIONAL CAPACITY (EXCELLENT CHAPTER):\n\n"));
        wattroff(pad, A_BOLD | A_REVERSE | COLOR_PAIR(54));

        line_count += 2;

        snprintf(str, 512, _("This planet commands the hour with magnificent backing.\n"
                        "Because its cosmic efficiency is highly abundant (%d%%), it acts as an honored\n"
                        "and powerful executive. The promises of this planet will manifest with clarity,\n"
                        "bringing structural progress, sudden expansion, and minimal friction.\n\n\n"), strength_reg_hour);
    } 
    else if (strength_reg_hour >= 35) {
        wattron(pad, A_BOLD | COLOR_PAIR(8)); // Moderado / Azul
        wprintw(pad, _(" • MODERATE OPERATIONAL CAPACITY (BALANCED CHAPTER):\n\n"));
        wattroff(pad, A_BOLD | COLOR_PAIR(8));

        line_count += 2;

        snprintf(str, 512, _("This planet holds average, stable ground in your baseline blueprint (%d%%).\n"
                        "It possesses the standard authority to execute its functions, but will demand steady\n"
                        "discipline and continuous focus from you. Events will unfold normally, tracking your\n"
                        "real-world daily effort without extraordinary windfalls or sudden structural collapses.\n\n\n"), strength_reg_hour);
    } 
    else {
        wattron(pad, A_BOLD | COLOR_PAIR(11)); // Crítico / Vermelho
        wprintw(pad, _(" • CRITICAL CAPACITY DRAIN (MUTED OR IMPEDED CHAPTER):\n\n"));
        wattroff(pad, A_BOLD | COLOR_PAIR(11));

        line_count += 2;

        snprintf(str, 512, _("WARNING: The Lord of the hour operates under extreme systemic debility (%d%%).\n"
                        "Even though it governs this time stream, it lacks the raw vital\n"
                        "resources to fulfill its promises easily. The sectors it triggers this day will demand\n"
                        "intense adjustments, manifesting through chronic delays, heavy exhaustion,\n"
                        "administrative blocks, or the feeling of working against a locked door.\n\n\n"), strength_reg_hour);
    }

    line_count += print_split_lines(pad, str, MAX_LINE_WIDTH);

    wprintw(pad, "\n\n");

    line_count += 2;

    wattron(pad, A_DIM);
    wprintw(pad, "───────────────────────────────────────────────────────────────────────────────────────────────\n");
    wprintw(pad, _("  [NARRATIVE END] - Press 'Q' or ESC to return to the table.\n"));
    wattroff(pad, A_DIM);

    line_count += 2;

    // 6. LOOP DE INTERAÇÃO E REDESENHO CONSTANTE DA PAD
    int pad_line_pos = 0;
    //int max_scroll_y = (qtd_vencedores > 1) ? 90 : 45; // Adapta a profundidade de scroll
    int ch;
    
   
    // Altura visível real onde o texto do pad aparece na tela
    int visible_height = (i_start_y + i_height - 4) - (i_start_y + 1) + 1;
    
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

        // --- 2. ENVIAR JANELAS PARA O BUFFER (Ordem correta de renderização) ---
        wnoutrefresh(border_win); 
        // pnoutrefresh envia os dados do pad diretamente para a tela virtual
        pnoutrefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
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
                        
                        // Definição das posições verticais (Seta de Cima é linha 1, Canal inicia na linha 2)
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
                                        int flag = 0;
                                        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
                                        wattron(border_win, COLOR_PAIR(28) | flag);
                                        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);
                                        wattroff(border_win, COLOR_PAIR(28) | flag);

                                        wnoutrefresh(border_win);
                                        pnoutrefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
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
                                        int flag = 0;
                                        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
                                        wattron(border_win, COLOR_PAIR(28) | flag);
                                        desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);
                                        wattroff(border_win, COLOR_PAIR(28) | flag);

                                        wnoutrefresh(border_win);
                                        pnoutrefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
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

                            // Calcula de forma reversa a posição visual exata do indicador do trilho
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
                                    // Arrasto relativo baseado na movimentação da mão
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
                                    int flag = 0;
                                    if (DARK_MODE) flag |= A_DIM | A_REVERSE;
                                    wattron(border_win, COLOR_PAIR(28) | flag);
                                    desenhar_scrollbar(border_win, pad_line_pos, line_count, visible_height, 1);
                                    wattroff(border_win, COLOR_PAIR(28) | flag);

                                    wnoutrefresh(border_win);
                                    pnoutrefresh(pad, pad_line_pos, 0, i_start_y + 1, i_start_x + 3, i_start_y + i_height - 3, i_start_x + i_width - 4);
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

    // 7. DESTRUIÇÃO E LIMPEZA
    delwin(pad);
    delwin(border_win);
    delwin(shadow_win);
}




void display_rising_times(PlotObject *plots, double tz_offset, int tipo_time) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    
    int table_height = 30;
    if (table_height > max_y - 2) table_height = max_y - 2;
    int table_width = max_x - 5;

    int start_y = (max_y - table_height) / 2;
    int start_x = (max_x - table_width) / 2;


    int object_diff = 0;
    if (show_modern_planets) {
        object_diff = 0;
    }
    else {
        object_diff = 3;
    }
    
    WINDOW *table_win = newwin(table_height, table_width, start_y, start_x);
    WINDOW *shadow_win = newwin(table_height, table_width, start_y + 1, start_x + 1);
    
    werase(shadow_win);
    wattron(shadow_win, COLOR_PAIR(9));
    box(shadow_win, 0, 0);
    wattroff(shadow_win, COLOR_PAIR(9));
    wnoutrefresh(shadow_win);

    box(table_win, 0, 0);
    wbkgd(table_win, COLOR_PAIR(6) | FLAGS);

    wattron(table_win, A_BOLD);
    const char *title = _(" Rising, Setting, Culmination & Anti-Culmination Times ");
    mvwprintw(table_win, 0, (table_width - get_visual_width(title)) / 2, title);

    mvwprintw(table_win, 2, 4, _("       Rising                    Setting                   Culmination          Anti-Culmination        Time zone: %s"), (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));
    mvwprintw(table_win, 3, 3, "────────────────────────────────────────────────────────────────────────────────────────────────────"); 
    wattroff(table_win, A_BOLD);

    int col_fechar = getmaxx(table_win) - 4;

    wattron(table_win, COLOR_PAIR(13));
    mvwprintw(table_win, 0, col_fechar, "[");
    mvwprintw(table_win, 0, col_fechar + 2, "]");
    wattroff(table_win, COLOR_PAIR(13));

    wattron(table_win, COLOR_PAIR(13) | A_BOLD);
    mvwprintw(table_win, 0, col_fechar + 1, "✖");
    wattroff(table_win, COLOR_PAIR(13) | A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED, NULL);
    mouseinterval(100);

    
    int row = 4;
    for (int i = 0; i < 12 - object_diff; i++) {
        
        double rise_hours = plots[i].rising_time + tz_offset;
        const char* rise_obs = "";
        if (rise_hours < 0.0) {
            rise_obs = " (-1d)"; // Indicador de dia anterior
            rise_hours += 24.0;
        } 
        else if (rise_hours >= 24.0) {
            rise_obs = " (+1d)"; // Indicador de dia seguinte
            rise_hours -= 24.0;
        }        

        Hora h_rise = get_fmt_hour(rise_hours);
        int rise_h = h_rise.hora;
        int rise_m = h_rise.min;
        int rise_s = h_rise.sec;

        
        double set_hours = plots[i].setting_time + tz_offset;
        const char* set_obs = "";
        if (set_hours < 0.0) {
            set_obs = " (-1d)"; // Indicador de dia anterior
            set_hours += 24.0;
        } 
        else if (set_hours >= 24.0) {
            set_obs = " (+1d)"; // Indicador de dia seguinte
            set_hours -= 24.0;
        }

        Hora h_set = get_fmt_hour(set_hours);
        int set_h = h_set.hora;
        int set_m = h_set.min;
        int set_s = h_set.sec;


        double mid_hours = plots[i].mid_time + tz_offset;
        const char* mid_obs = "";
        if (mid_hours < 0.0) {
            mid_obs = " (-1d)"; // Indicador de dia anterior
            mid_hours += 24.0;
        } 
        else if (mid_hours >= 24.0) {
            mid_obs = " (+1d)"; // Indicador de dia seguinte
            mid_hours -= 24.0;
        }

        Hora h_mid = get_fmt_hour(mid_hours);
        int mid_h = h_mid.hora;
        int mid_m = h_mid.min;
        int mid_s = h_mid.sec;


        double inf_hours = plots[i].inf_time + tz_offset;
        const char* inf_obs = "";
        if (inf_hours < 0.0) {
            inf_obs = " (-1d)"; // Indicador de dia anterior
            inf_hours += 24.0;
        } 
        else if (inf_hours >= 24.0) {
            inf_obs = " (+1d)"; // Indicador de dia seguinte
            inf_hours -= 24.0;
        }

        Hora h_inf = get_fmt_hour(inf_hours);
        int inf_h = h_inf.hora;
        int inf_m = h_inf.min;
        int inf_s = h_inf.sec;

        wattron(table_win, COLOR_PAIR(84) | A_BOLD);

        mvwprintw(table_win, row, 4, "%s      %02d:%02d:%02d %s", plots[i].object, rise_h, rise_m, rise_s, rise_obs);
        mvwprintw(table_win, row, 37, "%02d:%02d:%02d %s", set_h, set_m, set_s, set_obs);
        mvwprintw(table_win, row, 63, "%02d:%02d:%02d %s", mid_h, mid_m, mid_s, mid_obs);
        mvwprintw(table_win, row, 87, "%02d:%02d:%02d %s", inf_h, inf_m, inf_s, inf_obs);

        wattroff(table_win, COLOR_PAIR(84) | A_BOLD);

        wattron(table_win, COLOR_PAIR(10));
        mvwprintw(table_win, row + 1, 3, "────────────────────────────────────────────────────────────────────────────────────────────────────"); 
        wattroff(table_win, COLOR_PAIR(10));

        row += 2;
    }

    mvwprintw(table_win, table_height - 1, 2, _("Press ESC to return to chart"));

    wnoutrefresh(table_win);

    doupdate();

    keypad(table_win, TRUE);
    nodelay(table_win, FALSE);
    
    int ch;
    do {
        ch = wgetch(table_win);

        if (ch == KEY_MOUSE) {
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

    } while (ch != 27 && ch != 'q');
    
    delwin(shadow_win);
    delwin(table_win);
    touchwin(stdscr); 
    refresh();
 
}


int extract_local_datetime_from_jd(double jd, double offset, int *y, int *m, int *d, double *h, int gregflag) {
    // Retorna um valor negativo sentinela caso o Dia Juliano seja inválido
    if (jd < 0) {
        return -1; 
    }
    
    // 1. Aplica o fuso horário diretamente no Dia Juliano antes da conversão
    double local_jd = jd + (offset / 24.0);
    
    // 2. A biblioteca extrai a hora decimal local perfeita (já lida com as viradas de dia)
    swe_revjul(local_jd, gregflag, y, m, d, h);
    
    // 3. Garante que o valor retornado esteja estritamente no intervalo de [0.0, 24.0)
    // Isso previne anomalias matemáticas flutuantes nas bordas da meia-noite
    if (*h >= 24.0) {
        *h -= 24.0;
    }
    if (*h < 0.0) {
        *h += 24.0;
    }
    
    return 0;
}


int extract_local_datetime_from_jd2(double jd, double offset, int *y, int *m, int *d, double *h, double corte) {
    // Retorna um valor negativo sentinela caso o Dia Juliano seja inválido
    if (jd < 0) {
        return -1; 
    }
    
    // 1. Aplica o fuso horário diretamente no Dia Juliano antes da conversão
    double local_jd = jd + (offset / 24.0);
    int gregflag = (jd < corte) ? SE_JUL_CAL : SE_GREG_CAL;
    
    // 2. A biblioteca extrai a hora decimal local perfeita (já lida com as viradas de dia)
    swe_revjul(local_jd, gregflag, y, m, d, h);
    
    // 3. Garante que o valor retornado esteja estritamente no intervalo de [0.0, 24.0)
    // Isso previne anomalias matemáticas flutuantes nas bordas da meia-noite
    if (*h >= 24.0) {
        *h -= 24.0;
    }
    if (*h < 0.0) {
        *h += 24.0;
    }
    
    return 0;
}


void normalizar_struct_tm(struct tm *t, int gregflag) {
    // 1. Converte os campos (mesmo com segundos > 59 ou < 0) para hora decimal
    double hora_decimal = t->tm_hour + 
                          (t->tm_min / 60.0) + 
                          (t->tm_sec / 3600.0);

    // 2. A swe_julday() resolve automaticamente viradas de minuto, hora, dia, mês e ano bissexto!
    double jd_temp = swe_julday(t->tm_year + 1900, 
                                t->tm_mon + 1, 
                                t->tm_mday, 
                                hora_decimal, 
                                gregflag);

    
    // 4. Reverte de volta para os campos normalizados da struct tm
    int y, m, d;
    double h;
    swe_revjul(jd_temp + (0.5 / 86400.0), gregflag, &y, &m, &d, &h);

    Hora hora = get_fmt_hour(h);

    t->tm_year = y - 1900;
    t->tm_mon  = m - 1;
    t->tm_mday = d;
    t->tm_hour = hora.hora;
    t->tm_min  = hora.min;
    t->tm_sec  = hora.sec;

    // Atualiza também o dia da semana corretamente
    t->tm_wday = (swe_day_of_week(jd_temp) + 1) % 7;
}



double get_hours_from_jd(double jd, double offset, int gregflag) {
    // Retorna um valor negativo sentinela caso o Dia Juliano seja inválido
    if (jd < 0) {
        return -1.0; 
    }
    
    int y, m, d;
    double h;
    
    // 1. Aplica o fuso horário diretamente no Dia Juliano antes da conversão
    double local_jd = jd + (offset / 24.0);
    
    // 2. A biblioteca extrai a hora decimal local perfeita (já lida com as viradas de dia)
    swe_revjul(local_jd, gregflag, &y, &m, &d, &h);
    
    // 3. Garante que o valor retornado esteja estritamente no intervalo de [0.0, 24.0)
    // Isso previne anomalias matemáticas flutuantes nas bordas da meia-noite
    if (h >= 24.0) {
        h -= 24.0;
    }
    if (h < 0.0) {
        h += 24.0;
    }
    
    return h;
}


void format_event_time(double jd, double offset, char *dest, size_t size_of_dest, int gregflag) {
    if (jd < 0) {
        snprintf(dest, size_of_dest, "--:--:--");
        return;
    }
    
    int y, m, d; //, h, min;
    double h;
    
    // 1. Aplica o fuso horário diretamente no Dia Juliano antes da conversão
    double local_jd = jd + (offset / 24.0);

       
    // 2. Converte para a data e hora local
    swe_revjul(local_jd, gregflag, &y, &m, &d, &h);
    //swe_jdut1_to_utc(local_jd, 2, &y, &m, &d, &h, &min, &sec);
    
    // 3. Arredondamento matemático dos segundos (evita que 05:44:59.99 apareça como 05:44:59)
    // Adicionamos meio milissegundo (0.5 / 3600000.0) para estabilizar a exibição
    // h += 0.5 / 3600000.0;
    // if (h >= 24.0) {
    //     h -= 24.0;
    // }

    // 4. Extração matemática de horas, minutos e segundos
    // int hours = (int)h;
    // int minutes = (int)((h - hours) * 60.0);
    // double sec_decimal = (((h - hours) * 60.0) - minutes) * 60.0;
    // int seconds = (int)sec_decimal;
    
    // 5. Formata a string de saída com segurança (Ex: "06:45:23")



    // int secs = (int)(sec + 0.5);

    // // Tratamento de estouro de segundos (se der 60, vira 0 e soma 1 minuto)
    // if (secs >= 60) {
    //     secs = 0;
    //     min++;
    //     if (min >= 60) {
    //         min = 0;
    //         h++;
    //         // Nota: Se as horas estourarem (>=24), a função timegm() abaixo 
    //         // corrige os dias, meses e anos automaticamente para nós.
    //     }
    // }
    Hora hora = get_fmt_hour(h);



    snprintf(dest, size_of_dest, "%02d:%02d:%02d", hora.hora, hora.min, hora.sec);
}



void format_event_date_time(double jd, double offset, char *dest, size_t size_of_dest, int gregflag, int tipo_time) {
    if (jd < 0) {
        snprintf(dest, size_of_dest, "--/--/---- --:--:--");
        return;
    }
    
    int y, m, d; //, h, min;
    double h;
    
    // 1. Aplica o fuso horário diretamente no Dia Juliano antes da conversão
    double local_jd = jd + (offset / 24.0);

       
    // 2. Converte para a data e hora local
    swe_revjul(local_jd, gregflag, &y, &m, &d, &h);
        Hora hora = get_fmt_hour(h);



    snprintf(dest, size_of_dest, "%02d/%02d/%04d %02d:%02d:%02d %s%s", d, m, y, hora.hora, hora.min, hora.sec, (gregflag == SE_JUL_CAL ? "(Jul) ": ""), (tipo_time == TZ_TIME) ? _("Local") : ((tipo_time == LMT_TIME) ? _("LMT") : _("UTC")));
}


double calc_solar_time(double julian_day, double ut_hours, double lon) {
    
    // Descobrir o Delta T da data para converter UT em ET
    double delta_t = swe_deltat(julian_day);
    double julian_day_et = julian_day + delta_t; // Data em Ephemeris Time

    char serr[256];
    double teq;
    if (swe_time_equ(julian_day_et, &teq, serr) != 0) {
        fprintf(stderr, "Erro na EoT: %s\n", serr);
        return 1;
    }

    // Na Swiss Ephemeris teq = (Aparente - Médio) em frações de dia. Convertemos para horas.
    double eot_hours = teq * 24.0; 

    // Calcular o Local Apparent Solar Time (LAST) baseado no UTC real
    double lon_hours = lon / 15.0; // Assume convenção astronômica: Leste (+), Oeste (-)
    double lmt_hours = ut_hours + lon_hours;    // Tempo Médio Local exato
    
    // Aplica a EoT diretamente: Aparente = Médio + EoT
    double last_hours = lmt_hours + eot_hours;  

    // Normalizar LAST para o intervalo geométrico [0, 24)
    last_hours = fmod(last_hours, 24.0);
    if (last_hours < 0) last_hours += 24.0;

    return last_hours;
}



struct tm julian_day_para_struct_tm(double jd, int gregflag) {
    int y, m, d;
    double h;
    struct tm t_time = {0}; // Zera todos os campos com segurança

    swe_revjul(jd, gregflag, &y, &m, &d, &h);

    Hora hora = get_fmt_hour(h);

    t_time.tm_year  = y - 1900;
    t_time.tm_mon   = m - 1;
    t_time.tm_mday  = d;
    t_time.tm_hour  = hora.hora;
    t_time.tm_min   = hora.min;
    t_time.tm_sec   = hora.sec;
    t_time.tm_isdst = 0; // Como é UTC/UT, horário de verão é sempre 0

    // Preenche o dia da semana (tm_wday) com precisão astronômica para ambos os calendários!
    // swe_day_of_week retorna: 0 = Segunda, 1 = Terça ... 6 = Domingo
    // struct tm espera:        0 = Domingo, 1 = Segunda ... 6 = Sábado
    int swe_dow = swe_day_of_week(jd);
    t_time.tm_wday = (swe_dow + 1) % 7;

    return t_time;
}

struct tm julian_day_para_struct_tm2(double jd, double corte) {
    int y, m, d;
    double h;
    struct tm t_time = {0}; // Zera todos os campos com segurança
    
    int gregflag = (jd < corte) ? SE_JUL_CAL : SE_GREG_CAL;

    swe_revjul(jd, gregflag, &y, &m, &d, &h);

    Hora hora = get_fmt_hour(h);

    t_time.tm_year  = y - 1900;
    t_time.tm_mon   = m - 1;
    t_time.tm_mday  = d;
    t_time.tm_hour  = hora.hora;
    t_time.tm_min   = hora.min;
    t_time.tm_sec   = hora.sec;
    t_time.tm_isdst = 0; // Como é UTC/UT, horário de verão é sempre 0

    // Preenche o dia da semana (tm_wday) com precisão astronômica para ambos os calendários!
    // swe_day_of_week retorna: 0 = Segunda, 1 = Terça ... 6 = Domingo
    // struct tm espera:        0 = Domingo, 1 = Segunda ... 6 = Sábado
    int swe_dow = swe_day_of_week(jd);
    t_time.tm_wday = (swe_dow + 1) % 7;

    return t_time;
}


int calc_declination_ra_point(double jd, double longitude, double *ra_out, double *dec_out) {
    double xpin[3], xpout[3];
    double x_nut[6];
    char serr[256];
    
    // Calcular a Obliqüidade da Eclíptica para este momento (SE_ECL_NUT)
    if (swe_calc_ut(jd, SE_ECL_NUT, SEFLG_TOPOCTR, x_nut, serr) < 0) {
        printf("Erro ao calcular obliqüidade: %s\n", serr);
        return 0;
    }
    
    // x_nut[0] contém a obliqüidade verdadeira da eclíptica (true obliquity)
    double eps = x_nut[0];
    
    // Preparar o vetor de entrada (Coordenadas Eclípticas)
    xpin[0] = longitude; 
    xpin[1] = 0.0;        // Latitude zero (ponto matemático na eclíptica)
    xpin[2] = 1.0;        // Distância arbitrária
    
    // Executar a transformação para Coordenadas Equatoriais
    // O sinal negativo (-eps) converte de ECLÍPTICA para EQUATORIAL
    swe_cotrans(xpin, xpout, -eps);
    
    *ra_out = xpout[0];
    *dec_out = xpout[1];
    
    return 1;
}

double calc_declination_mathematical_point(double jd, double longitude) {
    double xpin[3], xpout[3];
    double x_nut[6];
    char serr[256];
    
    // Calcular a Obliqüidade da Eclíptica para este momento (SE_ECL_NUT)
    if (swe_calc_ut(jd, SE_ECL_NUT, SEFLG_TOPOCTR, x_nut, serr) < 0) {
        printf("Erro ao calcular obliqüidade: %s\n", serr);
        return NAN; // Retorna "Not a Number" em vez de 1.0 em caso de erro
    }
    
    // x_nut[0] contém a obliqüidade verdadeira da eclíptica (true obliquity)
    double eps = x_nut[0];
    
    // Preparar o vetor de entrada (Coordenadas Eclípticas)
    xpin[0] = longitude; 
    xpin[1] = 0.0;        // Latitude zero (ponto matemático na eclíptica)
    xpin[2] = 1.0;        // Distância arbitrária
    
    // Executar a transformação para Coordenadas Equatoriais
    // O sinal negativo (-eps) converte de ECLÍPTICA para EQUATORIAL
    swe_cotrans(xpin, xpout, -eps);
    
    return xpout[1]; // Retorna a declinação diretamente
}


// Exemplo de como calcular as coordenadas equatoriais de um limite de Termo
int obter_coordenadas_termo(double longitude_termo, double jd_natal, double *ra_out, double *dec_out) {
    double xpin[3], xpout[3];
    double x_nut[6];
    char serr[256];

    // 1. Obtém a obliquidade da eclíptica do nascimento
    if (swe_calc_ut(jd_natal, SE_ECL_NUT, SEFLG_TOPOCTR, x_nut, serr) < 0) {
        return 0; // Erro
    }
    double eps = x_nut[0];

    // 2. Prepara o vetor com LATITUDE ZERO
    xpin[0] = longitude_termo; 
    xpin[1] = 0.0;             // CRÍTICO: Termos são pontos matemáticos da eclíptica
    xpin[2] = 1.0;

    // 3. Converte para Equatorial via Swiss Ephemeris
    swe_cotrans(xpin, xpout, -eps);

    *ra_out = xpout[0];  // Ascensão Reta do Termo
    *dec_out = xpout[1]; // Declinação do Termo (Pronta para o cálculo mundano!)
    return 1;
}


double get_longitude_fim_term(int sign, int index, Termo tabela[12][5]) {
    return sign * 30.0 + tabela[sign][index].grau_limite;
}

double get_longitude_term(int sign, int index, Termo tabela[12][5]) {
    if (index == 0) {
        return sign * 30.0;
    }

    return sign * 30.0 + tabela[sign][index - 1].grau_limite;
}


char* format_deg(double longitude, const char* format) {
    long total_minutos = (long)round(longitude * 60.0);
    int degrees = (int)(total_minutos / 60);
    int minutes = (int)(total_minutos % 60);
    

    char buffer[16];
    // Format: degree part (modulo 30 for zodiac) and minutes
    snprintf(buffer, sizeof(buffer), format, degrees % 30, minutes);
    return strdup(buffer); 

}


char* format_min(double longitude) {
    long total_minutos = (long)round(longitude * 60.0);
    int minutes = (int)(total_minutos % 60);
    

    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%02d", minutes);
    return strdup(buffer);

}


void populate_plots(PlotObject *plots, bool show_modern_planets, double *longitudes, double *speeds, double *rising, double *setting, double *mid, double *inf, double *declin, double *lat, double *ra, double *houses, char *SAN, double *cusps) {
    PlotMetadata meta[] = {
        {"☉", _("Sol"), 1}, {"☾", _("Luna"), 1}, {"☿", _("Mercury"), 1},
        {"♀", _("Venus"), 1}, {"♂", _("Mars"), 1}, {"♃", _("Jupiter"), 1},
        {"♄", _("Saturn"), 1}, {"♅", _("Uranus"), 0}, {"♆", _("Neptune"), 0},
        {"⯓", _("Pluto"), 0}, {"☊", _("North Node"), 1}, {"☋", _("South Node"), 1}
    };

    int idx = 0;

    for (int i = 0; i < 12; i++) {
        if (!show_modern_planets && !meta[i].is_planet) continue;

        plots[idx].id = idx;
        plots[idx].longitude = longitudes[i];
        plots[idx].object = (char *)meta[i].symbol;
        plots[idx].object_name = (char *)meta[i].name;
        
        // Calculate Sign
        int sign_idx = (int)floor(longitudes[i] / 30);
        plots[idx].sign = get_sign(sign_idx);
        
        // Formatting
        plots[idx].degree = format_deg(longitudes[i], "%d°");
        plots[idx].min = format_min(longitudes[i]);
        
        // Retrograde and House
        plots[idx].retrograde = (speeds[i] >= 0 ? "" : "℞");
        plots[idx].house = (char *)get_house_roman(longitudes[i], cusps);
        
        // Astronomical data
        plots[idx].speed = speeds[i];
        plots[idx].rising_time = rising[i];
        plots[idx].setting_time = setting[i];
        plots[idx].mid_time = mid[i];
        plots[idx].inf_time = inf[i];
        plots[idx].declination = declin[i];
        plots[idx].latitude = lat[i];
        plots[idx].ra = ra[i];
        plots[idx].house_pos = houses[i];

        idx++;
    }

    plots[idx].id = idx;
    plots[idx].longitude = longitudes[12];
    plots[idx].object = "🝴";
    plots[idx].object_name = _("Part of Fortune");

    plots[idx].sign = get_sign((int)floor(longitudes[12] / 30));

    plots[idx].degree = format_deg(longitudes[12], "%d°");
    plots[idx].min = format_min(longitudes[12]);
    plots[idx].retrograde = "";
    plots[idx].house = (char *)get_house_roman(longitudes[12], cusps);
    plots[idx].speed = 0.0;
    plots[idx].rising_time = 0.0;
    plots[idx].setting_time = 0.0;
    plots[idx].mid_time = 0.0;
    plots[idx].inf_time = 0.0;
    plots[idx].declination = declin[12];
    plots[idx].latitude = lat[12];
    plots[idx].ra = ra[12];
    plots[idx].house_pos = houses[12];

    idx++;

    plots[idx].id = idx;
    plots[idx].longitude = longitudes[13];
    plots[idx].object = SAN;
    plots[idx].object_name = _("SAN");

    plots[idx].sign = get_sign((int)floor(longitudes[13] / 30));

    plots[idx].degree = format_deg(longitudes[13], "%d°");
    plots[idx].min = format_min(longitudes[13]);
    plots[idx].retrograde = "";
    plots[idx].house = (char *)get_house_roman(longitudes[13], cusps);
    plots[idx].speed = 0.0;
    plots[idx].rising_time = 0.0;
    plots[idx].setting_time = 0.0;
    plots[idx].mid_time = 0.0;
    plots[idx].inf_time = 0.0;
    plots[idx].declination = declin[13];
    plots[idx].latitude = lat[13];
    plots[idx].ra = ra[13];
    plots[idx].house_pos = houses[13];

    idx++;

    plots[idx].id = idx;
    plots[idx].longitude = longitudes[14];
    plots[idx].object = "AC";
    plots[idx].object_name = _("Ascendant");

    plots[idx].sign = get_sign((int)floor(longitudes[14] / 30));

    plots[idx].degree = format_deg(longitudes[14], "%d°");
    plots[idx].min = format_min(longitudes[14]);
    plots[idx].retrograde = "";
    plots[idx].house = (char *)get_house_roman(longitudes[14], cusps);
    plots[idx].speed = 0.0;
    plots[idx].rising_time = 0.0;
    plots[idx].setting_time = 0.0;
    plots[idx].mid_time = 0.0;
    plots[idx].inf_time = 0.0;
    plots[idx].declination = declin[14];
    plots[idx].latitude = lat[14];
    plots[idx].ra = ra[14];
    plots[idx].house_pos = houses[14];

    idx++;

    plots[idx].id = idx;
    plots[idx].longitude = longitudes[15];
    plots[idx].object = "MC";
    plots[idx].object_name = _("Midheaven");

    plots[idx].sign = get_sign((int)floor(longitudes[15] / 30));

    plots[idx].degree = format_deg(longitudes[15], "%d°");
    plots[idx].min = format_min(longitudes[15]);
    plots[idx].retrograde = "";
    plots[idx].house = (char *)get_house_roman(longitudes[15], cusps);
    plots[idx].speed = 0.0;
    plots[idx].rising_time = 0.0;
    plots[idx].setting_time = 0.0;
    plots[idx].mid_time = 0.0;
    plots[idx].inf_time = 0.0;
    plots[idx].declination = declin[15];
    plots[idx].latitude = lat[15];
    plots[idx].ra = ra[15];
    plots[idx].house_pos = houses[15];

    idx++;

    plots[idx].id = idx;
    plots[idx].longitude = longitudes[16];
    plots[idx].object = "DC";
    plots[idx].object_name = _("Descendant");

    plots[idx].sign = get_sign((int)floor(longitudes[16] / 30));

    plots[idx].degree = format_deg(longitudes[16], "%d°");
    plots[idx].min = format_min(longitudes[16]);
    plots[idx].retrograde = "";
    plots[idx].house = (char *)get_house_roman(longitudes[16], cusps);
    plots[idx].speed = 0.0;
    plots[idx].rising_time = 0.0;
    plots[idx].setting_time = 0.0;
    plots[idx].mid_time = 0.0;
    plots[idx].inf_time = 0.0;
    plots[idx].declination = declin[16];
    plots[idx].latitude = lat[16];
    plots[idx].ra = ra[16];
    plots[idx].house_pos = houses[16];

    idx++;

    plots[idx].id = idx;
    plots[idx].longitude = longitudes[17];
    plots[idx].object = "IC";
    plots[idx].object_name = _("Nadir");

    plots[idx].sign = get_sign((int)floor(longitudes[17] / 30));

    plots[idx].degree = format_deg(longitudes[17], "%d°");
    plots[idx].min = format_min(longitudes[17]);
    plots[idx].retrograde = "";
    plots[idx].house = (char *)get_house_roman(longitudes[17], cusps);
    plots[idx].speed = 0.0;
    plots[idx].rising_time = 0.0;
    plots[idx].setting_time = 0.0;
    plots[idx].mid_time = 0.0;
    plots[idx].inf_time = 0.0;
    plots[idx].declination = declin[17];
    plots[idx].latitude = lat[17];
    plots[idx].ra = ra[17];
    plots[idx].house_pos = houses[17];

    idx++;

    plots[idx].id = idx;
    plots[idx].longitude = longitudes[18];
    plots[idx].object = "🜊";
    plots[idx].object_name = _("Vertex");

    plots[idx].sign = get_sign((int)floor(longitudes[18] / 30));

    plots[idx].degree = format_deg(longitudes[18], "%d°");
    plots[idx].min = format_min(longitudes[18]);
    plots[idx].retrograde = "";
    plots[idx].house = (char *)get_house_roman(longitudes[18], cusps);
    plots[idx].speed = 0.0;
    plots[idx].rising_time = 0.0;
    plots[idx].setting_time = 0.0;
    plots[idx].mid_time = 0.0;
    plots[idx].inf_time = 0.0;
    plots[idx].declination = declin[18];
    plots[idx].latitude = lat[18];
    plots[idx].ra = ra[18];
    plots[idx].house_pos = houses[18];

    // idx++;

    // // include cusps
    // for (int i = 2; i <= 12; i++) {
    //     if (i == 4 || i == 7 || i == 10) continue;

    //     plots[idx].id = idx;
    //     plots[idx].longitude = cusps[i];
    //     plots[idx].object = " ";
    //     plots[idx].object_name = (char *)get_house_roman(cusps[i], cusps);

    //     plots[idx].sign = get_sign((int)floor(cusps[i] / 30));

    //     plots[idx].degree = format_deg(cusps[i], "%d°");
    //     plots[idx].min = format_min(cusps[i]);
    //     plots[idx].retrograde = "";
    //     plots[idx].house = (char *)get_house_roman(cusps[i], cusps);
    //     plots[idx].speed = 0.0;
    //     plots[idx].rising_time = 0.0;
    //     plots[idx].setting_time = 0.0;
    //     plots[idx].mid_time = 0.0;
    //     plots[idx].inf_time = 0.0;
    //     plots[idx].declination = 0.0;
    //     plots[idx].latitude = 0.0;
    //     plots[idx].ra = 0.0;
    //     plots[idx].house_pos = 0.0;

    //     idx++;
    // }

    // // include sign borders
    // for (int i = 0; i < 12; i++) {

    //     plots[idx].id = idx;
    //     plots[idx].longitude = (double)i * 30.0;
    //     plots[idx].object = " ";
        
    //     char sign_str[3];
    //     snprintf(sign_str, 3, "%02d", i + 1);
    //     plots[idx].object_name = sign_str;

    //     plots[idx].sign = get_sign(i);

    //     plots[idx].degree = format_deg((double)i * 30.0, "%d°");
    //     plots[idx].min = format_min((double)i * 30.0);
    //     plots[idx].retrograde = "";
    //     plots[idx].house = (char *)get_house_roman((double)i * 30.0, cusps);
    //     plots[idx].speed = 0.0;
    //     plots[idx].rising_time = 0.0;
    //     plots[idx].setting_time = 0.0;
    //     plots[idx].mid_time = 0.0;
    //     plots[idx].inf_time = 0.0;
    //     plots[idx].declination = 0.0;
    //     plots[idx].latitude = 0.0;
    //     plots[idx].ra = 0.0;
    //     plots[idx].house_pos = 0.0;

    //     idx++;
    // }


}




#define COLOR_BACK_1_SIGN  147 //217 //140 //140 //217
#define COLOR_BACK_2_SIGN  104 //181 //217 //146 //181

//#define COLOR_BACK_1 224 //219 // 218 //218 //153 //218 //219 //218 //218 //147 //219 //219 //193 //224 //182 //181 //225 //195 //230 // 194 //159
//#define COLOR_BACK_2 225 //183 // 182 //183 //218 //182 //183 //182 //217 //141 //217 //218 //194 //225 //181 //217 //224 //194 //229 // 193 //123

#define COLOR_BACK_DARK_1_SIGN 236
#define COLOR_BACK_DARK_2_SIGN 238

#define COLOR_BACK_DARK_1 233
#define COLOR_BACK_DARK_2 234

#define TABLE_BKGD 187 //223
#define TABLE_BKGD_DARK 235

void activate_colors() {
    use_default_colors();

    if (DARK_MODE) {
        init_pair(1, COLOR_WHITE, COLOR_BACK_DARK_1_SIGN);
        init_pair(46, COLOR_WHITE, COLOR_BACK_DARK_2_SIGN);

        init_pair(2, COLOR_RED, COLOR_BACK_DARK_1_SIGN);
        init_pair(42, COLOR_RED, COLOR_BACK_DARK_2_SIGN);

        init_pair(3, COLOR_GREEN, COLOR_BACK_DARK_1_SIGN);
        init_pair(43, COLOR_GREEN, COLOR_BACK_DARK_2_SIGN);

        init_pair(4, COLOR_YELLOW, COLOR_BACK_DARK_1_SIGN);
        init_pair(44, COLOR_YELLOW, COLOR_BACK_DARK_2_SIGN);

        init_pair(5, 33, COLOR_BACK_DARK_1_SIGN);
        init_pair(45, 33, COLOR_BACK_DARK_2_SIGN);

        init_pair(65, COLOR_MAGENTA, COLOR_BACK_DARK_1_SIGN);
        init_pair(66, COLOR_MAGENTA, COLOR_BACK_DARK_2_SIGN);

        
        init_pair(6, 250, TABLE_BKGD_DARK);
        init_pair(7, 200, TABLE_BKGD_DARK);
        init_pair(8, 45, TABLE_BKGD_DARK); // blue
        init_pair(9, 232, 232);

        init_pair(10, 242, TABLE_BKGD_DARK); // table line
        init_pair(50, TABLE_BKGD_DARK, COLOR_BACK_DARK_2);

        init_pair(11, 196, TABLE_BKGD_DARK); // red
        init_pair(12, 46, TABLE_BKGD_DARK); // green
        init_pair(13, 250, TABLE_BKGD_DARK); // white

        init_pair(14, COLOR_BLUE, COLOR_BLACK);
        init_pair(15, COLOR_YELLOW, 18); // yellow, blue

        init_pair(16, COLOR_WHITE, COLOR_BACK_DARK_1);
        init_pair(47, COLOR_WHITE, COLOR_BACK_DARK_2);

        init_pair(17, 201, COLOR_BACK_DARK_1);
        init_pair(48, 201, COLOR_BACK_DARK_2);

        init_pair(80, 165, COLOR_BACK_DARK_1); // magenta
        init_pair(81, 165, COLOR_BACK_DARK_2); // magenta

        init_pair(82, 199, COLOR_BACK_DARK_1); // magenta
        init_pair(83, 199, COLOR_BACK_DARK_2); // magenta

        init_pair(18, 39, COLOR_BACK_DARK_1); // blue
        init_pair(49, 39, COLOR_BACK_DARK_2); // blue

        init_pair(68, 25, COLOR_BACK_DARK_1); // azul claro
        init_pair(69, 25, COLOR_BACK_DARK_2); // azul claro

        init_pair(70, 124, COLOR_BACK_DARK_1); // red
        init_pair(71, 124, COLOR_BACK_DARK_2); // red

        init_pair(72, 196, COLOR_BACK_DARK_1); // abóbora
        init_pair(73, 196, COLOR_BACK_DARK_2); // abóbora

        init_pair(74, 22, COLOR_BACK_DARK_1); // verde
        init_pair(75, 22, COLOR_BACK_DARK_2); // verde

        init_pair(76, 28, COLOR_BACK_DARK_1); // grey
        init_pair(77, 28, COLOR_BACK_DARK_2); // grey

        init_pair(78, 129, COLOR_BACK_DARK_1); // purple
        init_pair(79, 129, COLOR_BACK_DARK_2); // purple

        init_pair(85, 239, COLOR_BACK_DARK_1); // grey
        init_pair(86, 239, COLOR_BACK_DARK_2); // grey

        init_pair(84, 141, TABLE_BKGD_DARK);


        init_pair(19, COLOR_BACK_DARK_1, COLOR_BACK_DARK_1);
        init_pair(20, COLOR_BLUE, COLOR_BACK_DARK_2);

        init_pair(21, COLOR_BLUE, COLOR_YELLOW);
        init_pair(22, 230, COLOR_BLACK);
        init_pair(23, 124, TABLE_BKGD_DARK); // red
        init_pair(24, 232, 232);
        init_pair(25, 226, COLOR_BLACK); //yellow
        init_pair(26, 242, COLOR_BLACK); 
        init_pair(27, COLOR_RED, COLOR_BLACK);
        init_pair(28, COLOR_BLACK, COLOR_MAGENTA);
        init_pair(29, COLOR_BLACK, COLOR_BLACK);
        init_pair(30, COLOR_CYAN, COLOR_MAGENTA);
        
        init_pair(31, COLOR_RED, COLOR_GREEN);
        init_pair(32, COLOR_GREEN, 54); // magenta
        init_pair(33, COLOR_BLUE, COLOR_BLACK);
        init_pair(34, COLOR_BLUE, COLOR_BLACK);
        init_pair(35, COLOR_WHITE, COLOR_BLACK);
        init_pair(36, 88, COLOR_WHITE); // red
        init_pair(37, COLOR_MAGENTA, COLOR_WHITE);
        init_pair(38, 22, COLOR_WHITE); // green
        init_pair(39, COLOR_GREEN, COLOR_BLACK);
        init_pair(40, 141, TABLE_BKGD_DARK);
        init_pair(41, COLOR_BACK_DARK_2, COLOR_BACK_DARK_2); // branco

        init_pair(51, 242, COLOR_BACK_DARK_1);
        init_pair(52, 242, COLOR_BACK_DARK_2);
        init_pair(53, 67, COLOR_BACK_DARK_1);
        init_pair(54, COLOR_GREEN, 91); // green, magenta
        init_pair(55, 232, 18); // dark, blue
        init_pair(56, 232, 54); // dark, magenta
        init_pair(57, 242, COLOR_BLACK);
        init_pair(58, COLOR_WHITE, COLOR_BLACK);
        init_pair(59, 242, COLOR_BLACK);
        init_pair(60, 25, 18);
        init_pair(61, 61, 54); // magenta
        init_pair(62, 60, TABLE_BKGD_DARK);

        init_pair(63, COLOR_WHITE, COLOR_BACK_DARK_1);
        init_pair(64, COLOR_WHITE, COLOR_BACK_DARK_2);

        init_pair(67, 66, TABLE_BKGD_DARK);

        init_pair(87, COLOR_BLACK, 38); // Verde quase ciano

        init_pair(88, COLOR_RED, 18);
        init_pair(89, 7, COLOR_RED);

        init_pair(90, 200, 240); // magenta
        init_pair(91, 45, 240); // azul
        init_pair(92, COLOR_RED, 240); // red
        init_pair(93, 82, 240); // green
        init_pair(94, COLOR_YELLOW, 240);

        init_pair(95, 248, 237); // amarelo / cinza
        init_pair(96, 242, 237); // cinza
        init_pair(97, 232, 237); // dark / azul
        init_pair(98, COLOR_RED, 237);

        init_pair(99, 242, COLOR_BACK_DARK_1_SIGN);
        init_pair(100, 242, COLOR_BACK_DARK_2_SIGN);
    } 
    else {
        init_pair(1, COLOR_BLACK, COLOR_BACK_1_SIGN);
        init_pair(46, COLOR_BLACK, COLOR_BACK_2_SIGN);

        init_pair(2, 196, COLOR_BACK_1_SIGN); // red
        init_pair(42, 196, COLOR_BACK_2_SIGN); // red

        init_pair(3, 28, COLOR_BACK_1_SIGN); // verde
        init_pair(43, 28, COLOR_BACK_2_SIGN); // verde

        init_pair(4, 214, COLOR_BACK_1_SIGN); // amarelo
        init_pair(44, 214, COLOR_BACK_2_SIGN); // amarelo

        init_pair(5, 21, COLOR_BACK_1_SIGN); // azul
        init_pair(45, 21, COLOR_BACK_2_SIGN); // azul

        init_pair(65, 21, COLOR_BACK_1_SIGN); // blue
        init_pair(66, 21, COLOR_BACK_2_SIGN); // blue

        
        
        init_pair(6, COLOR_BLACK, TABLE_BKGD);
        init_pair(7, COLOR_MAGENTA, TABLE_BKGD); // magenta
        init_pair(8, 21, TABLE_BKGD); // azul
        init_pair(9, 232, 232);
        
        init_pair(10, 244, TABLE_BKGD); // table line
        init_pair(50, TABLE_BKGD, COLOR_BACK_2);

        init_pair(11, 124, TABLE_BKGD); // red
        init_pair(12, 22, TABLE_BKGD); // green
        init_pair(13, COLOR_BLACK, TABLE_BKGD);
        
        init_pair(14, COLOR_WHITE, COLOR_BLACK);
        init_pair(15, 226, 24); // amarelo / azul



        init_pair(16, COLOR_BLACK, COLOR_BACK_1);
        init_pair(47, COLOR_BLACK, COLOR_BACK_2);

        init_pair(17, 201, COLOR_BACK_1); // magenta
        init_pair(48, 201, COLOR_BACK_2); // magenta

        init_pair(80, 165, COLOR_BACK_1); // magenta
        init_pair(81, 165, COLOR_BACK_2); // magenta

        init_pair(82, 199, COLOR_BACK_1); // magenta
        init_pair(83, 199, COLOR_BACK_2); // magenta

        init_pair(18, 57, COLOR_BACK_1); // azul
        init_pair(49, 57, COLOR_BACK_2); // azul

        init_pair(68, 25, COLOR_BACK_1); // azul claro
        init_pair(69, 25, COLOR_BACK_2); // azul claro

        init_pair(70, 124, COLOR_BACK_1); // red
        init_pair(71, 124, COLOR_BACK_2); // red

        init_pair(72, 196, COLOR_BACK_1); // abóbora
        init_pair(73, 196, COLOR_BACK_2); // abóbora

        init_pair(74, 22, COLOR_BACK_1); // verde
        init_pair(75, 22, COLOR_BACK_2); // verde

        init_pair(76, 28, COLOR_BACK_1); // green sat
        init_pair(77, 28, COLOR_BACK_2); // green sat

        init_pair(78, 54, COLOR_BACK_1); // purple
        init_pair(79, 54, COLOR_BACK_2); // purple

        init_pair(85, 94, COLOR_BACK_1); // brown node
        init_pair(86, 94, COLOR_BACK_2); // brown node

        init_pair(84, 53, TABLE_BKGD);

        init_pair(19, COLOR_BACK_1, COLOR_BACK_1); // branco/cinza claro
        init_pair(20, COLOR_WHITE, COLOR_BLUE);

        init_pair(21, COLOR_BLUE, COLOR_YELLOW);
        init_pair(22, COLOR_BLACK, 230);
        init_pair(23, COLOR_RED, TABLE_BKGD);
        init_pair(24, 232, 232);
        init_pair(25, 226, COLOR_BLACK); // yellow
        init_pair(26, COLOR_BLACK, 73); // Verde quase ciano
        init_pair(27, COLOR_RED, 73);
        init_pair(28, COLOR_MAGENTA, 249);
        init_pair(29, 230, 230);
        init_pair(30, COLOR_CYAN, COLOR_MAGENTA);

        init_pair(31, COLOR_GREEN, COLOR_RED);
        init_pair(32, COLOR_MAGENTA, COLOR_GREEN);
        init_pair(33, COLOR_WHITE, COLOR_BLUE);
        init_pair(34, COLOR_BACK_2, COLOR_BACK_2);
        init_pair(35, COLOR_WHITE, COLOR_BLACK);
        init_pair(36, 160, COLOR_WHITE); // red
        init_pair(37, COLOR_MAGENTA, 15);
        init_pair(38, 18, COLOR_WHITE);
        init_pair(39, 28, 211); // verde, magenta
        init_pair(40, 130, TABLE_BKGD); // amarelo escuro
        init_pair(41, 87, COLOR_BACK_2); // verde bem clarinho

        init_pair(51, 139, COLOR_BACK_1);
        init_pair(52, 139, COLOR_BACK_2);
        init_pair(53, 67, COLOR_BACK_1);
        init_pair(54, 76, 89); // green, magenta
        init_pair(55, 232, 24); // dark / azul
        init_pair(56, 232, 89); // dark, magenta
        init_pair(57, 242, 230); // para meia sombra nos botões das caixinhas
        init_pair(58, 242, COLOR_WHITE); 
        init_pair(59, 242, COLOR_CYAN);
        init_pair(60, 31, 24); // amarelo / azul
        init_pair(61, 97, 89); // magenta, magenta
        init_pair(62, 60, TABLE_BKGD);

        init_pair(63, COLOR_BLACK, 194);
        init_pair(64, COLOR_BLACK, 193);

        init_pair(67, 66, TABLE_BKGD);

        init_pair(87, COLOR_BLACK, 73); // Verde quase ciano

        init_pair(88, COLOR_RED, 24); // amarelo / azul
        init_pair(89, 7, 89);

        init_pair(90, COLOR_MAGENTA, 250); // magenta
        init_pair(91, 21, 250); // azul
        init_pair(92, COLOR_RED, 250); // red
        init_pair(93, 22, 250); // green
        init_pair(94, 130, 250); // amarelo escuro

        init_pair(95, 248, 237); // cinza
        init_pair(96, 242, 237); // cinza
        init_pair(97, 232, 237); // dark / azul
        init_pair(98, COLOR_RED, 237);

        init_pair(99, 139, COLOR_BACK_1_SIGN);
        init_pair(100, 139, COLOR_BACK_2_SIGN);

    }
}

int chart(struct tm *local_time, int tipo_time, int gregflag, double lat, double lon, double elev, double tz_offset, char *tz_iana, char *city, char *country, bool animated, int anim_interval, char *chart_name, char house_system, int gender_id, int darkmode, int mapa_retorno, TipoChart tipo_chart, int senhor_da_profeccao, int id_senhor_firdaria, int id_senhor_subfirdaria, double armc_natal, double lat_natal, PlanetDignities *dig_natal, char *nome_anareta_natal, char *nome_s8_natal, int tipo_h_natal, int idx_hyleg_natal, double *longitudes_natal, double jd_natal, int *strength_natal, double asc_natal, double *cusps_natal, ChartObject *obj_natal, int total_obj_natal, double idade, bool *natal_star_active, CalculatedStar *natal_stars, double lon_natal, double elev_natal) {
    int n = 1;

   
    static clock_t ultimo_clique_tempo = 0;
    static int ultimo_clique_x = 0;
    static int ultimo_clique_y = 0;
    
    bool dark_mode = (darkmode)?true:false;

    keypad(stdscr, TRUE);

    

    int is_dragging = 0;
    MEVENT mouse_event;
    
    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(50);
    ativar_arrasto_mouse();
    flushinp();

    float aspect_ratio = get_exact_aspect_ratio_ncurses(stdscr, 0);

    activate_colors();
    
    FLAGS = 0;
    if (dark_mode) {
        FLAGS |= 0; //A_DIM; // | A_REVERSE;
    }

    
    char err[256];
    char serr[256];
    double x2[6];
    double cusps[13];
    double ascmc[10];
    double julian_day;

    //int FLAGS_equatorial = SEFLG_SPEED | SEFLG_EQUATORIAL;
    int32 FLAGS_ecliptic = SEFLG_SPEED | SEFLG_TOPOCTR;

    
    int planets[11] = {
        SE_SUN, SE_MOON, SE_MERCURY, SE_VENUS, SE_MARS, 
        SE_JUPITER, SE_SATURN, SE_URANUS, SE_NEPTUNE, SE_PLUTO, SE_TRUE_NODE
    };
    double planet_longitudes[19];
    double planet_declinations[19];
    double planet_latitudes[19];
    double planet_ra[19];
    double speed[19];
    double planet_houses[19] = {0};


    double ascendant;
    double mc;

    planet_regent_names[0] = _("Sun");
    planet_regent_names[1] = _("Venus"); 
    planet_regent_names[2] = _("Mercury"); 
    planet_regent_names[3] = _("Moon"); 
    planet_regent_names[4] = _("Saturn"); 
    planet_regent_names[5] = _("Jupiter"); 
    planet_regent_names[6] = _("Mars");

  
    sqlite3 *db2 = open_database();
    if (db2) {
        sqlite3_stmt *stmt;
        const char *sql_select1 = "SELECT show_modern_planets FROM profiles WHERE profile = 'default';";
        if (sqlite3_prepare_v2(db2, sql_select1, -1, &stmt, NULL) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                int show_mod = sqlite3_column_int(stmt, 0);

                if (show_mod > 0) {
                    show_modern_planets = TRUE;
                }
                else {
                    show_modern_planets = FALSE;
                }
            }
            sqlite3_finalize(stmt);
        }
        close_database(db2);
    }
    int object_diff = 0;
    if (show_modern_planets) {
        object_diff = 0;
        NUM_OBJECTS = 19;
    }
    else {
        object_diff = 3;
        NUM_OBJECTS = 18; // excluding Vertex
    }




    ChartObject obj[100] = {0};
    ChartObject obj_dir[100] = {0};
   
    int total_objects = get_chart_objects(obj);
    get_chart_objects(obj_dir);





    
    // Carrega dados do banco (get_planet_orbis)
    int planet_ids[NUM_OBJECTS];
    double planet_orbis[NUM_OBJECTS];

    // define orbe mínimo de 1.0 para todos, antes de obter o orbe do planetas
    for (int i = 0; i < NUM_OBJECTS; i++, planet_orbis[i] = 1.0);
    char planet_symbols[NUM_OBJECTS][10];
    get_planet_orbis(planet_ids, planet_orbis, planet_symbols, 12);


    // Carrega dados do banco - parallel orbis
    double decl_orbis = 1.0;  // Orbe padrão se o banco falhar
    sqlite3 *db = open_database();
    if (db) {
        sqlite3_stmt *stmt;
        const char *sql_select_p_orbis = "SELECT parallel_orbis FROM profiles WHERE profile = 'default';";
        int rc = sqlite3_prepare_v2(db, sql_select_p_orbis, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                decl_orbis = sqlite3_column_double(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }


    // Carrega dados do banco - paran orbis
    double paran_orbis = ORB_PARAN_EXACT;  // Orbe padrão se o banco falhar
    sqlite3 *db3 = open_database();
    if (db3) {
        sqlite3_stmt *stmt;
        const char *sql_select_p_orbis = "SELECT paran_orb FROM profiles WHERE profile = 'default';";
        int rc = sqlite3_prepare_v2(db3, sql_select_p_orbis, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                paran_orbis = sqlite3_column_double(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }
        close_database(db3);
    }
    


    // Carrega dados do banco - consider_modern_planets_rulling
    consider_modern_planets_rulling = 1;
    sqlite3 *db1 = open_database();
    if (db1) {
        sqlite3_stmt *stmt;
        const char *sql_select = "SELECT modern_planets_rulling FROM profiles WHERE profile = 'default';";
        if (sqlite3_prepare_v2(db1, sql_select, -1, &stmt, NULL) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                consider_modern_planets_rulling = sqlite3_column_int(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }
        close_database(db1);
    }



    // Carrega dados do banco - get_default_terms_system
    terms_system = get_default_terms_system();



    unsigned int flag_stars = CAT_BEHENIAN | CAT_ROYAL | CAT_PTOLEMAIC | CAT_NEBULA;
    sqlite3 *db4 = open_database();
    if (db4) {
        sqlite3_stmt *stmt;
        const char *sql_select = "SELECT s.bits FROM star_classes_selection s INNER JOIN profiles p ON s.opt = p.star_classes_selection WHERE profile = 'default';";
        if (sqlite3_prepare_v2(db4, sql_select, -1, &stmt, NULL) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                flag_stars = sqlite3_column_int(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }
        close_database(db4);
    }



    if (tipo_chart == RADIX) {
        EpheInitStatus status_ephe = inicializar_swiss_ephemeris();

        if (status_ephe == EPHE_INIT_ERROR) {
            endwin();
            fprintf(stderr, _("Fatal Error: Ephemeris not initialized!\n"));
            terminate_database();
            exit(1);
        } else if (status_ephe == EPHE_INIT_MOSHIER) {
            show_alert_popup(
                _("Using Moshier fallback (reduced precision, no Fixed Stars)."),
                _("Warning: Ephemeris files (.se1) not found!")
            );
        } else if (status_ephe == EPHE_INIT_NO_STARS) {
            show_alert_popup(
                _("Fixed Stars and Parans calculations will be unavailable."),
                _("Warning: Star catalog (sefstars.txt) not found!")
            );
        }
    }


    // DEBUG
    // char delta_t_str[50];
    // snprintf(delta_t_str, 50, "%f", swe_deltat(2451545.0) * 86400.0);
    // show_alert_popup("Delta T em J2000 em segundos:", delta_t_str);



    if (tipo_chart == SOLAR_RETURN) {
        if (!dark_mode) {
            bkgd(COLOR_PAIR(54) | FLAGS);
        }
        else {
            bkgd(COLOR_PAIR(32) | FLAGS); 
        }
    }
    else if (tipo_chart == RADIX) {
        bkgd(COLOR_PAIR(15) | FLAGS | ' ');
    }
    else if (tipo_chart == SYZYGY) {
        bkgd(COLOR_PAIR(95) | FLAGS);         
    }
    else {
        bkgd(COLOR_PAIR(15) | FLAGS | ' ');
    }

    erase();

    
    // Zoom factor - start with 1.0 (normal size)
    float zoom_factor = 1.0f;
                
    // Panning offsets - start at center
    float pan_x = 1.0f;
    float pan_y = 0.0f;

    int start_mouse_x = 0;
    int start_mouse_y = 0;
    int start_pan_x = 0;
    int start_pan_y = 0;
    
       
    // Main loop for handling input and redrawing
    int ch;
    bool house_div = false;
    bool show_dec = false;
    bool show_terms = false;
    bool running = true;

    bool backup_mapa_diurno = false;
    bool backup_mapa_diurno_geo = false;


    const long long INTERVALO_ALVO_NS = 1000000000LL; 
    //int TIMEOUT = 976;
    
    // Set a timeout for getch() - this adds the pause functionality
    // 1000ms = 1 second timeout
    timeout(0); // This will make getch() wait for 1 second max
    
    while (running) {
        long long inicio_ciclo = obter_tempo_ns();

        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);
        
        int center_y = max_y / 2;
        int center_x = max_x / 2;


        
        // 1. Converter time para UT        
        struct tm backup_local = *local_time;

        // time_t timestamp_puro = timegm(local_time);

        // time_t tempo_utc_timestamp = timestamp_puro - (time_t)(tz_offset * 3600.0);
        
        struct tm ut_time = {0};
        struct tm *utc_time = &ut_time;
        memset(utc_time, 0, sizeof(struct tm));
        
        // gmtime_r(&tempo_utc_timestamp, utc_time);

        // double hora_utc_decimal = utc_time->tm_hour + 
        //                           (utc_time->tm_min / 60.0) + 
        //                           (utc_time->tm_sec / 3600.0);

        
        // 1.1. Extrai a hora local decimal diretamente do struct tm (sem usar timegm!)
        double hora_local_decimal = local_time->tm_hour + 
                                    (local_time->tm_min / 60.0) + 
                                    (local_time->tm_sec / 3600.0);


        // 1.2. Subtrai o offset (seja da libicu ou do LMT) para obter a hora em UT
        double hora_utc_decimal = hora_local_decimal - tz_offset;



        // 2. Initialize topocentric system
        swe_set_topo(lon, lat, elev);



        // // 3. Calcular o Julian Day correto em UT/UTC
        // julian_day = swe_julday(utc_time->tm_year + 1900, 
        //                         utc_time->tm_mon + 1, 
        //                         utc_time->tm_mday, 
        //                         hora_utc_decimal, 
        //                         gregflag);

        
        // 3. Calcular o Julian Day correto em UT/UTC
        // Nota: Se hora_utc_decimal ficar negativa (ex: -2.5) ou >= 24.0 (ex: 25.5),
        // a própria swe_julday() ajusta o dia/mês/ano automaticamente respeitando a gregflag!
        julian_day = swe_julday(local_time->tm_year + 1900, 
                        local_time->tm_mon + 1, 
                        local_time->tm_mday, 
                        hora_utc_decimal, 
                        gregflag); // SE_JUL_CAL (0) ou SE_GREG_CAL (1)

        *utc_time = julian_day_para_struct_tm(julian_day, gregflag);

        
        CalculatedStar stars[TRADITIONAL_STARS_COUNT];
        char err_log[AS_MAXCH * 2] = {0};
        
        // 4a. Calculate Fixed Stars
        int total_stars = calculate_traditional_stars(julian_day, flag_stars, SEFLG_SWIEPH | SEFLG_TOPOCTR, stars, err_log);
        
        // DEBUG:
        // char bits[10];
        // snprintf(bits, 10, "%d", CAT_BEHENIAN | CAT_ROYAL | CAT_PTOLEMAIC | CAT_NEBULA);
        // show_alert_popup(bits, "1");

        // snprintf(bits, 10, "%d", CAT_BEHENIAN | CAT_ROYAL | CAT_PTOLEMAIC);
        // show_alert_popup(bits, "2");

        // snprintf(bits, 10, "%d", CAT_BEHENIAN | CAT_ROYAL | CAT_NEBULA);
        // show_alert_popup(bits, "3");

        // snprintf(bits, 10, "%d", CAT_BEHENIAN | CAT_PTOLEMAIC | CAT_NEBULA);
        // show_alert_popup(bits, "4");

        // snprintf(bits, 10, "%d", CAT_ROYAL | CAT_PTOLEMAIC | CAT_NEBULA);
        // show_alert_popup(bits, "5");

        // snprintf(bits, 10, "%d", CAT_BEHENIAN | CAT_ROYAL);
        // show_alert_popup(bits, "6");

        // snprintf(bits, 10, "%d", CAT_BEHENIAN | CAT_PTOLEMAIC);
        // show_alert_popup(bits, "7");

        // snprintf(bits, 10, "%d", CAT_BEHENIAN | CAT_NEBULA);
        // show_alert_popup(bits, "8");

        // snprintf(bits, 10, "%d", CAT_ROYAL | CAT_PTOLEMAIC);
        // show_alert_popup(bits, "9");

        // snprintf(bits, 10, "%d", CAT_ROYAL | CAT_NEBULA);
        // show_alert_popup(bits, "10");

        // snprintf(bits, 10, "%d", CAT_PTOLEMAIC | CAT_NEBULA);
        // show_alert_popup(bits, "11");

        // snprintf(bits, 10, "%d", CAT_BEHENIAN);
        // show_alert_popup(bits, "12");

        // snprintf(bits, 10, "%d", CAT_ROYAL);
        // show_alert_popup(bits, "13");

        // snprintf(bits, 10, "%d", CAT_PTOLEMAIC);
        // show_alert_popup(bits, "14");

        // snprintf(bits, 10, "%d", CAT_NEBULA);
        // show_alert_popup(bits, "15");



        
        
        
        // 4. Calculate Ascendant, MC and houses        
        int result = swe_houses_ex(julian_day, FLAGS_ecliptic, lat, lon, house_system, cusps, ascmc);
        
        if (result == ERR || ((house_system == 'P' || house_system == 'B' || house_system == 'K') && (lat > 66.5 || lat < -66.5))) {            
            house_system = 'O'; // fallback to Porphyry System
            
            result = swe_houses_ex(julian_day, FLAGS_ecliptic, lat, lon, house_system, cusps, ascmc);

            if (result == ERR) {
                printf("Error calculating houses!");
                return 0;
            }
        }
        ascendant = ascmc[0];
        mc = ascmc[1];
        double vertex = ascmc[3];
        double armc = ascmc[2];
        double east_point = ascmc[4];

        double descendant = normalize360(ascendant - 180);
        double ic = normalize360(mc - 180);



        // 5. Calcula a obliquidade da eclíptica para o julian_day atual
        double eps[6];
        if (swe_calc_ut(julian_day, SE_ECL_NUT, SEFLG_TOPOCTR, eps, serr) < 0) {
            printf("Error calculating ecliptic obliquity: %s\n", serr);
            return 1;
        }
        double true_obliquity = eps[0];

        // deprecated code
        char house_system_pd = house_system;



        // 6. Loop to calculate the planetary positions                        
        for (int i = 0; i < 11; i++) {
            if (swe_calc_ut(julian_day, planets[i], FLAGS_ecliptic, x2, err) < 0) {
                printf("Error calculating planet %d: %s\n", planets[i], err);
                return 1;
            }
            planet_longitudes[i] = x2[0]; // Ecliptic Longitude (λ)
            planet_latitudes[i]  = x2[1]; // Ecliptic Latitude (β)
            speed[i]             = x2[3]; // Speed in Longitude

            double house_pos = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x2, serr);
            planet_houses[i] = house_pos;
        }

        // 7. Set the variable to indicate the sect of the chart
        MAPA_DIURNO_GEOMETRICO = (planet_houses[0] >= 7.0 && planet_houses[0] < 13.0);
        backup_mapa_diurno_geo = MAPA_DIURNO_GEOMETRICO;

        
        // 8. Set South Node positions
        double south_node = normalize360(planet_longitudes[10] - 180);
        speed[11] = speed[10];
        planet_longitudes[11] = south_node;
        planet_latitudes[11] = -planet_latitudes[10];

        double x_sn[6];
        x_sn[0] = south_node;
        x_sn[1] = planet_latitudes[11];

        planet_houses[11] = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);


        // 9. Fill the rest of the longitudes array
        planet_longitudes[14] = ascendant;
        planet_longitudes[15] = mc;
        planet_longitudes[16] = descendant;
        planet_longitudes[17] = ic;
        planet_longitudes[18] = vertex;

        // 9. Fill the rest of the latitudes array (angles and Vertex has lat == 0)
        planet_latitudes[14] = 0.0;
        planet_latitudes[15] = 0.0;
        planet_latitudes[16] = 0.0;
        planet_latitudes[17] = 0.0;
        planet_latitudes[18] = 0.0;

        
        // 10. Calculate the Vertex house position
        x_sn[0] = vertex;
        x_sn[1] = planet_latitudes[18];

        planet_houses[18] = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);


        // 11. Calculate SAN (Syzygy Ante Nativitatem)

        double last_conj = find_last_astrological_event(julian_day, false);
        double last_opp  = find_last_astrological_event(julian_day, true);

        double SAN, jdSAN;

        int sanYear, sanMon, sanDay;
        double sanHour;

        int tipo_san = 0;
        
        char san[10];
        
        if (last_conj > last_opp) {
            snprintf(san, sizeof(san), "%s", "🌑"); //⦿⏾
            jdSAN = last_conj;
            tipo_san = SAN_CONJUNCIONAL;
        } 
        else {
            snprintf(san, sizeof(san), "%s", "🌕"); //⨷⦾❍
            jdSAN = last_opp;
            tipo_san = SAN_PREVENCIONAL;
        }
        
        if (swe_calc_ut(jdSAN, SE_MOON, SEFLG_SPEED | SEFLG_TOPOCTR, x2, err) < 0) {
            printf("Error calculating planet %d: %s\n", SE_MOON, err);
            return 1;
        }
        SAN = x2[0];

        int corte = obter_corte_gregoriano_por_tz(TZ_IANA); 
        double corte_jd = corte_aaaammdd_para_jd(corte);      
        extract_local_datetime_from_jd2(jdSAN, tz_offset, &sanYear, &sanMon, &sanDay, &sanHour, corte_jd);



        // 12. Lot of Fortune & Lot of Spirit
        double fortuna = 0.0;
        double spirit = 0.0;

        if (MAPA_DIURNO_GEOMETRICO) {
            fortuna = ascendant + planet_longitudes[1] - planet_longitudes[0];
            spirit = ascendant + planet_longitudes[0] - planet_longitudes[1];
        } else {
            fortuna = ascendant + planet_longitudes[0] - planet_longitudes[1];
            spirit = ascendant + planet_longitudes[1] - planet_longitudes[0];
        }
        
        if (fortuna < 0) fortuna = fortuna + 360;
        if (fortuna > 360) fortuna = fortuna - 360;

        if (spirit < 0) spirit = spirit + 360;
        if (spirit > 360) spirit = spirit - 360;

        
        
        // 13. Fill the rest of the longitudes array
        planet_longitudes[12] = fortuna;
        planet_longitudes[13] = SAN;
        
        // 14. Fill the rest of the latitudes array (points have latitude == 0)
        planet_latitudes[12] = 0.0;
        planet_latitudes[13] = 0.0;

        
        // 15. Calculate house positions for the Fortune
        x_sn[0] = fortuna;
        x_sn[1] = planet_latitudes[12];

        planet_houses[12] = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);


        // 16. Calculate the house position for the SAN
        x_sn[0] = SAN;
        x_sn[1] = planet_latitudes[13];

        planet_houses[13] = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);


        // 17. Calculate the house position for the Angles and Vertex
        for (int i = 14; i < 19; i++) {
            x_sn[0] = planet_longitudes[i];
            x_sn[1] = planet_latitudes[i];

            planet_houses[i] = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);
        }


        // 18. Transformação EM MASSA para Coordenadas Equatoriais (RA e Dec)
        //     Isso garante que os pontos derivados (Desc, IC, Nó Sul) tenham RA/Dec astronômicas perfeitas!
        
        double xx_in[3], xx_out[3];
        for (int i = 0; i < 19; i++) {
            xx_in[0] = planet_longitudes[i];
            xx_in[1] = planet_latitudes[i];
            xx_in[2] = 1.0;
            
            swe_cotrans(xx_in, xx_out, -true_obliquity); 
            
            planet_ra[i]           = xx_out[0];
            planet_declinations[i] = xx_out[1];
        }



        // 19. Calculate Solar Time (LAST)
        double last_hours = calc_solar_time(julian_day, utc_time->tm_hour + utc_time->tm_min / 60.0 + utc_time->tm_sec / 3600.0, lon);
        
        int last_hr = (int)last_hours;
        int last_min = (int)((last_hours - last_hr) * 60.0);
        double last_sec = ((last_hours - last_hr) * 3600.0) - (last_min * 60.0);

        
        
        // 20. Calculate the sunrise and sunset
        double jd = swe_julday(utc_time->tm_year + 1900, utc_time->tm_mon + 1, utc_time->tm_mday, 0.0, gregflag);
        
        double sunrise_jd = find_sun_event(jd, lat, lon, elev, true); // true para sunrise
        double sunset_jd = find_sun_event(jd, lat, lon, elev, false); // false para sunset
        double next_sunrise_jd = find_sun_event(jd + 1.0, lat, lon, elev, true);
        double prev_sunset_jd = find_sun_event(jd - 1.0, lat, lon, elev, false);
        double prev_sunrise_jd = find_sun_event(jd - 1.0, lat, lon, elev, true);
        
        char sunrise_time[16] = "--:--:--";
        char sunset_time[16] = "--:--:--";
        char next_sunrise_time[16] = "--:--:--";
        char prev_sunset_time[16] = "--:--:--";
        
        format_event_time(sunrise_jd, tz_offset, sunrise_time, sizeof(sunrise_time), gregflag);
        format_event_time(sunset_jd, tz_offset, sunset_time, sizeof(sunset_time), gregflag);
        format_event_time(next_sunrise_jd, tz_offset, next_sunrise_time, sizeof(next_sunrise_time), gregflag);
        format_event_time(prev_sunset_jd, tz_offset, prev_sunset_time, sizeof(prev_sunset_time), gregflag);
               
        double riseHour = get_hours_from_jd(sunrise_jd, tz_offset, gregflag);
        double setHour = get_hours_from_jd(sunset_jd, tz_offset, gregflag);

        double next_riseHour = get_hours_from_jd(next_sunrise_jd, tz_offset, gregflag);
        double prev_setHour = get_hours_from_jd(prev_sunset_jd, tz_offset, gregflag);
        double prev_riseHour = get_hours_from_jd(prev_sunrise_jd, tz_offset, gregflag);



        // 21. TRATAMENTO PARA REGIÕES POLARES (ABORDAGEM ELEGANTE DE 2 HORAS POR HORA)
        int y, m, d;
        double h;
        double last_rise, last_set;
        int REGIAO_POLAR = 0;
        int SOL_PERMANENTE = 0;

        if (sunrise_jd < 0 || sunset_jd < 0 || riseHour < 0 || setHour < 0) {
            REGIAO_POLAR = 1;
            
            // Verificação de Verão (Sol da Meia-Noite) vs Inverno (Noite Polar)
            if ((lat > 0 && utc_time->tm_mon >= 3 && utc_time->tm_mon <= 8) ||
                (lat < 0 && (utc_time->tm_mon <= 2 || utc_time->tm_mon >= 9))) {
                SOL_PERMANENTE = 1; 
            }

            // Se o Sol é permanente, o "Dia" dura 24h (de 0h às 24h)
            // Se for Noite Polar, o "Dia" tem duração 0 e a "Noite" dura 24h (de 0h às 24h)
            if (SOL_PERMANENTE) {
                riseHour = 0.0;
                setHour = 24.0;
                next_riseHour = 24.0;
            } else {
                riseHour = 0.0;
                setHour = 0.0;
                next_riseHour = 24.0;
            }

            // LASTs virtuais para consistência de interface
            last_rise = 0.0;
            last_set = SOL_PERMANENTE ? 24.0 : 0.0;
        } 
        else {
            // CÁLCULO PADRÃO PARA O RESTO DO MUNDO
            swe_revjul(sunrise_jd, gregflag, &y, &m, &d, &h);        
            last_rise = calc_solar_time(sunrise_jd, h, lon);
            
            swe_revjul(sunset_jd, gregflag, &y, &m, &d, &h);
            last_set = calc_solar_time(sunset_jd, h, lon);
        }

        
        // 22. Definir MAPA_DIURNO com base no LAST ou na Solução Polar
        backup_mapa_diurno = MAPA_DIURNO_CIVIL;

        if (REGIAO_POLAR) {
            MAPA_DIURNO_CIVIL = (SOL_PERMANENTE) ? TRUE : FALSE;
        } else {
            MAPA_DIURNO_CIVIL = (last_hours >= last_rise && last_hours < last_set) ? TRUE : FALSE;
        }
        


        
        // 23. Planetary hours
        double current_rise = riseHour;
        double current_set = setHour;
        double next_rise = next_riseHour;

        *local_time = backup_local;

        double hour = (local_time->tm_hour * 60.0) + (local_time->tm_min) + (local_time->tm_sec / 60.0);
        hour = hour / 60.0;

        // IGNORA ajustes de madrugada se for polar, para não quebrar a baliza 0-24h fixa
        if (!REGIAO_POLAR) {
            if (!MAPA_DIURNO_CIVIL && hour < riseHour) {
                current_rise = prev_riseHour;
                current_set = prev_setHour;
                next_rise = riseHour;
            }

            if (current_set < current_rise) {
                current_set += 24.0;
            }

            while (next_rise < current_set) {
                next_rise += 24.0;
            }
        }

        // Cálculo dos intervalos (No polo, um dará 24.0 e o outro 0.0)
        double day_interval = current_set - current_rise;
        // Evita divisão por zero injetando 2.0 temporariamente para o laço não quebrar
        double daytime_hour = (day_interval > 0.0) ? (day_interval / 12.0) : 2.0; 

        double night_interval = next_rise - current_set;
        // Evita divisão por zero injetando 2.0 temporariamente para o laço não quebrar
        double nighttime_hour = (night_interval > 0.0) ? (night_interval / 12.0) : 2.0; 
            
        double hours[25];

        if (REGIAO_POLAR) {
            if (SOL_PERMANENTE) {
                // Sol da Meia-Noite: As 12 horas diurnas ocupam as 24h do dia (2h cada)
                for (int i = 0; i < 12; i++) {
                    hours[i] = current_rise + (double)i * daytime_hour;
                }
                
                // As 12 horas noturnas NÃO EXISTEM.
                // Injetamos -1.0 para que sua função de UI imprima "--:--:--"
                for (int i = 0; i < 12; i++) {
                    hours[i + 12] = -1.0;
                }

                hours[24] = 24.0;

            } else {
                // Noite Polar: As 12 horas diurnas NÃO EXISTEM.
                // Injetamos -1.0 para que sua função de UI imprima "--:--:--"
                for (int i = 0; i < 12; i++) {
                    hours[i] = -1.0;
                }
                
                // As 12 horas noturnas ocupam as 24h do dia (2h cada)
                for (int i = 0; i < 12; i++) {
                    hours[i + 12] = current_set + (double)i * nighttime_hour;
                }

                hours[24] = -1.0;
            }
            
        } 
        else {
            // Preenchimento padrão para o resto do mundo
            for (int i = 0; i < 12; i++) {
                hours[i] = current_rise + (double)i * daytime_hour;
            }
            for (int i = 0; i < 12; i++) {
                hours[i + 12] = current_set + (double)i * nighttime_hour;
            }

            hours[24] = next_rise;
        }

        int week_day = local_time->tm_wday;
        int planetary_hour = -1;

        // Ajuste de dia astrológico na madrugada (Apenas fora dos polos)
        if (!REGIAO_POLAR) {
            if (hour < current_rise) {
                hour += 24.0; 
                week_day -= 1;
                if (week_day < 0) week_day = 6;
            }
            else if (hour < current_rise + 4.0 && (hour + 24.0) < next_rise) {
                if (hour < current_set - 24.0) {
                    hour += 24.0;
                }
            }
        }

        // Determinação da hora planetária vigente
        if (REGIAO_POLAR) {
            // Como as 12 horas válidas ocupam o dia todo de 2h em 2h:
            int indice_direto = (int)(hour / 2.0);
            if (indice_direto > 11) indice_direto = 11;

            if (SOL_PERMANENTE) {
                planetary_hour = indice_direto; // Horas Diurnas (0 a 11)
            } else {
                planetary_hour = 12 + indice_direto; // Horas Noturnas (12 a 23)
            }
        } 
        else {
            

            if (hour >= current_rise && hour < current_set && MAPA_DIURNO_CIVIL) {
                planetary_hour = (int)((hour - current_rise) / daytime_hour);
                if (planetary_hour > 11) planetary_hour = 11; 
            }
            else if (hour >= current_rise && hour < current_set && !MAPA_DIURNO_CIVIL) {
                planetary_hour = (int)((hour + 24) / nighttime_hour);
                week_day -= 1;
                if (week_day < 0) week_day = 6;
                if (planetary_hour > 23) planetary_hour = 23; 
            } 
            else {
                planetary_hour = 12 + (int)((hour - current_set) / nighttime_hour);
                if (planetary_hour > 23) planetary_hour = 23; 
            }
        }

        if (REGIAO_POLAR) {
            if (SOL_PERMANENTE) {
                nighttime_hour = 0.0; 
                daytime_hour = 2.0;   
            } else {
                daytime_hour = 0.0;    
                nighttime_hour = 2.0;  
            }
        }

        // Se hours[i] for menor que 0, deixamos como -1.0
        for (int i = 0; i <= 24; i++) {
            if (hours[i] >= 0.0) { 
                hours[i] = fmod(hours[i], 24.0);
                if (hours[i] < 0.0) hours[i] += 24.0;
            }
        }


        // 24. Moon phase
        double angle = get_moon_phase_by_longitude(julian_day);

        int moon_phase_id = get_moon_phase_id(angle);
        const char* phase = get_moon_phase_name_by_id(moon_phase_id);

        int phase_id = get_moon_quarter(angle);

        
        // 25. Rising Times

        // CALCULO DINÂMICO DA ATMOSFERA PARA REFRAÇÃO
        double pressao_local = 1013.25;
        double temp_local = 15.0;
        calcular_atmosfera_por_altitude(elev, &pressao_local, &temp_local);

        double rising_times[12];
        
        for (int i = 0; i < 11; i++) {
            double geopos[3];
            
            geopos[0] = lon;
            geopos[1] = lat;
            geopos[2] = elev;
    
            int epheflag = SEFLG_SWIEPH | SEFLG_TOPOCTR;
            int rsmi = SE_CALC_RISE;
    
            double tret;
            char serr[256];
    
            int result = swe_rise_trans(jd, planets[i], NULL, epheflag, rsmi, geopos, pressao_local, temp_local, &tret, serr);
    
            if (result != ERR) {
                // O resultado 'tret' vem em Dia Juliano. Podemos converter para horas
                double jd_diff = tret - jd;
                double rise_hours = jd_diff * 24.0;
                
                rising_times[i] = rise_hours;
            }   
        }
        {
            double geopos_espelho[3] = {lon, -lat, elev}; // Latitude invertida
            double tret;
            char serr[256];
            // Calculamos usando o ID do Nodo Norte (planets[10]) na latitude invertida
            int result = swe_rise_trans(jd, planets[10], NULL, SEFLG_SWIEPH | SEFLG_TOPOCTR, SE_CALC_RISE, geopos_espelho, pressao_local, temp_local, &tret, serr);
            if (result != ERR) {
                double rise_hours = (tret - jd) * 24.0 + 12.0; // Soma 12 horas
                if (rise_hours >= 24.0) rise_hours -= 24.0;    // Normaliza para o intervalo do dia
                rising_times[11] = rise_hours;
            }
        }

        // 26. Set Times
        double set_times[12];
        
        for (int i = 0; i < 11; i++) {
            double geopos[3];
            
            geopos[0] = lon;
            geopos[1] = lat;
            geopos[2] = elev;
    
            int epheflag = SEFLG_SWIEPH | SEFLG_TOPOCTR;
            int rsmi = SE_CALC_SET;
    
            double tret;
            char serr[256];
    
            int result = swe_rise_trans(jd, planets[i], NULL, epheflag, rsmi, geopos, pressao_local, temp_local, &tret, serr);
    
            if (result != ERR) {
                // O resultado 'tret' vem em Dia Juliano. Podemos converter para horas
                double jd_diff = tret - jd;
                double set_hours = jd_diff * 24.0;
                
                set_times[i] = set_hours;
            }               
        }
        {
            double geopos_espelho[3] = {lon, -lat, elev}; // Latitude invertida
            double tret;
            char serr[256];
            // Calculamos usando o ID do Nodo Norte (planets[10]) na latitude invertida
            int result = swe_rise_trans(jd, planets[10], NULL, SEFLG_SWIEPH | SEFLG_TOPOCTR, SE_CALC_SET, geopos_espelho, pressao_local, temp_local, &tret, serr);
            if (result != ERR) {
                double set_hours = (tret - jd) * 24.0 + 12.0; // Soma 12 horas
                if (set_hours >= 24.0) set_hours -= 24.0;     // Normaliza para o intervalo do dia
                set_times[11] = set_hours;
            }
        }


        // 27. Mid Upper Times
        double mid_times[12];
        
        for (int i = 0; i < 11; i++) {
            double geopos[3];
            
            geopos[0] = lon;
            geopos[1] = lat;
            geopos[2] = elev;
    
            int epheflag = SEFLG_SWIEPH | SEFLG_TOPOCTR;
            int rsmi = SE_CALC_MTRANSIT;
    
            double tret;
            char serr[256];
    
            int result = swe_rise_trans(jd, planets[i], NULL, epheflag, rsmi, geopos, pressao_local, temp_local, &tret, serr);
    
            if (result != ERR) {
                // O resultado 'tret' vem em Dia Juliano. Podemos converter para horas
                double jd_diff = tret - jd;
                double mid_hours = jd_diff * 24.0;
                
                mid_times[i] = mid_hours;
            }               
                
        }
        {
            double geopos[3] = {lon, lat, elev}; // Latitude NORMAL
            double tret;
            char serr[256];
            // O Meio do Céu do Nodo Sul é o Nadir (SE_CALC_ITRANSIT) do Nodo Norte
            int result = swe_rise_trans(jd, planets[10], NULL, SEFLG_SWIEPH | SEFLG_TOPOCTR, SE_CALC_ITRANSIT, geopos, pressao_local, temp_local, &tret, serr);
            if (result != ERR) {
                mid_times[11] = (tret - jd) * 24.0;
            }
        }
        

        // 27a. Mid Lower Times
        double inf_times[12];
        
        for (int i = 0; i < 11; i++) {
            double geopos[3];
            
            geopos[0] = lon;
            geopos[1] = lat;
            geopos[2] = elev;
    
            int epheflag = SEFLG_SWIEPH | SEFLG_TOPOCTR;
            int rsmi = SE_CALC_ITRANSIT;
    
            double tret;
            char serr[256];
    
            int result = swe_rise_trans(jd, planets[i], NULL, epheflag, rsmi, geopos, pressao_local, temp_local, &tret, serr);
    
            if (result != ERR) {
                // O resultado 'tret' vem em Dia Juliano. Podemos converter para horas
                double jd_diff = tret - jd;
                double inf_hours = jd_diff * 24.0;
                
                inf_times[i] = inf_hours;
            }
        }
        {
            double geopos[3] = {lon, lat, elev}; // Latitude NORMAL
            double tret;
            char serr[256];
            // O Nadir do Nodo Sul é o Meio do Céu (SE_CALC_MTRANSIT) do Nodo Norte
            int result = swe_rise_trans(jd, planets[10], NULL, SEFLG_SWIEPH | SEFLG_TOPOCTR, SE_CALC_MTRANSIT, geopos, pressao_local, temp_local, &tret, serr);
            if (result != ERR) {
                inf_times[11] = (tret - jd) * 24.0;
            }
        }

                
        // 28. Building the PlotObject

        PlotObject plotsA[19];
        populate_plots(plotsA, true, planet_longitudes, speed, rising_times, set_times, mid_times, inf_times,
                       planet_declinations, planet_latitudes, planet_ra, planet_houses,
                       san, cusps);

        PlotObject plotsB[16];
        populate_plots(plotsB, false, planet_longitudes, speed, rising_times, set_times, mid_times, inf_times,
                       planet_declinations, planet_latitudes, planet_ra, planet_houses,
                       san, cusps);

        
        PlotObject *plots;
        if (!show_modern_planets) {
            plots = plotsB;  
        }
        else {
            plots = plotsA;
        }


        // 28a. Verificar o último eclipse

        struct tm t_eclipse_ant = {0};
        double geopos[3];
            
        geopos[0] = lon;
        geopos[1] = lat;
        geopos[2] = elev;
        
        DadosEclipse ecl_anterior;
        DadosEclipse ecl_mapa;
        DadosEclipse ecl_san;

        if (obter_eclipse_mais_proximo(julian_day, 1, (const double *)geopos, &ecl_anterior)) {         
            t_eclipse_ant = julian_day_para_struct_tm2(ecl_anterior.jd_maximo, corte);           
        }

        CategoriaEclipse cat_eclipse_ant = ecl_anterior.categoria;

        int tipo_time_ecl = TZ_TIME;
        int gregflag_ecl = determinar_calendario_swe(t_eclipse_ant.tm_year + 1900, t_eclipse_ant.tm_mon + 1, t_eclipse_ant.tm_mday, CAL_AUTO, corte);
        double offset_ecl = (double)obter_offset_total_segundos(TZ_IANA, lon, t_eclipse_ant.tm_year + 1900, t_eclipse_ant.tm_mon + 1, t_eclipse_ant.tm_mday, t_eclipse_ant.tm_hour, t_eclipse_ant.tm_min, gregflag_ecl, &tipo_time_ecl) / 3600.0;

        char last_ecl_time[32] = "--/--/---- --:--:--";

        format_event_date_time(ecl_anterior.jd_maximo, offset_ecl, last_ecl_time, 32, gregflag, tipo_time_ecl);

        

        // 28b. Verificar se o mapa atual está sob eclipse

        char eclipse_mapa_string[100];
        memset(eclipse_mapa_string, 0, sizeof(eclipse_mapa_string));

        if (verificar_jd_e_eclipse(julian_day, 0.0, geopos, &ecl_mapa)) {
            // Exibir alerta no painel: Mapa sob Eclipse (ecl_mapa.categoria, ecl_mapa.visivel_no_local)
            snprintf(eclipse_mapa_string, 100, "[ %s %s ]", _("Chart under"), ecl_mapa.categoria == ECL_SOLAR ? _("Solar Eclipse") : _("Lunar Eclipse"));
        }




        // 28c. Verificar se a SAN (Sizígia Pré-Natal) foi um eclipse

        char eclipse_san_string[100];
        memset(eclipse_san_string, 0, sizeof(eclipse_san_string));

        // Como o jdSAN já é o instante exato da Lua Nova/Cheia, uma tolerância de 0.1 dias (~2.4h) 
        // garante a captura mesmo com pequenas diferenças entre SAN eclíptica e o máximo do eclipse.
        
        if (verificar_jd_e_eclipse(jdSAN, 0.1, geopos, &ecl_san)) {
            snprintf(eclipse_san_string, 100, "[ %s %s ]", _("Pre-natal Syzygy was"), ecl_mapa.categoria == ECL_SOLAR ? _("Solar Eclipse") : _("Lunar Eclipse"));
        }


        
        // 29. Create and initialize the dignities array 
        PlanetDignities dig[NUM_OBJECTS - object_diff];

        for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
            if (i < 7) {
                dig[i].id = i + 1; // dignities of planets have ids 1 to 7
            }
            else {
                dig[i].id = i + 1 + object_diff; // normalize the ids according to the database 
            }
            
            dig[i].essential = 0;
            dig[i].accidental = 0;
            dig[i].row.movement = 0;
            dig[i].row.fast = 0;
            dig[i].row.feral = 0;
            dig[i].row.void_of_course = 0;
            dig[i].row.orientality = 0;
            dig[i].row.combust = 0;
            dig[i].row.under_rays = 0;
            dig[i].row.cazimi = 0;
            dig[i].row.under_siege = 0;
            dig[i].row.under_assistance = 0;
            dig[i].row.asp_benef_conj = 0;
            dig[i].row.asp_benef_trine = 0;
            dig[i].row.asp_benef_sextile = 0;
            dig[i].row.asp_malef_conj = 0;
            dig[i].row.asp_malef_opp = 0;
            dig[i].row.asp_malef_square = 0;
            dig[i].row.north_node_conj = 0;
            dig[i].row.south_node_conj = 0;
            dig[i].row.haym = 0;
            dig[i].row.hayz = 0;
            dig[i].row.hayz_extra = 0;
            dig[i].row.joy = 0;
            dig[i].row.sign_joy = 0;
            dig[i].row.mut_reception = 0;
            dig[i].row.mut_reception_asp = 0;
            dig[i].row.via_comb = 0;
        }


        // Moon - Via Combusta
        if (plots[1].longitude >= 195.0 && plots[1].longitude < 225.0) {
            dig[1].row.via_comb = 1;
            dig[1].accidental -= 2;
        }

       


        // 30. Initialize the Aspects Matrix
        AspectMatrix matrix = {0};
        for (int i = 0; i < 19; i++) {
            memset(matrix.grid[i], 0, sizeof(AspectCell));
        }

        // 30a. Initialize the Aspects Matrix Stars
        AspectStarMatrix matrix_stars = {0};
        for (int i = 0; i < 100; i++) {
            memset(matrix.grid[i], 0, sizeof(AspectCell));
        }




        // 31. Create the feral and void of course arrays
        int feral[12 - object_diff];
        int vazio_de_curso[12 - object_diff];

        // 32. Create and populate the retrograde array
        int retro[12 - object_diff];
        for (int i = 0; i < 12 - object_diff; i++) {
            retro[i] = (strcmp(plots[i].retrograde, "℞") == 0) ? 1 : 0;
        }

        
        // 33. Calculate aspects
        matrix = calculate_aspects(plots, planet_orbis, dig, feral, vazio_de_curso, retro);


        // 33a. Calculate aspects stars
        matrix_stars = calculate_aspects_stars(plots, stars, total_stars);
     
        

        // Iteration through the objects to generate the dignities array
        for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
            // 34. Cerco
            if (plots[i].id != P_MARS && plots[i].id != P_SATURN) {
                if (is_under_siege(plots[i].id, &matrix)) {

                    dig[i].accidental -= 5;
                    dig[i].row.under_siege = 1;
                }
            }

            // 35. Auxílio
            if (plots[i].id != P_VENUS && plots[i].id != P_JUPITER) {
                if (is_under_assistance(plots[i].id, &matrix)) {
                    
                    dig[i].accidental += 5;
                    dig[i].row.under_assistance = 1;
                }
            }


            // 36. Aspectos com maléficos
            if (plots[i].id != P_MARS) {
                if (((matrix.grid[i][P_MARS].has_aspect || matrix.grid[P_MARS][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_MARS].symbol, "☌") || strstr(matrix.grid[P_MARS][i].symbol, "☌"))) {
                    
                    dig[i].accidental -= 5;
                    dig[i].row.asp_malef_conj += 1;
                }
            }
            if (plots[i].id != P_SATURN) {
                if (((matrix.grid[i][P_SATURN].has_aspect || matrix.grid[P_SATURN][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_SATURN].symbol, "☌") || strstr(matrix.grid[P_SATURN][i].symbol, "☌"))) {
                    
                    dig[i].accidental -= 5;
                    dig[i].row.asp_malef_conj += 1;
                }
            }

            if (plots[i].id != P_MARS) {
                if (((matrix.grid[i][P_MARS].has_aspect || matrix.grid[P_MARS][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_MARS].symbol, "☍") || strstr(matrix.grid[P_MARS][i].symbol, "☍"))) {
                    
                    dig[i].accidental -= 4;
                    dig[i].row.asp_malef_opp += 1;
                }
            }
            if (plots[i].id != P_SATURN) {
                if (((matrix.grid[i][P_SATURN].has_aspect || matrix.grid[P_SATURN][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_SATURN].symbol, "□") || strstr(matrix.grid[P_SATURN][i].symbol, "□"))) {
                    
                    dig[i].accidental -= 3;
                    dig[i].row.asp_malef_square += 1;
                }
            }
            if (plots[i].id != P_SATURN) {
                if (((matrix.grid[i][P_SATURN].has_aspect || matrix.grid[P_SATURN][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_SATURN].symbol, "☍") || strstr(matrix.grid[P_SATURN][i].symbol, "☍"))) {
                    
                    dig[i].accidental -= 4;
                    dig[i].row.asp_malef_opp += 1;
                }
            }
            if (plots[i].id != P_MARS) {
                if (((matrix.grid[i][P_MARS].has_aspect || matrix.grid[P_MARS][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_MARS].symbol, "□") || strstr(matrix.grid[P_MARS][i].symbol, "□"))) {
                    
                    dig[i].accidental -= 3;
                    dig[i].row.asp_malef_square += 1;
                }
            }


            // 37. Aspectos com benéficos
            if (plots[i].id != P_VENUS) {
                if (((matrix.grid[i][P_VENUS].has_aspect || matrix.grid[P_VENUS][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_VENUS].symbol, "☌") || strstr(matrix.grid[P_VENUS][i].symbol, "☌"))) {
                    
                    dig[i].accidental += 5;
                    dig[i].row.asp_benef_conj += 1;
                }
            }
            if (plots[i].id != P_JUPITER) {
                if (((matrix.grid[i][P_JUPITER].has_aspect || matrix.grid[P_JUPITER][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_JUPITER].symbol, "△") || strstr(matrix.grid[P_JUPITER][i].symbol, "△"))) {
                    
                    dig[i].accidental += 4;
                    dig[i].row.asp_benef_trine += 1;
                }
            }

            if (plots[i].id != P_VENUS) {
                if (((matrix.grid[i][P_VENUS].has_aspect || matrix.grid[P_VENUS][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_VENUS].symbol, "⚹") || strstr(matrix.grid[P_VENUS][i].symbol, "⚹"))) {
                    
                    dig[i].accidental += 3;
                    dig[i].row.asp_benef_sextile += 1;
                }
            }

            if (plots[i].id != P_JUPITER) {
                if (((matrix.grid[i][P_JUPITER].has_aspect || matrix.grid[P_JUPITER][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_JUPITER].symbol, "☌") || strstr(matrix.grid[P_JUPITER][i].symbol, "☌"))) {
                    
                    dig[i].accidental += 5;
                    dig[i].row.asp_benef_conj += 1;
                }
            }
            if (plots[i].id != P_VENUS) {
                if (((matrix.grid[i][P_VENUS].has_aspect || matrix.grid[P_VENUS][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_VENUS].symbol, "△") || strstr(matrix.grid[P_VENUS][i].symbol, "△"))) {
                    
                    dig[i].accidental += 4;
                    dig[i].row.asp_benef_trine += 1;
                }
            }

            if (plots[i].id != P_JUPITER) {
                if (((matrix.grid[i][P_JUPITER].has_aspect || matrix.grid[P_JUPITER][i].has_aspect)) &&
                    (strstr(matrix.grid[i][P_JUPITER].symbol, "⚹") || strstr(matrix.grid[P_JUPITER][i].symbol, "⚹"))) {
                    
                    dig[i].accidental += 3;
                    dig[i].row.asp_benef_sextile += 1;
                }
            }


            // 38. Conjunção com nodos
            if (plots[i].id != P_NORTH_NODE - object_diff) {
                if ((matrix.grid[i][P_NORTH_NODE - object_diff].has_aspect || matrix.grid[P_NORTH_NODE - object_diff][i].has_aspect) &&
                    (strstr(matrix.grid[i][P_NORTH_NODE - object_diff].symbol, "☌") || strstr(matrix.grid[P_NORTH_NODE - object_diff][i].symbol, "☌"))) {
                    
                    dig[i].accidental += 4;
                    dig[i].row.north_node_conj = 1;
                }
            }

            if (plots[i].id != P_SOUTH_NODE - object_diff) {
                if ((matrix.grid[i][P_SOUTH_NODE - object_diff].has_aspect || matrix.grid[P_SOUTH_NODE - object_diff][i].has_aspect) &&
                    (strstr(matrix.grid[i][P_SOUTH_NODE - object_diff].symbol, "☌") || strstr(matrix.grid[P_SOUTH_NODE - object_diff][i].symbol, "☌"))) {
                    
                    dig[i].accidental -= 4;
                    dig[i].row.south_node_conj = 1;
                }
            }
        }
        


        
        // 39. Initialize Declination Aspects Matrix
        DeclMatrix matrix_decl = {0};
        for (int i = 0; i < 19; i++) {
            memset(matrix_decl.grid[i], 0, sizeof(DeclCell));
        }
        

        // 40. Calculate the declination aspects
        matrix_decl = calculate_declination_aspects(plots, decl_orbis);





        // 39a. Initialize Declination Aspects Matrix Stars
        DeclStarMatrix matrix_stars_decl = {0};
        for (int i = 0; i < 100; i++) {
            memset(matrix_stars_decl.grid[i], 0, sizeof(DeclCell));
        }
        

        // 40a. Calculate the declination aspects stars
        matrix_stars_decl = calculate_declination_aspects_stars(plots, stars, decl_orbis, total_stars);




        // 41. Build the Planets Main Table
        PlanetTableMatrix planet_matrix = {0};
        
        // Iterate through the objects to calculate the dignities and to fill the main table
        for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
            PlanetRowData *row = &planet_matrix.rows[i];

            double longitude_total = plots[i].longitude;

            // 42. Get the Decan ruler
            int ndec = get_decan(longitude_total);
            int decan_ruler = get_decan_ruler(ndec);

            char rdec[10];
            snprintf(rdec, 10, "%s", planet_regent_symbols[decan_ruler]);
            snprintf(row->decan, 10, "%s", rdec);


            // 43. Get the Term ruler
            int regente_do_termo = get_term_ruler(longitude_total);            
            
            char rterm[10];
            snprintf(rterm, sizeof(rterm), "%s", planet_regent_symbols[regente_do_termo]);
            snprintf(row->term, 10, "%s", rterm);
                        
            
            // 44. Fill the Declination field
            snprintf(row->decl_str, 15, "%6.2f", plots[i].declination);


            // 45. Fill the Speed and define the Colours
            double speed_abs = fabs(plots[i].speed);
            double mean_speed;
            
            get_planet_speed(plots[i].object, &mean_speed);

            int fast[12 - object_diff];

            
            // 46. Define 8% of the mean speed to consider the planet as stationary
            double speed_zero = speed_abs * 0.08;


            // 47. Define if a planet is fast or slow
            row->speed_color_pair = 0;
            if (i < 12 - object_diff) {
                snprintf(row->speed_str, 15, "%8.4f", plots[i].speed);
                if (speed_abs <= speed_zero) {
                    row->speed_color_pair = 6;
                }
                else if (speed_abs > speed_zero && speed_abs > mean_speed) {
                    row->speed_color_pair = 8;

                    if (i < 12 - object_diff) {
                        fast[i] = 1;
                        dig[i].row.fast = 1;
                    }
                }
                else if (speed_abs > speed_zero && speed_abs < mean_speed) {
                    row->speed_color_pair = 11;
                    if (i < 12 - object_diff) {
                        fast[i] = -1;
                        dig[i].row.fast = -1;
                    }
                }
                else if (speed_abs == mean_speed) {
                    row->speed_color_pair = 7;
                    if (i < 12 - object_diff) {
                        fast[i] = 0;
                        dig[i].row.fast = 0;
                    }
                }
            } else {
                snprintf(row->speed_str, 15, " ");
            }


            // 48. Set the points for retrograde motion
            if (i < 12 - object_diff) {
                if (retro[i]) {
                    dig[i].accidental -= 5;

                    if (speed_abs <= speed_zero) {
                        dig[i].row.movement = 0;
                    }
                    else {
                        dig[i].row.movement = -1;
                    }
                } 
                else if (plots[i].speed > 0.0 && speed_abs > speed_zero) {
                    if (plots[i].id > 1) {
                        dig[i].accidental += 4;                        
                    }
                    dig[i].row.movement = 1;
                }
                else if (speed_abs <= speed_zero) {
                    dig[i].row.movement = 0;
                }
            }


            // 49. Set the points to direct motion
            if (i < 12 - object_diff) {
                if (fast[i] > 0) {
                    dig[i].accidental +=2;
                }
                else if (fast[i] < 0) {
                    dig[i].accidental -=2;
                }                
            }

           
            // 50. Set the points for Void of Course and Feral
            if (i < 12 - object_diff) {
                
                // se forem os nodos, não se aplica VoC nem Feral
                if (i >= 10 - object_diff) {
                    vazio_de_curso[i] = 0;
                    feral[i] = 0;
                }

                if (feral[i]) {
                    dig[i].accidental -= 3;
                    dig[i].row.feral = 1;
                }
                else if (vazio_de_curso[i]) {
                    dig[i].accidental -= 2;
                    dig[i].row.void_of_course = 1;
                }                
            }

            // 51. Joy
            if (i < 7) {
                if (get_house(plots[i].longitude, cusps) == get_planetary_joy(plots[i].id + 1) ) {
                    dig[i].row.joy = 1;
                    dig[i].accidental += 2;
                }
                else {
                    dig[i].row.joy = 0;
                }

                if (get_sign_joy(plots[i].id + 1) == (int)(plots[i].longitude / 30.0) + 1) {
                    dig[i].row.sign_joy = 1;
                    dig[i].accidental += 3;
                }
                else {
                    dig[i].row.sign_joy = 0;
                }
            }

            // 52. Classificação de Cores das Casas
            row->house_color_pair = 0;
            if (strcmp(plots[i].house, "VI") == 0 || strcmp(plots[i].house, "VIII") == 0 || strcmp(plots[i].house, "XII") == 0) {
                row->house_color_pair = 11;
                
            }
            else if (strcmp(plots[i].house, "I") == 0 || strcmp(plots[i].house, "II") == 0 || strcmp(plots[i].house, "III") == 0 || 
                    strcmp(plots[i].house, "V") == 0 || strcmp(plots[i].house, "IX") == 0 || strcmp(plots[i].house, "X") == 0 || strcmp(plots[i].house, "XI") == 0) {
                row->house_color_pair = 8;
            }
            else if (strcmp(plots[i].house, "IV") == 0 || strcmp(plots[i].house, "VII") == 0) {
                row->house_color_pair = 7;
            }

            
            // 53. Points for House position
            if (i < NUM_OBJECTS - object_diff) {
                switch(get_house(plots[i].longitude, cusps)) {
                    case 1: dig[i].accidental += HOUSE_1_PT; break;
                    case 2: dig[i].accidental += HOUSE_2_PT; break;
                    case 3: dig[i].accidental += HOUSE_3_PT; break;
                    case 4: dig[i].accidental += HOUSE_4_PT; break;
                    case 5: dig[i].accidental += HOUSE_5_PT; break;
                    case 6: dig[i].accidental += HOUSE_6_PT; break;
                    case 7: dig[i].accidental += HOUSE_7_PT; break;
                    case 8: dig[i].accidental += HOUSE_8_PT; break;
                    case 9: dig[i].accidental += HOUSE_9_PT; break;
                    case 10: dig[i].accidental += HOUSE_10_PT; break;
                    case 11: dig[i].accidental += HOUSE_11_PT; break;
                    case 12: dig[i].accidental += HOUSE_12_PT; break;
                }
            }



            // 54. Dignidades Essenciais Tradicionais
            snprintf(row->dignity_str, 70, " ");
            row->dignity_color_pair = 0;

            int pilgrim = 1;
            dig[i].major_dig = NO_MAJOR_DIGNITY;
            dig[i].row.pilgrim = 1;

            if (i < 12 - object_diff) {
                int n_ruler, n_exalted, n_exile, n_fall, r1, r2, r3;
                get_rulers(plots[i].sign, &n_ruler, &n_exalted, &n_exile, &n_fall, &r1, &r2, &r3);

                char dom_str[10] = "";
                char exalt_str[10] = "";
                char trip_str[10] = "";
                char term_str[10] = "";
                char dec_str[10] = "";
                char exile_str[10] = "";
                char fall_str[10] = "";
                char pilgrim_str[10] = "";

                int dom = 0;
                if (n_ruler == i + 1) {
                    row->dignity_color_pair = 8;
                    snprintf(dom_str, 10, "%s", _("Dom "));
                    if (i < 7) {
                        pilgrim = 0;
                        dig[i].row.pilgrim = 0;
                    }
                    if (i < 12 - object_diff) {
                        dig[i].essential += 5;
                        dig[i].major_dig += DOMICILE;
                    }
                    dom = 1;
                }

                int exalt = 0;
                if ((n_exalted <= 7 + (consider_modern_planets_rulling ? 3 : 0) && n_exalted == (i + 1)) ||
                    (n_exalted > 10 && n_exalted - object_diff == (i + 1))) {
                    row->dignity_color_pair = 8;
                    snprintf(exalt_str, 10, "%s", _("Exalt "));
                    if (i < 7) {
                        pilgrim = 0;
                        dig[i].row.pilgrim = 0;
                    }
                    if (i < 12 - object_diff) {
                        dig[i].essential += 4;
                        dig[i].major_dig += EXALTATION;
                    }
                    exalt = 1;
                }

                int trip = 0;
                if (i + 1 == r1 || i + 1 == r2 || i + 1 == r3) {
                    trip = 1;
                    row->dignity_color_pair = 8;
                    snprintf(trip_str, 10, "%s", _("Tri "));
                    if (i < 7) {
                        pilgrim = 0;
                        dig[i].row.pilgrim = 0;
                    }
                    if (i < 12 - object_diff) {
                        dig[i].essential += 3;
                    }
                }

                int dec = 0;
                if (strcmp(rdec, plots[i].object) == 0) {
                    dec = 1;
                    row->dignity_color_pair = 8;
                    snprintf(dec_str, 10, "%s", _("Dec "));
                    if (i < 7) {
                        pilgrim = 0;
                        dig[i].row.pilgrim = 0;
                    }
                    if (i < 12 - object_diff) {
                        dig[i].essential += 1;
                    }
                }

                int term = 0;
                if (strcmp(rterm, plots[i].object) == 0) {
                    term = 1; 
                    row->dignity_color_pair = 8;
                    snprintf(term_str, 10, "%s", _("Term "));
                    if (i < 7) {
                        pilgrim = 0;
                        dig[i].row.pilgrim = 0;
                    }
                    if (i < 12 - object_diff) {
                        dig[i].essential += 2;
                    }
                }

                int tem_debilidade = 0;

                if (n_exile == i + 1) {
                    tem_debilidade = 1;
                    pilgrim = 0; // Independente de ser tradicional ou não, se tem exílio não é peregrino
                    dig[i].row.pilgrim = 0;
                    snprintf(exile_str, 10, "%s", _("Exile "));
                    if (i < 12 - object_diff) {
                        dig[i].essential -= 5;
                        dig[i].major_dig += EXILE;
                    }
                }

                if ((n_fall <= 7 + (consider_modern_planets_rulling ? 3 : 0) && n_fall == i + 1) ||
                    (n_fall > 10 && n_fall - object_diff == i + 1)) {
                    tem_debilidade = 1;
                    pilgrim = 0; // Se tem fall, não é peregrino
                    dig[i].row.pilgrim = 0;
                    snprintf(fall_str, 10, "%s", _("Fall "));
                    if (i < 12 - object_diff) {
                        dig[i].essential -= 4;
                        dig[i].major_dig += FALL;
                    }
                }

                // Tem alguma dignidade calculada antes?
                int tem_dignidade = (dig[i].major_dig > 0) || dom || exalt || trip || dec || term;

                // Se houver dignidades menores, ele deixa de ser peregrino (independente de ser i < 7 ou não)
                if (tem_dignidade) {
                    pilgrim = 0;
                    dig[i].row.pilgrim = 0;
                }

                // ATRIBUIÇÃO FINAL DA COR (Hierarquia correta e sem sobreposição indesejada)
                if (pilgrim) {
                    row->dignity_color_pair = 11; // Peregrino recebe a cor de desfavorável
                    if (i < 7) {
                        snprintf(pilgrim_str, 10, "%s", _("pilgrim "));
                    }
                } 
                else if (tem_debilidade && tem_dignidade) {
                    row->dignity_color_pair = 7;  // Condição mista (Exílio/Queda com Tri/Term/Dec)
                } 
                else if (tem_debilidade) {
                    row->dignity_color_pair = 11; // Debilidade pura
                } 
                else if (tem_dignidade) {
                    row->dignity_color_pair = 8;  // Dignidade pura
                } 
                else {
                    row->dignity_color_pair = 0;  // Neutro absoluto
                }

                snprintf(row->dignity_str, 80, "%s%s%s%s%s%s%s%s", dom_str, exalt_str, exile_str, fall_str, trip_str, term_str, dec_str, pilgrim_str);
                
                if (i < 7) {
                    if (pilgrim) {
                        dig[i].accidental -= 5;
                    }
                }
            }


            // 55. Recepção mútua
            if (i < 12 - object_diff) {    
                snprintf(row->mutual_reception, 32, " ");

                for (int j = 0; j < 12 - object_diff; j++) {
                    
                    if (i == j) continue;
                    if (strcmp(plots[i].sign, plots[j].sign) == 0) continue;

                    int element_i = 0;
                    int element_j = 0;
                    get_sign_element_id((int)floor(plots[i].longitude / 30) + 1, &element_i);
                    get_sign_element_id((int)floor(plots[j].longitude / 30) + 1, &element_j);
            
                    char *ruler_dom_de_i = NULL; // Quem rege o signo onde 'i' está hospedado
                    char *ruler_exal_de_i = NULL; // Quem exalta no signo onde 'i' está hospedado
                    char *ruler_ter_de_i = NULL;
                    char *ruler_dec_de_i = NULL;
                    char *ruler_tri1_de_i = NULL;
                    char *ruler_tri2_de_i= NULL;
                    char *ruler_tri3_de_i = NULL;
                    
                    char *ruler_dom_de_j = NULL; // Quem rege o signo onde 'j' está hospedado
                    char *ruler_exal_de_j = NULL; // Quem exalta no signo onde 'j' está hospedado
                    char *ruler_ter_de_j = NULL;
                    char *ruler_dec_de_j = NULL;
                    char *ruler_tri1_de_j = NULL;
                    char *ruler_tri2_de_j = NULL;
                    char *ruler_tri3_de_j = NULL;
                    
                    // 1. Descobre os donos da casa onde o Planeta I está pisando
                    int n_dom, n_exalted, n_tri1, n_tri2, n_tri3, n_term, n_dec;
                    n_dom = 0; n_exalted = 0; n_tri1 = 0; n_tri2 = 0; n_tri3 = 0; n_term = 0; n_dec = 0;
                    get_rulers_by_lon(plots[i].longitude, consider_modern_planets_rulling, &n_dom, &n_exalted, &n_tri1, &n_tri2, &n_tri3, &n_term, &n_dec);
                    get_planet_symbol(n_tri1, &ruler_tri1_de_i);
                    get_planet_symbol(n_tri2, &ruler_tri2_de_i);
                    get_planet_symbol(n_tri3, &ruler_tri3_de_i);

                    get_sign_ruler_by_domicile(plots[i].sign, &ruler_dom_de_i);
                    get_sign_ruler_by_exaltation(plots[i].sign, &ruler_exal_de_i, consider_modern_planets_rulling);

                    get_planet_symbol(n_term, &ruler_ter_de_i);
                    get_planet_symbol(n_dec, &ruler_dec_de_i);


                    
                    // 2. Descobre os donos da casa onde o Planeta J está pisando
                    n_dom = 0; n_exalted = 0; n_tri1 = 0; n_tri2 = 0; n_tri3 = 0; n_term = 0; n_dec = 0;
                    get_rulers_by_lon(plots[j].longitude, consider_modern_planets_rulling, &n_dom, &n_exalted, &n_tri1, &n_tri2, &n_tri3, &n_term, &n_dec);
                    get_planet_symbol(n_tri1, &ruler_tri1_de_j);
                    get_planet_symbol(n_tri2, &ruler_tri2_de_j);
                    get_planet_symbol(n_tri3, &ruler_tri3_de_j);
                    
                    get_sign_ruler_by_domicile(plots[j].sign, &ruler_dom_de_j);
                    get_sign_ruler_by_exaltation(plots[j].sign, &ruler_exal_de_j, consider_modern_planets_rulling);

                    get_planet_symbol(n_term, &ruler_ter_de_j);
                    get_planet_symbol(n_dec, &ruler_dec_de_j);



                    
                    // 3. A VERDADEIRA RECEPÇÃO MÚTUA (CRUZADA):
                    // O Planeta J é dono do lugar onde o Planeta I está? 
                    int j_recebe_i = (ruler_dom_de_i && strcmp(plots[j].object, ruler_dom_de_i) == 0) || 
                                     (ruler_exal_de_i && strcmp(plots[j].object, ruler_exal_de_i) == 0) ||
                                     (ruler_ter_de_i && strcmp(plots[j].object, ruler_ter_de_i) == 0) ||
                                     (ruler_dec_de_i && strcmp(plots[j].object, ruler_dec_de_i) == 0) ||
                                     (ruler_tri1_de_i && strcmp(plots[j].object, ruler_tri1_de_i) == 0 && element_i != element_j) ||
                                     (ruler_tri2_de_i && strcmp(plots[j].object, ruler_tri2_de_i) == 0 && element_i != element_j) ||
                                     (ruler_tri3_de_i && strcmp(plots[j].object, ruler_tri3_de_i) == 0 && element_i != element_j);
                                    
                    // O Planeta I é dono do lugar onde o Planeta J está?
                    int i_recebe_j = (ruler_dom_de_j && strcmp(plots[i].object, ruler_dom_de_j) == 0) || 
                                     (ruler_exal_de_j && strcmp(plots[i].object, ruler_exal_de_j) == 0) ||
                                     (ruler_ter_de_j && strcmp(plots[i].object, ruler_ter_de_j) == 0) ||
                                     (ruler_dec_de_j && strcmp(plots[i].object, ruler_dec_de_j) == 0) ||
                                     (ruler_tri1_de_j && strcmp(plots[i].object, ruler_tri1_de_j) == 0 && element_i != element_j) ||
                                     (ruler_tri2_de_j && strcmp(plots[i].object, ruler_tri2_de_j) == 0 && element_i != element_j) ||
                                     (ruler_tri3_de_j && strcmp(plots[i].object, ruler_tri3_de_j) == 0 && element_i != element_j);
                                    
                    int ha_recepcao = j_recebe_i && i_recebe_j && strcmp(plots[i].sign, plots[j].sign) != 0;
            
                    if (ha_recepcao) {
                        int sign_i = (int)floor(plots[i].longitude / 30) + 1;
                        int sign_j = (int)floor(plots[j].longitude / 30) + 1;
                        int sign_diff = diff_sign(sign_i, sign_j);

                        int tem_aspecto = matrix.grid[i][j].has_aspect || matrix.grid[j][i].has_aspect || 
                                          (sign_diff != 1 && sign_diff != 5);
                        
                        char mut[30];
                        if (tem_aspecto) {
                            if (ruler_dom_de_i && strcmp(plots[j].object, ruler_dom_de_i) == 0) {
                                dig[i].accidental += 5;
                            }
                            else if (ruler_exal_de_i && strcmp(plots[j].object, ruler_exal_de_i) == 0) {
                                dig[i].accidental += 4;
                            }
                            else if (ruler_ter_de_i && strcmp(plots[j].object, ruler_ter_de_i) == 0) {
                                dig[i].accidental += 2;
                            }
                            else if (ruler_dec_de_i && strcmp(plots[j].object, ruler_dec_de_i) == 0) {
                                dig[i].accidental += 1;
                            }
                            else if (ruler_tri1_de_i && strcmp(plots[j].object, ruler_tri1_de_i) == 0 && element_i != element_j) {
                                dig[i].accidental += 3;
                            }
                            else if (ruler_tri2_de_i && strcmp(plots[j].object, ruler_tri2_de_i) == 0 && element_i != element_j) {
                                dig[i].accidental += 3;
                            }
                            else if (ruler_tri3_de_i && strcmp(plots[j].object, ruler_tri3_de_i) == 0 && element_i != element_j) {
                                dig[i].accidental += 3;
                            }
                            

                            snprintf(mut, 30, "%s|%s ", plots[i].object, plots[j].object);
                            strncat(row->mutual_reception, mut, 50 - strlen(row->mutual_reception) - 1);

                            dig[i].row.mut_reception = 1;
                            dig[i].row.mut_reception_asp = 1;
                        } 
                        // else {
                        //     dig[i].accidental += 1; 

                        //     snprintf(mut, 30, "(%s|%s) ", plots[i].object, plots[j].object);
                        //     strncat(row->mutual_reception, mut, 50 - strlen(row->mutual_reception) - 1);

                        //     dig[i].row.mut_reception = 1;
                        //     dig[i].row.mut_reception_asp = 0;
                        // }
                    } 
          
                    if (ruler_dom_de_i) free(ruler_dom_de_i);
                    if (ruler_exal_de_i) free(ruler_exal_de_i);
                    if (ruler_dom_de_j) free(ruler_dom_de_j);
                    if (ruler_exal_de_j) free(ruler_exal_de_j);
                    if (ruler_ter_de_i) free(ruler_ter_de_i);
                    if (ruler_dec_de_i) free(ruler_dec_de_i);
                    if (ruler_ter_de_j) free(ruler_ter_de_j);
                    if (ruler_dec_de_j) free(ruler_dec_de_j);
                    if (ruler_tri1_de_i) free(ruler_tri1_de_i);
                    if (ruler_tri2_de_i) free(ruler_tri2_de_i);
                    if (ruler_tri3_de_i) free(ruler_tri3_de_i);
                    if (ruler_tri1_de_j) free(ruler_tri1_de_j);
                    if (ruler_tri2_de_j) free(ruler_tri2_de_j);
                    if (ruler_tri3_de_j) free(ruler_tri3_de_j);
                }
            


                // 56. Lógica de Gênero
                int planet_gen = -1, sign_gen = -1, quadrant_gen = -1;


                get_planet_gender(plots[i].object, &planet_gen);
                get_sign_gender(plots[i].sign, &sign_gen);
                

                double sun_rising_time = plots[0].rising_time;

                // Mercúrio Condicional Oriental/Ocidental
                if (i == 2) {
                    double diff_hours = sun_rising_time - plots[i].rising_time;

                    if (diff_hours > 12.0)  diff_hours -= 24.0;
                    if (diff_hours < -12.0) diff_hours += 24.0;

                    if (diff_hours > 0.0) {
                        // Oriental
                        planet_gen = 1;
                    }
                    else {
                        // Ocidental ou cazimi
                        planet_gen = 2;
                    }
                }
                row->gender_match = (sign_gen == planet_gen);

            

                // 57. Gender concerning to the quadrant
                int house_s = get_house(plots[i].longitude, cusps);
                            
                get_quadrant_gender(house_s, &quadrant_gen);
                row->quadrant_match = (quadrant_gen == planet_gen);



                // 58. Lógica de Seita (Sect / Hayz parcial)
                int planet_sect = -1;
                
                get_planet_sect(plots[i].object, &planet_sect);


                // Mercúrio Condicional Oriental/Ocidental
                if (i == 2) {
                    double diff_hours = sun_rising_time - plots[i].rising_time;

                    if (diff_hours > 12.0)  diff_hours -= 24.0;
                    if (diff_hours < -12.0) diff_hours += 24.0;

                    if (diff_hours > 0.0) {
                        // Oriental
                        planet_sect = 1;
                    }
                    else {
                        // Ocidental ou cazimi
                        planet_sect = 2;
                    }
                }

                row->sect_match = false;
                if (MAPA_DIURNO_GEOMETRICO) {
                    if ((planet_sect == 1 && house_s > 6) || (planet_sect == 2 && house_s < 7 && i != 1) || i == 0) {
                        row->sect_match = true;
                    }
                } else {
                    if ((planet_sect == 1 && house_s < 7 && i != 0) || (planet_sect == 2 && house_s > 6) || i == 1) {
                        row->sect_match = true;
                    }
                }


                // 59. Hayz
                int haym = 0;
                int hayz = 0;
                int hayz_extra = 0;

                if (i < 7) {            
                    if (row->gender_match && row->sect_match) {
                        hayz = 1;
                        haym = 0;
                        if (row->quadrant_match) {
                            hayz_extra = 1;
                        }             
                    }
                    else if (!row->gender_match && !row->sect_match) {
                        hayz = -1;
                        haym = 0;
                    }
                    else if (row->sect_match) {
                        hayz = 0;
                        haym = 1;
                    }

                    if (hayz == 1) {
                        dig[i].accidental += 3;
                        dig[i].row.hayz = 1;
                        dig[i].row.haym = 0;

                        if (hayz_extra) {
                            dig[i].accidental += 2; 
                            dig[i].row.hayz_extra = 1;
                        }
                    } 
                    else if (hayz == -1) {
                        dig[i].accidental -= 2;
                        dig[i].row.hayz = -1;
                    } 
                    else if (hayz == 0) {
                        dig[i].row.hayz = 0;
                    }

                    if (haym) {
                        dig[i].accidental += 2;
                        dig[i].row.haym = 1;
                    }
                }
                
                //DEBUG
                // terminate_database();
                // endwin();
                // for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
                //     fprintf(stderr, "%d %d %d\n", dig[i].id, dig[i].essential, dig[i].accidental);
                // }        
                // exit(1);
                
            
                // 60. Orientality
                //if (i < 12 - object_diff) {
                char *planet_orientality = " ";
                char orientality_str[11];

                int found = get_planet_orientality(plots[i].object, &planet_orientality);

                double diff_hours = sun_rising_time - plots[i].rising_time;

                if (diff_hours > 12.0)  diff_hours -= 24.0;
                if (diff_hours < -12.0) diff_hours += 24.0;

                if (diff_hours > 0.0) {
                    snprintf(row->orientality_str, 30, "%s", _("Orient"));
                    snprintf(orientality_str, 11, "%s", "Oriental");

                } else if (diff_hours < 0.0) {
                    snprintf(row->orientality_str, 30, "%s", _("Occid"));
                    snprintf(orientality_str, 11, "%s", "Occidental");
                }
                
                if (strcmp(orientality_str, planet_orientality) == 0) {
                    row->orientality_color_pair = 8;

                    dig[i].accidental += 2;
                    dig[i].row.orientality = 1;
                }
                else if (strcmp(" ", planet_orientality) != 0) {
                    row->orientality_color_pair = 11;

                    dig[i].accidental -= 2;
                    dig[i].row.orientality = 0;
                }

                if (found) free(planet_orientality);

            }


            // 61. The Rulers
            char *ruler = NULL;
            char *ruler2 = NULL;
            get_sign_ruler_by_domicile(plots[i].sign, &ruler);
            get_sign_ruler_by_exaltation(plots[i].sign, &ruler2, consider_modern_planets_rulling);

            int rd, re, rex, rf, rt1, rt2, rt3;
            get_rulers(plots[i].sign, &rd, &re, &rex, &rf, &rt1, &rt2, &rt3);        
            
            snprintf(row->rulers_str, 30, "%s %s", ruler ? ruler : "", ruler2 ? ruler2 : "");
            snprintf(row->tri, 30, "%s %s %s", plots[rt1 - 1].object, plots[rt2 - 1].object, plots[rt3 - 1].object);

            if (ruler) free(ruler);
            if (ruler2) free(ruler2);

            char istr[20];
            snprintf(istr, 20, "%d", i);
            //show_alert_popup("dentro do for", istr);

        }
        

        
        // 62. Season and its temperament
        int season_id = 0;
        get_season_id((int)(plots[0].longitude / 30) + 1, &season_id);

        char season_fmt[30];

        if (season_id == 1) {
            snprintf(season_fmt, 30, "%s (%s)", _("Spring"), _("Sanguine"));
        }
        else if (season_id == 2) {
            snprintf(season_fmt, 30, "%s (%s)", _("Summer"), _("Choleric"));
        }
        else if (season_id == 3) {
            snprintf(season_fmt, 30, "%s (%s)", _("Autumn"), _("Melancholic"));
        }
        else if (season_id == 4) {
            snprintf(season_fmt, 30, "%s (%s)", _("Winter"), _("Phlegmatic"));
        }

                      
        // 63. Moon's temperament        
        char moon_temperament[20];

        switch(moon_phase_id) {
            case 1:
            case 2:
                snprintf(moon_temperament, 20, "%s", _("Sanguine"));
                break;
            case 3:
            case 4:
                snprintf(moon_temperament, 20, "%s", _("Choleric"));
                break;
            case 5:
            case 6:
                snprintf(moon_temperament, 20, "%s", _("Melancholic"));
                break;
            case 7:
            case 8:
                snprintf(moon_temperament, 20, "%s", _("Phlegmatic"));
                break;
        }



        // 64. Strength of the Planets
        int strength_planets[NUM_OBJECTS - object_diff];
        calcular_forca_planetas(dig, strength_planets, show_modern_planets);

        

        // 65. Cusps
        char pHouse[12][100];

        for (int i = 0; i < 12; i++) {
            pHouse[i][0] = '\0'; 
        }

        for (int i = 0; i < 12; i++) {
            for (int j = 0; j < NUM_OBJECTS - object_diff; j++) {
                if (get_house(plots[j].longitude, cusps) == i + 1) {
                    strncat(pHouse[i], plots[j].object, 100 - strlen(pHouse[i]) - 1);
                    strncat(pHouse[i], " ", 100 - strlen(pHouse[i]) - 1);
                }

            }
        }


        char **house_ruler_str = (char **)malloc(13 * sizeof(char *));
        int house_rulers[13] = {0};

        for (int i = 1; i <= 12; i++) {

            // Motivação Primária

            int sign = (int)(cusps[i] / 30);
            int n_ruler = obter_regente_tradicional(sign + 1);
            house_rulers[i] = n_ruler;

            
            // Houses
            
            house_ruler_str[i] = (char *)malloc(10 * sizeof(char));
    
            char sign_str[10];   
            snprintf(sign_str, sizeof(sign_str), "%s", get_sign(sign));
    
            char *house_ruler;
            get_sign_ruler_by_domicile(sign_str, &house_ruler);        
            
            char *house_ruler2;
            get_sign_ruler_by_exaltation(sign_str, &house_ruler2, consider_modern_planets_rulling);
            
            snprintf(house_ruler_str[i], 10, "%s %s", house_ruler, house_ruler2);
    
            free(house_ruler);
            free(house_ruler2);
        }
        char house_system_str[50];
        char *house_system_name;    
        get_house_system_name(house_system, &house_system_name);

        snprintf(house_system_str, 50, "%c - %s", house_system, house_system_name);
        free(house_system_name);

        
                

        

        // terminate_database();
        // endwin();
        // for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
        //     fprintf(stderr, "%d %d %d\n", dig[i].id, dig[i].essential, dig[i].accidental);
        // }        
        // exit(1);
        
        
        // 66. Hyleg, Alcochoden and Almuten
        PontosHylegiacos pontos_calculados = {
            plots[P_SOL].longitude,
            plots[P_LUNA].longitude,
            plots[P_ASC - object_diff].longitude,
            plots[P_FORTUNA - object_diff].longitude,
            plots[P_SAN - object_diff].longitude
        };
        
        int id_almuten_ref = 0;
        ResultadoAlcochoden alco = {"None", "", 0, "None", 0};
        int regente_dia = converter_codigo_planeta(get_hour_regent(week_day, (MAPA_DIURNO_CIVIL)?0:12));
        int regente_hora = converter_codigo_planeta(get_hour_regent(week_day, planetary_hour));
        
        // 1. Antes do laço do teclado começar, calcule os dados base de expectativa vital:
        int tipo_h = -1;
        int idx_objeto_h = -1;

              
        if (!mapa_retorno) {
            tipo_h = get_hyleg(pontos_calculados, plots, &matrix, &id_almuten_ref, regente_dia, regente_hora, tipo_san, dig);
                    
            if (tipo_h == H_SOL) idx_objeto_h = 0;
            else if (tipo_h == H_LUNA) idx_objeto_h = 1;
            else if (tipo_h == H_SAN) idx_objeto_h = P_SAN - object_diff;
            else if (tipo_h == H_ALMUTEN) idx_objeto_h = id_almuten_ref - 1;
            else if (tipo_h == H_ALMUTEN_HYL) idx_objeto_h = id_almuten_ref - 1;
            else {
                for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
                    if (tipo_h == H_ASC && plots[i].id == P_ASC - object_diff) { idx_objeto_h = i; break; }
                    if (tipo_h == H_FORTUNA && plots[i].id == P_FORTUNA - object_diff) { idx_objeto_h = i; break; }
                }
            }
        }
        else {
            tipo_h = tipo_h_natal;
            idx_objeto_h = idx_hyleg_natal;
        }


        double lon_hyleg = plots[idx_objeto_h].longitude;
        char *nome_hyleg = plots[idx_objeto_h].object_name;
        char *glifo_hyleg = plots[idx_objeto_h].object; 


      
        alco = calcular_alcochoden(tipo_h, idx_objeto_h + 1, &matrix, plots, dig, regente_dia, regente_hora, pontos_calculados);

        
        // 67. Anareta
        int signo_da_casa_8 = (int)(cusps[8] / 30) + 1;

        
        // para direções
        int id_senhor_da_casa8 = 0;
        get_ruler_dom_by_sign_id(signo_da_casa_8, &id_senhor_da_casa8);
        ResultadoAnareta anar = calcular_anareta(idx_objeto_h, &matrix, plots, dig, signo_da_casa_8);

        char *nome_senhor_da_casa8 = (mapa_retorno) ? nome_s8_natal : (char *)obter_nome_planeta_por_id(id_senhor_da_casa8);
        char nome_anareta[20];
        snprintf(nome_anareta, 20, (mapa_retorno) ? nome_anareta_natal : anar.name);





        // 68. Constrói o ChartObject
        for (int i = 0; i < total_objects; i++) {
            for (int j = 0; j < NUM_OBJECTS; j++) {
                if (obj[i].id == plotsA[j].id + 1 && obj[i].longitude == 0.0) {
                    obj[i].longitude = plotsA[j].longitude;
                    obj[i].latitude = plotsA[j].latitude;
                    obj[i].declination = plotsA[j].declination;
                    obj[i].ra = plotsA[j].ra;
                    obj[i].house = get_house(plotsA[j].longitude, cusps);
                    break;
                }
            }            
        }

        for (int i = 0; i < total_objects; i++) {
            for (int j = 0; j < NUM_OBJECTS; j++) {
                if (obj_dir[i].id == plotsA[j].id + 1 && obj_dir[i].longitude == 0.0) {
                    obj_dir[i].longitude = plotsA[j].longitude;
                    obj_dir[i].latitude = plotsA[j].latitude;
                    obj_dir[i].declination = plotsA[j].declination;
                    obj_dir[i].ra = plotsA[j].ra;
                    obj_dir[i].house = get_house(plotsA[j].longitude, cusps);
                    break;
                }
            }            
        }






        for (int i = 0; i < total_objects; i++) {
            if (obj[i].type == OBJ_DISPOSITOR) {
                continue;
            }
            if (obj[i].type == OBJ_ZODIAC_DEGREE) {
                obj[i].house = get_house(obj[i].longitude, cusps);
            }
            if (obj[i].type == OBJ_CUSP) {
                for (int j = 1; j <= 12; j++) {
                    obj[i + j - 1].longitude = cusps[j];
                    obj[i + j - 1].house = j;
                }
            }
            if (strcmp(obj[i].object, "SPI") == 0) {
                obj[i].longitude = spirit;
                obj[i].house = get_house(spirit, cusps);
            }
        }

        for (int i = 0; i < total_objects; i++) {
            if (obj_dir[i].type == OBJ_DISPOSITOR) {
                continue;
            }
            if (obj_dir[i].type == OBJ_ZODIAC_DEGREE) {
                obj_dir[i].house = get_house(obj[i].longitude, cusps);
            }
            if (obj_dir[i].type == OBJ_CUSP) {
                for (int j = 1; j <= 12; j++) {
                    obj_dir[i + j - 1].longitude = cusps[j];
                    obj_dir[i + j - 1].house = j;
                }
            }
            if (strcmp(obj_dir[i].object, "SPI") == 0) {
                obj_dir[i].longitude = spirit;
                obj_dir[i].house = get_house(spirit, cusps);
            }
        }
                
        for (int i = 0; i < total_objects; i++) {
            if (obj[i].type == OBJ_DISPOSITOR) {
                int ref = obj[i].object_ref;

                for (int j = 0; j < total_objects; j++) {
                    if (obj[j].id == ref) {
                        int sign = (int)(obj[j].longitude / 30.0) + 1;
                        int ruler = 0;

                        get_ruler_dom_by_sign_id(sign, &ruler);

                        for (int k = 0; k < 7; k++) {
                            if (obj[k].id == ruler) {
                                obj[i].longitude = obj[k].longitude;
                                obj[i].house = get_house(obj[k].longitude, cusps);
                                break;
                            }
                        }
                        break;
                    }
                }
            
            }           
            
        }


        for (int i = 0; i < total_objects; i++) {
            if (obj_dir[i].type == OBJ_DISPOSITOR) {
                int ref = obj_dir[i].object_ref;

                for (int j = 0; j < total_objects; j++) {
                    if (obj_dir[j].id == ref) {
                        int sign = (int)(obj_dir[j].longitude / 30.0) + 1;
                        int ruler = 0;

                        get_ruler_dom_by_sign_id(sign, &ruler);

                        for (int k = 0; k < 7; k++) {
                            if (obj_dir[k].id == ruler) {
                                obj_dir[i].longitude = obj_dir[k].longitude;
                                obj_dir[i].house = get_house(obj_dir[k].longitude, cusps);
                                break;
                            }
                        }
                        break;
                    }
                }
            
            }           
            
        }
        // DEBUG
        // bool zica = false;
        // for (int i = 0; i < total_objects; i++) {
        //     if (obj[i].longitude == 0.0) {
        //         zica = true;
        //         fprintf(stderr, "%d %f\n", obj[i].id, obj[i].longitude);
        //     }
        // }
        // if (zica) {
        //     terminate_database();
        //     endwin();

        //     for (int i = 0; i < total_objects; i++) {
        //         fprintf(stderr, "%d %f\n", obj[i].id, obj[i].longitude);
        //     }
        //     exit(1);
        // }
        
        // DEBUG
        // terminate_database();
        // endwin();
        // for (int i = 0; i < total_objects; i++) {
        //     fprintf(stderr, "%d %f\n", obj[i].id, obj[i].longitude);
        // }        
        // exit(1);

        // ArabicPartCalculada parts[MAX_PARTS];
        // memset(parts, 0, sizeof(parts));

        // int qtd_partes = load_and_calculate_arabic_parts(obj, total_objects, cusps, lista);



        // 69. Mind
        DadosPlanetaMente mercurio = {3, dig[P_MERCURY].essential, dig[P_MERCURY].accidental, dig[P_MERCURY].row.combust};
        DadosPlanetaMente lua = {1, dig[P_LUNA].essential, dig[P_LUNA].accidental, dig[P_LUNA].row.combust};


        // 70. Almuten da revolução
        int almuten_rev[12] = {0};
        int almuten_score_rev[12] = {0};
        int qtd_almuten_rev = 0;
        
        double almuten_lon[12] = {0};
        int dig_almuten_natal[12] = {0};
        double almuten_lat[12] = {0};
        
        if (mapa_retorno) {
            qtd_almuten_rev = calcular_almuten_figuris(pontos_calculados, plots, &matrix, regente_dia, regente_hora, almuten_rev, almuten_score_rev);
            if (qtd_almuten_rev > 0) {
                for (int i = 0; i < qtd_almuten_rev; i++) {
                    almuten_lon[i] = plots[almuten_rev[i] - 1].longitude;
                    almuten_lat[i] = plots[almuten_rev[i] - 1].latitude;
                    dig_almuten_natal[i] = dig_natal[almuten_rev[i] - 1].essential + dig_natal[almuten_rev[i] - 1].accidental;
                }                
            }
        }
        

        // 71. Array de Significadores
        Promissor sig[50] = {0};

        Promissor fortuna_m = {0};
        snprintf(fortuna_m.object, 10, "%s", "🜨");
        snprintf(fortuna_m.object_name, 30, "%s", _("Mundane Part of Fortune"));

        fortuna_m.type = PROM_PART;

        int idx_fortuna = 0;
        int sig_id = 0;
        for (int i = 0; i < NUM_OBJECTS - object_diff; i++) {
            strcpy(sig[i].object, plots[i].object);
            strcpy(sig[i].object_name, plots[i].object_name);
            sig[i].id = plots[i].id;
            sig[i].longitude = plots[i].longitude;
            sig[i].latitude = plots[i].latitude;
            sig[i].declination = plots[i].declination;
            sig[i].ra = plots[i].ra;
            sig[i].house = get_house(plots[i].longitude, cusps);
            sig[i].house_pos = plots[i].house_pos;
            
            if (i < 12 - object_diff) {
                sig[i].type = PROM_PLANET;
            } else if (strcmp(sig[i].object_name, "SAN") == 0) {
                sig[i].type = PROM_POINT;
            } else if (strcmp(sig[i].object_name, _("Part of Fortune")) == 0) {
                idx_fortuna = i;                
                sig[i].type = PROM_PART;
            } else {
                sig[i].type = PROM_ANGLE;
            }
            sig_id++;
        }
        
        Promissor pp = sig[P_ASC - object_diff];
        Promissor significador = (MAPA_DIURNO_GEOMETRICO ? sig[1] : sig[0]);
        Promissor trig = (MAPA_DIURNO_GEOMETRICO ? sig[0] : sig[1]);

        ArabicPartCalculadaDirections for_m = {0};
        
        for_m.pp_o         = pp;
        for_m.sig_o        = significador;
        for_m.trig_o       = trig;
        snprintf(for_m.name, sizeof(for_m.name), "%s", _("Part of Fortune"));
        for_m.longitude    = fortuna_m.longitude;
        for_m.latitude     = fortuna_m.latitude;;
        for_m.declination  = fortuna_m.declination;
        for_m.ra           = fortuna_m.ra;
        for_m.house_pos    = fortuna_m.house_pos;

        // Mundane Part of Fortune

        //calc_mundane_lot(&sig[0], &sig[1], &sig[0], &sig[P_ASC - object_diff], true, armc, julian_day, lat, cusps, &fortuna_m);
        
        if (METODO_CALCULO_ATIVO == METODO_PLACIDUS_SEMI_ARCO) {
            calc_mundane_part_placidus(&significador, &trig, &pp, armc, julian_day, lat, cusps, &for_m);
        }
        else {
            calc_mundane_part_regiomontanus(&significador, &trig, &pp, armc, julian_day, lat, cusps, &for_m);
        }
        
        fortuna_m.longitude = for_m.longitude;
        fortuna_m.latitude = for_m.latitude;
        fortuna_m.declination = for_m.declination;
        fortuna_m.ra = for_m.ra;
        fortuna_m.house = (int)for_m.house_pos;
        fortuna_m.house_pos = for_m.house_pos;


        sig[idx_fortuna].longitude = fortuna_m.longitude;
        sig[idx_fortuna].latitude = fortuna_m.latitude;
        sig[idx_fortuna].declination = fortuna_m.declination;
        sig[idx_fortuna].ra = fortuna_m.ra;
        sig[idx_fortuna].house = fortuna_m.house;
        sig[idx_fortuna].house_pos = fortuna_m.house_pos;



        for (int i = 0; i < total_objects; i++) {
            if (strcmp(obj_dir[i].object_name, _("Part of Fortune")) == 0) {
                obj_dir[i].longitude = fortuna_m.longitude;
                obj_dir[i].latitude = fortuna_m.latitude;
                obj_dir[i].declination = fortuna_m.declination;
                obj_dir[i].ra = fortuna_m.ra;
                obj_dir[i].house = fortuna_m.house;
                obj_dir[i].house_pos = fortuna_m.house_pos;
                break;
            }
        }



        char *hc;
        for (int i = 1; i <= 12; i++) {
            hc = intToRoman(i);
            snprintf(sig[sig_id].object, 10, "%s", hc);
            snprintf(sig[sig_id].object_name, 30, _("Cusp %d"), i);

            sig[sig_id].id = sig_id; //plots[P_IC - object_diff].id + i + 1;
            sig[sig_id].longitude = cusps[i];
            sig[sig_id].latitude = 0.0;
            sig[sig_id].house_pos = (double)i;

            double xx[3];
            double xequat[3];
            xx[0] = cusps[i];   
            xx[1] = 0.0; // Latitude 0.0
            xx[2] = 1.0;

            swe_cotrans(xx, xequat, -get_obliquidade(julian_day));

            sig[sig_id].declination = xequat[1];
            sig[sig_id].ra = xequat[0];
            sig[sig_id].house = i;
            sig[sig_id].type = PROM_CUSP;
           
            sig_id++;
        }
        free(hc);


        // DEBUG
        // terminate_database();
        // swe_close();

        // endwin();
        // for (int i = 0; i < sig_id; i++) {
        //      fprintf(stderr, "%d %f %s %s %d\n", sig[i].id, sig[i].longitude, sig[i].object, sig[i].object_name, sig[i].type);
        // }        
        // exit(1);


        // 72. Array de Promissores
        //     criar Promissor objects array com as coordenadas dos 7 planetas, antiscia, contrantiscia e termos
        Promissor prom[200] = {0};
        prom_id = 0;

        for (int i = 0; i < NUM_OBJECTS - object_diff - 4 - (show_modern_planets ? 1 : 0); i++) {
            snprintf(prom[i].object, 10, "%s", plots[i].object);
            snprintf(prom[i].object_name, 30, "%s", plots[i].object_name);
            prom[i].id = plots[i].id;
            prom[i].longitude = plots[i].longitude;
            prom[i].latitude = plots[i].latitude;
            prom[i].declination = plots[i].declination;
            prom[i].ra = plots[i].ra;
            prom[i].house_pos = plots[i].house_pos;
            prom[i].house = get_house(plots[i].longitude, cusps);
            if (i < 12 - object_diff) {
                prom[i].type = PROM_PLANET;
            } else if (strcmp(prom[i].object_name, "SAN") == 0) {
                prom[i].type = PROM_POINT;
            } else if (strcmp(prom[i].object_name, _("Part of Fortune")) == 0) {
                prom[i].longitude = fortuna_m.longitude;
                prom[i].latitude = fortuna_m.latitude;
                prom[i].declination = fortuna_m.declination;
                prom[i].ra = fortuna_m.ra;
                prom[i].house_pos = fortuna_m.house_pos;
                prom[i].house = fortuna_m.house;
                prom[i].type = PROM_PART;
            }

            if (i == 4 || i == 6 || i == 11 - object_diff) {
                prom[i].nature = MALEFIC;
            } else if (i == 3 || i == 5 || i == 10 - object_diff) {
                prom[i].nature = BENEFIC;
            } else {
                prom[i].nature = MIXED;
            }
            prom_id++;
        }
        
        
        double longitudes_termos[60] = {0};
        double ra_termos[60] = {0};
        double decl_termos[60] = {0};

        double longitudes_fim[60] = {0};
        
        char termos_regentes[60][10];
        
        int index = 0;

        for (int i = 0; i < 12; i++) {
            for (int j = 0; j < 5; j++, index++) {
                if (terms_system == 1) {
                    longitudes_termos[index] = get_longitude_term(i, j, tabela_termos_egipcios);
                    longitudes_fim[index] = get_longitude_fim_term(i, j, tabela_termos_egipcios);
                    snprintf(termos_regentes[index], 10, "%s%s", get_sign(i), planet_regent_symbols[tabela_termos_egipcios[i][j].regente]);
                    snprintf(prom[prom_id + index].object_name, 30, "%s", planet_regent_names[tabela_termos_egipcios[i][j].regente]);
                } 
                else {
                    longitudes_termos[index] = get_longitude_term(i, j, tabela_termos_ptolomeu);
                    longitudes_fim[index] = get_longitude_fim_term(i, j, tabela_termos_ptolomeu);
                    snprintf(termos_regentes[index], 10, "%s%s", get_sign(i), planet_regent_symbols[tabela_termos_ptolomeu[i][j].regente]);
                    snprintf(prom[prom_id + index].object_name, 30, "%s", planet_regent_names[tabela_termos_ptolomeu[i][j].regente]);          
                }

            }
        }

        for (int i = 0; i < 60; i++, prom_id++) {
            obter_coordenadas_termo(longitudes_termos[i], julian_day, &ra_termos[i], &decl_termos[i]);
            snprintf(prom[prom_id].object, 10, "%s", termos_regentes[i]);            

            prom[prom_id].id = prom_id;  
            prom[prom_id].longitude = longitudes_termos[i];
            prom[prom_id].latitude = 0.0;
            prom[prom_id].declination = decl_termos[i];
            prom[prom_id].ra = ra_termos[i];
            prom[prom_id].house = get_house(longitudes_termos[i], cusps);

            x_sn[0] = prom[prom_id].longitude;
            x_sn[1] = prom[prom_id].latitude;

            prom[prom_id].house_pos = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);

            prom[prom_id].longitude_fim = longitudes_fim[i];
            
            prom[prom_id].type = PROM_TERM;
        }

        int num_ants = 34 - (object_diff * 2);
        AntObject ants[num_ants];
        
        double longitudes_ant[num_ants / 2];

        int index_ant = 0;
        for (int i = 0; i < 18 - object_diff; i++) {
            // Filtragem correta dos planetas tradicionais / modernos / nodos
            if (strcmp(plots[i].object_name, _("SAN")) == 0) {
                continue;
            }
                
            snprintf(prom[prom_id].object, 10, "A-%s", plots[i].object);
            snprintf(prom[prom_id].object_name, 30, "%s", plots[i].object_name);
            prom[prom_id].id = prom_id;

            longitudes_ant[index_ant] = calcular_antiscia(plots[i].longitude);

            prom[prom_id].longitude = longitudes_ant[index_ant];            
            prom[prom_id].latitude = 0.0; // Rigorosamente 0.0 na eclíptica
            
            double xx_in[3], xx_out[3];
            xx_in[0] = prom[prom_id].longitude;
            xx_in[1] = prom[prom_id].latitude;
            xx_in[2] = 1.0;
            swe_cotrans(xx_in, xx_out, -true_obliquity);
            prom[prom_id].declination = xx_out[1];
            prom[prom_id].ra = xx_out[0];
            
            prom[prom_id].house = get_house(prom[prom_id].longitude, cusps);
            prom[prom_id].type = PROM_ANTISCIUM;

            x_sn[0] = prom[prom_id].longitude;
            x_sn[1] = prom[prom_id].latitude;
            prom[prom_id].house_pos = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);


            // Preenchimento do speculum local 'ants'
            ants[index_ant].id = index_ant;
            ants[index_ant].type = ANTISSIUM;
            ants[index_ant].longitude = prom[prom_id].longitude;
            ants[index_ant].latitude = prom[prom_id].latitude;
            ants[index_ant].declination = prom[prom_id].declination;
            ants[index_ant].house = prom[prom_id].house;
            snprintf(ants[index_ant].object, 10, "A-%s", plots[i].object);
            snprintf(ants[index_ant].object_name, 30, "Antiscium %s", plots[i].object_name);

            // calcula o antíscio da Parte da Fortuna Mundana para promissores
            if (strcmp(plots[i].object_name, _("Part of Fortune")) == 0) {
                prom[prom_id].longitude = calcular_antiscia(fortuna_m.longitude);
                xx_in[0] = prom[prom_id].longitude;
                xx_in[1] = prom[prom_id].latitude;
                xx_in[2] = 1.0;
                swe_cotrans(xx_in, xx_out, -true_obliquity);
                prom[prom_id].declination = xx_out[1];
                prom[prom_id].ra = xx_out[0];
                
                prom[prom_id].house = get_house(prom[prom_id].longitude, cusps);
                prom[prom_id].type = PROM_ANTISCIUM;

                x_sn[0] = prom[prom_id].longitude;
                x_sn[1] = prom[prom_id].latitude;
                prom[prom_id].house_pos = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);
            }

            if (i == 3 || i == 5 || i == 10 - object_diff) {
                prom[prom_id].nature = BENEFIC;
            } else if (i == 4 || i == 6 || i == 11 - object_diff) {
                prom[prom_id].nature = MALEFIC;
            } else {
                prom[prom_id].nature = MIXED;
            }

            if (strcmp(plots[i].object_name, _("Ascendant")) == 0 || strcmp(plots[i].object_name, _("Descendant")) == 0 ||
                strcmp(plots[i].object_name, _("Midheaven")) == 0 || strcmp(plots[i].object_name, _("Nadir")) == 0
            ) {

            } else {
                prom_id++;
            }                          
            
            index_ant++;
        
        }

        double longitudes_cant[num_ants / 2];

        int index_cant = 0;
        int metade_ants = num_ants / 2;
        
        for (int i = 0; i < 18 - object_diff; i++) {
            if (strcmp(plots[i].object_name, _("SAN")) == 0) {
                continue;
            }

            snprintf(prom[prom_id].object, 10, "CA-%s", plots[i].object);
            snprintf(prom[prom_id].object_name, 30, "%s", plots[i].object_name);
            prom[prom_id].id = prom_id;

            longitudes_cant[index_cant] = calcular_contra_antiscia(plots[i].longitude);
            
            prom[prom_id].longitude = longitudes_cant[index_cant];
            prom[prom_id].latitude = 0.0;
            
            double xx_in[3], xx_out[3];
            xx_in[0] = prom[prom_id].longitude;
            xx_in[1] = prom[prom_id].latitude;
            xx_in[2] = 1.0;
            swe_cotrans(xx_in, xx_out, -true_obliquity);
            prom[prom_id].declination = xx_out[1];
            prom[prom_id].ra = xx_out[0];
            
            prom[prom_id].house = get_house(prom[prom_id].longitude, cusps);
            prom[prom_id].type = PROM_CONTRANTISCIUM;

            x_sn[0] = prom[prom_id].longitude;
            x_sn[1] = prom[prom_id].latitude;
            prom[prom_id].house_pos = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);

            // Preenchimento do speculum de contra-antíssias deslocado na metade superior do array
            int target_idx = index_cant + metade_ants;
            ants[target_idx].id = target_idx;
            ants[target_idx].type = CONTRANTISSIUM;
            ants[target_idx].longitude = prom[prom_id].longitude;
            ants[target_idx].latitude = prom[prom_id].latitude;
            ants[target_idx].declination = prom[prom_id].declination;
            ants[target_idx].house = prom[prom_id].house;
            snprintf(ants[target_idx].object, 10, "CA-%s", plots[i].object);
            snprintf(ants[target_idx].object_name, 30, "Contrantiscium %s", plots[i].object_name);

            // calcula o contrantíscio da Parte da Fortuna Mundana para promissores
            if (strcmp(plots[i].object_name, _("Part of Fortune")) == 0) {
                prom[prom_id].longitude = calcular_contra_antiscia(fortuna_m.longitude);
                xx_in[0] = prom[prom_id].longitude;
                xx_in[1] = prom[prom_id].latitude;
                xx_in[2] = 1.0;
                swe_cotrans(xx_in, xx_out, -true_obliquity);
                prom[prom_id].declination = xx_out[1];
                prom[prom_id].ra = xx_out[0];
                
                prom[prom_id].house = get_house(prom[prom_id].longitude, cusps);
                prom[prom_id].type = PROM_CONTRANTISCIUM;

                x_sn[0] = prom[prom_id].longitude;
                x_sn[1] = prom[prom_id].latitude;
                prom[prom_id].house_pos = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);
            }

            if (strcmp(plots[i].object_name, _("Ascendant")) == 0 || strcmp(plots[i].object_name, _("Descendant")) == 0 ||
                strcmp(plots[i].object_name, _("Midheaven")) == 0 || strcmp(plots[i].object_name, _("Nadir")) == 0
            ) {
                // does nothing, just ignore 
            } else {
                prom_id++;
            }  
            
            if (i == 3 || i == 5 || i == 10 - object_diff) {
                prom[prom_id].nature = BENEFIC;
            } else if (i == 4 || i == 6 || i == 11 - object_diff) {
                prom[prom_id].nature = MALEFIC;
            } else {
                prom[prom_id].nature = MIXED;
            }
            
            index_cant++;
                    
        }

        for (int i = 0; i < total_stars; i++) {
            snprintf(prom[prom_id].object, 10, "%s", stars[i].meta->object);
            snprintf(prom[prom_id].object_name, 30, "%s", stars[i].meta->swe_name);
            prom[prom_id].id = prom_id;
            prom[prom_id].longitude = stars[i].longitude;
            prom[prom_id].latitude = stars[i].latitude;
            prom[prom_id].declination = stars[i].declination;
            prom[prom_id].ra = stars[i].ra;
            prom[prom_id].house = get_house(stars[i].longitude, cusps);
            prom[prom_id].type = PROM_STAR;

            x_sn[0] = prom[prom_id].longitude;
            x_sn[1] = prom[prom_id].latitude;
            prom[prom_id].house_pos = swe_house_pos(armc, lat, true_obliquity, house_system_pd, x_sn, serr);
            
            if (stars[i].meta->polarity == POL_MALEFIC) {
                prom[prom_id].nature = MALEFIC;
            } else if (stars[i].meta->polarity == POL_BENEFIC) {
                prom[prom_id].nature = BENEFIC;
            } else {
                prom[prom_id].nature = MIXED;
            }

            prom_id++;
        }


        // DEBUG
        // terminate_database();
        // swe_close();

        // endwin();
        // for (int i = 69; i < prom_id; i++) {
        //     fprintf(stderr, "%d %f %s %s\n", prom[i].id, prom[i].longitude, prom[i].object, prom[i].object_name);
        // }        
        // exit(1);

        
        // Aries offset to draw the chart (deprecated code)
        n = mod_a(13 - ((int)ascendant / 30), 12);

        
        if (strcmp(sunrise_time, "--:--:--") != 0) {
            Hora hr = get_fmt_hour(hours[0]);
            snprintf(sunrise_time, sizeof(sunrise_time), "%02d:%02d:%02d", hr.hora, hr.min, hr.sec);
        }
        if (strcmp(sunset_time, "--:--:--") != 0) {
            Hora hs = get_fmt_hour(hours[12]);
            snprintf(sunset_time, sizeof(sunset_time), "%02d:%02d:%02d", hs.hora, hs.min, hs.sec);
        }
        if (strcmp(next_sunrise_time, "--:--:--") != 0) {
            Hora hn = get_fmt_hour(hours[24]);
            snprintf(next_sunrise_time, sizeof(next_sunrise_time), "%02d:%02d:%02d", hn.hora, hn.min, hn.sec);
        }

        // Draw the chart
        draw_chart(center_y, center_x, max_y, max_x, aspect_ratio, zoom_factor, pan_x, pan_y, n - 1, local_time, tipo_time, lat, lon, elev, tz_offset, plots, cusps,
                   sanYear, sanMon, sanDay, sanHour, sunrise_time, sunset_time, next_sunrise_time, city, translate_country(country), 
                   daytime_hour, nighttime_hour, week_day + 1, planetary_hour + 1, phase, 
                   dark_mode, animated, anim_interval, mapa_retorno, tipo_chart, chart_name, house_system, gender_id, 
                   house_div, last_hr, last_min, last_sec, show_dec, 
                   (terms_system == 1) ? tabela_termos_egipcios : tabela_termos_ptolomeu, show_terms, gregflag, eclipse_mapa_string);

        
        bool saiu_retorno = false;


        ContextoMenu ctx;

        ctx.julian_day = julian_day;
        ctx.local_time = local_time;
        ctx.lat = lat;
        ctx.lon = lon;
        ctx.elev = elev;
        ctx.plots = plots;
        ctx.season_fmt = season_fmt;
        ctx.sanYear = sanYear;
        ctx.sanMon = sanMon;
        ctx.sanDay = sanDay;
        ctx.sanHour = sanHour;
        ctx.sunrise_time = sunrise_time;
        ctx.sunset_time = sunset_time;
        ctx.next_sunrise_time = next_sunrise_time;
        ctx.city = city;
        ctx.country = country;
        ctx.phase = phase;
        ctx.moon_temperament = moon_temperament;
        ctx.dark_mode = dark_mode;
        ctx.last_hr = last_hr;
        ctx.last_min = last_min;
        ctx.last_sec = last_sec;
        ctx.chart_name = chart_name;
        ctx.gender_id = gender_id;
        
        ctx.planet_matrix = planet_matrix;
        ctx.dig = dig;
        
        ctx.matrix = matrix;
        ctx.matrix_decl = matrix_decl;
        
        ctx.week_day = week_day;
        ctx.hours = hours;
        ctx.planetary_hour = planetary_hour;
        ctx.daytime_hour = daytime_hour;
        ctx.nighttime_hour = nighttime_hour;

        ctx.cusps = cusps;
        ctx.pHouse = (char **)pHouse;
        ctx.house_ruler_str = (char **)house_ruler_str;
        ctx.house_system_str = house_system_str;

        ctx.pontos_calculados = pontos_calculados;

        ctx.phase_id = phase_id;
        ctx.season_id = season_id;
        
        ctx.anos_alcochoden = alco.anos_concedidos;

        ctx.signo_da_casa_8 = signo_da_casa_8;
        ctx.regente_dia = regente_dia;
        ctx.regente_hora = regente_hora;

        ctx.obj = obj;
        ctx.total_objects = total_objects;

        ctx.animated = animated;
        ctx.anim_interval = anim_interval;

        ctx.mercurio = mercurio;
        ctx.lua = lua;
        ctx.mercury_retro = retro[P_MERCURY];

        ctx.zoom_factor = zoom_factor;
        ctx.pan_x = pan_x;
        ctx.pan_y = pan_y;
        ctx.n = n;
        ctx.tz_offset = tz_offset;
        ctx.house_div = house_div;
        ctx.house_system = house_system;

        ctx.mapa_retorno = mapa_retorno;
        ctx.qtd_almuten_rev = qtd_almuten_rev;
        ctx.almuten_rev = almuten_rev;

        ctx.almuten_lon = almuten_lon;
        ctx.almuten_lat = almuten_lat;
        ctx.armc = armc;
        ctx.dig_almuten_natal = dig_almuten_natal;
        ctx.ascendant = ascendant;
        ctx.lat_natal = lat_natal;
        ctx.senhor_da_profeccao = senhor_da_profeccao;
        ctx.id_senhor_firdaria = id_senhor_firdaria;
        ctx.id_senhor_subfirdaria = id_senhor_subfirdaria;
        ctx.armc_natal = armc_natal;

        ctx.nome_anareta = nome_anareta;
        ctx.nome_senhor_da_casa8 = nome_senhor_da_casa8;
        ctx.tipo_h = tipo_h;
        ctx.idx_objeto_h = idx_objeto_h;
        ctx.planet_longitudes = planet_longitudes;
        ctx.jd_natal = jd_natal;
        ctx.planet_latitudes = planet_latitudes;

        ctx.strength_planets = strength_planets;

        ctx.strength_natal = strength_natal;

        ctx.longitudes_natal = longitudes_natal;
        ctx.tipo_h_natal = tipo_h_natal;
        ctx.idx_hyleg_natal = idx_hyleg_natal;

        ctx.asc_natal = asc_natal;

        ctx.cusps_natal = cusps_natal;

        ctx.tipo_san = tipo_san;

        ctx.prom = prom;
        ctx.sig = sig;

        ctx.ants = ants;
        ctx.num_ants = num_ants;

        ctx.house_rulers = house_rulers;

        ctx.obj_natal = obj_natal;
        ctx.total_obj_natal = total_obj_natal;

        ctx.idade = idade;

        ctx.vertex = vertex;
        ctx.east_point = east_point;

        ctx.fortuna_m = fortuna_m;
        ctx.obj_dir = obj_dir;
        ctx.object_diff = object_diff;

        ctx.stars = stars;
        ctx.matrix_stars = matrix_stars;
        ctx.matrix_stars_decl = matrix_stars_decl;
        ctx.total_stars = total_stars;
        ctx.planet_ids = planet_ids;
        ctx.paran_orbis = paran_orbis;
        ctx.lon_natal = lon_natal;
        ctx.elev_natal = elev_natal;
        ctx.natal_star_active = natal_star_active;
        ctx.natal_stars = natal_stars;

        ctx.mc = mc;
        ctx.descendant = descendant;
        ctx.ic = ic;

        ctx.lon_hyleg = lon_hyleg;
        ctx.nome_hyleg = nome_hyleg;
        ctx.glifo_hyleg = glifo_hyleg;

        ctx.gregflag = gregflag;
        ctx.tipo_time = tipo_time;
        ctx.tz_iana = TZ_IANA;

        ctx.last_ecl_time = last_ecl_time;
        ctx.cat_eclipse_ant = cat_eclipse_ant;
        ctx.eclipse_mapa_string = eclipse_mapa_string;
        ctx.eclipse_san_string = eclipse_san_string;
        ctx.geopos = geopos;
        ctx.jdSAN = jdSAN;
        ctx.corte = corte;

        ctx.tipo_chart = tipo_chart;



        long long tempo_gasto_total = obter_tempo_ns() - inicio_ciclo;
        long long tempo_restante_ns = INTERVALO_ALVO_NS - tempo_gasto_total;

        if (tempo_restante_ns < 0) {
            tempo_restante_ns = 0;
        }

        int timeout_ms = (int)(tempo_restante_ns / 1000000LL);


        // Handle input with timeout
        ch = getch();
        
        switch (ch) {
            case '*':
                aspect_ratio += 0.1;
                if (aspect_ratio > 4.0) aspect_ratio = 4.0;
                break;
            case '/':
                aspect_ratio -= 0.1;
                if (aspect_ratio < 0.5) aspect_ratio = 0.5;
                break;
            case '+':
            case '=':
                zoom_factor += 0.1;
                if (zoom_factor > 4.0) zoom_factor = 4.0; // Cap at 4x zoom
                break;
            case '-':
            case '_':
                zoom_factor -= 0.1;
                if (zoom_factor < 0.3) zoom_factor = 0.3; // Cap at 0.3x zoom
                break;
            case 'q':
            case 'Q':
                running = false;
                break;
            case 'r':
            case 'R':
                // Reset panning and zoom
                pan_x = 0.0;
                pan_y = 0.0;
                zoom_factor = 1.0;
                start_mouse_x = 0;
                start_mouse_y = 0;
                start_pan_x = 0;
                start_pan_y = 0;
                aspect_ratio = get_exact_aspect_ratio_ncurses(stdscr, timeout_ms);
                break;
            case KEY_UP:
                pan_y -= 1.0; // Move up
                if (pan_y < -max_y) pan_y = -max_y;
                break;
            case KEY_DOWN:
                pan_y += 1.0; // Move down
                if (pan_y > max_y) pan_y = max_y;
                break;
            case KEY_LEFT:
                pan_x -= 1.0; // Move left
                if (pan_x < -max_x) pan_x = -max_x;
                break;
            case KEY_RIGHT:
                pan_x += 1.0; // Move right
                if (pan_x > max_x) pan_x = max_x;
                break;
            case '[':
                anim_interval -= 60;
                break;
            case ']':
                anim_interval += 60;
                break;
            case '{':
                anim_interval -= 1;
                break;
            case '}':
                anim_interval += 1;
                break;
 
            case 'a':
            case 'A':
            case ' ':
                animated = !animated;
                break;
            case 'b':
            case 'B':
                    show_terms = !show_terms;
                    if (show_terms) {
                        show_dec = false;
                    }
                    break;
            case 'c':
            case 'C':
                if (mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    processar_confronto_natal_revolucao(
                        qtd_almuten_rev,
                        almuten_rev,
                        almuten_lon,
                        almuten_lat,
                        dig_almuten_natal,
                        lat_natal,
                        armc_natal,
                        senhor_da_profeccao,
                        id_senhor_firdaria,
                        id_senhor_subfirdaria,
                        ascendant,
                        strength_natal,
                        jd_natal,
                        julian_day,
                        armc,
                        lat,
                        asc_natal,
                        cusps,
                        cusps_natal
                    );
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case 'd':
            case 'D':
                show_dec = !show_dec;
                if (show_dec) {
                    show_terms = false;
                }
                break;
            case 'e':
            case 'E':
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                }
                
                LinhaTabelaEclipse lista_eclipse[50];
                memset(lista_eclipse, 0, sizeof(lista_eclipse));

                int total_itens_ecl = gerar_lista_eclipses_tabela(julian_day, jdSAN, geopos, cusps, 7, 7, lista_eclipse, 15, corte, TZ_IANA, lon);
                display_tabela_eclipses(lista_eclipse, total_itens_ecl, &matrix, plots);

                ativar_arrasto_mouse();
                flushinp();
                break;
            case 'h':
            case 'H':
                    house_div = !house_div;
                    break;
            case 'l':
            case 'L':
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_mansion(plots[1].longitude, julian_day, TZ_IANA, lon, true);

                ativar_arrasto_mouse();
                flushinp();
                break;
            case 'm':
            case 'M':            
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                }                 
                open_menu_tables(&ctx);
                ativar_arrasto_mouse();
                flushinp();

                break;
            case 'p':
            case 'P':
                if (mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                                         
                    display_arabic_parts_solar_natal_confrontation(obj, cusps, total_objects, cusps_natal, obj_natal);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;                
            case 't':
            case 'T':
                if (mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                                        
                    process_revolution_transits(jd_natal, planet_longitudes, planet_latitudes, armc_natal, lat_natal, house_system, tipo_h_natal, idx_hyleg_natal, longitudes_natal, cusps_natal, obj_natal, total_obj_natal);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case 'o':
            case 'O':
                if (mapa_retorno) {
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    }

                    if (!estrelas_fixas_disponiveis()) {
                        show_alert_popup(
                            _("Check if 'sefstars.txt' is inside your ephe folder."),
                            _("Fixed Stars catalog not loaded!")
                        );
                        
                    } else {
                        SRFixedStarHit out_hits[200];
                        memset(out_hits, 0, sizeof(out_hits));
                                            
                        int hit_count = compute_sr_fixed_stars(
                            plots,
                            NUM_OBJECTS - object_diff,
                            stars,
                            total_stars,
                            natal_star_active,
                            out_hits,
                            natal_stars,
                            jd_natal,
                            lon_natal,
                            lat_natal,
                            elev_natal,
                            200
                        );
                        
                        display_sr_fixed_stars_table(out_hits, hit_count);
                    }

                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case 'v':
            case 'V':
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_declination_aspects_stars(plots, stars, &matrix_stars_decl, total_stars);

                ativar_arrasto_mouse();
                flushinp();
                break;            
            case 's':
            case 'S':
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_aspects_stars(plots, stars, &matrix_stars, total_stars);

                ativar_arrasto_mouse();
                flushinp();
                break;
            case 'y':
            case 'Y':
                {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    }
                    
                    if (!estrelas_fixas_disponiveis()) {
                        show_alert_popup(
                            _("Check if 'sefstars.txt' is inside your ephe folder."),
                            _("Fixed Stars catalog not loaded!")
                        );
                        
                    } else {
                        ParanEntry parans[200];
                        memset(parans, 0, sizeof(parans));
                    
                        int max_entries = 200;
                        double max_orb_minutes = ORB_PARAN_EXACT;
                        int paran_count = 0;

                        paran_count = compute_parans(julian_day, lon, lat, elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, planet_ids, 9 - object_diff, stars, total_stars, max_orb_minutes, parans, max_entries); 
                        
                        bool stars_active[total_stars];
                        memset(stars_active, 0, sizeof(stars_active));
                        
                    
                        for (int i = 0; i < total_stars; i++) {
                            for (int j = 0; j < NUM_OBJECTS - object_diff; j++) {
                    
                                AspectCell c = matrix_stars.grid[i][j];
                    
                                if (c.has_aspect) {
                                    stars_active[i] = true;
                                    break;
                                }
                    
                            }
                        }
                        for (int i = 0; i < total_stars; i++) {
                            for (int j = 0; j < NUM_OBJECTS - object_diff; j++) {
                                
                                DeclCell c = matrix_stars_decl.grid[i][j];
                    
                                if (c.has_aspect) {
                                    stars_active[i] = true;
                                    break;
                                }
                    
                            }
                        }
                        for (int i = 0; i < paran_count; i++) {
                            stars_active[parans[i].star_index] = true;        
                        }

                        abrir_janela_interpretacao_estrelas(
                            plots,
                            NUM_OBJECTS - object_diff,
                            stars,
                            total_stars,
                            stars_active,
                            parans,
                            paran_count,
                            lon_hyleg,
                            nome_hyleg,
                            glifo_hyleg,
                            julian_day,
                            lon,
                            lat,
                            elev,
                            mapa_retorno,
                            mapa_retorno ? natal_star_active : NULL
                        );
                    }

                    ativar_arrasto_mouse();
                    flushinp();
                }                                            
                break;
            case 'i':
            case 'I':
            case KEY_F(1):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_table_data(
                    tipo_chart, julian_day, local_time, tipo_time, tz_iana, lat, lon, elev, plots, season_fmt,
                    jdSAN, sanYear, sanMon, sanDay, sanHour, sunrise_time, sunset_time, next_sunrise_time, city, translate_country(country), 
                    phase, moon_temperament, armc, vertex, east_point, last_hr, last_min, last_sec, chart_name, gender_id, idade, gregflag, last_ecl_time, cat_eclipse_ant, eclipse_mapa_string, eclipse_san_string
                );
                ativar_arrasto_mouse();
                flushinp();         
                break;
            case 'z':
            case 'Z':
                if (tipo_chart != SYZYGY) {   
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    struct tm tm_san;
                    memset(&tm_san, 0, sizeof(struct tm));

                    int san_h = (int)sanHour;
                    int san_min = (int)((sanHour - san_h) * 60.0);
                    double san_sec_decimal = (((sanHour - san_h) * 60.0) - san_min) * 60.0;
                    int san_seconds = (int)san_sec_decimal;

                    tm_san.tm_year  = sanYear - 1900;
                    tm_san.tm_mon   = sanMon - 1;
                    tm_san.tm_mday  = sanDay;
                    tm_san.tm_hour  = san_h;
                    tm_san.tm_min   = san_min;
                    tm_san.tm_sec   = san_seconds + 1;

                    int tipo_time_san = TZ_TIME;

                    int corte_san = obter_corte_gregoriano_por_tz(TZ_IANA);
                    int gregflag_san = determinar_calendario_swe(sanYear, sanMon, sanDay, CAL_AUTO, corte_san);
                    double offset_san = (double)obter_offset_total_segundos(TZ_IANA, lon, sanYear, sanMon, sanDay, san_h, san_min, gregflag_san, &tipo_time_san) / 3600.0;

                    // Normaliza tm_wday e tm_yday de forma neutra (sem depender do fuso da máquina)
                    normalizar_struct_tm(&tm_san, gregflag_san);

                    
                    char san_chart_name[120] = "";
                    snprintf(san_chart_name, 120, "%s (%s)", chart_name, mapa_retorno ? _("Pre solar return syzygy") : _("Pre-Natal Syzygy"));

                    
                    chart(&tm_san, tipo_time_san, gregflag_san, lat, lon, elev, offset_san, TZ_IANA, city, country, false, 0, san_chart_name, house_system, gender_id, darkmode, false, SYZYGY, 0, 0, 0, armc, 0.0, dig, NULL, NULL, 0, 0, NULL, julian_day, NULL, ascendant, cusps, obj, total_objects, 0.0, NULL, stars, 0.0, 0.0);

                    ativar_arrasto_mouse();
                    flushinp();

                    if (tipo_chart == SOLAR_RETURN) {
                        if (!dark_mode) {
                            bkgd(COLOR_PAIR(54) | FLAGS);
                        }
                        else {
                            bkgd(COLOR_PAIR(32) | FLAGS); 
                        }
                    }
                    else if (tipo_chart == RADIX) {
                        bkgd(COLOR_PAIR(15) | FLAGS | ' ');
                    }
                    else if (tipo_chart == SYZYGY) {
                        bkgd(COLOR_PAIR(95) | FLAGS);         
                    }
                    else {
                        bkgd(COLOR_PAIR(15) | FLAGS | ' ');
                    }
                }            
                break;
            case KEY_F(2):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_table(plots, &planet_matrix, dig, strength_planets, armc, lat, julian_day, &fortuna_m);
                ativar_arrasto_mouse();
                flushinp();
                break;    
            case 'x':
            case 'X':
            case KEY_F(3):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_aspects(plots, &matrix, &matrix_decl, ants, num_ants);
                ativar_arrasto_mouse();
                flushinp();
                break;
            case KEY_F(4):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_hours(week_day + 1, hours, planetary_hour + 1, daytime_hour, nighttime_hour, strength_planets, dig);
                ativar_arrasto_mouse();
                flushinp();
                break;
            case KEY_F(5):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_rising_times(plots, tz_offset, tipo_time);
                ativar_arrasto_mouse();
                flushinp();
                break;
            case KEY_F(6):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_houses(plots, cusps, pHouse, house_ruler_str, house_system_str);
                ativar_arrasto_mouse();
                flushinp();
                break;
            case KEY_F(7):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_almutens(pontos_calculados, plots, &matrix, week_day + 1, planetary_hour + 1, mapa_retorno);
                ativar_arrasto_mouse();
                flushinp();
                break;
            case KEY_F(8):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_temperament(plots, &matrix, phase_id, season_id, week_day + 1, planetary_hour + 1);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case KEY_F(9):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_profections(plots, alco.anos_concedidos, cusps, obj, total_objects, julian_day, tz_iana);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case KEY_F(12):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_firdaria(plots, &matrix, dig, pontos_calculados, signo_da_casa_8, regente_dia, regente_hora, tipo_san);
                    ativar_arrasto_mouse();
                    flushinp();
                }                
                break;
            case '1':
            case KEY_F(13):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_life_givers(pontos_calculados, dig, plots, &matrix, week_day + 1, planetary_hour + 1, tipo_san);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;            
            case '2':
            case KEY_F(14):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_anareta(plots, &matrix, dig, pontos_calculados, signo_da_casa_8, week_day + 1, planetary_hour + 1, tipo_san);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case '3':
            case KEY_F(15):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_primary_directions(plots, sig, &matrix, pontos_calculados, regente_dia, regente_hora, nome_anareta, nome_senhor_da_casa8, tipo_h, idx_objeto_h, mapa_retorno, julian_day, tipo_san, dig, armc, lat, prom, obj_dir[P_FORTUNA - object_diff], TZ_IANA);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case '4':
            case KEY_F(16):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_primary_directions_parts(prom, nome_anareta, nome_senhor_da_casa8, obj_dir, total_objects, cusps, julian_day, armc, lat, TZ_IANA);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case '5':
            case KEY_F(17):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_arabic_parts(obj, cusps, total_objects);
                ativar_arrasto_mouse();
                flushinp();
                break;
            case '6':                   
            case KEY_F(18):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_natal_mind_analysis(
                        mercurio,
                        lua,
                        retro[P_MERCURY],
                        phase_id,       // 1=Nova, 2=Crescente, 3=Cheia, 4=Minguante
                        &matrix,
                        pontos_calculados,
                        plots
                    );
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case '7':
            case KEY_F(19):
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    }
                    
                    ParanEntry parans[200];
                    memset(parans, 0, sizeof(parans));
                
                    int max_entries = 200;
                    double max_orb_minutes = ORB_PARAN_EXACT;
                    int paran_count = 0;

                    paran_count = compute_parans(julian_day, lon, lat, elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, planet_ids, 9 - object_diff, stars, total_stars, max_orb_minutes, parans, max_entries); 
                    
                    if (disparar_revolucao_solar(julian_day, CHART_NAME, cusps, MAPA_DIURNO_GEOMETRICO, lat, armc, dig, nome_anareta, nome_senhor_da_casa8, tipo_h, idx_objeto_h, planet_longitudes, strength_planets, obj, total_objects, stars, total_stars, parans, paran_count, &matrix_stars, &matrix_stars_decl, lon, elev)) {
                        saiu_retorno = true;
                    } else {
                        saiu_retorno = true;
                    }
                    ativar_arrasto_mouse();
                    flushinp();
                    
                }                                
                break; 
            case '8':
            case KEY_F(20):
                desativar_arrasto_mouse();
                if (animated) {
                    mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                    wnoutrefresh(stdscr);
                } 
                
                display_planetary_energy_profile(plots, strength_planets);
                ativar_arrasto_mouse();
                flushinp();
                break;
            
            case '9':  {                     
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    if (!estrelas_fixas_disponiveis()) {
                        show_alert_popup(
                            _("Check if 'sefstars.txt' is inside your ephe folder."),
                            _("Fixed Stars catalog not loaded!")
                        );
                        
                    } else {
                        ParanEntry parans[200];
                        memset(parans, 0, sizeof(parans));
                    
                        int max_entries = 200;
                        double max_orb_minutes = paran_orbis;
                        int paran_count = 0;

                        paran_count = compute_parans(julian_day, lon, lat, elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, planet_ids, 9 - object_diff, stars, total_stars, max_orb_minutes, parans, max_entries);
                        display_parans_table(parans, paran_count, stars, tz_offset, max_orb_minutes);
                    }

                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case 'f':
            case 'F':
            case KEY_F(21): {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 

                    if (!estrelas_fixas_disponiveis()) {
                        show_alert_popup(
                            _("Check if 'sefstars.txt' is inside your ephe folder."),
                            _("Fixed Stars catalog not loaded!")
                        );
                        
                    } else {
                        display_heliacal_phases_table(julian_day, lon, lat, elev, tz_offset, stars, total_stars);
                    }

                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case '0':
                if (!mapa_retorno) {
                    desativar_arrasto_mouse();
                    if (animated) {
                        mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                        wnoutrefresh(stdscr);
                    } 
                    
                    display_motivation(plots, house_rulers, &matrix);
                    ativar_arrasto_mouse();
                    flushinp();
                }
                break;
            case 27:
                running = false;
                break;
            case KEY_RESIZE:
                aspect_ratio = get_exact_aspect_ratio_ncurses(stdscr, timeout_ms);
                break;
            case 10:
            case ERR: // No key pressed within timeout (1 second)
                // Do nothing - just continue the loop
                if (animated) {
                    local_time->tm_sec += anim_interval;
                    normalizar_struct_tm(local_time, gregflag);
                    if (QUICK_CHART && !mapa_retorno) {
                        YY = local_time->tm_year + 1900;
                        MM = local_time->tm_mon + 1;
                        DD = local_time->tm_mday;
                        HH = local_time->tm_hour;
                        MIN = local_time->tm_min;
                        SEC = local_time->tm_sec;
                    }
                }
                break;              
                
            case KEY_MOUSE:
                if (getmouse(&mouse_event) == OK) {
                    float max_r_y = (max_y / 2.0) - 0.0;
                    float max_r_x = (max_x / 2.0) / aspect_ratio;
                    float base_radius = (max_r_y < max_r_x) ? max_r_y : max_r_x;
                    
                    int linha_clique = mouse_event.y;
                    int col_clique = mouse_event.x;
                    
                    int linha_botao = LINES - 6;
                    int col_inicio_botao = max_x - 17;
                    int col_fim_botao = col_inicio_botao + 16;

                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(stdscr) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique == 0 && col_clique >= col_inicio_fechar && col_clique < col_fim_fechar) {
                        if (mouse_event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            running = false;
                            break; // Sai do switch do mouse e fecha a janela
                        }
                    }



                    // ========================================================
                    // ROTEAMENTO 1: O clique acertou o BOTÃO OK?
                    // ========================================================
                    // ========================================================
                    // ROTEAMENTO 1: O clique acertou o BOTÃO MENU?
                    // ========================================================
                    if (linha_clique == linha_botao && col_clique >= col_inicio_botao && col_clique < col_fim_botao) {
                        
                        // 1. TRATA O MOMENTO DE PRESSIONAR (Independente)
                        if (mouse_event.bstate & (BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_DOUBLE_CLICKED)) {
                            
                            if (animated) {
                                mvprintw(LINES - 1, max_x - 48, "%s", _("⏸️  Stopped"));
                                wnoutrefresh(stdscr);
                            } 
                            
                            mvprintw(LINES - 6, max_x - 17, "              ");
                            attron(COLOR_PAIR(26) | A_BOLD);                            
                            mvprintw(LINES - 5, max_x - 16, _("[    MENU    ]"));
                            attroff(COLOR_PAIR(26) | A_BOLD);

                            //bButtonPressed = true;

                            wnoutrefresh(stdscr);
                            doupdate();

                            napms(125); 
                                              
                            attron(COLOR_PAIR(26) | A_BOLD);
                            mvprintw(LINES - 6, max_x - 17, _("[    MENU    ]"));
                            attroff(COLOR_PAIR(26) | A_BOLD);

                            if (mapa_retorno) attron(COLOR_PAIR(56));
                            else attron(COLOR_PAIR(55));
                            mvprintw(LINES - 6, max_x - 3, "▖");
                            mvprintw(LINES - 5, max_x - 16,    "▀▀▀▀▀▀▀▀▀▀▀▀▀▘");
                            if (mapa_retorno) attroff(COLOR_PAIR(56));
                            else attroff(COLOR_PAIR(55));

                            wnoutrefresh(stdscr);
                            doupdate();

                            // Pausa cirúrgica de 40ms apenas se o clique foi ultra rápido.
                            // Isso garante que o usuário consiga enxergar visualmente a animação do botão voltando
                            // antes que a nova tela 'open_menu_tables' cubra tudo.
                            napms(40); 

                            desativar_arrasto_mouse();                      
                            open_menu_tables(&ctx);
                            ativar_arrasto_mouse();
                            flushinp();

                            break; 
                        }
                    }


                    // ========================================================
                    // ROTEAMENTO 2: LÓGICA DE ARRASTO E DUPLO CLIQUE MANUAL
                    // ========================================================
                    
                    // 2.1. DETECTAR O CLIQUE (PRESS) -> Aqui calculamos o duplo clique real
                    if (mouse_event.bstate & BUTTON1_PRESSED) {
                        double dx = (mouse_event.x - (center_x + pan_x)) / aspect_ratio;
                        double dy = mouse_event.y - (center_y + pan_y);
                        double distance = sqrt(dx*dx + dy*dy);
            
                        if (distance <= base_radius + 1) {
                            
                            // 🌟 ALGORITMO DO DUPLO CLIQUE MANUAL:
                            clock_t tempo_atual = clock();
                            // Converte a diferença de tempo para milissegundos
                            double milissegundos_passados = ((double)(tempo_atual - ultimo_clique_tempo) / CLOCKS_PER_SEC) * 1000.0;

                            // Se o clique foi rápido (menos de 250ms) e na mesma região (tolerância de 1 caractere)
                            if (milissegundos_passados < 250.0 && 
                                abs(mouse_event.x - ultimo_clique_x) <= 1 && 
                                abs(mouse_event.y - ultimo_clique_y) <= 1) 
                            {
                                // 🔍 EXECUTAR AÇÃO DE ZOOM:
                                if (zoom_factor > 1.0) {
                                    zoom_factor = 1.0;
                                } else {
                                    zoom_factor += 0.3;
                                    if (zoom_factor > 4.0) zoom_factor = 4.0; // Limite de 4x zoom
                                }
                                                               
                                is_dragging = 0; // Cancela o arrasto para o zoom não dar trancos
                                ultimo_clique_tempo = 0; // Reseta para evitar um "triplo" clique acidental
                            } 
                            else {
                                // Se passou do tempo, foi apenas o primeiro clique de um arrasto comum
                                is_dragging = 1; 
                                start_mouse_x = mouse_event.x;
                                start_mouse_y = mouse_event.y;
                                start_pan_x = pan_x;
                                start_pan_y = pan_y;
                                
                                // Guarda a posição e o tempo deste clique para avaliar o próximo
                                ultimo_clique_tempo = tempo_atual;
                                ultimo_clique_x = mouse_event.x;
                                ultimo_clique_y = mouse_event.y;
                            }
                        }
                    }
                    
                    // 2.2. DETECTAR O MOVIMENTO (Permanece idêntico)
                    if (mouse_event.bstate & REPORT_MOUSE_POSITION) {
                        if (is_dragging) {
                            pan_y = start_pan_y + (mouse_event.y - start_mouse_y);
                            pan_x = start_pan_x + (mouse_event.x - start_mouse_x);
                        }
                    }
                    
                    // 2.3. DETECTAR O FIM DO ARRASTE (Permanece idêntico)
                    if (mouse_event.bstate & BUTTON1_RELEASED) {
                        is_dragging = 0; 
                    }
                }
                break;
                
            
        }
        
        if (saiu_retorno) {
            memset(local_time, 0, sizeof(struct tm));
            local_time->tm_year = YY - 1900;
            local_time->tm_mon  = MM - 1;
            local_time->tm_mday = DD;
            local_time->tm_hour = HH;
            local_time->tm_min  = MIN;
            local_time->tm_sec  = SEC;

            normalizar_struct_tm(local_time, gregflag);


            bkgd(COLOR_PAIR(15) | FLAGS);
            erase();

            total_objects = get_chart_objects(obj);
            get_chart_objects(obj_dir);

            saiu_retorno = false;

        }

        for (int k = 1; k < 13; k++) {
            free(house_ruler_str[k]);
        }
        free(house_ruler_str);



        timeout(timeout_ms);

        
    }

    MAPA_DIURNO_CIVIL = backup_mapa_diurno;
    MAPA_DIURNO_GEOMETRICO = backup_mapa_diurno_geo;

    desativar_arrasto_mouse();

    swe_close();

    return 0;
}



void open_menu_tables(ContextoMenu *ctx) {
    // 1. Definição estática das diversas opções de funções
    const char *opcoes1[] = {
        _("01. Chart Data Panel"),
        _("02. Speculum"),
        _("03. Dignities & Rulerships"),        
        _("04. Accidental Dignities"),
        _("05. Strength of the Planets"),
        _("06. Planetary Energy Profile"),
        _("07. Houses"),
        _("08. Aspects"),
        _("09. Declination Aspects"),        
        _("10. Aspects by Sign"),
        _("11. Aspects to Antiscia"),
        _("12. Aspects to Contrantiscia"),
        _("13. Conjunctions with Fixed Stars"),
        _("14. Declination Aspects with Fixed Stars"),
        _("15. Rising, Setting & Culmination Times"),        
        _("16. Hylegiacal & Figuris Almuten"),
        _("17. Temperament Analysis"),
        _("18. Mind Analysis"),
        _("19. Primary Motivation"),
        _("20. Planetary Hours"),               
        _("21. Arabic Parts"),
        _("22. Annual Profections"),
        _("23. Firdaria"),
        _("24. Vital Chronocrators: Life Givers"),
        _("25. Vital Threats: The Anareta"),
        _("26. Primary Directions"),
        _("27. Prymary Directions to Arabic Parts"),               
        _("28. Solar Revolution"),
        _("29. Fixed Stars Parans"),
        _("30. Heliacal Phases & Stars Visibility"),
        _("31. Activated Fixed Stars & Delineation"),
        _("32. Aspects to House Cusps"),
        _("33. Lunar Mansion"),
        _("34. Eclipses"),
        _("35. Pre-Natal Syzygy Chart")
    };
    // Calcula automaticamente o total de opções adicionadas ao array
    int total_opcoes1 = sizeof(opcoes1) / sizeof(opcoes1[0]);

    const char *opcoes2[] = {
        _("01. Chart Data Panel"),
        _("02. Speculum"),
        _("03. Dignities & Rulerships"),        
        _("04. Accidental Dignities"),
        _("05. Strength of the Planets"),
        _("06. Planetary Energy Profile"),
        _("07. Houses"),
        _("08. Aspects"),
        _("09. Declination Aspects"),        
        _("10. Aspects by Sign"),
        _("11. Aspects to Antiscia"),
        _("12. Aspects to Contrantiscia"),
        _("13. Conjunctions with Fixed Stars"),
        _("14. Declination Aspects with Fixed Stars"),
        _("15. Rising, Setting & Culmination Times"),        
        _("16. Hylegiacal & Figuris Almuten"),         
        _("17. Planetary Hours"),
        _("18. Arabic Parts"),
        _("19. Arabic Parts Solar Return Radix Confrontation"),       
        _("20. Radix Confrontation: Solar Return Integration"),
        _("21. Annual Transits & Radical Projections"),
        _("22. Fixed Stars Parans"),
        _("23. Heliacal Phases & Stars Visibility"),
        _("24. Activated Stars On Solar Revolution"),
        _("25. Activated Fixed Stars in SR & Delineation"),
        _("26. Aspects to House Cusps"),
        _("27. Lunar Mansion"),
        _("28. Eclipses"),
        _("29. Pre-Solar Return Syzygy Chart")
    };
    // Calcula automaticamente o total de opções adicionadas ao array
    int total_opcoes2 = sizeof(opcoes2) / sizeof(opcoes2[0]);

    const char **opcoes;
    int total_opcoes = 0;

    if (ctx->mapa_retorno) {
        opcoes = (const char **)opcoes2;
        total_opcoes = total_opcoes2;
    }
    else {
        opcoes = (const char **)opcoes1;
        total_opcoes = total_opcoes1;
    }

    int term_w, term_h;
    getmaxyx(stdscr, term_h, term_w);
    
    int menu_width = 65;
    int menu_height = 15;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    WINDOW *win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    // Opcional: Se quiser que o gráfico atrás atualize, mude para o tempo desejado
    wtimeout(win, 1000); 
    keypad(win, TRUE);
    curs_set(0);
    
    // Variables for scrolling and selection
    int selected_index = 0;  
    int scroll_offset = 0;   
    int max_display_items = menu_height - 2;  
    int menu_selected = 0;
    int key;

    // Clear and draw shadow
    werase(shadow);
    wattron(shadow, COLOR_PAIR(24));
    box(shadow, 0, 0);
    wattroff(shadow, COLOR_PAIR(24));
    wnoutrefresh(shadow);

    int color_pair = (DARK_MODE ? 87 : 26);

    wbkgd(win, COLOR_PAIR(color_pair) | FLAGS);

    int col_fechar = getmaxx(win) - 4;

    wattron(win, COLOR_PAIR(color_pair));
    mvwprintw(win, 0, col_fechar, "[");
    mvwprintw(win, 0, col_fechar + 2, "]");
    wattroff(win, COLOR_PAIR(color_pair));

    wattron(win, COLOR_PAIR(color_pair) | A_BOLD);
    mvwprintw(win, 0, col_fechar + 1, "✖");
    wattroff(win, COLOR_PAIR(color_pair) | A_BOLD);
    wnoutrefresh(win);


    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(166);

    drag_and_drop_on();

      
    bool saiu_retorno = false;

    while (!menu_selected) {
        
        // Clear and redraw main menu
        werase(win);
        wattron(win, COLOR_PAIR(color_pair));
        box(win, 0, 0);
        
        char *title = _(" Select a Module or Action ");
        wattron(win, A_BOLD);
        mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
        wattroff(win, A_BOLD);
        wattroff(win, COLOR_PAIR(color_pair));

        wattron(win, COLOR_PAIR(color_pair));
        mvwprintw(win, 0, col_fechar, "[");
        mvwprintw(win, 0, col_fechar + 2, "]");
        wattroff(win, COLOR_PAIR(color_pair));

        wattron(win, COLOR_PAIR(color_pair) | A_BOLD);
        mvwprintw(win, 0, col_fechar + 1, "✖");
        wattroff(win, COLOR_PAIR(color_pair) | A_BOLD);
        
        for (int i = 0; i < max_display_items; i++) {
            int item_index = i + scroll_offset;
            if (item_index < total_opcoes) {
                int attr = (item_index == selected_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(color_pair);
                wattron(win, attr);
                mvwprintw(win, i + 1, 1, " %s%*s ", opcoes[item_index], (menu_width - 1 - 4) - get_visual_width(opcoes[item_index]) - 1, " ");
                wattroff(win, attr);
            }
        }
        int altura_barra = max_display_items - 2;

        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar3(win, scroll_offset, total_opcoes, max_display_items, altura_barra, 1);
        wattroff(win, COLOR_PAIR(28) | flag);

        mvwaddstr(win, 1, menu_width - 2, "▲");
        mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");

        wnoutrefresh(win);
        
        doupdate();
        
        key = wgetch(win);
        
        // Se houver timeout do loop principal do gráfico ao fundo (ch == ERR)
        if (key == ERR) {
            // Chame aqui a função que atualiza o gráfico em tempo real, se necessário:
            // atualizar_chart(ctx->janela_chart);
            
            continue; 
        }
        
        // Handle letter jumping (Mudado o offset para 0 para ler do início da string)
        if (isalpha(key)) {
            int new_index = find_first_item_with_letter_offset((const char**)opcoes, total_opcoes, selected_index, key, 4);
            if (new_index != selected_index) {
                selected_index = new_index;
                if (selected_index < scroll_offset) {
                    scroll_offset = selected_index;
                } else if (selected_index >= scroll_offset + max_display_items) {
                    scroll_offset = selected_index - max_display_items + 1;
                }
                continue; 
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_index > 0) {
                    selected_index--;
                    if (selected_index < scroll_offset) {
                        scroll_offset = selected_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_index < total_opcoes - 1) {
                    selected_index++;
                    if (selected_index >= scroll_offset + max_display_items) {
                        scroll_offset = selected_index - max_display_items + 1;
                    }
                }
                break;

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    int col_clique_janela = event.x - getbegx(win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'
                    
                    int start_x_absoluto = getbegx(win);
                    //int end_x_absoluto = start_x_absoluto + getmaxx(win);
                    
                    int linha_clique_janela = event.y - getbegy(win);
                    int offset_inicio_dados = 1; // Devido à borda superior
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            delwin(win);
                            delwin(shadow);
                            return;
                        }
                        break;
                    }
                    
                    
                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(win) + (getmaxx(win) - 2);
                    
                    // --- CLIQUE NA SETA PARA CIMA (▲) ---
                    if (event.x == col_scrollbar_absoluta && linha_clique_janela == 1) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            // Define temporariamente a janela como não-bloqueante para checar o release
                            nodelay(win, TRUE); 
                            
                            while (1) {
                                if (scroll_offset > 0) {
                                    scroll_offset--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado

                                    if (selected_index > 0) {
                                        selected_index--;
                                        if (selected_index < scroll_offset) {
                                            scroll_offset = selected_index;
                                        }
                                    }
                                    
                                    werase(win);
                                    wattron(win, COLOR_PAIR(color_pair));
                                    box(win, 0, 0);
                                    
                                    char *title = _(" Select a Module or Action ");
                                    wattron(win, A_BOLD);
                                    mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(win, A_BOLD);
                                    wattroff(win, COLOR_PAIR(color_pair));

                                    wattron(win, COLOR_PAIR(color_pair));
                                    mvwprintw(win, 0, col_fechar, "[");
                                    mvwprintw(win, 0, col_fechar + 2, "]");
                                    wattroff(win, COLOR_PAIR(color_pair));

                                    wattron(win, COLOR_PAIR(color_pair) | A_BOLD);
                                    mvwprintw(win, 0, col_fechar + 1, "✖");
                                    wattroff(win, COLOR_PAIR(color_pair) | A_BOLD);
                                    
                                    // Draw options items with proper scrolling (idêntico ao loop do chart)
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + scroll_offset;
                                        if (item_index < total_opcoes) {
                                            int attr = (item_index == selected_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(color_pair);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", opcoes[item_index], (menu_width - 1 - 4) - get_visual_width(opcoes[item_index]) - 1, " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, scroll_offset, total_opcoes, max_display_items, altura_barra, 1);

                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();
                                }
                                
                                // Pausa curta (em microssegundos) para controlar a velocidade da rolagem
                                napms(125); 

                                // Verifica se há um novo evento de mouse indicando o RELEASE
                                int ch_check = wgetch(win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break; // O usuário soltou o botão, para a rolagem!
                                        }
                                    }
                                }
                            }
                            nodelay(win, FALSE); // Restaura o modo bloqueante original
                        }
                    }
                    
                    // --- CLIQUE NA SETA PARA BAIXO (▼) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == menu_height - 2) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            nodelay(win, TRUE);
                            
                            while (1) {
                                if (scroll_offset < total_opcoes - max_display_items) {
                                    scroll_offset++;

                                    if (selected_index < total_opcoes - 1) {
                                        selected_index++;
                                        if (selected_index >= scroll_offset + max_display_items) {
                                            scroll_offset = selected_index - max_display_items + 1;
                                        }
                                    }
                                    
                                    werase(win);
                                    
                                    wattron(win, COLOR_PAIR(color_pair));
                                    box(win, 0, 0);
                                    
                                    char *title = _(" Select a Module or Action ");
                                    wattron(win, A_BOLD);
                                    mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(win, A_BOLD);
                                    wattroff(win, COLOR_PAIR(color_pair));

                                    wattron(win, COLOR_PAIR(color_pair));
                                    mvwprintw(win, 0, col_fechar, "[");
                                    mvwprintw(win, 0, col_fechar + 2, "]");
                                    wattroff(win, COLOR_PAIR(color_pair));

                                    wattron(win, COLOR_PAIR(color_pair) | A_BOLD);
                                    mvwprintw(win, 0, col_fechar + 1, "✖");
                                    wattroff(win, COLOR_PAIR(color_pair) | A_BOLD);
                                    
                                    // Draw options items with proper scrolling (idêntico ao loop do chart)
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + scroll_offset;
                                        if (item_index < total_opcoes) {
                                            int attr = (item_index == selected_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(color_pair);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", opcoes[item_index], (menu_width - 1 - 4) - get_visual_width(opcoes[item_index]) - 1, " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, scroll_offset, total_opcoes, max_display_items, altura_barra, 1);
                                    
                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();
                                } else {
                                    break; // Chegou ao fim do arquivo
                                }
                                
                                napms(125); // Velocidade da rolagem (80 milissegundos)

                                int ch_check = wgetch(win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                    }
                                }
                            }
                            nodelay(win, FALSE);
                        }
                    }
                  
                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    else if (event.x == col_scrollbar_absoluta) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(win, TRUE);

                            int posicao_relativa_tela = selected_index - scroll_offset;
                            if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                                posicao_relativa_tela = 0; // Fallback de segurança
                            }


                            
                            // --- DETECÇÃO DO TRILHO (O SEGREDO PARA EVITAR O SALTO) ---
                            int max_scroll_y = total_opcoes - max_display_items;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // Calcula exatamente qual é a linha visual atual do trilho na tela
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && max_display_items > 1) {
                                linha_trilho_atual = (scroll_offset * (altura_barra)) / max_scroll_y;
                            }
                            // Ajusta para a coordenada interna da janela (considerando o offset inicial 2)
                            int linha_trilho_janela = linha_trilho_atual + 1;

                            // Se o clique foi EXATAMENTE em cima do trilho, entramos no modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            
                            // Guarda a posição inicial do clique para calcular o deslocamento (delta)
                            int linha_inicial_mouse = linha_clique_janela;
                            int scroll_offset_original = scroll_offset;

                            while (1) {
                                int novo_offset = scroll_offset;

                                if (modo_arrasto_trilho) {
                                    // MODO ARRASTO RELATIVO: Move proporcionalmente ao movimento da mão do usuário
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if (max_display_items > 1 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (altura_barra);
                                        novo_offset = scroll_offset_original + delta_scroll;
                                    }
                                } else {
                                    // MODO CLIQUE ABSOLUTO: Mantém o comportamento de teleportar se clicar fora do trilho
                                    int offset_inicio_barra = 1; 
                                    int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_display_items) {                            
                                        if (max_display_items > 1 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (altura_barra);                                
                                        }
                                    }
                                }

                                // Limita os valores para não estourar os limites do arquivo
                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (scroll_offset != novo_offset) {
                                    scroll_offset = novo_offset;

                                    selected_index = scroll_offset + posicao_relativa_tela;

                                    // 3. Proteções para não estourar os limites do vetor de opções
                                    if (selected_index >= total_opcoes) {
                                        selected_index = total_opcoes - 1;
                                        
                                        // Se o ajuste forçado jogar a seleção para fora da tela, recalcula o scroll
                                        if (selected_index < scroll_offset) {
                                            scroll_offset = selected_index - max_display_items + 1;
                                            if (scroll_offset < 0) scroll_offset = 0;
                                        }
                                    }
                                    if (selected_index < 0) {
                                        selected_index = 0;
                                    }

                                    // Redesenha a interface
                                    
                                    werase(win);
                                    
                                    wattron(win, COLOR_PAIR(color_pair));
                                    box(win, 0, 0);
                                    
                                    char *title = _(" Select a Module or Action ");
                                    wattron(win, A_BOLD);
                                    mvwprintw(win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(win, A_BOLD);
                                    wattroff(win, COLOR_PAIR(color_pair));

                                    wattron(win, COLOR_PAIR(color_pair));
                                    mvwprintw(win, 0, col_fechar, "[");
                                    mvwprintw(win, 0, col_fechar + 2, "]");
                                    wattroff(win, COLOR_PAIR(color_pair));

                                    wattron(win, COLOR_PAIR(color_pair) | A_BOLD);
                                    mvwprintw(win, 0, col_fechar + 1, "✖");
                                    wattroff(win, COLOR_PAIR(color_pair) | A_BOLD);
                                    
                                    // Draw options items with proper scrolling (idêntico ao loop do chart)
                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + scroll_offset;
                                        if (item_index < total_opcoes) {
                                            int attr = (item_index == selected_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(color_pair);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", opcoes[item_index], (menu_width - 1 - 4) - get_visual_width(opcoes[item_index]) - 1, " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, scroll_offset, total_opcoes, max_display_items, altura_barra, 1);
                                    
                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();
                                }

                                // Se foi apenas um clique rápido fora do trilho, encerra imediatamente
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }

                                napms(10); 

                                int ch_check = wgetch(win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(win, FALSE);
                        }
                    }
                    
                    

                    // ========================================================
                    // PRIORIDADE 2: Se não foi na barra, verifica se foi no texto
                    // ========================================================
                    else if (event.x >= start_x_absoluto && event.x < col_scrollbar_absoluta) { // Protegido para não invadir a barra
                        
                        if (linha_clique_dados >= 0 && linha_clique_dados < max_display_items) {
                            int indice_clicado = scroll_offset + linha_clique_dados;

                            if (indice_clicado < total_opcoes) {
                                selected_index = indice_clicado;

                                if (event.bstate & BUTTON1_DOUBLE_CLICKED) {

                                    for (int i = 0; i < max_display_items; i++) {
                                        int item_index = i + scroll_offset;
                                        if (item_index < total_opcoes) {
                                            int attr = (item_index == selected_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(color_pair);
                                            wattron(win, attr);
                                            mvwprintw(win, i + 1, 1, " %s%*s ", opcoes[item_index], (menu_width - 1 - 4) - get_visual_width(opcoes[item_index]) - 1, " ");
                                            wattroff(win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(win, scroll_offset, total_opcoes, max_display_items, altura_barra, 1);
                                    
                                    mvwaddstr(win, 1, menu_width - 2, "▲");
                                    mvwaddstr(win, menu_height - 2, menu_width - 2, "▼");
                                    
                                    wnoutrefresh(win);
                                    doupdate();

                                    napms(40);

                                    menu_selected = 1;
                                    break; 
                                }
                            }
                        }
                    }
                }
                break;
            }
            
            case 10: // Enter
                menu_selected = 1;
                break;
            case 'q':
            case 'Q':
            case 27: // ESC
                delwin(win);
                delwin(shadow);
                return; // Aborta o menu limpo sem executar nada
        }
    }

    desativar_arrasto_mouse();

    AspectMatrix matrix_ants = {0}; 

    switch(selected_index) {
        case 0:
            display_table_data(
                ctx->tipo_chart, ctx->julian_day, ctx->local_time, ctx->tipo_time, ctx->tz_iana, ctx->lat, ctx->lon, ctx->elev, ctx->plots, ctx->season_fmt,
                ctx->jdSAN, ctx->sanYear, ctx->sanMon, ctx->sanDay, ctx->sanHour, ctx->sunrise_time, ctx->sunset_time, ctx->next_sunrise_time, ctx->city, translate_country(ctx->country), 
                ctx->phase, ctx->moon_temperament, ctx->armc, ctx->vertex, ctx->east_point, ctx->last_hr, ctx->last_min, ctx->last_sec, ctx->chart_name, ctx->gender_id, ctx->idade, ctx->gregflag, ctx->last_ecl_time, ctx->cat_eclipse_ant, ctx->eclipse_mapa_string, ctx->eclipse_san_string
            );
            break;
        case 1:
            display_positions(ctx->plots, &ctx->planet_matrix, ctx->armc, ctx->lat, ctx->julian_day, &ctx->fortuna_m);            
            break;
        case 2:
            display_table(ctx->plots, &ctx->planet_matrix, ctx->dig, ctx->strength_planets, ctx->armc, ctx->lat, ctx->julian_day, &ctx->fortuna_m);
            break;
        case 3:
            display_dignities(ctx->plots, ctx->dig, ctx->strength_planets);
            break;
        case 4:
            display_force(ctx->plots, ctx->dig, ctx->strength_planets);
            break;
        case 5:   
            display_planetary_energy_profile(ctx->plots, ctx->strength_planets);
            break;
        case 6:
            display_houses(ctx->plots, ctx->cusps, (char (*)[100])ctx->pHouse, ctx->house_ruler_str, ctx->house_system_str);
            break;
        case 7:    
            display_aspects(ctx->plots, &ctx->matrix, &ctx->matrix_decl, ctx->ants, ctx->num_ants);
            break;
        case 8:
            display_declination_aspects(ctx->plots, &ctx->matrix_decl);
            break;
        case 9: {
            AspectMatrix matrix_sign = {0};
            matrix_sign = calculate_aspects_by_sign(ctx->plots);
            display_aspects_by_sign(ctx->plots, &matrix_sign);
        }
        break;
        case 10: {
            matrix_ants = calculate_aspects_antiscium(ctx->plots, &ctx->ants[0], ctx->num_ants / 2, get_antissia_orbis(), ANTISSIUM);
            display_aspects_antissium(ctx->plots, &ctx->ants[0], ctx->num_ants / 2, &matrix_ants, ANTISSIUM);
        }
        break;
        case 11: {
            matrix_ants = calculate_aspects_antiscium(ctx->plots, &ctx->ants[ctx->num_ants / 2], ctx->num_ants / 2, get_antissia_orbis(), CONTRANTISSIUM);
            display_aspects_antissium(ctx->plots, &ctx->ants[ctx->num_ants / 2], ctx->num_ants / 2, &matrix_ants, CONTRANTISSIUM);
        }
        break;
        case 12:    
            display_aspects_stars(ctx->plots, ctx->stars, &ctx->matrix_stars, ctx->total_stars);
            break;
        case 13:
            display_declination_aspects_stars(ctx->plots, ctx->stars, &ctx->matrix_stars_decl, ctx->total_stars);
            break;
        case 14:
            display_rising_times(ctx->plots, ctx->tz_offset, ctx->tipo_time);
            break;
        case 15:
            display_almutens(ctx->pontos_calculados, ctx->plots, &ctx->matrix, ctx->week_day + 1, ctx->planetary_hour + 1, ctx->mapa_retorno);
            break;
        case 16:
            if (!ctx->mapa_retorno) {
                display_temperament(ctx->plots, &ctx->matrix, ctx->phase_id, ctx->season_id, ctx->week_day + 1, ctx->planetary_hour + 1);
            } else {           
                display_hours(ctx->week_day + 1, ctx->hours, ctx->planetary_hour + 1, ctx->daytime_hour, ctx->nighttime_hour, ctx->strength_planets, ctx->dig);
            }
            break;
        case 17:
            if (!ctx->mapa_retorno) {
                display_natal_mind_analysis(ctx->mercurio, ctx->lua, ctx->mercury_retro, ctx->phase_id, &ctx->matrix, ctx->pontos_calculados, ctx->plots);
            } else {           
                display_arabic_parts(ctx->obj, ctx->cusps, ctx->total_objects);
            }
            break;
        case 18:
            if (!ctx->mapa_retorno) {
                display_motivation(ctx->plots, ctx->house_rulers, &ctx->matrix);
            } else {           
                display_arabic_parts_solar_natal_confrontation(ctx->obj, ctx->cusps, ctx->total_objects, ctx->cusps_natal, ctx->obj_natal);
            }
            break;
        case 19:
            if (!ctx->mapa_retorno) {
                display_hours(ctx->week_day + 1, ctx->hours, ctx->planetary_hour + 1, ctx->daytime_hour, ctx->nighttime_hour, ctx->strength_planets, ctx->dig);
            } else {
                processar_confronto_natal_revolucao(
                    ctx->qtd_almuten_rev,
                    ctx->almuten_rev,
                    ctx->almuten_lon,
                    ctx->almuten_lat,
                    ctx->dig_almuten_natal,
                    ctx->lat_natal,
                    ctx->armc_natal,
                    ctx->senhor_da_profeccao,
                    ctx->id_senhor_firdaria,
                    ctx->id_senhor_subfirdaria,
                    ctx->ascendant,
                    ctx->strength_natal,
                    ctx->jd_natal,
                    ctx->julian_day,
                    ctx->armc,
                    ctx->lat,
                    ctx->asc_natal,
                    ctx->cusps,
                    ctx->cusps_natal
                );
            }
            break;
        case 20:
            if (!ctx->mapa_retorno) {
                display_arabic_parts(ctx->obj, ctx->cusps, ctx->total_objects);
            } else {
                process_revolution_transits(ctx->jd_natal, ctx->planet_longitudes, ctx->planet_latitudes, ctx->armc_natal, ctx->lat_natal, ctx->house_system, ctx->tipo_h_natal, ctx->idx_hyleg_natal, ctx->longitudes_natal, ctx->cusps_natal, ctx->obj_natal, ctx->total_obj_natal);
            }    
            break;
        case 21:
            if (!ctx->mapa_retorno) {
                display_profections(ctx->plots, ctx->anos_alcochoden, ctx->cusps, ctx->obj, ctx->total_objects, ctx->julian_day, ctx->tz_iana);
            } else {
                ParanEntry parans[200];
                memset(parans, 0, sizeof(parans));
            
                int max_entries = 200;
                double max_orb_minutes = ctx->paran_orbis;
                int paran_count = 0;

                paran_count = compute_parans(ctx->julian_day, ctx->lon, ctx->lat, ctx->elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, ctx->planet_ids, 9 - ctx->object_diff, ctx->stars, ctx->total_stars, max_orb_minutes, parans, max_entries);
                display_parans_table(parans, paran_count, ctx->stars, ctx->tz_offset, max_orb_minutes);
            }
            break;
        case 22:
            if (!ctx->mapa_retorno) {
                display_firdaria(ctx->plots, &ctx->matrix, ctx->dig, ctx->pontos_calculados, ctx->signo_da_casa_8, ctx->regente_dia, ctx->regente_hora, ctx->tipo_san);
            } else {
                if (!estrelas_fixas_disponiveis()) {
                    show_alert_popup(
                        _("Check if 'sefstars.txt' is inside your ephe folder."),
                        _("Fixed Stars catalog not loaded!")
                    );
                    
                } else {
                    display_heliacal_phases_table(ctx->julian_day, ctx->lon, ctx->lat, ctx->elev, ctx->tz_offset, ctx->stars, ctx->total_stars);
                }
            }
            break;            
        case 23:
            if (!ctx->mapa_retorno) {
                display_life_givers(ctx->pontos_calculados, ctx->dig, ctx->plots, &ctx->matrix, ctx->week_day + 1, ctx->planetary_hour + 1, ctx->tipo_san);
            } else {
                if (!estrelas_fixas_disponiveis()) {
                    show_alert_popup(
                        _("Check if 'sefstars.txt' is inside your ephe folder."),
                        _("Fixed Stars catalog not loaded!")
                    );
                    
                } else {
                
                    SRFixedStarHit out_hits[200];
                    memset(out_hits, 0, sizeof(out_hits));
                                        
                    int hit_count = compute_sr_fixed_stars(
                        ctx->plots,
                        NUM_OBJECTS - ctx->object_diff,
                        ctx->stars,
                        ctx->total_stars,
                        ctx->natal_star_active,
                        out_hits,
                        ctx->natal_stars,
                        ctx->jd_natal,
                        ctx->lon_natal,
                        ctx->lat_natal,
                        ctx->elev_natal,
                        200
                    );
                    
                    display_sr_fixed_stars_table(out_hits, hit_count);
                }
            }
            break;
        case 24:
            if (!ctx->mapa_retorno) {
                display_anareta(ctx->plots, &ctx->matrix, ctx->dig, ctx->pontos_calculados, ctx->signo_da_casa_8, ctx->week_day + 1, ctx->planetary_hour + 1, ctx->tipo_san);
            } else {
                if (!estrelas_fixas_disponiveis()) {
                    show_alert_popup(
                        _("Check if 'sefstars.txt' is inside your ephe folder."),
                        _("Fixed Stars catalog not loaded!")
                    );
                    
                } else {               
                
                    ParanEntry parans[200];
                    memset(parans, 0, sizeof(parans));
                
                    int max_entries = 200;
                    double max_orb_minutes = ORB_PARAN_EXACT;
                    int paran_count = 0;

                    paran_count = compute_parans(ctx->julian_day, ctx->lon, ctx->lat, ctx->elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, ctx->planet_ids, 9 - ctx->object_diff, ctx->stars, ctx->total_stars, max_orb_minutes, parans, max_entries);
                    
                    bool stars_active[ctx->total_stars];
                    memset(stars_active, 0, sizeof(stars_active));
                    
                
                    for (int i = 0; i < ctx->total_stars; i++) {
                        for (int j = 0; j < NUM_OBJECTS - ctx->object_diff; j++) {
                
                            AspectCell c = ctx->matrix_stars.grid[i][j];
                
                            if (c.has_aspect) {
                                stars_active[i] = true;
                                break;
                            }
                
                        }
                    }
                    for (int i = 0; i < ctx->total_stars; i++) {
                        for (int j = 0; j < NUM_OBJECTS - ctx->object_diff; j++) {
                            
                            DeclCell c = ctx->matrix_stars_decl.grid[i][j];
                
                            if (c.has_aspect) {
                                stars_active[i] = true;
                                break;
                            }
                
                        }
                    }
                    for (int i = 0; i < paran_count; i++) {
                        stars_active[parans[i].star_index] = true;        
                    }

                    abrir_janela_interpretacao_estrelas(
                        ctx->plots,
                        NUM_OBJECTS - ctx->object_diff,
                        ctx->stars,
                        ctx->total_stars,
                        stars_active,
                        parans,
                        paran_count,
                        ctx->lon_hyleg,
                        ctx->nome_hyleg,
                        ctx->glifo_hyleg,
                        ctx->julian_day,
                        ctx->lon,
                        ctx->lat,
                        ctx->elev,
                        ctx->mapa_retorno,
                        ctx->mapa_retorno ? ctx->natal_star_active : NULL
                    );
                }
            }
            break;
        case 25:
            if (!ctx->mapa_retorno) {
                display_primary_directions(ctx->plots, ctx->sig, &ctx->matrix, ctx->pontos_calculados, ctx->regente_dia, ctx->regente_hora, ctx->nome_anareta, ctx->nome_senhor_da_casa8, ctx->tipo_h, ctx->idx_objeto_h, ctx->mapa_retorno, ctx->julian_day, ctx->tipo_san, ctx->dig, ctx->armc, ctx->lat, ctx->prom, ctx->obj_dir[P_FORTUNA - ctx->object_diff], ctx->tz_iana);
            } else {
                AspectHouseMatrix matrix = {0}; 
                matrix = calculate_aspects_with_cusps(ctx->plots, ctx->cusps);

                display_aspects_with_cusps(ctx->plots, ctx->cusps, &matrix);
            }
            break;
        case 26:
            if (!ctx->mapa_retorno) {
                display_primary_directions_parts(ctx->prom, ctx->nome_anareta, ctx->nome_senhor_da_casa8, ctx->obj_dir, ctx->total_objects, ctx->cusps, ctx->julian_day, ctx->armc, ctx->lat, ctx->tz_iana);
            } else {
                display_mansion(ctx->plots[1].longitude, ctx->julian_day, ctx->tz_iana, ctx->lon, true);               
            }         
            break;
        case 27:
            if (!ctx->mapa_retorno) {
                ParanEntry parans[200];
                memset(parans, 0, sizeof(parans));
            
                int max_entries = 200;
                double max_orb_minutes = ORB_PARAN_EXACT;
                int paran_count = 0;

                paran_count = compute_parans(ctx->julian_day, ctx->lon, ctx->lat, ctx->elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, ctx->planet_ids, 9 - ctx->object_diff, ctx->stars, ctx->total_stars, max_orb_minutes, parans, max_entries);
                
                if (disparar_revolucao_solar(ctx->julian_day, ctx->chart_name, ctx->cusps, MAPA_DIURNO_GEOMETRICO, ctx->lat, ctx->armc, ctx->dig, ctx->nome_anareta, ctx->nome_senhor_da_casa8, ctx->tipo_h, ctx->idx_objeto_h, ctx->planet_longitudes, ctx->strength_planets, ctx->obj, ctx->total_objects, ctx->stars, ctx->total_stars, parans, paran_count, &ctx->matrix_stars, &ctx->matrix_stars_decl, ctx->lon, ctx->elev)) {
                    saiu_retorno = true;
                } else {
                    saiu_retorno = true;
                }              
            }
            else {
                LinhaTabelaEclipse lista_eclipse[50];
                memset(lista_eclipse, 0, sizeof(lista_eclipse));

                int total_itens_ecl = gerar_lista_eclipses_tabela(ctx->julian_day, ctx->jdSAN, ctx->geopos, ctx->cusps, 7, 7, lista_eclipse, 15, ctx->corte, ctx->tz_iana, ctx->lon);
                display_tabela_eclipses(lista_eclipse, total_itens_ecl, &ctx->matrix, ctx->plots);
            }
            break;
        case 28:
            if (!ctx->mapa_retorno) {
                ParanEntry parans[200];
                memset(parans, 0, sizeof(parans));
            
                int max_entries = 200;
                double max_orb_minutes = ctx->paran_orbis;
                int paran_count = 0;

                paran_count = compute_parans(ctx->julian_day, ctx->lon, ctx->lat, ctx->elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, ctx->planet_ids, 9 - ctx->object_diff, ctx->stars, ctx->total_stars, max_orb_minutes, parans, max_entries);
                display_parans_table(parans, paran_count, ctx->stars, ctx->tz_offset, max_orb_minutes);

            } else {
                if (ctx->tipo_chart != SYZYGY) {   
                    struct tm tm_san;
                    memset(&tm_san, 0, sizeof(struct tm));

                    int san_h = (int)ctx->sanHour;
                    int san_min = (int)((ctx->sanHour - san_h) * 60.0);
                    double san_sec_decimal = (((ctx->sanHour - san_h) * 60.0) - san_min) * 60.0;
                    int san_seconds = (int)san_sec_decimal;

                    tm_san.tm_year  = ctx->sanYear - 1900;
                    tm_san.tm_mon   = ctx->sanMon - 1;
                    tm_san.tm_mday  = ctx->sanDay;
                    tm_san.tm_hour  = san_h;
                    tm_san.tm_min   = san_min;
                    tm_san.tm_sec   = san_seconds + 1;

                    int tipo_time_san = TZ_TIME;

                    int corte_san = obter_corte_gregoriano_por_tz(ctx->tz_iana);
                    int gregflag_san = determinar_calendario_swe(ctx->sanYear, ctx->sanMon, ctx->sanDay, CAL_AUTO, corte_san);
                    double offset_san = (double)obter_offset_total_segundos(ctx->tz_iana, ctx->lon, ctx->sanYear, ctx->sanMon, ctx->sanDay, san_h, san_min, gregflag_san, &tipo_time_san) / 3600.0;

                    // Normaliza tm_wday e tm_yday de forma neutra (sem depender do fuso da máquina)
                    normalizar_struct_tm(&tm_san, gregflag_san);

                    
                    char san_chart_name[120] = "";
                    snprintf(san_chart_name, 120, "%s (%s)", ctx->chart_name, _("Pre solar return syzygy"));

                    
                    chart(&tm_san, tipo_time_san, gregflag_san, ctx->lat, ctx->lon, ctx->elev, offset_san, ctx->tz_iana, ctx->city, ctx->country, false, 0, san_chart_name, ctx->house_system, ctx->gender_id, ctx->dark_mode, false, SYZYGY, 0, 0, 0, ctx->armc, 0.0, ctx->dig, NULL, NULL, 0, 0, NULL, ctx->julian_day, NULL, ctx->ascendant, ctx->cusps, ctx->obj, ctx->total_objects, 0.0, NULL, ctx->stars, 0.0, 0.0);

                    if (ctx->tipo_chart == SOLAR_RETURN) {
                        if (!ctx->dark_mode) {
                            bkgd(COLOR_PAIR(54) | FLAGS);
                        }
                        else {
                            bkgd(COLOR_PAIR(32) | FLAGS); 
                        }
                    }
                    else if (ctx->tipo_chart == RADIX) {
                        bkgd(COLOR_PAIR(15) | FLAGS | ' ');
                    }
                    else if (ctx->tipo_chart == SYZYGY) {
                        bkgd(COLOR_PAIR(95) | FLAGS);         
                    }
                    else {
                        bkgd(COLOR_PAIR(15) | FLAGS | ' ');
                    }
                }            
                break;
            }
            break;
        case 29:
            if (!ctx->mapa_retorno) {
                display_heliacal_phases_table(ctx->julian_day, ctx->lon, ctx->lat, ctx->elev, ctx->tz_offset, ctx->stars, ctx->total_stars);
            }
            break;
        case 30:
            if (!ctx->mapa_retorno) {
                
                ParanEntry parans[200];
                memset(parans, 0, sizeof(parans));
            
                int max_entries = 200;
                double max_orb_minutes = ORB_PARAN_EXACT;
                int paran_count = 0;

                paran_count = compute_parans(ctx->julian_day, ctx->lon, ctx->lat, ctx->elev, SEFLG_SWIEPH | SEFLG_TOPOCTR, ctx->planet_ids, 9 - ctx->object_diff, ctx->stars, ctx->total_stars, max_orb_minutes, parans, max_entries);
                
                bool stars_active[ctx->total_stars];
                memset(stars_active, 0, sizeof(stars_active));
                
            
                for (int i = 0; i < ctx->total_stars; i++) {
                    for (int j = 0; j < NUM_OBJECTS - ctx->object_diff; j++) {
            
                        AspectCell c = ctx->matrix_stars.grid[i][j];
            
                        if (c.has_aspect) {
                            stars_active[i] = true;
                            break;
                        }
            
                    }
                }
                for (int i = 0; i < ctx->total_stars; i++) {
                    for (int j = 0; j < NUM_OBJECTS - ctx->object_diff; j++) {
                        
                        DeclCell c = ctx->matrix_stars_decl.grid[i][j];
            
                        if (c.has_aspect) {
                            stars_active[i] = true;
                            break;
                        }
            
                    }
                }
                for (int i = 0; i < paran_count; i++) {
                    stars_active[parans[i].star_index] = true;        
                }

                abrir_janela_interpretacao_estrelas(
                    ctx->plots,
                    NUM_OBJECTS - ctx->object_diff,
                    ctx->stars,
                    ctx->total_stars,
                    stars_active,
                    parans,
                    paran_count,
                    ctx->lon_hyleg,
                    ctx->nome_hyleg,
                    ctx->glifo_hyleg,
                    ctx->julian_day,
                    ctx->lon,
                    ctx->lat,
                    ctx->elev,
                    ctx->mapa_retorno,
                    ctx->mapa_retorno ? ctx->natal_star_active : NULL
                );
            }
            break;
        case 31:
            if (!ctx->mapa_retorno) {
                AspectHouseMatrix matrix = {0}; 
                matrix = calculate_aspects_with_cusps(ctx->plots, ctx->cusps);

                display_aspects_with_cusps(ctx->plots, ctx->cusps, &matrix);
            }
            break;
        case 32:
            if (!ctx->mapa_retorno) {
                display_mansion(ctx->plots[1].longitude, ctx->julian_day, ctx->tz_iana, ctx->lon, true);               
            }
            break;
        case 33:
            if (!ctx->mapa_retorno) {
                LinhaTabelaEclipse lista_eclipse[50];
                memset(lista_eclipse, 0, sizeof(lista_eclipse));

                int total_itens_ecl = gerar_lista_eclipses_tabela(ctx->julian_day, ctx->jdSAN, ctx->geopos, ctx->cusps, 7, 7, lista_eclipse, 15, ctx->corte, ctx->tz_iana, ctx->lon);
                display_tabela_eclipses(lista_eclipse, total_itens_ecl, &ctx->matrix, ctx->plots);
            }
            break;
        case 34:
            if (ctx->tipo_chart != SYZYGY) {
                struct tm tm_san;
                memset(&tm_san, 0, sizeof(struct tm));

                int san_h = (int)ctx->sanHour;
                int san_min = (int)((ctx->sanHour - san_h) * 60.0);
                double san_sec_decimal = (((ctx->sanHour - san_h) * 60.0) - san_min) * 60.0;
                int san_seconds = (int)san_sec_decimal;

                tm_san.tm_year  = ctx->sanYear - 1900;
                tm_san.tm_mon   = ctx->sanMon - 1;
                tm_san.tm_mday  = ctx->sanDay;
                tm_san.tm_hour  = san_h;
                tm_san.tm_min   = san_min;
                tm_san.tm_sec   = san_seconds + 1;

                int tipo_time_san = TZ_TIME;

                int corte_san = obter_corte_gregoriano_por_tz(ctx->tz_iana);
                int gregflag_san = determinar_calendario_swe(ctx->sanYear, ctx->sanMon, ctx->sanDay, CAL_AUTO, corte_san);
                double offset_san = (double)obter_offset_total_segundos(ctx->tz_iana, ctx->lon, ctx->sanYear, ctx->sanMon, ctx->sanDay, san_h, san_min, gregflag_san, &tipo_time_san) / 3600.0;

                // Normaliza tm_wday e tm_yday de forma neutra (sem depender do fuso da máquina)
                normalizar_struct_tm(&tm_san, gregflag_san);

                
                char san_chart_name[120] = "";
                snprintf(san_chart_name, 120, "%s (%s)", ctx->chart_name, _("Pre-Natal Syzygy"));

                
                chart(&tm_san, tipo_time_san, gregflag_san, ctx->lat, ctx->lon, ctx->elev, offset_san, ctx->tz_iana, ctx->city, ctx->country, false, 0, san_chart_name, ctx->house_system, ctx->gender_id, ctx->dark_mode, false, SYZYGY, 0, 0, 0, ctx->armc, 0.0, ctx->dig, NULL, NULL, 0, 0, NULL, ctx->julian_day, NULL, ctx->ascendant, ctx->cusps, ctx->obj, ctx->total_objects, 0.0, NULL, ctx->stars, 0.0, 0.0);

                
                if (ctx->tipo_chart == SOLAR_RETURN) {
                    if (!ctx->dark_mode) {
                        bkgd(COLOR_PAIR(54) | FLAGS);
                    }
                    else {
                        bkgd(COLOR_PAIR(32) | FLAGS); 
                    }
                }
                else if (ctx->tipo_chart == RADIX) {
                    bkgd(COLOR_PAIR(15) | FLAGS | ' ');
                }
                else if (ctx->tipo_chart == SYZYGY) {
                    bkgd(COLOR_PAIR(95) | FLAGS);         
                }
                else {
                    bkgd(COLOR_PAIR(15) | FLAGS | ' ');
                }
            }
            break;

        default:
            break;
    }

    ativar_arrasto_mouse();

    if (saiu_retorno) {
        memset(ctx->local_time, 0, sizeof(struct tm));
        ctx->local_time->tm_year = YY - 1900;
        ctx->local_time->tm_mon  = MM - 1;
        ctx->local_time->tm_mday = DD;
        ctx->local_time->tm_hour = HH;
        ctx->local_time->tm_min  = MIN;
        ctx->local_time->tm_sec  = SEC;

        normalizar_struct_tm(ctx->local_time, ctx->gregflag);


        ctx->total_objects = get_chart_objects(ctx->obj);
        get_chart_objects(ctx->obj_dir);

        bkgd(COLOR_PAIR(15) | FLAGS);
        erase();

        saiu_retorno = false;

    }

    delwin(win);
    delwin(shadow);

    drag_and_drop_off();
}