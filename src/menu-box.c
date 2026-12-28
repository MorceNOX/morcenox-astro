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

//#define _XOPEN_SOURCE
#define NCURSES_WIDECHAR 1
#include "swephexp.h"
#include <ncurses.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#define access _access
#ifndef F_OK
#define F_OK 0
#endif
#else
#include <unistd.h>
#include <limits.h>
#include <sys/ioctl.h>
#endif

#include <locale.h>
#include <string.h>
#include <wchar.h>
#include <time.h>
#include <sqlite3.h>
#include <menu.h>
#include <ctype.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#define IS_PATH_SEP(c) ((c) == '/' || (c) == '\\')
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MAKE_DIR(path) mkdir((path), 0755)
#define IS_PATH_SEP(c) ((c) == '/')
#endif

#ifdef _WIN32
static inline struct tm *gmtime_r(const time_t *timep, struct tm *result) {
    return (gmtime_s(result, timep) == 0) ? result : NULL;
}
#define timegm _mkgmtime
#endif

#ifdef _WIN32
static inline struct tm *localtime_r(const time_t *timep, struct tm *result) {
    return (localtime_s(result, timep) == 0) ? result : NULL;
}
#endif

#include <libintl.h>
#include "draw-chart.h"
#include "fuso-horario.h"
#include "db-utils.h"
#include "selections.h"
#include "helper.h"
#include "var.h"
#include "environment.h"
#include "zonedetect.h"
#include "draw-chart.h"
#include <errno.h>
#include <stdio.h>     // fopen, fread, fwrite, fclose, fseek, ftell, snprintf
#include <stdbool.h>   // bool, true, false


#ifndef VERSION
#define VERSION "0.0.0-unknown"
#endif

#ifndef APPLICATION_NAME
#define APPLICATION_NAME "MorceNOX-Astro"
#endif

#ifndef APP_DATADIR
#define APP_DATADIR "/usr/share/MorceNOX-Astro"
#endif


#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

void call_chart_now();
void call_chart();




typedef struct {
    char *option;      // The text shown in the menu
    char *text;        // The description text shown under the menu or in the status bar
    void (*command)(void); // Pointer to the function to execute
} MenuOption;


const char *sol_7lines[] = {
    "      ",
    " ▞▀▀▖ ",
    "▐ ▗ ▐ ",
    "▝▖  ▞ ",
    " ▝▀▀  ",
    "      ",
    "      "
};

const char *lua_7lines[] = {
    "  ▗ ",
    " ▞▌ ",
    "▐▐  ",
    " ▚▌ ",
    "  ▝ ",
    "    ",
    "    "
};

const char *mercury_7lines[] = {
    "▖ ▖ ",
    "▞▀▖ ",
    "▌ ▌ ",
    "▝▛  ",
    "▄▙▖ ",
    " ▌  ",
    "    "
};

   
const char *venus_7lines[] = {
    "    ",
    "▞▀▖ ",
    "▌ ▌ ",
    "▝▛  ",
    "▄▙▖ ",
    " ▌  ",
    "    "
};

const char *pluto_7lines[] = {
    " ▗▄   ",
    "▖▚▄▘▖ ",
    "▝▄▄▞  ",
    " ▄▙▖  ",
    "  ▌   ",
    "      ",
    "      "
};

const char *Pluto_7lines[] = {
    "    ",
    "▛▀▖ ",
    "▙▄▘ ",
    "▌   ",
    "▀▀▘ ",
    "    ",
    "    "
};

const char *netuno_7lines[] = {
    "      ",
    "▌ ▌ ▌ ",
    "▝▄▙▞  ",
    " ▄▙▖  ",
    "  ▌   ",
    "      ",
    "      "
};
    
const char *urano_7lines[] = {
    "       ",
    "▖ ▗  ▖ ",
    "▐▄▟▄▟  ",
    "▞▗▟▄▝▖ ",
    " ▌  ▌  ",
    " ▝▀▀   ",
    "       "
};

const char *jupiter_7lines[] = {
    "      ",
    "▞▀▖   ",
    " ▗▘   ",
    "▗▘ ▌  ",
    "▀▀▀▛▀ ",
    "   ▘  ",
    "      "
};

const char *saturno_7lines[] = {
    "     ",
    " ▌   ",
    "▀▛▘  ",
    " ▀▀▖ ",
    "  ▗▘ ",
    "  ▘  ",
    "     "   
};

const char *marte_7lines[] = {
    "    ",
    "▗▚  ",
    "▘▌▘ ",
    "▞▀▖ ",
    "▌ ▌ ",
    "▝▀  ",
    "    "
};

const char *cauda_draconis_7lines[] = {
    "      ",    
    "▞▚ ▞▚ ",
    " ▞ ▝▖ ",
    "▐   ▐ ",
    " ▚▄▄▘ ",
    "      ",
    "      "
};

const char *caput_draconis_7lines[] = {
    "      ",
    " ▞▀▀▖ ",
    "▝▖  ▞ ",
    " ▐ ▞  ",
    "▚▞ ▚▞ ",
    "      ",
    "      "
};


const char *fortuna_7lines[] = {
    "       ",
    " ▟▀▀▀▄ ",
    "▐ ▀▄▀ ▌",
    "▝▄▀ ▀▄▘",
    " ▝▀▀▀  ",
    "       ",
    "       "
};


const char *sagittarius_[] = {
    "▗▚  ",
    "▘▌▘ ",
    "▄▙▖ ",
    " ▌  ",
    "    "
};

const char *taurus_[] = {
    "▝▖  ▞ ",
    " ▞▀▀▖ ",
    "▐   ▐ ",
    " ▚▄▄▘ ",
    "      "
};


const char *aries_[] = {
    "       ",
    "▞▀▖▞▀▖ ",
    "  ▐    ",
    "  ▐    ",
    "       "
};

const char *gemini_[] = {
    "▄▄▄▄▖ ",
    " ▌ ▌  ",
    " ▌ ▌  ",
    "▄▙▄▙▖ ",
    "      "
};

const char *leo_[] = {
    " ▞▀▀▖ ",
    "▞▚  ▞ ",
    "▚▞ ▐  ",
    "    ▚ ",
    "      "
};


const char *pisces_[] = {
    "▝▖  ▞ ",
    "▗▟▄▟▄ ",
    " ▞ ▝▖ ",
    "▝   ▝ ",
    "      "
};


const char *aquarius_[] = {
    "      ",
    "▞▚▞▚▞ ",
    "      ",
    "▞▚▞▚▞ ",
    "      "
};

const char *cancer_[] = {
    "      ",
    "▞▜▀▀  ",
    "▚▞ ▞▚ ",
    " ▄▄▙▞ ",
    "      "
};

const char *libra_[] = {
    "     ",
    " ▞▚  ",
    "▀▀▀▀ ",
    "▀▀▀▀ ",
    "     "
};

const char *scorpio_[] = {
    "     ",
    "▛▚▀▖ ",
    "▌▐ ▌ ",
    "▘▝ ▚ ",
    "     "
};

const char *virgo_[] = {
    "      ",
    "▛▚▀▞▚ ",
    "▌▐ ▌▞ ",
    "▘▝ ▜  ",
    "      "
};

const char *capricorn_[] = {
    "      ",
    "▚▗▜▞▚ ",
    " ▌ ▚▞ ",
    "   ▞  ",
    "      "
};

     
WINDOW *shadow_bar, *bar_win;
int msg_start_x = 0;
int espaco_remanescente = 0;  
     

const char *LOGO[] = {
    "              ▖  ▖        ▖ ▖▄▖▖▖TM           ",
    "              ▛▖▞▌▛▌▛▘▛▘█▌▛▖▌▌▌▚▘             ",
    "              ▌▝ ▌▙▌▌ ▙▖▙▖▌▝▌▙▌▌▌             ",
    "                                              ",
    " ▄▄▄        ██████ ▄▄▄█████▓ ██▀███   ▒█████  ",
    "▒████▄    ▒██    ▒ ▓  ██▒ ▓▒▓██ ▒ ██▒▒██▒  ██▒",
    "▒██  ▀█▄  ░ ▓██▄   ▒ ▓██░ ▒░▓██ ░▄█ ▒▒██░  ██▒",
    "░██▄▄▄▄██   ▒   ██▒░ ▓██▓ ░ ▒██▀▀█▄  ▒██   ██░",
    " ▓█   ▓██▒▒██████▒▒  ▒██▒ ░ ░██▓ ▒██▒░ ████▓▒░",
    " ▒▒   ▓▒█░▒ ▒▓▒ ▒ ░  ▒ ░░   ░ ▒▓ ░▒▓░░ ▒░▒░▒░ ",
    "  ▒   ▒▒ ░░ ░▒  ░ ░    ░      ░▒ ░ ▒░  ░ ▒ ▒░ ",
    "  ░   ▒   ░  ░  ░    ░        ░░   ░ ░ ░ ░ ▒  ",
    "      ░  ░      ░              ░         ░ ░  "
};


// Copia um arquivo sobrescrevendo o destino (usado para o backup .bak antes de migrar)
static bool copy_file_overwrite(const char *src_path, const char *dst_path) {
    FILE *src = fopen(src_path, "rb");
    if (!src) return false;

    FILE *dst = fopen(dst_path, "wb");
    if (!dst) {
        fclose(src);
        return false;
    }

    char buf[1024];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        fwrite(buf, 1, n, dst);
    }

    fclose(src);
    fclose(dst);
    return true;
}


// // Cria diretórios recursivamente (equivalente a mkdir -p)
// static void mkdir_p(const char *dir) {
//     char tmp[512];
//     char *p = NULL;
//     size_t len;

//     snprintf(tmp, sizeof(tmp), "%s", dir);
//     len = strlen(tmp);
//     if (len > 0 && tmp[len - 1] == '/') {
//         tmp[len - 1] = '\0';
//     }
//     for (p = tmp + 1; *p; p++) {
//         if (*p == '/') {
//             *p = '\0';
//             mkdir(tmp, 0755);
//             *p = '/';
//         }
//     }
//     mkdir(tmp, 0755);
// }



// Cria diretórios recursivamente (equivalente a mkdir -p)
static void mkdir_p(const char *dir) {
    char tmp[512];
    char *p = NULL;
    size_t len;

    snprintf(tmp, sizeof(tmp), "%s", dir);
    len = strlen(tmp);
    if (len > 0 && IS_PATH_SEP(tmp[len - 1])) {
        tmp[len - 1] = '\0';
    }

    p = tmp + 1;
#ifdef _WIN32
    // Pula a letra da unidade no Windows (ex.: "C:\Users\...") para não tentar criar "C:"
    if (len >= 3 && isalpha((unsigned char)tmp[0]) && tmp[1] == ':' && IS_PATH_SEP(tmp[2])) {
        p = tmp + 3;
    }
#endif

    for (; *p; p++) {
        if (IS_PATH_SEP(*p)) {
            char orig = *p;
            *p = '\0';
            MAKE_DIR(tmp);
            *p = orig;
        }
    }
    MAKE_DIR(tmp);
}


// Copia um arquivo binário ou texto se o destino ainda não existir
static bool copy_file_if_missing(const char *src_path, const char *dst_path) {
    if (access(dst_path, F_OK) == 0) {
        return true; // Já existe, preserva o arquivo do usuário
    }

    FILE *src = fopen(src_path, "rb");
    if (!src) return false;

    FILE *dst = fopen(dst_path, "wb");
    if (!dst) {
        fclose(src);
        return false;
    }

    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        fwrite(buf, 1, n, dst);
    }

    fclose(src);
    fclose(dst);
    return true;
}


// Cria ou atualiza um link simbólico apontando para o arquivo mestre (APP_DATADIR ou local)
// static void update_symlink_asset(const char *src_path, const char *dst_path) {
//     char abs_src[1024];
//     // Converte src_path para caminho absoluto (essencial se estiver rodando ./astro na pasta local)
//     if (realpath(src_path, abs_src) == NULL) {
//         return;
//     }

//     // Remove arquivo físico antigo ou link quebrado caso exista no destino
//     unlink(dst_path);

//     // Cria o novo link simbólico atualizado
//     if (symlink(abs_src, dst_path) != 0) {
//         // Fallback: se o sistema de arquivos não suportar symlinks, copia o arquivo
//         copy_file_overwrite(abs_src, dst_path);
//     }
// }

// Cria ou atualiza um link simbólico (POSIX) ou copia o arquivo atualizado (Windows)
static void update_symlink_asset(const char *src_path, const char *dst_path) {
#ifdef _WIN32
    char abs_src[MAX_PATH];
    if (_fullpath(abs_src, src_path, sizeof(abs_src)) == NULL) {
        return;
    }
    _unlink(dst_path);
    copy_file_overwrite(abs_src, dst_path);
#else
    char abs_src[PATH_MAX];
    // Converte src_path para caminho absoluto (essencial se estiver rodando ./astro na pasta local)
    if (realpath(src_path, abs_src) == NULL) {
        return;
    }

    // Remove arquivo físico antigo ou link quebrado caso exista no destino
    unlink(dst_path);

    // Cria o novo link simbólico atualizado
    if (symlink(abs_src, dst_path) != 0) {
        // Fallback: se o sistema de arquivos não suportar symlinks, copia o arquivo
        copy_file_overwrite(abs_src, dst_path);
    }
#endif
}


static int get_db_user_version(sqlite3 *db) {
    sqlite3_stmt *stmt = NULL;
    int version = 0;
    if (sqlite3_prepare_v2(db, "PRAGMA user_version;", -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            version = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }
    return version;
}


// Localiza um arquivo base procurando primeiro em APP_DATADIR (/usr/share) e depois localmente
// static const char *resolve_asset_path(const char *rel_path, char *out_buf, size_t buf_size) {
//     snprintf(out_buf, buf_size, "%s/%s", APP_DATADIR, rel_path);
//     if (access(out_buf, F_OK) == 0) return out_buf;

//     snprintf(out_buf, buf_size, "%s", rel_path);
//     if (access(out_buf, F_OK) == 0) return out_buf;

//     snprintf(out_buf, buf_size, "assets/%s", rel_path);
//     if (access(out_buf, F_OK) == 0) return out_buf;

//     return NULL;
// }

// Localiza um arquivo base procurando em APP_DATADIR, na pasta do executável (Windows) e localmente
static const char *resolve_asset_path(const char *rel_path, char *out_buf, size_t buf_size) {
    snprintf(out_buf, buf_size, "%s/%s", APP_DATADIR, rel_path);
    if (access(out_buf, F_OK) == 0) return out_buf;

#ifdef _WIN32
    // Procura relativo ao diretório onde astro.exe está instalado
    char exe_path[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exe_path, sizeof(exe_path));
    if (len > 0 && len < sizeof(exe_path)) {
        char *last_sep = strrchr(exe_path, '\\');
        if (!last_sep) last_sep = strrchr(exe_path, '/');
        if (last_sep) {
            *last_sep = '\0';
            snprintf(out_buf, buf_size, "%s/%s", exe_path, rel_path);
            if (access(out_buf, F_OK) == 0) return out_buf;
        }
    }
#endif

    snprintf(out_buf, buf_size, "%s", rel_path);
    if (access(out_buf, F_OK) == 0) return out_buf;

    snprintf(out_buf, buf_size, "assets/%s", rel_path);
    if (access(out_buf, F_OK) == 0) return out_buf;

    out_buf[0] = '\0';
    return NULL;
}



// Cria e estrutura o banco SQLite executando o arquivo .sql via API C
static void ensure_database_initialized(const char *db_path) {
    struct stat st;
    if (stat(db_path, &st) == 0 && st.st_size > 0) {
        return; 
    }

    char sql_path[512];
    if (!resolve_asset_path("astro.db.sql", sql_path, sizeof(sql_path))) {
        fprintf(stderr, "[ERRO DB] astro.db.sql nao encontrado! APP_DATADIR = '%s'\n", APP_DATADIR);
        return;
    }

    FILE *fp = fopen(sql_path, "rb");
    if (!fp) {
        fprintf(stderr, "[ERRO DB] Nao foi possivel abrir %s\n", sql_path);
        return;
    }

    fseek(fp, 0, SEEK_END);
    long fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (fsize <= 0) {
        fclose(fp);
        return;
    }

    char *sql_buf = (char *)malloc((size_t)fsize + 1);
    if (!sql_buf) {
        fclose(fp);
        return;
    }

    size_t n = fread(sql_buf, 1, (size_t)fsize, fp);
    sql_buf[n] = '\0';
    fclose(fp);

    // Ignora BOM UTF-8 caso o arquivo tenha sido salvo com assinatura
    const char *sql_start = sql_buf;
    if (n >= 3 && (unsigned char)sql_buf[0] == 0xEF &&
                  (unsigned char)sql_buf[1] == 0xBB &&
                  (unsigned char)sql_buf[2] == 0xBF) {
        sql_start += 3;
    }

    sqlite3 *db = NULL;
    if (sqlite3_open(db_path, &db) == SQLITE_OK) {
        // Registra a collation customizada GLOBAL_SEM_ACENTO antes de rodar o .sql!
        configurar_banco(db);

        char *err_msg = NULL;
        if (sqlite3_exec(db, sql_start, NULL, NULL, &err_msg) != SQLITE_OK) {
            fprintf(stderr, "[ERRO SQLITE] Falha ao executar %s: %s\n", sql_path, err_msg);
            sqlite3_free(err_msg);
        }
        sqlite3_close(db);
    } else {
        fprintf(stderr, "[ERRO SQLITE] Falha ao abrir %s: %s\n", db_path, sqlite3_errmsg(db));
    }

    free(sql_buf);
}


#ifdef _WIN32
static void ensure_windows_start_menu_shortcut(void) {
    const char *appdata = getenv("APPDATA");
    if (!appdata || appdata[0] == '\0') return;

    char lnk_path[MAX_PATH];
    snprintf(lnk_path, sizeof(lnk_path), "%s\\Microsoft\\Windows\\Start Menu\\Programs\\MorceNOX Astro.lnk", appdata);

    // Se o atalho já existe, não recria
    if (access(lnk_path, F_OK) == 0) return;

    char exe_path[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exe_path, sizeof(exe_path));
    if (len == 0 || len >= sizeof(exe_path)) return;

    char work_dir[MAX_PATH];
    strncpy(work_dir, exe_path, sizeof(work_dir) - 1);
    work_dir[sizeof(work_dir) - 1] = '\0';
    char *sep = strrchr(work_dir, '\\');
    if (sep) *sep = '\0';

    char cmd[2048];
    snprintf(cmd, sizeof(cmd),
        "powershell -NoProfile -NonInteractive -WindowStyle Hidden -Command \""
        "$ws = New-Object -ComObject WScript.Shell; "
        "$s = $ws.CreateShortcut('%s'); "
        "$s.TargetPath = '%s'; "
        "$s.WorkingDirectory = '%s'; "
        "$s.IconLocation = '%s,0'; "
        "$s.Description = 'Traditional Astrology calculation engine and TUI'; "
        "$s.Save()\"",
        lnk_path, exe_path, work_dir, exe_path);

    system(cmd);
}
#endif


// Prepara toda a estrutura ~/.config/MorceNOX-Astro na primeira execução
void ensure_user_environment(const char *config_dir) {
    char sub_dir[512];
    char src_path[512];
    char dst_path[512];

    mkdir_p(config_dir);

    snprintf(sub_dir, sizeof(sub_dir), "%s/export", config_dir);
    mkdir_p(sub_dir);

    // Copia o .env padrão (procura default.env em APP_DATADIR ou .env local)
    snprintf(dst_path, sizeof(dst_path), "%s/.env", config_dir);
    if (resolve_asset_path("default.env", src_path, sizeof(src_path)) ||
        resolve_asset_path(".env", src_path, sizeof(src_path))) {
        copy_file_if_missing(src_path, dst_path);
    }

    // Copia os arquivos de Ajuda e Tópicos Técnicos
    const char *text_files[] = {"help_en.txt", "topics_en.txt", "help_pt.txt", "topics_pt.txt", "help_es.txt", "topics_es.txt"};
    for (int i = 0; i < 6; i++) {
        if (resolve_asset_path(text_files[i], src_path, sizeof(src_path))) {
            snprintf(dst_path, sizeof(dst_path), "%s/%s", config_dir, text_files[i]);
            update_symlink_asset(src_path, dst_path);
        }
    }

    // Cria out_v1/ e copia timezone21.bin e country21.bin
    snprintf(sub_dir, sizeof(sub_dir), "%s/out_v1", config_dir);
    mkdir_p(sub_dir);

    // const char *zd_files[] = {"timezone21.bin", "country21.bin"};
    // for (int i = 0; i < 2; i++) {
    //     char rel[256];
    //     // Tenta primeiro database/out_v1/... e depois database/...
    //     snprintf(rel, sizeof(rel), "database/out_v1/%s", zd_files[i]);
    //     if (!resolve_asset_path(rel, src_path, sizeof(src_path))) {
    //         snprintf(rel, sizeof(rel), "database/%s", zd_files[i]);
    //         resolve_asset_path(rel, src_path, sizeof(src_path));
    //     }

    //     if (src_path[0] != '\0') {
    //         snprintf(dst_path, sizeof(dst_path), "%s/out_v1/%s", config_dir, zd_files[i]);
    //         copy_file_if_missing(src_path, dst_path);
    //     }
    // }

    const char *zd_files[] = {"timezone21.bin", "country21.bin"};
    for (int i = 0; i < 2; i++) {
        char rel[256];
        const char *found = NULL;

        snprintf(rel, sizeof(rel), "database/out_v1/%s", zd_files[i]);
        found = resolve_asset_path(rel, src_path, sizeof(src_path));
        if (!found) {
            snprintf(rel, sizeof(rel), "database/%s", zd_files[i]);
            found = resolve_asset_path(rel, src_path, sizeof(src_path));
        }

        if (found) {
            snprintf(dst_path, sizeof(dst_path), "%s/out_v1/%s", config_dir, zd_files[i]);
            copy_file_if_missing(found, dst_path);
        }
    }

#ifdef _WIN32
    ensure_windows_start_menu_shortcut();
#endif
}


// Executa migrações SQL incrementais (migrations/002.sql, 003.sql...) preservando dados do usuário
void run_database_migrations(const char *db_path) {
    sqlite3 *db = NULL;
    if (sqlite3_open(db_path, &db) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return;
    }

    int current_ver = get_db_user_version(db);
    if (current_ver >= CURRENT_DB_SCHEMA_VERSION) {
        sqlite3_close(db);
        return;
    }

    // Cria backup preventivo antes de aplicar alterações no esquema
    char backup_path[512];
    snprintf(backup_path, sizeof(backup_path), "%s.bak", db_path);
    copy_file_overwrite(db_path, backup_path);

    configurar_banco(db);

    for (int v = current_ver + 1; v <= CURRENT_DB_SCHEMA_VERSION; v++) {
        char rel_mig[128];
        char full_mig_path[512];
        snprintf(rel_mig, sizeof(rel_mig), "migrations/%03d.sql", v);

        if (!resolve_asset_path(rel_mig, full_mig_path, sizeof(full_mig_path))) {
            continue;
        }

        FILE *fp = fopen(full_mig_path, "rb");
        if (!fp) continue;

        fseek(fp, 0, SEEK_END);
        long fsize = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        if (fsize <= 0) {
            fclose(fp);
            continue;
        }

        char *sql_buf = (char *)malloc((size_t)fsize + 1);
        if (!sql_buf) {
            fclose(fp);
            break;
        }

        size_t n = fread(sql_buf, 1, (size_t)fsize, fp);
        sql_buf[n] = '\0';
        fclose(fp);

        // Ignora BOM UTF-8 se houver
        const char *sql_start = sql_buf;
        if (n >= 3 && (unsigned char)sql_buf[0] == 0xEF &&
                      (unsigned char)sql_buf[1] == 0xBB &&
                      (unsigned char)sql_buf[2] == 0xBF) {
            sql_start += 3;
        }

        char *err_msg = NULL;
        sqlite3_exec(db, "BEGIN TRANSACTION;", NULL, NULL, NULL);

        if (sqlite3_exec(db, sql_start, NULL, NULL, &err_msg) == SQLITE_OK) {
            char pragma_cmd[128];
            snprintf(pragma_cmd, sizeof(pragma_cmd), "PRAGMA user_version = %d;", v);
            sqlite3_exec(db, pragma_cmd, NULL, NULL, NULL);
            sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);

            reconstruir_indice_cidades(db);
            save_ram_to_disk(db);

        } else {
            fprintf(stderr, "[MIGRATION ERROR v%d] %s\n", v, err_msg);
            sqlite3_free(err_msg);
            sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
            free(sql_buf);
            break;
        }

        //compactar_e_otimizar_banco(global_db);
        //save_ram_to_disk(global_db);
        
        free(sql_buf);
    }

    sqlite3_close(db);
}








typedef enum {
    DATA_VALIDA = 0,
    ERRO_BISSEXTO_GREGORIANO, // Ex: 29/02/1900 em país já gregoriano
    ERRO_DIA_SUPRIMIDO_REFORMA // Ex: 10/10/1582 em país católico ou 10/09/1752 em Londres
} StatusValidacaoData;

StatusValidacaoData validar_data_com_localidade(int ano, int mes, int dia, int corte_aaaammdd, int modo_calendar) {
    int gregflag = determinar_calendario_swe(ano, mes, dia, modo_calendar, corte_aaaammdd);

    // 1. Valida 29 de fevereiro com o calendário real daquela localidade
    if (mes == 2 && dia == 29) {
        bool bissexto = (gregflag == SE_JUL_CAL)
            ? (ano % 4 == 0)
            : ((ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0));

        if (!bissexto) {
            return ERRO_BISSEXTO_GREGORIANO;
        }
    }

    // 2. Valida o "buraco" da reforma (apenas no modo automático)
    // Como a reforma sempre pulou de 10 a 13 dias, qualquer data no calendário Gregoriano
    // dentro dos primeiros dias do corte cujo equivalente juliano ainda estava no passado
    // (ou vice-versa) pode ser detectada via Swiss Ephemeris:
    if (modo_calendar == CAL_AUTO) {
        double jd = swe_julday(ano, mes, dia, 12.0, gregflag);
        // Converte de volta no calendário que deveria estar vigente naquele JD
        double corte_jd = corte_aaaammdd_para_jd(corte_aaaammdd);
        int flag_real_no_jd = (jd < corte_jd) ? SE_JUL_CAL : SE_GREG_CAL;

        if (flag_real_no_jd != gregflag) {
            return ERRO_DIA_SUPRIMIDO_REFORMA;
        }
    }

    return DATA_VALIDA;
}













void set_data() {
    desativar_arrasto_mouse();

    char chart_name[100];
    char location[100];
    char country_code[10];

    //int calendar_mode = select_calendar_mode();
    //if (calendar_mode < 0) return;
    int calendar_mode = CAL_AUTO;

    DataNascimento dt;
    DateEdition ed = select_chart_date(calendar_mode);

    if (!ed.changed || ed.changed < 0) {
        ativar_arrasto_mouse();
        flushinp();
        return;
    }

    char city_bkp[100];
    char country_bkp[100];
    char state_bkp[100];
    char county_bkp[100];
    char tz_iana_bkp[100];
    double tz_offset_bkp = TZ_OFFSET;
    strncpy(city_bkp, CITY, 100);
    strncpy(country_bkp, COUNTRY, 100);
    strncpy(state_bkp, STATE, 100);
    strncpy(county_bkp, COUNTY, 100);
    strncpy(tz_iana_bkp, TZ_IANA, 100);
    int yy_bkp = YY;
    int mm_bkp = MM;
    int dd_bkp = DD;
    int hh_bkp = HH;
    int min_bkp = MIN;
    int sec_bkp = SEC;
    int gender_bkp = GENDER;



    dt = ed.date;

    YY = dt.ano;
    MM = dt.mes;
    DD = dt.dia;

    Hora hr;
    HoraEdition ed_h = selecionar_hora();

    if (!ed_h.changed) {
        ativar_arrasto_mouse();
        flushinp();
        return;
    }

    hr = ed_h.hora;

    HH = hr.hora;
    MIN = hr.min;
    SEC = hr.sec;

    int gender_id = select_gender();
    if (!gender_id) {
        ativar_arrasto_mouse();
        flushinp();
        return;
    }

    GENDER = gender_id;

    double lat = 0.0, lon = 0.0, elev = 0.0;
    
    bool cont = true;
    bool found_city = false;

    while (cont) {
        found_city = load_city_coordinates(CITY, COUNTRY, STATE, COUNTY, TZ_IANA, &TZ_OFFSET, &lat, &lon, &elev);

        touchwin(stdscr);
        wnoutrefresh(stdscr);
        touchwin(shadow_bar);
        wnoutrefresh(shadow_bar);
        touchwin(bar_win);
        wnoutrefresh(bar_win);
        doupdate();

        if (!found_city) {
            if (show_confirm_yesno(_("Location not found!"), _("Do you want to search for location again?"))) {
                cont = true;
                continue;
            }
            else {
                cont = false;

                touchwin(stdscr);
                wnoutrefresh(stdscr);
                touchwin(shadow_bar);
                wnoutrefresh(shadow_bar);
                touchwin(bar_win);
                wnoutrefresh(bar_win);
                doupdate();
            }
        } else {
            cont = false;
        }
    }
    if (!found_city) {
        
        if (show_confirm_yesno(_("To continue you have to enter the coordinates or restart the operation."), _("Do you want to enter the coordinates of the location?"))) {

            USAR_COORDENADAS = true;

            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_bar);
            wnoutrefresh(shadow_bar);
            touchwin(bar_win);
            wnoutrefresh(bar_win);
            doupdate();
            
            GrausEdition ed_lon = set_lon();
            touchwin(stdscr);
            wnoutrefresh(stdscr);
            touchwin(shadow_bar);
            wnoutrefresh(shadow_bar);
            touchwin(bar_win);
            wnoutrefresh(bar_win);
            doupdate();

            if (ed_lon.changed) {
                GrausEdition ed_lat = set_lat();

                touchwin(stdscr);
                wnoutrefresh(stdscr);
                touchwin(shadow_bar);
                wnoutrefresh(shadow_bar);
                touchwin(bar_win);
                wnoutrefresh(bar_win);
                doupdate();
                
                if (ed_lat.changed) {                    
                                       
                    lat = get_decimal_degrees(ed_lat.grau);
                    lon = get_decimal_degrees(ed_lon.grau);

                    ZoneDetect *cdtz = ZDOpenDatabase(ZD_DATABASE_TIMEZONE_PATH);
                    if (cdtz) {
                        char *fuso_detectado = ZDHelperSimpleLookupString(cdtz, lat, lon);                       
                                              
                        snprintf(TZ_IANA, sizeof(TZ_IANA), "%s", fuso_detectado);
                        snprintf(CITY, 100, "%s", location);
                        
                        TZ_OFFSET = obter_segundos_gmt_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600;
                        DST_OFFSET = obter_segundos_dst_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600;
                        
                        show_alert_popup(_("Timezone:"), TZ_IANA);
                        ZDHelperSimpleLookupStringFree(fuso_detectado);                     
                    }
                    ZDCloseDatabase(cdtz);

                    ZoneDetect *cdc = ZDOpenDatabase(ZD_DATABASE_COUNTRY_PATH);
                    if (cdc) {
                        char *pais_detectado = ZDHelperSimpleLookupString(cdc, lat, lon);                       
                                              
                        if (pais_detectado){
                            snprintf(COUNTRY, sizeof(COUNTRY), "%s", pais_detectado);
                            get_country_code(pais_detectado, country_code);
                        }
                        else {
                            show_alert_popup(_("Country not found!"), _("Please, verify the coordinates!"));

                            strncpy(CITY, city_bkp, 100);
                            strncpy(COUNTRY, country_bkp, 100);
                            strncpy(STATE, state_bkp, 100);
                            strncpy(COUNTY, county_bkp, 100);
                            strncpy(TZ_IANA, tz_iana_bkp, 100);
                            TZ_OFFSET = tz_offset_bkp;
                            YY = yy_bkp;
                            MM = mm_bkp;
                            DD = dd_bkp;
                            HH = hh_bkp;
                            MIN = min_bkp;
                            SEC = sec_bkp;
                            GENDER = gender_bkp;
                            snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));

                            ZDHelperSimpleLookupStringFree(pais_detectado);
                            ZDCloseDatabase(cdc);

                            ativar_arrasto_mouse();
                            flushinp();

                            return;
                        }
                        show_alert_popup(_("Country:"), COUNTRY);
                        ZDHelperSimpleLookupStringFree(pais_detectado);               
                    }
                    ZDCloseDatabase(cdc);

                    CidadeVizinha viz = {0};

                    if (get_data_from_nearest_city(lat, lon, country_code, &viz)) {
                        snprintf(STATE, sizeof(STATE), "%s", viz.state);
                        ELEV = viz.elev;

                        char elev_str[20];
                        snprintf(elev_str, 20, "%8.2f", ELEV);
                        show_alert_popup(_("State:"), STATE);
                        show_alert_popup(_("Elevation:"), elev_str);

                        set_elevation();
                    }

                    set_location_name(location, sizeof(location));
                    touchwin(stdscr);
                    wnoutrefresh(stdscr);
                    touchwin(shadow_bar);
                    wnoutrefresh(shadow_bar);
                    touchwin(bar_win);
                    wnoutrefresh(bar_win);
                    doupdate();



                    int corte = obter_corte_gregoriano_por_tz(TZ_IANA);
                    int gregflag = determinar_calendario_swe(YY, MM, DD, CAL_AUTO, corte);

                    if (MM == 2 && DD == 29) {
                        bool bissexto = (gregflag == SE_JUL_CAL)
                            ? (YY % 4 == 0)
                            : ((YY % 4 == 0 && YY % 100 != 0) || (YY % 400 == 0));
                
                        while ((MM == 2 && DD == 29) && !bissexto) {
                            if (!show_confirm_yesno_win(bar_win, shadow_bar, _("Select the date again?"), _("The chosen year is not a leap year!"))) {
                                                                                               
                                touchwin(stdscr);
                                wnoutrefresh(stdscr);
                                doupdate();

                                touchwin(shadow_bar);
                                wnoutrefresh(shadow_bar);
                                touchwin(bar_win);
                                wnoutrefresh(bar_win);
                                doupdate(); 

                                strncpy(CITY, city_bkp, 100);
                                strncpy(COUNTRY, country_bkp, 100);
                                strncpy(STATE, state_bkp, 100);
                                strncpy(COUNTY, county_bkp, 100);
                                strncpy(TZ_IANA, tz_iana_bkp, 100);
                                TZ_OFFSET = tz_offset_bkp;
                                YY = yy_bkp;
                                MM = mm_bkp;
                                DD = dd_bkp;
                                HH = hh_bkp;
                                MIN = min_bkp;
                                SEC = sec_bkp;
                                GENDER = gender_bkp;
                                snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));
            
                                return;
                            }
                            gregflag = determinar_calendario_swe(YY, MM, DD, CAL_AUTO, corte);
                            ed = select_chart_date(gregflag == SE_GREG_CAL ? CAL_GREGORIANO : CAL_JULIANO);
                            if (ed.changed < 0) {
                                strncpy(CITY, city_bkp, 100);
                                strncpy(COUNTRY, country_bkp, 100);
                                strncpy(STATE, state_bkp, 100);
                                strncpy(COUNTY, county_bkp, 100);
                                strncpy(TZ_IANA, tz_iana_bkp, 100);
                                TZ_OFFSET = tz_offset_bkp;
                                YY = yy_bkp;
                                MM = mm_bkp;
                                DD = dd_bkp;
                                HH = hh_bkp;
                                MIN = min_bkp;
                                SEC = sec_bkp;
                                GENDER = gender_bkp;
                                snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));

                                touchwin(stdscr);
                                wnoutrefresh(stdscr);
                                doupdate();
                                
                                touchwin(shadow_bar);
                                wnoutrefresh(shadow_bar);
                                touchwin(bar_win);
                                wnoutrefresh(bar_win);
                                doupdate(); 
            
                                return;
                            }
                            if (ed.changed) {
                                dt = ed.date;

                                DD = dt.dia;
                                MM = dt.mes;
                                YY = dt.ano;

                                bissexto = (gregflag == SE_JUL_CAL)
                                            ? (YY % 4 == 0)
                                            : ((YY % 4 == 0 && YY % 100 != 0) || (YY % 400 == 0));
                            }
                        }
                    }
                    if (calendar_mode == CAL_AUTO) {
                        double jd = swe_julday(YY, MM, DD, 12.0, gregflag);                        
                        double corte_jd = corte_aaaammdd_para_jd(corte);
                        int flag_real_no_jd = (jd < corte_jd) ? SE_JUL_CAL : SE_GREG_CAL;
                
                        while (flag_real_no_jd != gregflag) {
                            if (!show_confirm_yesno_win(bar_win, shadow_bar, _("Select the date again?"), _("Invalid date! (It was suppressed during calendar transition)"))) {
                                
                                touchwin(stdscr);
                                wnoutrefresh(stdscr);
                                doupdate();
                                
                                touchwin(shadow_bar);
                                wnoutrefresh(shadow_bar);
                                touchwin(bar_win);
                                wnoutrefresh(bar_win);

                                doupdate();

                                strncpy(CITY, city_bkp, 100);
                                strncpy(COUNTRY, country_bkp, 100);
                                strncpy(STATE, state_bkp, 100);
                                strncpy(COUNTY, county_bkp, 100);
                                strncpy(TZ_IANA, tz_iana_bkp, 100);
                                TZ_OFFSET = tz_offset_bkp;
                                YY = yy_bkp;
                                MM = mm_bkp;
                                DD = dd_bkp;
                                HH = hh_bkp;
                                MIN = min_bkp;
                                SEC = sec_bkp;
                                GENDER = gender_bkp;
                                snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));
            
                                return;
                            }
                            ed = select_chart_date(gregflag == SE_GREG_CAL ? CAL_GREGORIANO : CAL_JULIANO);
                            if (ed.changed < 0) {
                                strncpy(CITY, city_bkp, 100);
                                strncpy(COUNTRY, country_bkp, 100);
                                strncpy(STATE, state_bkp, 100);
                                strncpy(COUNTY, county_bkp, 100);
                                strncpy(TZ_IANA, tz_iana_bkp, 100);
                                TZ_OFFSET = tz_offset_bkp;
                                YY = yy_bkp;
                                MM = mm_bkp;
                                DD = dd_bkp;
                                HH = hh_bkp;
                                MIN = min_bkp;
                                SEC = sec_bkp;
                                GENDER = gender_bkp;
                                snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));

                                touchwin(stdscr);
                                wnoutrefresh(stdscr);
                                touchwin(shadow_bar);
                                wnoutrefresh(shadow_bar);
                                touchwin(bar_win);
                                wnoutrefresh(bar_win);
                                doupdate(); 
            
                                return;
                            }
                            if (ed.changed) {
                                dt = ed.date;

                                DD = dt.dia;
                                MM = dt.mes;
                                YY = dt.ano;
                            
                                jd = swe_julday(YY, MM, DD, 12.0, gregflag);                        
                                corte_jd = corte_aaaammdd_para_jd(corte);
                                flag_real_no_jd = (jd < corte_jd) ? SE_JUL_CAL : SE_GREG_CAL;
                            }
                        }
                    }

    
                    set_chart_name(chart_name, sizeof(chart_name));

                    touchwin(stdscr);
                    wnoutrefresh(stdscr);
                    doupdate();
                    
                    touchwin(shadow_bar);
                    wnoutrefresh(shadow_bar);
                    touchwin(bar_win);
                    wnoutrefresh(bar_win);
                    doupdate();   

                    snprintf(CITY, sizeof(CITY), "%s", location);
                    snprintf(CHART_NAME, sizeof(CHART_NAME), "%s", chart_name);                  
                    LAT = lat;
                    LON = lon;


                    call_chart();


                } else {
                    strncpy(CITY, city_bkp, 100);
                    strncpy(COUNTRY, country_bkp, 100);
                    strncpy(STATE, state_bkp, 100);
                    strncpy(COUNTY, county_bkp, 100);
                    strncpy(TZ_IANA, tz_iana_bkp, 100);
                    TZ_OFFSET = tz_offset_bkp;
                    YY = yy_bkp;
                    MM = mm_bkp;
                    DD = dd_bkp;
                    HH = hh_bkp;
                    MIN = min_bkp;
                    SEC = sec_bkp;
                    GENDER = gender_bkp;
                    snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));
        
                }
            } else {
                strncpy(CITY, city_bkp, 100);
                strncpy(COUNTRY, country_bkp, 100);
                strncpy(STATE, state_bkp, 100);
                strncpy(COUNTY, county_bkp, 100);
                strncpy(TZ_IANA, tz_iana_bkp, 100);
                TZ_OFFSET = tz_offset_bkp;
                YY = yy_bkp;
                MM = mm_bkp;
                DD = dd_bkp;
                HH = hh_bkp;
                MIN = min_bkp;
                SEC = sec_bkp;
                GENDER = gender_bkp;
                snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));
            }
        } 
        else {
            strncpy(CITY, city_bkp, 100);
            strncpy(COUNTRY, country_bkp, 100);
            strncpy(STATE, state_bkp, 100);
            strncpy(COUNTY, county_bkp, 100);
            strncpy(TZ_IANA, tz_iana_bkp, 100);
            TZ_OFFSET = tz_offset_bkp;
            YY = yy_bkp;
            MM = mm_bkp;
            DD = dd_bkp;
            HH = hh_bkp;
            MIN = min_bkp;
            SEC = sec_bkp;
            GENDER = gender_bkp;
            snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));
        }                    
        
       
    }
    else {
        int corte = obter_corte_gregoriano_por_tz(TZ_IANA);
        int gregflag = determinar_calendario_swe(YY, MM, DD, CAL_AUTO, corte);

        if (MM == 2 && DD == 29) {
            bool bissexto = (gregflag == SE_JUL_CAL)
                ? (YY % 4 == 0)
                : ((YY % 4 == 0 && YY % 100 != 0) || (YY % 400 == 0));
    
            while ((MM == 2 && DD == 29) && !bissexto) {
                if (!show_confirm_yesno_win(bar_win, shadow_bar, _("Select the date again?"), _("The chosen year is not a leap year!"))) {
                    
                    touchwin(stdscr);
                    wnoutrefresh(stdscr);
                    doupdate();
                    
                    touchwin(shadow_bar);
                    wnoutrefresh(shadow_bar);
                    touchwin(bar_win);
                    wnoutrefresh(bar_win);
                    doupdate();

                    strncpy(CITY, city_bkp, 100);
                    strncpy(COUNTRY, country_bkp, 100);
                    strncpy(STATE, state_bkp, 100);
                    strncpy(COUNTY, county_bkp, 100);
                    strncpy(TZ_IANA, tz_iana_bkp, 100);
                    TZ_OFFSET = tz_offset_bkp;
                    YY = yy_bkp;
                    MM = mm_bkp;
                    DD = dd_bkp;
                    HH = hh_bkp;
                    MIN = min_bkp;
                    SEC = sec_bkp;
                    GENDER = gender_bkp;
                    snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));

                    return;
                }
                gregflag = determinar_calendario_swe(YY, MM, DD, CAL_AUTO, corte);
                ed = select_chart_date(gregflag == SE_GREG_CAL ? CAL_GREGORIANO : CAL_JULIANO);

                if (ed.changed < 0) {
                    strncpy(CITY, city_bkp, 100);
                    strncpy(COUNTRY, country_bkp, 100);
                    strncpy(STATE, state_bkp, 100);
                    strncpy(COUNTY, county_bkp, 100);
                    strncpy(TZ_IANA, tz_iana_bkp, 100);
                    TZ_OFFSET = tz_offset_bkp;
                    YY = yy_bkp;
                    MM = mm_bkp;
                    DD = dd_bkp;
                    HH = hh_bkp;
                    MIN = min_bkp;
                    SEC = sec_bkp;
                    GENDER = gender_bkp;
                    snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));

                    wclear(stdscr);
                    wrefresh(stdscr);

                    touchwin(stdscr);
                    wnoutrefresh(stdscr);
                    doupdate();
                                
                    touchwin(shadow_bar);
                    wnoutrefresh(shadow_bar);
                    touchwin(bar_win);
                    wnoutrefresh(bar_win);
                    doupdate();

                    return;
                }
                if (ed.changed) {
                    dt = ed.date;

                    DD = dt.dia;
                    MM = dt.mes;
                    YY = dt.ano;

                    bissexto = (gregflag == SE_JUL_CAL)
                                ? (YY % 4 == 0)
                                : ((YY % 4 == 0 && YY % 100 != 0) || (YY % 400 == 0));
                }
            }
        }
        if (calendar_mode == CAL_AUTO) {
            double jd = swe_julday(YY, MM, DD, 12.0, gregflag);                        
            double corte_jd = corte_aaaammdd_para_jd(corte);
            int flag_real_no_jd = (jd < corte_jd) ? SE_JUL_CAL : SE_GREG_CAL;
    
            while (flag_real_no_jd != gregflag) {
                if (!show_confirm_yesno_win(bar_win, shadow_bar, _("Select the date again?"), _("Invalid date! (It was suppressed during calendar transition)"))) {
                    
                    touchwin(stdscr);
                    wnoutrefresh(stdscr);
                    doupdate();
                                
                    touchwin(shadow_bar);
                    wnoutrefresh(shadow_bar);
                    touchwin(bar_win);
                    wnoutrefresh(bar_win);
                    doupdate();

                    strncpy(CITY, city_bkp, 100);
                    strncpy(COUNTRY, country_bkp, 100);
                    strncpy(STATE, state_bkp, 100);
                    strncpy(COUNTY, county_bkp, 100);
                    strncpy(TZ_IANA, tz_iana_bkp, 100);
                    TZ_OFFSET = tz_offset_bkp;
                    YY = yy_bkp;
                    MM = mm_bkp;
                    DD = dd_bkp;
                    HH = hh_bkp;
                    MIN = min_bkp;
                    SEC = sec_bkp;
                    GENDER = gender_bkp;
                    snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));

                    return;
                }
                gregflag = determinar_calendario_swe(YY, MM, DD, CAL_AUTO, corte);
                ed = select_chart_date(gregflag == SE_GREG_CAL ? CAL_GREGORIANO : CAL_JULIANO);

                if (ed.changed < 0) {
                    strncpy(CITY, city_bkp, 100);
                    strncpy(COUNTRY, country_bkp, 100);
                    strncpy(STATE, state_bkp, 100);
                    strncpy(COUNTY, county_bkp, 100);
                    strncpy(TZ_IANA, tz_iana_bkp, 100);
                    TZ_OFFSET = tz_offset_bkp;
                    YY = yy_bkp;
                    MM = mm_bkp;
                    DD = dd_bkp;
                    HH = hh_bkp;
                    MIN = min_bkp;
                    SEC = sec_bkp;
                    GENDER = gender_bkp;
                    snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Data have not been changed."));

                    touchwin(stdscr);
                    wnoutrefresh(stdscr);
                    doupdate();
                                
                    touchwin(shadow_bar);
                    wnoutrefresh(shadow_bar);
                    touchwin(bar_win);
                    wnoutrefresh(bar_win);
                    doupdate();

                    return;
                }
                if (ed.changed) {
                    dt = ed.date;

                    DD = dt.dia;
                    MM = dt.mes;
                    YY = dt.ano;
                
                    jd = swe_julday(YY, MM, DD, 12.0, gregflag);                        
                    corte_jd = corte_aaaammdd_para_jd(corte);
                    flag_real_no_jd = (jd < corte_jd) ? SE_JUL_CAL : SE_GREG_CAL;
                }
            }
        }


        set_chart_name(chart_name, sizeof(chart_name));
        snprintf(CHART_NAME, sizeof(CHART_NAME), "%s", chart_name);

        touchwin(stdscr);
        wnoutrefresh(stdscr);
        doupdate();
                                
        touchwin(shadow_bar);
        wnoutrefresh(shadow_bar);
        touchwin(bar_win);
        wnoutrefresh(bar_win);
        doupdate();

        USAR_COORDENADAS = false;

        LAT = lat;
        LON = lon;
        ELEV = elev;
        TZ_OFFSET = obter_segundos_gmt_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600;
        DST_OFFSET = obter_segundos_dst_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600;
        
        call_chart();

    }

    ativar_arrasto_mouse();
    flushinp();
}


void save_chart() {
    if (USAR_COORDENADAS) {
        if (!save_city()) {
            show_alert_popup(_("City could not be saved!"), _("Chart not saved!"));
            snprintf(MESSAGE, sizeof(MESSAGE), _("Chart not saved!"));
            return;
        }
    }

    sqlite3 *db;
    sqlite3_stmt *stmt_city = NULL;
    sqlite3_stmt *stmt_ram = NULL;
    sqlite3_stmt *stmt_disc = NULL;
    int rc;

    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in save_chart\n");
        return;
    }

    if (!set_chart_name(CHART_NAME, sizeof(CHART_NAME))) {
        snprintf(MESSAGE, sizeof(MESSAGE), _("Chart not saved!"));
        return;
    }                                

    int confirm = show_confirm_yesno(CHART_NAME, _("Are you sure you want to SAVE the chart"));
    if (!confirm) {
        snprintf(MESSAGE, sizeof(MESSAGE), _("Chart not saved!"));
        return;
    }

    // 1. BUSCA O CITY_ID (Rápido, rodando na RAM)
    int city_id = 0;
    const char *sql_city = "SELECT id FROM main.cities WHERE country = ? AND state = ? COLLATE GLOBAL_SEM_ACENTO AND city = ? COLLATE GLOBAL_SEM_ACENTO LIMIT 1;";
    rc = sqlite3_prepare_v2(db, sql_city, -1, &stmt_city, NULL);
    if (rc == SQLITE_OK) {
        sqlite3_bind_text(stmt_city, 1, COUNTRY, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt_city, 2, STATE, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt_city, 3, CITY, -1, SQLITE_STATIC);
        if (sqlite3_step(stmt_city) == SQLITE_ROW) {
            city_id = sqlite3_column_int(stmt_city, 0);
        }
        sqlite3_finalize(stmt_city); // Finaliza imediatamente após usar!
    }

    DST_OFFSET = obter_segundos_dst_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600.0;

    // 2. CONECTA O ARQUIVO FÍSICO DO DISCO (Sem hardcoding)
    char *sql_attach = sqlite3_mprintf("ATTACH DATABASE %Q AS disco;", DB_PATH);
    sqlite3_exec(db, sql_attach, NULL, NULL, NULL);
    sqlite3_free(sql_attach);

    // 3. O TRUQUE: O comando UPSERT Unificado (Serve para INSERT ou UPDATE automaticamente se o nome conflitar)
    const char *sql_upsert_ram = 
        "INSERT INTO main.charts (chart_name, year, month, day, hour, min, sec, dst, tz_offset, country, state, city, dst_offset, gender, city_id) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(chart_name) DO UPDATE SET "
        "year=excluded.year, month=excluded.month, day=excluded.day, hour=excluded.hour, min=excluded.min, sec=excluded.sec, "
        "dst=excluded.dst, tz_offset=excluded.tz_offset, country=excluded.country, state=excluded.state, city=excluded.city, "
        "dst_offset=excluded.dst_offset, gender=excluded.gender, city_id=excluded.city_id;";

    const char *sql_upsert_disc = 
        "INSERT INTO disco.charts (chart_name, year, month, day, hour, min, sec, dst, tz_offset, country, state, city, dst_offset, gender, city_id) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(chart_name) DO UPDATE SET "
        "year=excluded.year, month=excluded.month, day=excluded.day, hour=excluded.hour, min=excluded.min, sec=excluded.sec, "
        "dst=excluded.dst, tz_offset=excluded.tz_offset, country=excluded.country, state=excluded.state, city=excluded.city, "
        "dst_offset=excluded.dst_offset, gender=excluded.gender, city_id=excluded.city_id;";

    // 4. PREPARA OS DOIS STATEMENTS DE ESCRITA SIMULTÂNEA
    if (sqlite3_prepare_v2(db, sql_upsert_ram, -1, &stmt_ram, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, sql_upsert_disc, -1, &stmt_disc, NULL) != SQLITE_OK) {
        show_alert_popup(_("Chart not saved! (Prepare error)"), sqlite3_errmsg(db));
        if (stmt_ram) sqlite3_finalize(stmt_ram);
        if (stmt_disc) sqlite3_finalize(stmt_disc);
        sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);
        return;
    }

    // 5. LOOP DE BIND E EXECUÇÃO ESPELHADA (Passa os parâmetros uma única vez para os dois!)
    int gravou_tudo = 1;
    sqlite3_stmt *statements[2] = {stmt_ram, stmt_disc};

    for (int i = 0; i < 2; i++) {
        //if (!statements[i]) continue;

        sqlite3_bind_text(statements[i], 1, CHART_NAME, -1, SQLITE_STATIC);
        sqlite3_bind_int(statements[i], 2, YY);
        sqlite3_bind_int(statements[i], 3, MM);
        sqlite3_bind_int(statements[i], 4, DD);
        sqlite3_bind_int(statements[i], 5, HH);
        sqlite3_bind_int(statements[i], 6, MIN);
        sqlite3_bind_double(statements[i], 7, SEC);
        sqlite3_bind_int(statements[i], 8, DST);
        sqlite3_bind_double(statements[i], 9, TZ_OFFSET);
        sqlite3_bind_text(statements[i], 10, COUNTRY, -1, SQLITE_STATIC);
        sqlite3_bind_text(statements[i], 11, STATE, -1, SQLITE_STATIC);
        sqlite3_bind_text(statements[i], 12, CITY, -1, SQLITE_STATIC);
        sqlite3_bind_double(statements[i], 13, DST_OFFSET);
        sqlite3_bind_int(statements[i], 14, GENDER);
        sqlite3_bind_int(statements[i], 15, city_id);

        if (sqlite3_step(statements[i]) != SQLITE_DONE) {
            gravou_tudo = 0;
        }
        
    }

    if (stmt_ram) sqlite3_finalize(stmt_ram);
    if (stmt_disc) sqlite3_finalize(stmt_disc);

    // CORREÇÃO CRUCIAL 2: Capturar erro do DETACH para diagnóstico no console
    char *zErrMsg = NULL;
    rc = sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, &zErrMsg);
    if (rc != SQLITE_OK) {
        show_alert_popup(zErrMsg,"ERRO CRITICO: Nao foi possivel fechar o arquivo fisico (DETACH falhou)");
        sqlite3_free(zErrMsg);
    }

    // 6. Resposta para a interface
    if (gravou_tudo) {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Chart saved!"));
        show_alert_popup(_("Chart saved successfully!"), "");
    } else {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Chart not saved completely!"));
        show_alert_popup(_("Failed saving chart to Disk!"), sqlite3_errmsg(db));
    }

    close_database(db);
}


void del_chart() {
    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;
    
    // Open database
    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in del_chart\n");
        return;
    }
    
    // Get list of chart names
    const char *sql_select = "SELECT chart_name FROM charts ORDER BY chart_name COLLATE GLOBAL_SEM_ACENTO;";
    rc = sqlite3_prepare_v2(db, sql_select, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return;
    }
    
    // First pass: count rows
    int row_count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        row_count++;
    }
    
    // Reset statement
    sqlite3_reset(stmt);
    
    // If no charts found, return
    if (row_count == 0) {
        sqlite3_finalize(stmt);
        close_database(db);
        // Print message that no charts exist
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("No charts available."));
        return;
    }
    
    // Allocate array for chart names
    char **chart_names = malloc(row_count * sizeof(char*));
    if (!chart_names) {
        sqlite3_finalize(stmt);
        close_database(db);
        return;
    }
    
    // Second pass: fill array with chart names
    int index = 0;
    sqlite3_reset(stmt);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *chart_name = (const char*)sqlite3_column_text(stmt, 0);
        chart_names[index] = strdup(chart_name);
        index++;
    }
    
    sqlite3_finalize(stmt);
    
    // Get terminal dimensions
    int term_w, term_h;
    getmaxyx(stdscr, term_h, term_w);
    
    // Calculate window size for chart menu
    int menu_width = 75;
    int menu_height = 20;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    // Create windows
    WINDOW *chart_win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *chart_shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    

    // Chart selection variables
    int selected_chart_index = 0;  // This tracks the actual index in the array
    int chart_scroll_offset = 0;   // This tracks which item is at the top of the visible list
    int max_display_items = menu_height - 2;  // Adjust for title and borders
    
    // Initialize ncurses for this menu
    nodelay(chart_win, FALSE);
    keypad(chart_win, TRUE);
    curs_set(0);

    int col_fechar = getmaxx(chart_win) - 4; // Abre espaço para 3 caracteres: '[', 'X', ']'

    mvwprintw(chart_win, 0, col_fechar, "[");
    mvwprintw(chart_win, 0, col_fechar + 2, "]");

    wattron(chart_win, A_BOLD);
    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
    wattroff(chart_win, A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(166);

    drag_and_drop_on();

    int chart_selected = 0;
    int key;
    
    // Clear and redraw shadow
    werase(chart_shadow);
    wattron(chart_shadow, COLOR_PAIR(4));
    box(chart_shadow, 0, 0);
    wattroff(chart_shadow, COLOR_PAIR(4));
    wnoutrefresh(chart_shadow);

    wbkgd(chart_win, COLOR_PAIR(2) | FLAGS);

    while (!chart_selected) {
               
        // Clear and redraw main menu
        werase(chart_win);
        wattron(chart_win, COLOR_PAIR(2) | A_DIM);
        box(chart_win, 0, 0);
                
        const char *title = _(" Select Chart to Delete ");

        mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
        wattroff(chart_win, COLOR_PAIR(2) | A_DIM);

        mvwprintw(chart_win, 0, col_fechar, "[");
        mvwprintw(chart_win, 0, col_fechar + 2, "]");
    
        wattron(chart_win, A_BOLD);
        mvwprintw(chart_win, 0, col_fechar + 1, "✖");
        wattroff(chart_win, A_BOLD);
        
        // Draw chart items with proper scrolling
        int display_count = (row_count < max_display_items) ? row_count : max_display_items;
        for (int i = 0; i < display_count; i++) {
            int item_index = i + chart_scroll_offset;
            if (item_index < row_count) {
                int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(3) | A_REVERSE | A_BOLD) : COLOR_PAIR(2);
                wattron(chart_win, attr);
                mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                wattroff(chart_win, attr);
            }
        }
        int altura_barra = max_display_items - 2;

        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(chart_win, COLOR_PAIR(28) | flag);
        ScrollbarStatus bar = desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);
        wattroff(chart_win, COLOR_PAIR(28) | flag);

        if (bar == SCROLLBAR_YES) {
            mvwaddstr(chart_win, 1, menu_width - 2, "▲");
            mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
        }
        wattroff(chart_win, COLOR_PAIR(28) | flag);
        
        wnoutrefresh(chart_win);

        doupdate();
        
        key = wgetch(chart_win);
        
        // Handle letter jumping
        if (isalpha(key)) {
            int new_index = find_first_item_with_letter((const char**)chart_names, row_count, selected_chart_index, key);
            if (new_index != selected_chart_index) {
                selected_chart_index = new_index;
                // Adjust scroll offset to keep selected item visible
                if (selected_chart_index < chart_scroll_offset) {
                    chart_scroll_offset = selected_chart_index;
                } else if (selected_chart_index >= chart_scroll_offset + max_display_items) {
                    chart_scroll_offset = selected_chart_index - max_display_items + 1;
                }
                continue; // Skip the normal key processing
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_chart_index > 0) {
                    selected_chart_index--;
                    // Adjust scroll offset if needed
                    if (selected_chart_index < chart_scroll_offset) {
                        chart_scroll_offset = selected_chart_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_chart_index < row_count - 1) {
                    selected_chart_index++;
                    // Adjust scroll offset if needed
                    if (selected_chart_index >= chart_scroll_offset + max_display_items) {
                        chart_scroll_offset = selected_chart_index - max_display_items + 1;
                    }
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                   
                    int linha_clique_janela = event.y - getbegy(chart_win);
                    int offset_inicio_dados = 0; // As opções começam na linha 1 devido à borda superior
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;

                    int col_clique_janela = event.x - getbegx(chart_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(chart_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        // Cleanup and return
                        for (int i = 0; i < row_count; i++) {
                            free(chart_names[i]);
                        }
                        free(chart_names);
                        delwin(chart_win);
                        delwin(chart_shadow);
                        close_database(db);

                        drag_and_drop_off();
                        return;
                    }
                    // 1. Descobre os limites da barra de rolagem
                    int col_scrollbar_absoluta = getbegx(chart_win) + (getmaxx(chart_win) - 2);
                    
                                        
                    // --- CLIQUE NA SETA PARA CIMA (▲) ---
                    if (event.x == col_scrollbar_absoluta && linha_clique_janela == 1) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            // Define temporariamente a janela como não-bloqueante para checar o release
                            nodelay(chart_win, TRUE); 
                            
                            while (1) {
                                if (chart_scroll_offset > 0) {
                                    chart_scroll_offset--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado
                                    
                                    if (selected_chart_index > 0) {
                                        selected_chart_index--;
                                        // Adjust scroll offset if needed
                                        if (selected_chart_index < chart_scroll_offset) {
                                            chart_scroll_offset = selected_chart_index;
                                        }
                                    }


                                    werase(chart_win);
                                    wattron(chart_win, COLOR_PAIR(22) | A_DIM);
                                    box(chart_win, 0, 0);
                                    
                                    wattroff(chart_win, COLOR_PAIR(22) | A_DIM);
                                    //wrefresh(chart_win);

                                    wattron(chart_win, A_BOLD);
                                    const char *title = _(" Select Chart to Load ");
                                    
                                    mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(chart_win, A_BOLD);

                                    mvwprintw(chart_win, 0, col_fechar, "[");
                                    mvwprintw(chart_win, 0, col_fechar + 2, "]");
                                
                                    wattron(chart_win, A_BOLD);
                                    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
                                    wattroff(chart_win, A_BOLD);

                                    
                                    // Draw chart items with proper scrolling
                                    int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                    for (int i = 0; i < display_count; i++) {
                                        int item_index = i + chart_scroll_offset;
                                        if (item_index < row_count) {
                                            int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(chart_win, attr);
                                            mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                            wattroff(chart_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);

                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                    }
                                    wnoutrefresh(chart_win);
                                    doupdate();
                                }
                                
                                // Pausa curta (em microssegundos) para controlar a velocidade da rolagem
                                napms(125); 

                                // Verifica se há um novo evento de mouse indicando o RELEASE
                                int ch_check = wgetch(chart_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break; // O usuário soltou o botão, para a rolagem!
                                        }
                                    }
                                }
                            }
                            nodelay(chart_win, FALSE); // Restaura o modo bloqueante original
                        }
                    }
                    
                    // --- CLIQUE NA SETA PARA BAIXO (▼) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == menu_height - 2) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            nodelay(chart_win, TRUE);
                            
                            while (1) {
                                if (chart_scroll_offset < row_count - max_display_items) {
                                    chart_scroll_offset++;

                                    if (selected_chart_index < row_count - 1) {
                                        selected_chart_index++;
                                        // Adjust scroll offset if needed
                                        if (selected_chart_index >= chart_scroll_offset + max_display_items) {
                                            chart_scroll_offset = selected_chart_index - max_display_items + 1;
                                        }
                                    }
                                    
                                    werase(chart_win);
                                    wattron(chart_win, COLOR_PAIR(22) | A_DIM);
                                    box(chart_win, 0, 0);
                                    
                                    wattroff(chart_win, COLOR_PAIR(22) | A_DIM);
                                    //wrefresh(chart_win);

                                    wattron(chart_win, A_BOLD);
                                    const char *title = _(" Select Chart to Load ");
                                    
                                    mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(chart_win, A_BOLD);

                                    mvwprintw(chart_win, 0, col_fechar, "[");
                                    mvwprintw(chart_win, 0, col_fechar + 2, "]");
                                
                                    wattron(chart_win, A_BOLD);
                                    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
                                    wattroff(chart_win, A_BOLD);

                                    
                                    // Draw chart items with proper scrolling
                                    int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                    for (int i = 0; i < display_count; i++) {
                                        int item_index = i + chart_scroll_offset;
                                        if (item_index < row_count) {
                                            int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(chart_win, attr);
                                            mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                            wattroff(chart_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);

                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                    }
                                    wnoutrefresh(chart_win);
                                    doupdate();
                                } else {
                                    break; // Chegou ao fim do arquivo
                                }
                                
                                napms(125); // Velocidade da rolagem (80 milissegundos)

                                int ch_check = wgetch(chart_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                    }
                                }
                            }
                            nodelay(chart_win, FALSE);
                        }
                    }
                  
                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    else if (event.x == col_scrollbar_absoluta) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(chart_win, TRUE);

                            int posicao_relativa_tela = selected_chart_index - chart_scroll_offset;
                            if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                                posicao_relativa_tela = 0; // Fallback de segurança
                            }


                            
                            // --- DETECÇÃO DO TRILHO (O SEGREDO PARA EVITAR O SALTO) ---
                            int max_scroll_y = row_count - max_display_items;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // Calcula exatamente qual é a linha visual atual do trilho na tela
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && max_display_items > 1) {
                                linha_trilho_atual = (chart_scroll_offset * (altura_barra)) / max_scroll_y;
                            }
                            // Ajusta para a coordenada interna da janela (considerando o offset inicial 2)
                            int linha_trilho_janela = linha_trilho_atual + 1;

                            // Se o clique foi EXATAMENTE em cima do trilho, entramos no modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            
                            // Guarda a posição inicial do clique para calcular o deslocamento (delta)
                            int linha_inicial_mouse = linha_clique_janela;
                            int scroll_offset_original = chart_scroll_offset;

                            while (1) {
                                int novo_offset = chart_scroll_offset;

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

                                if (chart_scroll_offset != novo_offset) {
                                    chart_scroll_offset = novo_offset;

                                    selected_chart_index = chart_scroll_offset + posicao_relativa_tela;

                                    // 3. Proteções para não estourar os limites do vetor de opções
                                    if (selected_chart_index >= row_count) {
                                        selected_chart_index = row_count - 1;
                                        
                                        // Se o ajuste forçado jogar a seleção para fora da tela, recalcula o scroll
                                        if (selected_chart_index < chart_scroll_offset) {
                                            chart_scroll_offset = selected_chart_index - max_display_items + 1;
                                            if (chart_scroll_offset < 0) chart_scroll_offset = 0;
                                        }
                                    }
                                    if (selected_chart_index < 0) {
                                        selected_chart_index = 0;
                                    }

                                    // Redesenha a interface
                                    
                                    werase(chart_win);
                                    wattron(chart_win, COLOR_PAIR(22) | A_DIM);
                                    box(chart_win, 0, 0);
                                    
                                    wattroff(chart_win, COLOR_PAIR(22) | A_DIM);
                                    //wrefresh(chart_win);

                                    wattron(chart_win, A_BOLD);
                                    const char *title = _(" Select Chart to Load ");
                                    
                                    mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(chart_win, A_BOLD);

                                    mvwprintw(chart_win, 0, col_fechar, "[");
                                    mvwprintw(chart_win, 0, col_fechar + 2, "]");
                                
                                    wattron(chart_win, A_BOLD);
                                    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
                                    wattroff(chart_win, A_BOLD);

                                    
                                    // Draw chart items with proper scrolling
                                    int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                    for (int i = 0; i < display_count; i++) {
                                        int item_index = i + chart_scroll_offset;
                                        if (item_index < row_count) {
                                            int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(chart_win, attr);
                                            mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                            wattroff(chart_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);
                                    
                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                    }
                                    wnoutrefresh(chart_win);
                                    doupdate();

                                }

                                // Se foi apenas um clique rápido fora do trilho, encerra imediatamente
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }

                                napms(10); 

                                int ch_check = wgetch(chart_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(chart_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(chart_win, FALSE);
                        }
                    }
                    // ========================================================
                    // CASO B: O clique ocorreu no TEXTO
                    // ========================================================
                    else {
                        int start_x_absoluto = getbegx(chart_win);
                        if (event.x >= start_x_absoluto && event.x < col_scrollbar_absoluta) {
                            
                            if (linha_clique_dados >= 1 && linha_clique_dados <= max_display_items) {
                                int indice_clicado = chart_scroll_offset + linha_clique_dados - 1;
                                
                                if (indice_clicado < row_count) {
                                    // 1. Em qualquer clique (simples ou duplo), atualiza a seleção atual
                                    selected_chart_index = indice_clicado;

                                    // 2. Verifica se foi um DUPLO CLIQUE
                                    if (event.bstate & BUTTON1_DOUBLE_CLICKED) {
                                        
                                        int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                        for (int i = 0; i < display_count; i++) {
                                            int item_index = i + chart_scroll_offset;
                                            if (item_index < row_count) {
                                                int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                                wattron(chart_win, attr);
                                                mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                                wattroff(chart_win, attr);
                                            }
                                        }

                                        desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);

                                        if (bar == SCROLLBAR_YES) {
                                            mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                            mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                        }
                                        wnoutrefresh(chart_win);
                                        doupdate();

                                        chart_selected = 1;
                                        
                                        break; 
                                    }
                                }
                            }
                        }
                    }

                }
                if (DARK_MODE) flag |= A_DIM | A_REVERSE;
                wattron(chart_win, COLOR_PAIR(28) | flag);
                desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);
                wattroff(chart_win, COLOR_PAIR(28) | flag);

                if (bar == SCROLLBAR_YES) {
                    mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                    mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                }

                wnoutrefresh(chart_win);
                doupdate();
                break;
            }
            case 10: //
                // INTERCEPTAÇÃO: Mostra o popup antes de fechar o menu
                if (show_confirm_delete_popup(chart_names[selected_chart_index])) {
                    chart_selected = 1; // Se confirmou, sai do loop e vai deletar
                } else {
                    // Se cancelou, redesenha o menu principal e continua nele
                    touchwin(chart_shadow);
                    touchwin(chart_win);
                    wnoutrefresh(chart_shadow);
                    wnoutrefresh(chart_win);

                    doupdate();
                }
                break;

            case 27: // ESC
                // Cleanup and return
                for (int i = 0; i < row_count; i++) {
                    free(chart_names[i]);
                }
                free(chart_names);
                delwin(chart_win);
                delwin(chart_shadow);
                close_database(db);

                drag_and_drop_off();

                return;
        }
    }
    drag_and_drop_off();
    
    // Get the selected chart name
    const char *selected_chart_name = chart_names[selected_chart_index];


    int confirm = show_confirm_delete_popup(selected_chart_name);
    if (!confirm) {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("No chart deleted!"));
        for (int i = 0; i < row_count; i++) free(chart_names[i]);
        free(chart_names);
        delwin(chart_win);
        delwin(chart_shadow);
        close_database(db);
        return;
    }


    // A. Conecta ao arquivo físico em disco
    char *sql_attach = sqlite3_mprintf("ATTACH DATABASE %Q AS disco;", DB_PATH);
    sqlite3_exec(db, sql_attach, NULL, NULL, NULL);
    sqlite3_free(sql_attach);

    // B. Declaração e preparação dos comandos espelhados
    const char *sql_del_ram  = "DELETE FROM main.charts WHERE chart_name = ? COLLATE GLOBAL_SEM_ACENTO;";
    const char *sql_del_disc = "DELETE FROM disco.charts WHERE chart_name = ? COLLATE GLOBAL_SEM_ACENTO;";
    
    sqlite3_stmt *stmt_ram = NULL;
    sqlite3_stmt *stmt_disc = NULL;

    if (sqlite3_prepare_v2(db, sql_del_ram, -1, &stmt_ram, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, sql_del_disc, -1, &stmt_disc, NULL) != SQLITE_OK) {
        
        fprintf(stderr, "Failed to prepare delete statements: %s\n", sqlite3_errmsg(db));
        if (stmt_ram) sqlite3_finalize(stmt_ram);
        if (stmt_disc) sqlite3_finalize(stmt_disc);
        
        sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);

        // Limpeza de janelas e memória ncurses
        for (int i = 0; i < row_count; i++) free(chart_names[i]);
        free(chart_names);
        delwin(chart_win);
        delwin(chart_shadow);
        close_database(db);
        return;
    }
    
    // C. Loop de Bind e Execução simétrica
    int sucesso = 1;
    sqlite3_stmt *statements[2] = {stmt_ram, stmt_disc};
    for (int i = 0; i < 2; i++) {
        if (!statements[i]) continue;

        sqlite3_bind_text(statements[i], 1, selected_chart_name, -1, SQLITE_STATIC);
        
        if (sqlite3_step(statements[i]) != SQLITE_DONE) {
            fprintf(stderr, "Failed deleting chart on index %d: %s\n", i, sqlite3_errmsg(db));
            sucesso = 0;
        }
    }
    
    // D. Limpeza final de ponteiros do banco e liberação do arquivo físico
    sqlite3_finalize(stmt_ram);
    sqlite3_finalize(stmt_disc);
    sqlite3_exec(db, "DETACH DATABASE disco;", NULL, NULL, NULL);

    if (!sucesso) {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Error deleting chart."));
        for (int i = 0; i < row_count; i++) free(chart_names[i]);
        free(chart_names);
        delwin(chart_win);
        delwin(chart_shadow);
        close_database(db);
        return;
    }

    snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Chart deleted successfully."));
    close_database(db);

    // Cleanup
    for (int i = 0; i < row_count; i++) {
        free(chart_names[i]);
    }
    free(chart_names);
    delwin(chart_win);
    delwin(chart_shadow);
    
}






void load_chart() {
    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;
    
    // Open database
    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in load_chart\n");
        return;
    }
    
    // Get list of chart names
    const char *sql_select = "SELECT chart_name FROM charts ORDER BY chart_name COLLATE GLOBAL_SEM_ACENTO;";
    rc = sqlite3_prepare_v2(db, sql_select, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        
        sqlite3_close(db);
        return;
    }
    
    // First pass: count rows
    int row_count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        row_count++;
    }
    
    // Reset statement
    sqlite3_reset(stmt);
    
    // If no charts found, return
    if (row_count == 0) {
        sqlite3_finalize(stmt);
        close_database(db);
        // Print message that no charts exist
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("No charts available."));
        return;
    }
    
    // Allocate array for chart names
    char **chart_names = malloc(row_count * sizeof(char*));
    if (!chart_names) {
        sqlite3_finalize(stmt);
        close_database(db);
        return;
    }
    
    // Second pass: fill array with chart names
    int index = 0;
    sqlite3_reset(stmt);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *chart_name = (const char*)sqlite3_column_text(stmt, 0);
        chart_names[index] = strdup(chart_name);
        index++;
    }
    
    sqlite3_finalize(stmt);
    
    // Get terminal dimensions
    unsigned short term_w = get_terminal_width();
    unsigned short term_h = get_terminal_height();
    
    // Calculate window size for chart menu
    int menu_width = 75;
    int menu_height = 20;
    int menu_start_x = (term_w - menu_width) / 2;
    int menu_start_y = (term_h - menu_height) / 2;
    
    // Create windows
    WINDOW *chart_win = newwin(menu_height, menu_width, menu_start_y, menu_start_x);
    WINDOW *chart_shadow = newwin(menu_height, menu_width, menu_start_y + 1, menu_start_x + 1);
    
    // Chart selection variables
    int selected_chart_index = 0;  // This tracks the actual index in the array
    int chart_scroll_offset = 0;   // This tracks which item is at the top of the visible list
    int max_display_items = menu_height - 2;  // Adjust for title and borders
    
    // Initialize ncurses for this menu
    nodelay(chart_win, FALSE);
    keypad(chart_win, TRUE);
    //curs_set(0);
    
    int col_fechar = getmaxx(chart_win) - 4; // Abre espaço para 3 caracteres: '[', 'X', ']'

    mvwprintw(chart_win, 0, col_fechar, "[");
    mvwprintw(chart_win, 0, col_fechar + 2, "]");

    wattron(chart_win, A_BOLD);
    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
    wattroff(chart_win, A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(166);

    drag_and_drop_on();

    int chart_selected = 0;
    int key;
    
    // Clear and redraw shadow
    werase(chart_shadow);
    wattron(chart_shadow, COLOR_PAIR(24));
    box(chart_shadow, 0, 0);
    wattroff(chart_shadow, COLOR_PAIR(24));
    wnoutrefresh(chart_shadow);

    wbkgd(chart_win, COLOR_PAIR(22) | FLAGS);

    while (!chart_selected) {
                
        // Clear and redraw main menu
        werase(chart_win);
        wattron(chart_win, COLOR_PAIR(22) | A_DIM);
        box(chart_win, 0, 0);
        
        wattroff(chart_win, COLOR_PAIR(22) | A_DIM);
        //wrefresh(chart_win);

        wattron(chart_win, A_BOLD);
        const char *title = _(" Select Chart to Load ");
        
        mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
        wattroff(chart_win, A_BOLD);

        mvwprintw(chart_win, 0, col_fechar, "[");
        mvwprintw(chart_win, 0, col_fechar + 2, "]");
    
        wattron(chart_win, A_BOLD);
        mvwprintw(chart_win, 0, col_fechar + 1, "✖");
        wattroff(chart_win, A_BOLD);

        
        // Draw chart items with proper scrolling
        int display_count = (row_count < max_display_items) ? row_count : max_display_items;
        for (int i = 0; i < display_count; i++) {
            int item_index = i + chart_scroll_offset;
            if (item_index < row_count) {
                int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                wattron(chart_win, attr);
                mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                wattroff(chart_win, attr);
            }
        }

        int altura_barra = max_display_items - 2;

        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(chart_win, COLOR_PAIR(28) | flag);
        ScrollbarStatus bar = desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);
        wattroff(chart_win, COLOR_PAIR(28) | flag);

        if (bar == SCROLLBAR_YES) {
            mvwaddstr(chart_win, 1, menu_width - 2, "▲");
            mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
        }
        wattroff(chart_win, COLOR_PAIR(28) | flag);
        
        wnoutrefresh(chart_win);

        doupdate();
        
        key = wgetch(chart_win);
        
        // Handle letter jumping
        if (isalpha(key)) {
            int new_index = find_first_item_with_letter((const char**)chart_names, row_count, selected_chart_index, key);
            if (new_index != selected_chart_index) {
                selected_chart_index = new_index;
                // Adjust scroll offset to keep selected item visible
                if (selected_chart_index < chart_scroll_offset) {
                    chart_scroll_offset = selected_chart_index;
                } else if (selected_chart_index >= chart_scroll_offset + max_display_items) {
                    chart_scroll_offset = selected_chart_index - max_display_items + 1;
                }
                continue; // Skip the normal key processing
            }
        }
        
        switch(key) {
            case KEY_UP:
                if (selected_chart_index > 0) {
                    selected_chart_index--;
                    // Adjust scroll offset if needed
                    if (selected_chart_index < chart_scroll_offset) {
                        chart_scroll_offset = selected_chart_index;
                    }
                }
                break;
            case KEY_DOWN:
                if (selected_chart_index < row_count - 1) {
                    selected_chart_index++;
                    // Adjust scroll offset if needed
                    if (selected_chart_index >= chart_scroll_offset + max_display_items) {
                        chart_scroll_offset = selected_chart_index - max_display_items + 1;
                    }
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                   
                    int linha_clique_janela = event.y - getbegy(chart_win);
                    int offset_inicio_dados = 0; // As opções começam na linha 1 devido à borda superior
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;

                    int col_clique_janela = event.x - getbegx(chart_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(chart_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        // Cleanup and return
                        for (int i = 0; i < row_count; i++) {
                            free(chart_names[i]);
                        }
                        free(chart_names);
                        delwin(chart_win);
                        delwin(chart_shadow);
                        close_database(db);

                        drag_and_drop_off();
                        return;
                    }
                    // 1. Descobre os limites da barra de rolagem
                    int col_scrollbar_absoluta = getbegx(chart_win) + (getmaxx(chart_win) - 2);
                    
                                        
                    // --- CLIQUE NA SETA PARA CIMA (▲) ---
                    if (event.x == col_scrollbar_absoluta && linha_clique_janela == 1) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            // Define temporariamente a janela como não-bloqueante para checar o release
                            nodelay(chart_win, TRUE); 
                            
                            while (1) {
                                if (chart_scroll_offset > 0) {
                                    chart_scroll_offset--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado
                                    
                                    if (selected_chart_index > 0) {
                                        selected_chart_index--;
                                        // Adjust scroll offset if needed
                                        if (selected_chart_index < chart_scroll_offset) {
                                            chart_scroll_offset = selected_chart_index;
                                        }
                                    }


                                    werase(chart_win);
                                    wattron(chart_win, COLOR_PAIR(22) | A_DIM);
                                    box(chart_win, 0, 0);
                                    
                                    wattroff(chart_win, COLOR_PAIR(22) | A_DIM);
                                    //wrefresh(chart_win);

                                    wattron(chart_win, A_BOLD);
                                    const char *title = _(" Select Chart to Load ");
                                    
                                    mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(chart_win, A_BOLD);

                                    mvwprintw(chart_win, 0, col_fechar, "[");
                                    mvwprintw(chart_win, 0, col_fechar + 2, "]");
                                
                                    wattron(chart_win, A_BOLD);
                                    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
                                    wattroff(chart_win, A_BOLD);

                                    
                                    // Draw chart items with proper scrolling
                                    int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                    for (int i = 0; i < display_count; i++) {
                                        int item_index = i + chart_scroll_offset;
                                        if (item_index < row_count) {
                                            int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(chart_win, attr);
                                            mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                            wattroff(chart_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);

                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                    }
                                    wnoutrefresh(chart_win);
                                    doupdate();
                                }
                                
                                // Pausa curta (em microssegundos) para controlar a velocidade da rolagem
                                napms(125); 

                                // Verifica se há um novo evento de mouse indicando o RELEASE
                                int ch_check = wgetch(chart_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break; // O usuário soltou o botão, para a rolagem!
                                        }
                                    }
                                }
                            }
                            nodelay(chart_win, FALSE); // Restaura o modo bloqueante original
                        }
                    }
                    
                    // --- CLIQUE NA SETA PARA BAIXO (▼) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == menu_height - 2) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            nodelay(chart_win, TRUE);
                            
                            while (1) {
                                if (chart_scroll_offset < row_count - max_display_items) {
                                    chart_scroll_offset++;

                                    if (selected_chart_index < row_count - 1) {
                                        selected_chart_index++;
                                        // Adjust scroll offset if needed
                                        if (selected_chart_index >= chart_scroll_offset + max_display_items) {
                                            chart_scroll_offset = selected_chart_index - max_display_items + 1;
                                        }
                                    }
                                    
                                    werase(chart_win);
                                    wattron(chart_win, COLOR_PAIR(22) | A_DIM);
                                    box(chart_win, 0, 0);
                                    
                                    wattroff(chart_win, COLOR_PAIR(22) | A_DIM);
                                    //wrefresh(chart_win);

                                    wattron(chart_win, A_BOLD);
                                    const char *title = _(" Select Chart to Load ");
                                    
                                    mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(chart_win, A_BOLD);

                                    mvwprintw(chart_win, 0, col_fechar, "[");
                                    mvwprintw(chart_win, 0, col_fechar + 2, "]");
                                
                                    wattron(chart_win, A_BOLD);
                                    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
                                    wattroff(chart_win, A_BOLD);

                                    
                                    // Draw chart items with proper scrolling
                                    int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                    for (int i = 0; i < display_count; i++) {
                                        int item_index = i + chart_scroll_offset;
                                        if (item_index < row_count) {
                                            int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(chart_win, attr);
                                            mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                            wattroff(chart_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);

                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                    }
                                    wnoutrefresh(chart_win);
                                    doupdate();
                                } else {
                                    break; // Chegou ao fim do arquivo
                                }
                                
                                napms(125); // Velocidade da rolagem (80 milissegundos)

                                int ch_check = wgetch(chart_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                    }
                                }
                            }
                            nodelay(chart_win, FALSE);
                        }
                    }
                  
                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    else if (event.x == col_scrollbar_absoluta) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(chart_win, TRUE);

                            int posicao_relativa_tela = selected_chart_index - chart_scroll_offset;
                            if (posicao_relativa_tela < 0 || posicao_relativa_tela >= max_display_items) {
                                posicao_relativa_tela = 0; // Fallback de segurança
                            }


                            
                            // --- DETECÇÃO DO TRILHO (O SEGREDO PARA EVITAR O SALTO) ---
                            int max_scroll_y = row_count - max_display_items;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // Calcula exatamente qual é a linha visual atual do trilho na tela
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && max_display_items > 1) {
                                linha_trilho_atual = (chart_scroll_offset * (altura_barra)) / max_scroll_y;
                            }
                            // Ajusta para a coordenada interna da janela (considerando o offset inicial 2)
                            int linha_trilho_janela = linha_trilho_atual + 1;

                            // Se o clique foi EXATAMENTE em cima do trilho, entramos no modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            
                            // Guarda a posição inicial do clique para calcular o deslocamento (delta)
                            int linha_inicial_mouse = linha_clique_janela;
                            int scroll_offset_original = chart_scroll_offset;

                            while (1) {
                                int novo_offset = chart_scroll_offset;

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

                                if (chart_scroll_offset != novo_offset) {
                                    chart_scroll_offset = novo_offset;

                                    selected_chart_index = chart_scroll_offset + posicao_relativa_tela;

                                    // 3. Proteções para não estourar os limites do vetor de opções
                                    if (selected_chart_index >= row_count) {
                                        selected_chart_index = row_count - 1;
                                        
                                        // Se o ajuste forçado jogar a seleção para fora da tela, recalcula o scroll
                                        if (selected_chart_index < chart_scroll_offset) {
                                            chart_scroll_offset = selected_chart_index - max_display_items + 1;
                                            if (chart_scroll_offset < 0) chart_scroll_offset = 0;
                                        }
                                    }
                                    if (selected_chart_index < 0) {
                                        selected_chart_index = 0;
                                    }

                                    // Redesenha a interface
                                    
                                    werase(chart_win);
                                    wattron(chart_win, COLOR_PAIR(22) | A_DIM);
                                    box(chart_win, 0, 0);
                                    
                                    wattroff(chart_win, COLOR_PAIR(22) | A_DIM);
                                    //wrefresh(chart_win);

                                    wattron(chart_win, A_BOLD);
                                    const char *title = _(" Select Chart to Load ");
                                    
                                    mvwprintw(chart_win, 0, (menu_width - get_visual_width(title)) / 2, title);
                                    wattroff(chart_win, A_BOLD);

                                    mvwprintw(chart_win, 0, col_fechar, "[");
                                    mvwprintw(chart_win, 0, col_fechar + 2, "]");
                                
                                    wattron(chart_win, A_BOLD);
                                    mvwprintw(chart_win, 0, col_fechar + 1, "✖");
                                    wattroff(chart_win, A_BOLD);

                                    
                                    // Draw chart items with proper scrolling
                                    int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                    for (int i = 0; i < display_count; i++) {
                                        int item_index = i + chart_scroll_offset;
                                        if (item_index < row_count) {
                                            int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                            wattron(chart_win, attr);
                                            mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                            wattroff(chart_win, attr);
                                        }
                                    }

                                    desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);
                                    
                                    if (bar == SCROLLBAR_YES) {
                                        mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                        mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                    }
                                    wnoutrefresh(chart_win);
                                    doupdate();

                                }

                                // Se foi apenas um clique rápido fora do trilho, encerra imediatamente
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }

                                napms(10); 

                                int ch_check = wgetch(chart_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(chart_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(chart_win, FALSE);
                        }
                    }
                    // ========================================================
                    // CASO B: O clique ocorreu no TEXTO
                    // ========================================================
                    else {
                        int start_x_absoluto = getbegx(chart_win);
                        if (event.x >= start_x_absoluto && event.x < col_scrollbar_absoluta) {
                            
                            if (linha_clique_dados >= 1 && linha_clique_dados <= max_display_items) {
                                int indice_clicado = chart_scroll_offset + linha_clique_dados - 1;
                                
                                if (indice_clicado < row_count) {
                                    // 1. Em qualquer clique (simples ou duplo), atualiza a seleção atual
                                    selected_chart_index = indice_clicado;

                                    // 2. Verifica se foi um DUPLO CLIQUE
                                    if (event.bstate & BUTTON1_DOUBLE_CLICKED) {
                                        
                                        int display_count = (row_count < max_display_items) ? row_count : max_display_items;
                                        for (int i = 0; i < display_count; i++) {
                                            int item_index = i + chart_scroll_offset;
                                            if (item_index < row_count) {
                                                int attr = (item_index == selected_chart_index) ? (COLOR_PAIR(23) | A_REVERSE | A_BOLD) : COLOR_PAIR(22);
                                                wattron(chart_win, attr);
                                                mvwprintw(chart_win, i + 1, 1, " %s%*s ", chart_names[item_index], menu_width - 4 - get_visual_width(chart_names[item_index]) - 2, "");
                                                wattroff(chart_win, attr);
                                            }
                                        }

                                        desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);

                                        if (bar == SCROLLBAR_YES) {
                                            mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                                            mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                                        }
                                        wnoutrefresh(chart_win);
                                        doupdate();

                                        chart_selected = 1;
                                        
                                        break; 
                                    }
                                }
                            }
                        }
                    }

                }
                if (DARK_MODE) flag |= A_DIM | A_REVERSE;
                wattron(chart_win, COLOR_PAIR(28) | flag);
                desenhar_scrollbar3(chart_win, chart_scroll_offset, row_count, max_display_items, altura_barra, 1);
                wattroff(chart_win, COLOR_PAIR(28) | flag);

                if (bar == SCROLLBAR_YES) {
                    mvwaddstr(chart_win, 1, menu_width - 2, "▲");
                    mvwaddstr(chart_win, 2 + altura_barra, menu_width - 2, "▼");
                }

                wnoutrefresh(chart_win);
                doupdate();
                break;
            }


            case 10: // Enter
                chart_selected = 1;
                break;
            case 27: // ESC
                // Cleanup and return
                for (int i = 0; i < row_count; i++) {
                    free(chart_names[i]);
                }
                free(chart_names);
                delwin(chart_win);
                delwin(chart_shadow);
                close_database(db);
                drag_and_drop_off();
                return;
        }
    }
    drag_and_drop_off();
    
    // Get the selected chart name
    const char *selected_chart_name = chart_names[selected_chart_index];
    
    // Now load the full chart data
    const char *sql_load = "SELECT c.year, c.month, c.day, c.hour, c.min, c.sec, c.dst, i.gmt_offset_secs, c.country, c.state, c.city, c.dst_offset, i.timezone, c.gender, c.city_id, i.lat, i.lon, i.elev FROM charts c INNER JOIN cities i ON c.city_id = i.id WHERE c.chart_name = ? COLLATE GLOBAL_SEM_ACENTO;";
    rc = sqlite3_prepare_v2(db, sql_load, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare load statement: %s\n", sqlite3_errmsg(db));
        // Cleanup
        for (int i = 0; i < row_count; i++) {
            free(chart_names[i]);
        }
        free(chart_names);
        delwin(chart_win);
        delwin(chart_shadow);
        close_database(db);
        return;
    }
    
    sqlite3_bind_text(stmt, 1, selected_chart_name, -1, SQLITE_STATIC);
    
    int found = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        // Load data into global variables
        YY = sqlite3_column_int(stmt, 0);
        MM = sqlite3_column_int(stmt, 1);
        DD = sqlite3_column_int(stmt, 2);
        HH = sqlite3_column_int(stmt, 3);
        MIN = sqlite3_column_int(stmt, 4);
        SEC = sqlite3_column_double(stmt, 5);
        DST = sqlite3_column_int(stmt, 6);
        TZ_OFFSET = sqlite3_column_double(stmt, 7) / 3600;
        
        const char *country = (const char*)sqlite3_column_text(stmt, 8);
        const char *state = (const char*)sqlite3_column_text(stmt, 9);
        const char *city = (const char*)sqlite3_column_text(stmt, 10);

        DST_OFFSET = sqlite3_column_double(stmt, 11) / 3600;
        const char *timezone = (const char*)sqlite3_column_text(stmt, 12);

        GENDER = sqlite3_column_int(stmt, 13);

        CITY_ID = sqlite3_column_int(stmt, 14);
        
        LAT = sqlite3_column_double(stmt, 15);
        LON = sqlite3_column_double(stmt, 16);
        ELEV = sqlite3_column_double(stmt, 17);
        
        if (country) {
            snprintf(COUNTRY, sizeof(COUNTRY), "%s", country);
        }
        if (state) {
            snprintf(STATE, sizeof(STATE), "%s", state);
        }
        if (city) {
            snprintf(CITY, sizeof(CITY), "%s", city);
        }
        if (timezone) {
            snprintf(TZ_IANA, sizeof(TZ_IANA), "%s", timezone);
        }
        
        // Set chart name
        snprintf(CHART_NAME, sizeof(CHART_NAME), "%s", selected_chart_name);
        
        found = 1;
    }
    
    sqlite3_finalize(stmt);
    close_database(db);
    
    // Cleanup
    for (int i = 0; i < row_count; i++) {
        free(chart_names[i]);
    }
    free(chart_names);
    delwin(chart_win);
    delwin(chart_shadow);
    
    if (!found) {
        fprintf(stderr, "Warning: Chart '%s' not found in database.\n", selected_chart_name);
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Chart not found!"));
    }
    else {

        DST_OFFSET = obter_segundos_dst_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600;
        call_chart();
    }
}


int menu(MenuOption *options, int n_choices, int *highlight, int *delay) {
    WINDOW *main_menu_win, *shadow_win;

    int choice = -1;
    int c;

    
    
    cchar_t ls, rs, ts, bs, tl, tr, bl, br;

    // Set standard straight lines for borders
    setcchar(&ls, L"│", 0, 0, NULL); // Left side
    setcchar(&rs, L"│", 0, 0, NULL); // Right side
    setcchar(&ts, L"─", 0, 0, NULL); // Top side
    setcchar(&bs, L"─", 0, 0, NULL); // Bottom side

    // Set rounded corner glyphs (Unicode Box Drawing characters)
    setcchar(&tl, L"╭", 0, 0, NULL); // Top Left Corner
    setcchar(&tr, L"╮", 0, 0, NULL); // Top Right Corner
    setcchar(&bl, L"╰", 0, 0, NULL); // Bottom Left Corner
    setcchar(&br, L"╯", 0, 0, NULL); // Bottom Right Corner

    int multiplier = 75;
    bool clockwise = true;


    


    bkgd(COLOR_PAIR(9) | A_DIM | A_REVERSE);
    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(125);

    while(1) {
        erase();

        int max_y, max_x;
        getmaxyx(stdscr, max_y, max_x);
        
        int center_y = max_y / 2;
        int center_x = max_x / 2;

        unsigned short term_w = (unsigned short)max_x; // get_terminal_width();
        unsigned short term_h = (unsigned short)max_y; // get_terminal_height();
    
        // 2. Calculate Menu Box Dimensions
        int max_choice_width = 0;
        for (int j = 0; j < n_choices; j++) {
            int w = get_visual_width(options[j].option);
            if (w > max_choice_width) max_choice_width = w;
        }
        
        int box_width = max_choice_width + 4;
        if (box_width % 2 != 0) box_width++;
        
        int box_padding_x = (term_w - box_width) / 2;
        int logo_lines = ARRAY_SIZE(LOGO);
        int menu_y_start = logo_lines + 2;

        main_menu_win = newwin(n_choices + 2, box_width, menu_y_start, box_padding_x);
        shadow_win = newwin(n_choices + 2, box_width, menu_y_start + 1, box_padding_x + 1);
        bar_win = newwin(3, term_w - 3, term_h - 5, 1);
        shadow_bar = newwin(3, term_w - 3, term_h - 4, 2);
            

        keypad(main_menu_win, TRUE);
                        
            
        // 1. Draw Logo
        
        for (int i = 0; i < (int)ARRAY_SIZE(LOGO); i++) {
            draw_centered_text(stdscr, 1 + i, 0, term_w, LOGO[i], COLOR_PAIR(32));
            if (*delay > 0) {
                refresh();
                napms(*delay * (multiplier / 1.5));
            }
        }
        
               
        // 5. Decorations
        wattron(stdscr, COLOR_PAIR(33) | A_DIM);
        for (int i = 0; i < 6; i++) {
            mvwprintw(stdscr, 1+i, 2, jupiter_7lines[i]);
        }
        if (*delay > 0) {
            refresh();
            napms(*delay * multiplier * 1.5);
        }
        
        for (int i = 0; i < 6; i++) {
            mvwprintw(stdscr, 3+i, 8, saturno_7lines[i]);
        }
        if (*delay > 0) {
            refresh();
            napms(*delay * multiplier);
        }
        
        for (int i = 0; i < 5; i++) {
            mvwprintw(stdscr, 2+i, 12, sol_7lines[i]);
        }
        if (*delay > 0) {
            refresh();
            napms(*delay * multiplier);
        }

        for (int i = 0; i < 6; i++) {
            mvwprintw(stdscr, 1+i, term_w - 5, mercury_7lines[i]);
        }
        if (*delay > 0) {
            refresh();
            napms(*delay * multiplier);
        }
        
        for (int i = 0; i < 6; i++) {
            mvwprintw(stdscr, 3+i, term_w - 10, venus_7lines[i]);
        }
        if (*delay > 0) {
            refresh();
            napms(*delay * multiplier);
        }

        for (int i = 0; i < 6; i++) {
            mvwprintw(stdscr, 1+i, term_w - 15, marte_7lines[i]);
        }


        int flag = 0;
        int cor = 15;
        if (DARK_MODE) { 
            flag |= A_DIM; cor = 16;
        }


        wattron(stdscr, COLOR_PAIR(cor) | flag);
        for (int i = 0; i < 4; i++) {
            mvwprintw(stdscr, menu_y_start + (n_choices / 2) + i, term_w / 3 * 2, leo_[i]);
        
            if (*delay > 0) {
                refresh();
                napms(*delay * multiplier);
            }
        }

        for (int i = 0; i < 4; i++) {
            mvwprintw(stdscr, menu_y_start + (n_choices / 2) + i, term_w / 3 - 2, aries_[i]);
        
            if (*delay > 0) {
                refresh();
                napms(*delay * multiplier);
            }
        }

        for (int i = 0; i < 4; i++) {
            mvwprintw(stdscr, menu_y_start + (n_choices) + 4 + i, term_w / 2 - 2, taurus_[i]);
        
            if (*delay > 0) {
                refresh();
                napms(*delay * multiplier);
            }
        }


        for (int i = 0; i < 4; i++) {
            mvwprintw(stdscr, menu_y_start - 1 + i, term_w / 3 - 5, cancer_[i]);
        
            if (*delay > 0) {
                refresh();
                napms(*delay * multiplier);
            }
        }


        for (int i = 0; i < 4; i++) {
            mvwprintw(stdscr, menu_y_start - 1 + i, term_w / 3 * 2 + 6, libra_[i]);
        
            if (*delay > 0) {
                refresh();
                napms(*delay * multiplier);
            }
        }


        for (int i = 0; i < 5; i++) {
            mvwprintw(stdscr, menu_y_start - 8 + i, term_w / 3 - 6, sagittarius_[i]);
        
            if (*delay > 0) {
                refresh();
                napms(*delay * multiplier);
            }
        }


        for (int i = 0; i < 4; i++) {
            mvwprintw(stdscr, menu_y_start - 8 + i, term_w / 3 * 2 + 7, capricorn_[i]);
        
            if (*delay > 0) {
                refresh();
                napms(*delay * multiplier);
            }
        }
        wattroff(stdscr, COLOR_PAIR(cor) | flag);





 
        if (DARK_MODE) {
            attron(COLOR_PAIR(25) | A_DIM);
        }
        else {
            attron(COLOR_PAIR(31));
        }    
        
        draw_circle_points_delay(center_y - 2, center_x, 25, 2.0, 1.0, L"░▒▓█▓▒░", *delay, clockwise);
        
        if (DARK_MODE) {
            attroff(COLOR_PAIR(25) | A_DIM);
            attron(COLOR_PAIR(9) | A_DIM);
        }
        else {
            attroff(COLOR_PAIR(31));
            attron(COLOR_PAIR(9) | A_DIM);
        }
        
        draw_circle_points_delay(center_y - 2, center_x, 27, 2.0, 1.0, L"░▒▓█▓▒░", *delay, clockwise);
        
        if (DARK_MODE) {
            attroff(COLOR_PAIR(7) | COLOR_PAIR(9) | A_DIM);
        }
        else {
            attroff(COLOR_PAIR(31) | COLOR_PAIR(9) | A_BOLD | A_DIM);
        }

       
        // Version
        char version_str[30];
        snprintf(version_str, 30, "v%s", VERSION);
        attron(COLOR_PAIR(17) | A_BOLD);
        mvwprintw(stdscr, term_h - 7, term_w - strlen(version_str) - 3, version_str);
        attroff(COLOR_PAIR(17) | A_BOLD);
        
        wnoutrefresh(stdscr);
        *delay = 0;

        
        
        
        // Draw Shadow
        wattron(shadow_win, COLOR_PAIR(4));
        box(shadow_win, 0, 0);
        wattroff(shadow_win, COLOR_PAIR(4));
        wnoutrefresh(shadow_win);
    
        // Draw Menu Border
        // 5. Apply the rounded border to the window
        wborder_set(main_menu_win, &ls, &rs, &ts, &bs, &tl, &tr, &bl, &br);

        int cor_menu = 10;
        if (DARK_MODE) {
            cor_menu = 10;
        }

        wattron(main_menu_win, COLOR_PAIR(cor_menu) | A_DIM);
        wbkgd(main_menu_win, COLOR_PAIR(cor_menu));
        wattroff(main_menu_win, COLOR_PAIR(cor_menu) | A_DIM);
        
        // 3. Draw Menu Options
        for(int i = 0; i < n_choices; i++) {
            int attr = (i == *highlight) ? (COLOR_PAIR(3) | A_REVERSE | A_BOLD) : COLOR_PAIR(cor_menu);
            
            // The usable width inside the box is box_width - 2 (to account for borders)
            draw_centered_text(main_menu_win, i + 1, 1, box_width - 2, options[i].option, attr);
        }
        wnoutrefresh(main_menu_win);
        
        // 4. Draw Description Text using the new function
        //int desc_y = menu_y_start + (n_choices + 2) + 2;
        //draw_centered_text(stdscr, desc_y, 0, term_w, options[*highlight].text, COLOR_PAIR(7) | A_BOLD);
        
                        
        // 6. Draw the Status Bar    

        wborder_set(bar_win, &ls, &rs, &ts, &bs, &tl, &tr, &bl, &br);

        wbkgd(shadow_bar, COLOR_PAIR(24));
        wnoutrefresh(shadow_bar);
        
        wattron(bar_win, COLOR_PAIR(11));
        wbkgd(bar_win, COLOR_PAIR(11));
        wattroff(bar_win, COLOR_PAIR(11));
        
        char str_bar[term_w];
        snprintf(str_bar, sizeof(str_bar), "%s", CITY);
        
        // Use wcwidth to properly calculate width for wide characters
        int city_width = get_visual_width(str_bar);
        // Also ensure we're calculating the width correctly for the status bar area
        int bar_width = term_w - 5;
        
        draw_centered_text(bar_win, 1, 1, bar_width, "", COLOR_PAIR(11) | A_BOLD);
        wattron(bar_win, COLOR_PAIR(11) | A_BOLD);
        mvwprintw(bar_win, 1, 1, _("Location: "));
        wattroff(bar_win, COLOR_PAIR(11) | A_BOLD);

        wattron(bar_win, COLOR_PAIR(6));
        mvwprintw(bar_win, 1, 11, " %s ", str_bar);
        wattroff(bar_win, COLOR_PAIR(6));

        wattron(bar_win, COLOR_PAIR(11) | A_BOLD);
        mvwprintw(bar_win, 1, 11 + city_width + 2, _("┃ Date/Time: "));        
        wattroff(bar_win, COLOR_PAIR(11) | A_BOLD);

        wattron(bar_win, COLOR_PAIR(6));
        mvwprintw(bar_win, 1, 11 + city_width + 2 + 13, " %02d/%02d/%04d %02d:%02d:%02d ", DD, MM, YY, HH, MIN, SEC);
        wattroff(bar_win, COLOR_PAIR(6));

        wattron(bar_win, COLOR_PAIR(11) | A_BOLD);
        mvwprintw(bar_win, 1, 11 + city_width + 2 + 13 + 2 + 18, _("┃ Dst: "));        
        wattroff(bar_win, COLOR_PAIR(5) | A_BOLD);

        wattron(bar_win, COLOR_PAIR(6));
        mvwprintw(bar_win, 1, 11 + city_width + 2 + 13 + 2 + 18 + 7, " %2s ", (DST == 1)?_("Yes "):(DST == 0)?_("No  "):_("Auto"));
        wattroff(bar_win, COLOR_PAIR(6));

        wattron(bar_win, COLOR_PAIR(11) | A_BOLD);
        mvwprintw(bar_win, 1, 11 + city_width + 2 + 13 + 2 + 18 + 7 + 5, _("┃ Gen: "));        
        wattroff(bar_win, COLOR_PAIR(11) | A_BOLD);

        wattron(bar_win, COLOR_PAIR(6));
        mvwprintw(bar_win, 1, 11 + city_width + 2 + 13 + 2 + 18 + 7 + 5 + 7, " %s", (GENDER == 1)?"M":((GENDER == 2)?"F":"N"));
        wattroff(bar_win, COLOR_PAIR(6));

        wattron(bar_win, COLOR_PAIR(11) | A_BOLD);
        mvwprintw(bar_win, 1, 11 + city_width + 2 + 13 + 2 + 18 + 7 + 5 + 7 + 2, "┃");        
        wattroff(bar_win, COLOR_PAIR(11) | A_BOLD);

        wattron(bar_win, COLOR_PAIR(12));
        if (strcmp(MESSAGE, "") != 0) {
            wattron(bar_win, A_BOLD);
        }
        
        // === CÁLCULO DA MENSAGEM COM RETICÊNCIAS ===
        msg_start_x = 11 + city_width + 2 + 13 + 2 + 18 + 7 + 5 + 7 + 2 + 2 + 1;
        int limite_borda_direita = bar_width - 1;
        espaco_remanescente = limite_borda_direita - msg_start_x;

        if (espaco_remanescente < 0) espaco_remanescente = 0;

        wattron(bar_win, COLOR_PAIR(12));
        if (strcmp(MESSAGE, "") != 0) {
            wattron(bar_win, A_BOLD);
        }

        char *msg_para_exibir = (strcmp(MESSAGE, "") == 0) ? options[*highlight].text : MESSAGE;
        char msg_final[term_w];

        // Se a mensagem original for maior do que o espaço que temos na tela
        if (get_visual_width(msg_para_exibir) > espaco_remanescente) {
            // Reserva apenas 1 espaço para a reticência Unicode ("…")
            int espaco_para_texto = espaco_remanescente - 1;
            if (espaco_para_texto < 0) espaco_para_texto = 0;

            // Corta o texto e concatena o caractere único de reticências
            snprintf(msg_final, sizeof(msg_final), "%.*s…", espaco_para_texto, msg_para_exibir);
        } else {
            snprintf(msg_final, sizeof(msg_final), "%s", msg_para_exibir);
        }


        mvwprintw(bar_win, 1, msg_start_x, "%s", msg_final);        
        wattroff(bar_win, COLOR_PAIR(12) | A_BOLD | A_BLINK);

        wnoutrefresh(bar_win);
        doupdate();

        snprintf(MESSAGE, sizeof(MESSAGE), "%s", "");
        
        
        c = wgetch(main_menu_win);
        switch(c) {
            case KEY_UP:
            case KEY_LEFT:
                snprintf(MESSAGE, sizeof(MESSAGE), "%s", "");
                *highlight = (*highlight == 0) ? n_choices - 1 : *highlight - 1;
                break;
            case KEY_DOWN:
            case KEY_RIGHT:
                snprintf(MESSAGE, sizeof(MESSAGE), "%s", "");
                *highlight = (*highlight == n_choices - 1) ? 0 : *highlight + 1;
                break;
            case 10: // Enter
                choice = *highlight;
                //if (options[choice].command != NULL) options[choice].command();
                break;

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    int start_x_absoluto = getbegx(main_menu_win);
                    int end_x_absoluto = start_x_absoluto + getmaxx(main_menu_win);
                    
                    int linha_clique_janela = event.y - getbegy(main_menu_win);
                    int offset_inicio_dados = 1; // As opções começam na linha 1 devido à borda superior
                    int linha_clique_dados = linha_clique_janela - offset_inicio_dados;

                    // 1. Verifica se o clique ocorreu dentro dos limites horizontais do menu
                    if (event.x >= start_x_absoluto && event.x < end_x_absoluto) {
                        
                        // 2. Verifica se a linha clicada corresponde a uma opção válida do menu
                        if (linha_clique_dados >= 0 && linha_clique_dados < n_choices) {
                            
                            // CORREÇÃO CRÍTICA: Sem scrollbar, a linha clicada é DIRETAMENTE o índice do item
                            *highlight = linha_clique_dados;

                            // 3. Verifica se foi um DUPLO CLIQUE para disparar a ação do ENTER
                            if (event.bstate & BUTTON1_DOUBLE_CLICKED) {
                                choice = *highlight;

                                // 3. Draw Menu Options
                                for(int i = 0; i < n_choices; i++) {
                                    int attr = (i == *highlight) ? (COLOR_PAIR(3) | A_REVERSE | A_BOLD) : COLOR_PAIR(cor_menu);
                                    
                                    // The usable width inside the box is box_width - 2 (to account for borders)
                                    draw_centered_text(main_menu_win, i + 1, 1, box_width - 2, options[i].option, attr);
                                }
                                wnoutrefresh(main_menu_win);
                                doupdate();

                                napms(40);

                                break; 
                            }
                        }
                    }
                }
                break;
            }
    
            case 27: // ESC
                choice = n_choices;
                break;
        }
        if(choice != -1) break; 
    }

    delwin(main_menu_win);
    delwin(shadow_win);
    
    return choice;
}


void action_exit() {
    printf("Exiting program...\n");

    delwin(bar_win);
    delwin(shadow_bar);
    
    endwin();    
    terminate_database();

    exit(0);
}


void call_chart_now() {
    struct tm city_time;
    double lat = 0.0, lon = 0.0, elev = 0.0;
    double tz_offset = 0.0;
    char country[100] = "";
    char tz_iana[100] = "";

    // 1. Captura o instante atual universal (UTC), independente do fuso da máquina
    time_t raw_time;
    time(&raw_time);
    gmtime_r(&raw_time, &city_time);

    // 2. Busca as coordenadas e o fuso da DEFAULT_CITY no banco
    sqlite3 *db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in call_chart_now\n");
        return;
    }

    const char *sql_select = "SELECT a.lat, a.lon, a.elev, a.country, a.gmt_offset_secs, a.timezone FROM cities a LEFT JOIN counties c ON a.county_id = c.id WHERE a.country = ? AND a.state = ? COLLATE GLOBAL_SEM_ACENTO AND COALESCE(c.county, '') = ? AND a.city = ? COLLATE GLOBAL_SEM_ACENTO;";
    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, sql_select, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement in call_chart_now: %s\n", sqlite3_errmsg(db));
        close_database(db);
        return;
    }

    char city[100];
    snprintf(city, sizeof(city), "%s", DEFAULT_CITY);

    sqlite3_bind_text(stmt, 1, DEFAULT_COUNTRY, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, DEFAULT_STATE, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, DEFAULT_COUNTY, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, city, -1, SQLITE_STATIC);

    int found = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        lat  = sqlite3_column_double(stmt, 0);
        lon  = sqlite3_column_double(stmt, 1);
        elev = sqlite3_column_double(stmt, 2);
        snprintf(country, sizeof(country), "%s", (const char *)sqlite3_column_text(stmt, 3));
        tz_offset = sqlite3_column_double(stmt, 4) / 3600.0;
        snprintf(tz_iana, sizeof(tz_iana), "%s", (const char *)sqlite3_column_text(stmt, 5));
        found = 1;
    }

    sqlite3_finalize(stmt);
    close_database(db);

    if (!found) {
        fprintf(stderr, "Warning: City '%s' not found in database.\n", city);
    }

    // 1. Converte UTC para o horário padrão local da DEFAULT_CITY (sem DST ainda)
    city_time.tm_sec += (int)(tz_offset * 3600.0);
    timegm(&city_time);

    // 2. Agora city_time está no horário local da cidade! Consulta o DST nesse horário local:
    int dst_secs = obter_segundos_dst_na_data(
        tz_iana,
        city_time.tm_year + 1900,
        city_time.tm_mon + 1,
        city_time.tm_mday,
        city_time.tm_hour,
        city_time.tm_min
    );

    double dst_offset = (dst_secs > -9000) ? ((double)dst_secs / 3600.0) : 0.0;

    // 3. Se houver horário de verão ativo na cidade, avança o relógio local pelo DST
    if (dst_secs > 0) {
        city_time.tm_sec += dst_secs;
        timegm(&city_time);
    }

    TZ_OFFSET  = tz_offset;
    DST_OFFSET = dst_offset;
    tz_offset  = tz_offset + dst_offset;


    GENDER = get_default_gender();

    snprintf(COUNTRY, sizeof(COUNTRY), "%s", country);
    snprintf(CITY, sizeof(CITY), "%s", city);
    snprintf(STATE, sizeof(STATE), "%s", DEFAULT_STATE);
    snprintf(TZ_IANA, sizeof(TZ_IANA), "%s", tz_iana);
    snprintf(CHART_NAME, 100, _("Here And Now"));

    QUICK_CHART = true;

    chart(&city_time, TZ_TIME, SE_GREG_CAL, lat, lon, elev, tz_offset, TZ_IANA, city, country, true, 1, CHART_NAME, HOUSE_SYSTEM, GENDER, DARK_MODE, false, RADIX, 0, 0, 0, 0.0, 0.0, NULL, NULL, NULL, -1, -1, NULL, 0.0, NULL, 0.0, NULL, NULL, 0, 0, NULL, NULL, 0.0, 0.0);
}



void call_chart() {
    struct tm local_time_struct;
    memset(&local_time_struct, 0, sizeof(struct tm));

    local_time_struct.tm_year  = YY - 1900;
    local_time_struct.tm_mon   = MM - 1;
    local_time_struct.tm_mday  = DD;
    local_time_struct.tm_hour  = HH;
    local_time_struct.tm_min   = MIN;
    local_time_struct.tm_sec   = SEC;
    local_time_struct.tm_isdst = DST;

    int tipo_time = TZ_TIME;

    int corte = obter_corte_gregoriano_por_tz(TZ_IANA);
    int gregflag = determinar_calendario_swe(YY, MM, DD, CAL_AUTO, corte);
    double offset_total = (double)obter_offset_total_segundos(TZ_IANA, LON, YY, MM, DD, HH, MIN, gregflag, &tipo_time) / 3600.0;

    // Normaliza tm_wday e tm_yday de forma neutra (sem depender do fuso da máquina)
    normalizar_struct_tm(&local_time_struct, gregflag);

    //double dst_offset = (double)obter_segundos_dst_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600.0; 
    //double tz_offset  = (double)obter_segundos_gmt_na_data(TZ_IANA, YY, MM, DD, HH, MIN) / 3600.0;   

    //tz_offset = tz_offset + dst_offset;

    QUICK_CHART = false;

    chart(&local_time_struct, tipo_time, gregflag, LAT, LON, ELEV, offset_total, TZ_IANA, CITY, COUNTRY, false, 0, CHART_NAME, HOUSE_SYSTEM, GENDER, DARK_MODE, false, RADIX, 0, 0, 0, 0.0, 0.0, NULL, NULL, NULL, -1, -1, NULL, 0.0, NULL, 0.0, NULL, NULL, 0, 0, NULL, NULL, 0.0, 0.0);
}



void load_default_values() {
    time_t tempo_atual = time(NULL);

    struct tm local_tm;
    struct tm *local = localtime_r(&tempo_atual, &local_tm);

    YY = local->tm_year + 1900;
    MM = local->tm_mon + 1;
    DD = local->tm_mday;
    HH = local->tm_hour;
    MIN = local->tm_min;
    SEC = local->tm_sec;

    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;

    db = open_database();
    if (!db) {
        fprintf(stderr, "Failed to open database in load_default_values\n");
        return;
    }

    const char *sql_select_city = "SELECT c.city, c.country, c.state, c.timezone, p.dst, p.dark_mode, p.house_system, p.triplicity_system, p.gender, p.show_modern_planets, p.language, p.time_key, p.antiscia_as_promissor, p.pd_arc_calc, p.zod_pd_with_lat, p.stars_as_promissor, p.theme FROM profiles p INNER JOIN cities c ON p.city_id = c.id WHERE p.profile = ?;";
    rc = sqlite3_prepare_v2(db, sql_select_city, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Failed to prepare statement (main): %s\n", sqlite3_errmsg(db));
        close_database(db);
        return;
    }
    sqlite3_bind_text(stmt, 1, "default", -1, SQLITE_STATIC);
    
    //int found = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {        
        const char *city = (const char*)sqlite3_column_text(stmt, 0);
        const char *country = (const char*)sqlite3_column_text(stmt, 1);
        const char *state = (const char*)sqlite3_column_text(stmt, 2);
        const char *timezone = (const char*)sqlite3_column_text(stmt, 3);
        int dst = sqlite3_column_int(stmt, 4);
        int dark_mode = sqlite3_column_int(stmt, 5);
        const char *db_house_system = (const char*)sqlite3_column_text(stmt, 6);
        //int triplicity_system = sqlite3_column_int(stmt, 6);
        int gender_id = sqlite3_column_int(stmt, 8);
        int show_mod = sqlite3_column_int(stmt, 9);
        const char *def_lang = (const char*)sqlite3_column_text(stmt, 10);
        int key = sqlite3_column_int(stmt, 11);
        int ant_prom = sqlite3_column_int(stmt, 12);
        int pd_arc_calc = sqlite3_column_int(stmt, 13);
        int zod_pd_with_lat = sqlite3_column_int(stmt, 14);
        int star_prom = sqlite3_column_int(stmt, 15);
        int theme_id = sqlite3_column_int(stmt, 16);
    
        if (city) snprintf(DEFAULT_CITY, sizeof(DEFAULT_CITY), "%s", city);
        if (country) snprintf(DEFAULT_COUNTRY, sizeof(DEFAULT_COUNTRY), "%s", country);
        if (state) snprintf(DEFAULT_STATE, sizeof(DEFAULT_STATE), "%s", state);
        if (timezone) snprintf(DEFAULT_TZ_IANA, 100, "%s", timezone);
        
        if (city) snprintf(CITY, sizeof(CITY), "%s", city);
        if (country) snprintf(COUNTRY, sizeof(COUNTRY), "%s", country);
        if (state) snprintf(STATE, sizeof(STATE), "%s", state);
        if (timezone) snprintf(TZ_IANA, 100, "%s", timezone);

        if (def_lang) snprintf(LANGUAGE, 10, "%s", def_lang);

        DST = dst;
        DARK_MODE = dark_mode;

        TIME_KEY = key;
        ANT_PROM = ant_prom;
        STAR_PROM = star_prom;
        METODO_CALCULO_ATIVO = pd_arc_calc;
        ZOD_PD_WITH_LAT = zod_pd_with_lat;
        
        THEME = theme_id;
        
        if (db_house_system) {
            char *house_system = strdup(db_house_system);
            HOUSE_SYSTEM = house_system[0];
            free(house_system);
        }

        if (DARK_MODE) {
            FLAGS |= 0; //A_DIM | A_REVERSE;
        }
        else {
            FLAGS = 0;
        }

        GENDER = gender_id;

        if (show_mod > 0) {
            show_modern_planets = true;
        }
        else {
            show_modern_planets = false;
        }
            
        //found = 1;
    }
    // if (found && strcmp(TZ_IANA, "") == 0)
    //     get_iana_timezone(CITY, STATE, COUNTRY, &TZ_IANA);
    
    sqlite3_finalize(stmt);
    
    sqlite3_stmt *stmt_theme;
    const char *sql_select_themes = "SELECT color1, color2 FROM themes WHERE id = ? ORDER BY id;";
    rc = sqlite3_prepare_v2(db, sql_select_themes, -1, &stmt_theme, NULL);
    if (rc == SQLITE_OK) {
        
        sqlite3_bind_int(stmt_theme, 1, THEME);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int color1 = sqlite3_column_int(stmt_theme, 0);
            int color2 = sqlite3_column_int(stmt_theme, 1);

            COLOR_BACK_1 = color1;
            COLOR_BACK_2 = color2;
        }            
        sqlite3_finalize(stmt_theme);
    }

    close_database(db);
}


void show_text_file(const char* filename, const char* title, int from_line) {
    
    char help_path[512];
    snprintf(help_path, sizeof(help_path), "%s/%s", CONFIG_PATH, filename);
    
    char* file_content = load_file_content(help_path);
    
    char** help_lines;
    int line_count;

    int term_w = getmaxx(stdscr);
    int term_h = getmaxy(stdscr);
    
    int win_w = (term_w > 71) ? MAX_HELP_LINE_WIDTH + 4 : term_w - 3;
    int win_h = (term_h > 20) ? 20 : term_h - 4;
    int win_x = (term_w - win_w) / 2;
    int win_y = (term_h - win_h) / 2;
    
    if (file_content) {
        help_lines = split_lines_wrap(file_content, &line_count, win_w - 4);
        if (!help_lines) {
            // Fallback to hardcoded text if splitting fails
            free(file_content);
            help_lines = NULL;
        }
    }
    
    if (!help_lines) {
        const char *default_help_text[] = {
            "Welcome to the MorceNOX™ ASTRO!",
            "===============================",
            "",
            "This program allows you to create and view astrological charts.",
            "",
            "Press Q or ESC to return to menu.",
            NULL  // Sentinel to mark end of array
        };
        
        // Make a copy of the array to work with
        line_count = 0;
        while (default_help_text[line_count] != NULL) {
            line_count++;
        }
        
        help_lines = malloc((line_count + 1) * sizeof(char*));
        if (help_lines) {
            for (int i = 0; i < line_count; i++) {
                help_lines[i] = strdup(default_help_text[i]);
            }
            help_lines[line_count] = NULL;
        }
    }
    
    if (!help_lines) {
        return; // Failed to load help content
    }
    
    WINDOW *help_win = newwin(win_h, win_w, win_y, win_x);
    WINDOW *shadow_win = newwin(win_h, win_w, win_y + 1, win_x + 1);

    int txt_h = win_h - 4;
    int txt_w = win_w - 4; // Mantém o espaço da scrollbar na direita
    int txt_y = win_y + 2; // Desce 2 linhas em relação à borda para pular o título
    int txt_x = win_x + 1; // Avança 1 coluna em relação à borda esquerda
    WINDOW *txt_win = newwin(txt_h, txt_w, txt_y, txt_x);
    
    if (!help_win || !shadow_win || !txt_win) {
        if (txt_win) delwin(txt_win);
        if (help_win) delwin(help_win);
        if (shadow_win) delwin(shadow_win);
                
        // Clean up allocated memory
        for (int i = 0; help_lines[i] != NULL; i++) {
            free(help_lines[i]);
        }
        free(help_lines);
        if (file_content) free(file_content);

        return;
    }



    char **topics = NULL;
    int *indices;
    int topic_count = 0;
    
    indices = get_topics_grep_split(&topics, &topic_count, help_path, win_w - 4);

    char *title2 = "";
    int index = 0;
    for (int i = 0; i < topic_count; i++) {
        if (indices[i] == from_line) {
            index = i;
            title2 = &help_lines[indices[i]-1][10];
            break;
        }
    }

    char title0[txt_w];
    snprintf(title0, txt_w, "%s - %s", title, title2);

    wbkgd(shadow_win, COLOR_PAIR(24));
    wnoutrefresh(shadow_win);
    
    wbkgd(help_win, COLOR_PAIR(22) | FLAGS);
    wbkgd(txt_win, COLOR_PAIR(22) | FLAGS);

    box(help_win, 0, 0);
    wattron(help_win, A_BOLD);
    mvwprintw(help_win, 0, (win_w - get_visual_width(title0)) / 2, title0);
    wattroff(help_win, A_BOLD);
   
    // Calculate how many lines we can display
    int max_lines = win_h - 4;  // Leave space for border and title
    int start_line = from_line;
    int key;
    int done = 0;

    curs_set(0);
    nodelay(help_win, FALSE);
    keypad(help_win, TRUE);

    int col_fechar = getmaxx(help_win) - 4;

    mvwprintw(help_win, 0, col_fechar, "[");
    mvwprintw(help_win, 0, col_fechar + 2, "]");

    wattron(help_win, A_BOLD);
    mvwprintw(help_win, 0, col_fechar + 1, "✖");
    wattroff(help_win, A_BOLD);

    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(225);

    drag_and_drop_on();

    //leaveok(stdscr, TRUE);
    //leaveok(shadow_win, TRUE);
    //leaveok(help_win, TRUE);
    //leaveok(txt_win, TRUE);
    
    while (!done) {
        werase(txt_win);

        title2 = &help_lines[indices[index]-1][10];
        snprintf(title0, txt_w, "%s - %s", title, title2);

        box(help_win, 0, 0);
        wattron(help_win, A_BOLD);
        mvwprintw(help_win, 0, (win_w - get_visual_width(title0)) / 2, title0);
        wattroff(help_win, A_BOLD);
        
        mvwprintw(help_win, 0, col_fechar, "[");
        mvwprintw(help_win, 0, col_fechar + 2, "]");
    
        wattron(help_win, A_BOLD);
        mvwprintw(help_win, 0, col_fechar + 1, "✖");
        wattroff(help_win, A_BOLD);
        
        int display_lines = 0;
        for (int i = start_line; i < line_count && display_lines < max_lines; i++) {
            if (help_lines[i]) {
                if (strstr(help_lines[i], "•") != NULL) wattron(txt_win, A_BOLD);
                mvwprintw(txt_win, display_lines, 0, "%s", help_lines[i]);
                if (strstr(help_lines[i], "•") != NULL) wattroff(txt_win, A_BOLD);
                display_lines++;
            }
        }

        //mvwprintw(help_win, win_h - 1, 2, _(" Q or ESC: return to the main menu "));
        
        // Draw scrollbar if needed
        //if (line_count > max_lines) {
            int scrollbar_height = max_lines;
            //int scrollbar_pos = (start_line * scrollbar_height) / (line_count - max_lines);
            
            // for (int i = 0; i < scrollbar_height; i++) {
            //     if (i >= scrollbar_pos && i < scrollbar_pos + 1) {
            //         mvwaddch(help_win, 2 + i, win_w - 2, ACS_BLOCK);
            //     } else {
            //         mvwaddch(help_win, 2 + i, win_w - 2, ACS_VLINE);
            //     }
            // }
        //}
        int flag = 0;
        if (DARK_MODE) flag |= A_DIM | A_REVERSE;
        wattron(help_win, COLOR_PAIR(28) | flag);
        desenhar_scrollbar(help_win, start_line, line_count, scrollbar_height, 1);
        wattroff(help_win, COLOR_PAIR(28) | flag);

        mvwaddstr(help_win, 1, win_w - 2, "▲");
        mvwaddstr(help_win, win_h - 2, win_w - 2, "▼");
        
        wnoutrefresh(help_win);
        wnoutrefresh(txt_win);
        doupdate();

        key = wgetch(help_win);
        
        switch (key) {
            case KEY_UP:
                if (start_line > 0) {
                    start_line--;

                    if (index > 0) {
                        if (start_line < indices[index]) {
                            index--;
                        }
                    }
                }
                break;
            case KEY_DOWN:
                if (start_line < line_count - max_lines) {
                    start_line++;

                    if (index < topic_count - 1) {
                        if (start_line >= indices[index+1]) {
                            index++;
                        }
                    }
                }
                break;
            case KEY_PPAGE:
                if (start_line > max_lines) {
                    start_line -= max_lines;
                } else {
                    start_line = 0;
                }
                if (index > 0) {
                    if (start_line < indices[index]) {
                        index--;
                    }
                }
                break;
            case KEY_NPAGE:
                if (start_line < line_count - max_lines) {
                    start_line += max_lines;
                } else {
                    start_line = line_count - max_lines;
                }
                if (start_line < 0) start_line = 0;

                if (index < topic_count - 1) {
                    if (start_line >= indices[index+1]) {
                        index++;
                    }
                }
                break;
            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    
                    // --- NOVA LÓGICA: DETECÇÃO DE CLIQUE EM LINKS DINÂMICOS ---
                    int txt_beg_x = getbegx(txt_win);
                    int txt_beg_y = getbegy(txt_win);
                    int txt_max_x = getmaxx(txt_win);
                    int txt_max_y = getmaxy(txt_win);

                    // Verifica se o clique ocorreu dentro dos limites da janela de texto (txt_win)
                    if (event.y >= txt_beg_y && event.y < txt_beg_y + txt_max_y &&
                        event.x >= txt_beg_x && event.x < txt_beg_x + txt_max_x) {
                        
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            // Descobre qual linha relativa da janela foi clicada e soma ao start_line atual
                            int linha_relativa_janela = event.y - txt_beg_y;
                            int linha_real_arquivo = start_line + linha_relativa_janela;
                            
                            // Descobre a coluna clicada em relação ao início do texto
                            int col_clique_texto = event.x - txt_beg_x;

                            // Garante que estamos dentro do limite do arquivo
                            if (linha_real_arquivo < line_count && help_lines[linha_real_arquivo]) {                                
                                char *url_detectada = extrair_url_da_posicao(help_lines[linha_real_arquivo], col_clique_texto);
                             
                                if (url_detectada != NULL) {
                                    if (show_confirm_yesno(url_detectada, _("Are you sure you want to OPEN this link?"))) {
                                        touchwin(shadow_bar);
                                        wnoutrefresh(shadow_bar);
                                        touchwin(bar_win);
                                        wnoutrefresh(bar_win);
                                        touchwin(shadow_win);
                                        wnoutrefresh(shadow_win);
                                        touchwin(help_win);
                                        wnoutrefresh(help_win);
                                        touchwin(txt_win);
                                        wnoutrefresh(txt_win);
                                        doupdate();

                                        abrir_no_navegador(url_detectada);

                                    } else {
                                        touchwin(shadow_bar);
                                        wnoutrefresh(shadow_bar);
                                        touchwin(bar_win);
                                        wnoutrefresh(bar_win);
                                        touchwin(shadow_win);
                                        wnoutrefresh(shadow_win);
                                        touchwin(help_win);
                                        wnoutrefresh(help_win);
                                        touchwin(txt_win);
                                        wnoutrefresh(txt_win);
                                        doupdate();
                                    }
                                    free(url_detectada); // Libera a memória alocada pela busca

                                    mousemask(BUTTON1_PRESSED | BUTTON1_RELEASED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | REPORT_MOUSE_POSITION, NULL);
                                    mouseinterval(225);
                                    drag_and_drop_on();
                                    break; // Para o processamento do mouse aqui

                                }
                            }
                        }
                    }
                    // --- FIM DA NOVA LÓGICA ---

                    int col_clique_janela = event.x - getbegx(help_win);
                    
                    // Define matematicamente a caixa de clique do botão fechar
                    int col_inicio_fechar = getmaxx(help_win) - 4;
                    int col_fim_fechar = col_inicio_fechar + 3; // Abrange '[X]'
                    
                                      
                    int linha_clique_janela = event.y - getbegy(help_win);

                    // ========================================================
                    // NOVO ROTEAMENTO: O clique acertou o botão [X]?
                    // ========================================================
                    if (linha_clique_janela == 0 && col_clique_janela >= col_inicio_fechar && col_clique_janela < col_fim_fechar) {
                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) {
                            done = 1;
                            break;
                        }
                    }

                    // 1. Descobre a coluna onde a barra é desenhada
                    int col_scrollbar_absoluta = getbegx(help_win) + (getmaxx(help_win) - 2);
                    
                    // --- CLIQUE NA SETA PARA CIMA (▲) ---
                    if (event.x == col_scrollbar_absoluta && linha_clique_janela == 1) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            // Define temporariamente a janela como não-bloqueante para checar o release
                            nodelay(help_win, TRUE); 
                            
                            while (1) {
                                if (start_line > 0) {
                                    start_line--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado

                                    if (index > 0) {
                                        if (start_line < indices[index]) {
                                            index--;
                                        }
                                    }

                                    title2 = &help_lines[indices[index]-1][10];
                                    snprintf(title0, txt_w, "%s - %s", title, title2);

                                    box(help_win, 0, 0);
                                    wattron(help_win, A_BOLD);
                                    mvwprintw(help_win, 0, (win_w - get_visual_width(title0)) / 2, title0);
                                    wattroff(help_win, A_BOLD);
                                    
                                    mvwprintw(help_win, 0, col_fechar, "[");
                                    mvwprintw(help_win, 0, col_fechar + 2, "]");
                                
                                    wattron(help_win, A_BOLD);
                                    mvwprintw(help_win, 0, col_fechar + 1, "✖");
                                    wattroff(help_win, A_BOLD);

                                    //mvwprintw(help_win, win_h - 1, 2, _(" Q or ESC: return to the main menu "));
                                    
                                    // Atualiza a tela para o usuário ver o texto subindo em tempo real
                                    werase(txt_win);
                                    int display_lines = 0;
                                    for (int i = start_line; i < line_count && display_lines < max_lines; i++) {
                                        if (help_lines[i]) {
                                            if (strstr(help_lines[i], "•") != NULL) wattron(txt_win, A_BOLD);
                                            mvwprintw(txt_win, display_lines, 0, "%s", help_lines[i]);
                                            if (strstr(help_lines[i], "•") != NULL) wattroff(txt_win, A_BOLD);
                                            display_lines++;
                                        }
                                    }
                                    desenhar_scrollbar(help_win, start_line, line_count, max_lines, 1);
                                    wnoutrefresh(help_win);
                                    wnoutrefresh(txt_win);
                                    doupdate();
                                }
                                
                                // Pausa curta (em microssegundos) para controlar a velocidade da rolagem
                                napms(80); 

                                // Verifica se há um novo evento de mouse indicando o RELEASE
                                int ch_check = wgetch(help_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break; // O usuário soltou o botão, para a rolagem!
                                        }
                                    }
                                }
                            }
                            nodelay(help_win, FALSE); // Restaura o modo bloqueante original
                        }
                        else if (event.bstate & BUTTON1_CLICKED) {
                            nodelay(help_win, TRUE);
                            if (start_line > 0) {
                                start_line--; // Rola 1 por 1 ou 2 por 2 enquanto pressionado

                                if (index > 0) {
                                    if (start_line < indices[index]) {
                                        index--;
                                    }
                                }

                                title2 = &help_lines[indices[index]-1][10];
                                snprintf(title0, txt_w, "%s - %s", title, title2);


                                box(help_win, 0, 0);
                                wattron(help_win, A_BOLD);
                                mvwprintw(help_win, 0, (win_w - get_visual_width(title0)) / 2, title0);
                                wattroff(help_win, A_BOLD);
                                
                                mvwprintw(help_win, 0, col_fechar, "[");
                                mvwprintw(help_win, 0, col_fechar + 2, "]");
                            
                                wattron(help_win, A_BOLD);
                                mvwprintw(help_win, 0, col_fechar + 1, "✖");
                                wattroff(help_win, A_BOLD);

                                //mvwprintw(help_win, win_h - 1, 2, _(" Q or ESC: return to the main menu "));
                                    
                                
                                // Atualiza a tela para o usuário ver o texto subindo em tempo real
                                werase(txt_win);
                                int display_lines = 0;
                                for (int i = start_line; i < line_count && display_lines < max_lines; i++) {
                                    if (help_lines[i]) {
                                        if (strstr(help_lines[i], "•") != NULL) wattron(txt_win, A_BOLD);
                                        mvwprintw(txt_win, display_lines, 0, "%s", help_lines[i]);
                                        if (strstr(help_lines[i], "•") != NULL) wattroff(txt_win, A_BOLD);
                                        display_lines++;
                                    }
                                }
                                desenhar_scrollbar(help_win, start_line, line_count, max_lines, 1);
                                wnoutrefresh(help_win);
                                wnoutrefresh(txt_win);
                                doupdate();
                            }
                            nodelay(help_win, FALSE);                            
                        }
                    }
                    
                    // --- CLIQUE NA SETA PARA BAIXO (▼) ---
                    else if (event.x == col_scrollbar_absoluta && linha_clique_janela == win_h - 2) {
                        if (event.bstate & BUTTON1_PRESSED) {
                            nodelay(help_win, TRUE);
                            
                            while (1) {
                                if (start_line < line_count - max_lines) {
                                    start_line++;

                                    if (index < topic_count - 1) {
                                        if (start_line >= indices[index+1]) {
                                            index++;
                                        }
                                    }

                                    title2 = &help_lines[indices[index]-1][10];
                                    snprintf(title0, txt_w, "%s - %s", title, title2);

                                    
                                    box(help_win, 0, 0);
                                    wattron(help_win, A_BOLD);
                                    mvwprintw(help_win, 0, (win_w - get_visual_width(title0)) / 2, title0);
                                    wattroff(help_win, A_BOLD);
                                    
                                    mvwprintw(help_win, 0, col_fechar, "[");
                                    mvwprintw(help_win, 0, col_fechar + 2, "]");
                                
                                    wattron(help_win, A_BOLD);
                                    mvwprintw(help_win, 0, col_fechar + 1, "✖");
                                    wattroff(help_win, A_BOLD);

                                    //mvwprintw(help_win, win_h - 1, 2, _(" Q or ESC: return to the main menu "));
                                    

                                    werase(txt_win);
                                    int display_lines = 0;
                                    for (int i = start_line; i < line_count && display_lines < max_lines; i++) {
                                        if (help_lines[i]) {
                                            if (strstr(help_lines[i], "•") != NULL) wattron(txt_win, A_BOLD);
                                            mvwprintw(txt_win, display_lines, 0, "%s", help_lines[i]);
                                            if (strstr(help_lines[i], "•") != NULL) wattroff(txt_win, A_BOLD);
                                            display_lines++;
                                        }
                                    }
                                    desenhar_scrollbar(help_win, start_line, line_count, max_lines, 1);
                                    wnoutrefresh(help_win);
                                    wnoutrefresh(txt_win);
                                    doupdate();
                                } else {
                                    break; // Chegou ao fim do arquivo
                                }
                                
                                napms(80); // Velocidade da rolagem (80 milissegundos)

                                int ch_check = wgetch(help_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                    }
                                }
                            }
                            nodelay(help_win, FALSE);
                        }
                        else if (event.bstate & BUTTON1_CLICKED) {
                            nodelay(help_win, TRUE);
                            if (start_line < line_count - max_lines) {
                                start_line++;

                                if (index < topic_count - 1) {
                                    if (start_line >= indices[index+1]) {
                                        index++;
                                    }
                                }
                                
                                title2 = &help_lines[indices[index]-1][10];
                                snprintf(title0, txt_w, "%s - %s", title, title2);


                                box(help_win, 0, 0);
                                wattron(help_win, A_BOLD);
                                mvwprintw(help_win, 0, (win_w - get_visual_width(title0)) / 2, title0);
                                wattroff(help_win, A_BOLD);
                                
                                mvwprintw(help_win, 0, col_fechar, "[");
                                mvwprintw(help_win, 0, col_fechar + 2, "]");
                            
                                wattron(help_win, A_BOLD);
                                mvwprintw(help_win, 0, col_fechar + 1, "✖");
                                wattroff(help_win, A_BOLD);

                                //mvwprintw(help_win, win_h - 1, 2, _(" Q or ESC: return to the main menu "));
                                


                                werase(txt_win);
                                int display_lines = 0;
                                for (int i = start_line; i < line_count && display_lines < max_lines; i++) {
                                    if (help_lines[i]) {
                                        if (strstr(help_lines[i], "•") != NULL) wattron(txt_win, A_BOLD);
                                        mvwprintw(txt_win, display_lines, 0, "%s", help_lines[i]);
                                        if (strstr(help_lines[i], "•") != NULL) wattroff(txt_win, A_BOLD);
                                        display_lines++;
                                    }
                                }
                                desenhar_scrollbar(help_win, start_line, line_count, max_lines, 1);
                                wnoutrefresh(help_win);
                                wnoutrefresh(txt_win);
                                doupdate();
                            }
                            nodelay(help_win, FALSE);                          
                        }
                    }
                  
                    // 2. Verifica se o clique do mouse ocorreu exatamente na coluna da barra de rolagem
                    else if (event.x == col_scrollbar_absoluta) {
                        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED | REPORT_MOUSE_POSITION)) {
                            nodelay(help_win, TRUE);
                            
                            // --- DETECÇÃO DO TRILHO (O SEGREDO PARA EVITAR O SALTO) ---
                            int max_scroll_y = line_count - max_lines;
                            if (max_scroll_y < 0) max_scroll_y = 0;

                            // Calcula exatamente qual é a linha visual atual do trilho na tela
                            int linha_trilho_atual = 0;
                            if (max_scroll_y > 0 && max_lines > 1) {
                                linha_trilho_atual = (start_line * (max_lines - 1)) / max_scroll_y;
                            }
                            // Ajusta para a coordenada interna da janela (considerando o offset inicial 2)
                            int linha_trilho_janela = linha_trilho_atual + 2;

                            // Se o clique foi EXATAMENTE em cima do trilho, entramos no modo de arrasto relativo
                            int modo_arrasto_trilho = (linha_clique_janela == linha_trilho_janela);
                            
                            // Guarda a posição inicial do clique para calcular o deslocamento (delta)
                            int linha_inicial_mouse = linha_clique_janela;
                            int start_line_original = start_line;

                            while (1) {
                                int novo_offset = start_line;

                                if (modo_arrasto_trilho) {
                                    // MODO ARRASTO RELATIVO: Move proporcionalmente ao movimento da mão do usuário
                                    int delta_mouse = linha_clique_janela - linha_inicial_mouse;
                                    if (max_lines > 1 && max_scroll_y > 0) {
                                        int delta_scroll = (delta_mouse * max_scroll_y) / (max_lines - 1);
                                        novo_offset = start_line_original + delta_scroll;
                                    }
                                } else {
                                    // MODO CLIQUE ABSOLUTO: Mantém o comportamento de teleportar se clicar fora do trilho
                                    int offset_inicio_barra = 2; 
                                    int linha_clique_barra = linha_clique_janela - offset_inicio_barra;

                                    if (linha_clique_barra >= 0 && linha_clique_barra < max_lines) {                            
                                        if (max_lines > 1 && max_scroll_y > 0) {
                                            novo_offset = (linha_clique_barra * max_scroll_y) / (max_lines - 1);                                
                                        }
                                    }
                                }

                                // Limita os valores para não estourar os limites do arquivo
                                if (novo_offset < 0) novo_offset = 0;
                                if (novo_offset > max_scroll_y) novo_offset = max_scroll_y;

                                if (start_line != novo_offset) {
                                    //int old_line = start_line;
                                    start_line = novo_offset;

                                    if (start_line >= indices[index]) {
                                        for (int i = index; i < topic_count; i++) {
                                            if (i < topic_count - 1) {
                                                if (start_line < indices[i+1]) {
                                                    index = i;
                                                    break;
                                                }
                                            } else {
                                                index = i;
                                                break;
                                            } 
                                        }
                                    } else {                                        
                                        for (int i = index; i >= 0; i--) {
                                            if (i > 0) {
                                                if (start_line >= indices[i-1]) {
                                                    index = i - 1;
                                                    break;
                                                }
                                            } else {
                                                index = 0;
                                                break;
                                            }                                        
                                        }
                                    }

                                    // if (start_line != old_line) {
                                    //     for (int i = 0; i < topic_count; i++) {
                                    //         if (start_line >= indices[i]) {
                                    //             if (i < topic_count - 1) {
                                    //                 if (start_line < indices[i+1]) {
                                    //                     index = i;
                                    //                     break;
                                    //                 }
                                    //             } else {
                                    //                 index = i;
                                    //                 break;
                                    //             } 
                                    //         } else if (start_line == 0) {
                                    //             index = 0;
                                    //             break;
                                    //         }
                                    //     }
                                    // }                                

                                    title2 = &help_lines[indices[index]-1][10];
                                    snprintf(title0, txt_w, "%s - %s", title, title2);


                                    box(help_win, 0, 0);
                                    wattron(help_win, A_BOLD);
                                    mvwprintw(help_win, 0, (win_w - get_visual_width(title0)) / 2, title0);
                                    wattroff(help_win, A_BOLD);
                                    
                                    mvwprintw(help_win, 0, col_fechar, "[");
                                    mvwprintw(help_win, 0, col_fechar + 2, "]");
                                
                                    wattron(help_win, A_BOLD);
                                    mvwprintw(help_win, 0, col_fechar + 1, "✖");
                                    wattroff(help_win, A_BOLD);

                                    //mvwprintw(help_win, win_h - 1, 2, _(" Q or ESC: return to the main menu "));
                                    


                                    // Redesenha a interface
                                    werase(txt_win);
                                    int display_lines = 0;
                                    for (int i = start_line; i < line_count && display_lines < max_lines; i++) {
                                        if (help_lines[i]) {
                                            if (strstr(help_lines[i], "•") != NULL) wattron(txt_win, A_BOLD);
                                            mvwprintw(txt_win, display_lines, 0, "%s", help_lines[i]);
                                            if (strstr(help_lines[i], "•") != NULL) wattroff(txt_win, A_BOLD);
                                            display_lines++;
                                        }
                                    }
                                    desenhar_scrollbar(help_win, start_line, line_count, max_lines, 1);
                                    wnoutrefresh(help_win);
                                    wnoutrefresh(txt_win);
                                    doupdate();
                                }

                                // Se foi apenas um clique rápido fora do trilho, encerra imediatamente
                                if ((event.bstate & BUTTON1_CLICKED) && !modo_arrasto_trilho) {
                                    break;
                                }

                                napms(10); 

                                int ch_check = wgetch(help_win);
                                if (ch_check == KEY_MOUSE) {
                                    MEVENT check_event;
                                    if (getmouse(&check_event) == OK) {
                                        if (check_event.bstate & BUTTON1_RELEASED) {
                                            break;
                                        }
                                        linha_clique_janela = check_event.y - getbegy(help_win);
                                    }
                                } else if (ch_check != ERR) {
                                    ungetch(ch_check);
                                    break;
                                }
                            }
                            nodelay(help_win, FALSE);
                        }
                    }
                }
                break;
            }
                
            case 'q':
            case 27: // ESC
                done = 1;
                break;
        }
    }

    if (topic_count > 0) {
        for (int i = 0; i < topic_count; i++) {
            free(topics[i]);
        }
        free(topics);                    
        free(indices);
    }
    
    // Clean up
    for (int i = 0; help_lines[i] != NULL; i++) {
        free(help_lines[i]);
    }
    free(help_lines);
    if (file_content) free(file_content);
    delwin(txt_win);
    delwin(help_win);
    delwin(shadow_win);

    drag_and_drop_off();
}

void show_help_screen() {
    char path[285];
    char filename[21];

    snprintf(filename, sizeof(filename), "%s_%s.txt", "help", LANGUAGE);
    snprintf(path, sizeof(path), "%s/%s", CONFIG_PATH, filename);

    int term_w = getmaxx(stdscr);
    int win_w = (term_w > 71) ? MAX_HELP_LINE_WIDTH + 4 : term_w - 3;

    int line = select_topic(path, win_w - 4);
    
    if (line < 0) {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Help file could not be loaded!"));
        return;
    }
    else if (line > 0) {

        char *help_message = _("Showing help file. Press Q or ESC to return.");

        wattron(bar_win, A_BOLD);
        mvwprintw(bar_win, 1, msg_start_x, "%s%*s", help_message, espaco_remanescente - 1 - get_visual_width(help_message), "");
        wattroff(bar_win, A_BOLD);
        touchwin(shadow_bar);
        wnoutrefresh(shadow_bar);
        touchwin(bar_win);
        wnoutrefresh(bar_win);
        doupdate();

        show_text_file(filename, _("Help"), line);
    }
}

void show_topics() {
    char path[287];
    char filename[21];

    snprintf(filename, sizeof(filename), "%s_%s.txt", "topics", LANGUAGE);
    snprintf(path, sizeof(path), "%s/%s", CONFIG_PATH, filename);

    int term_w = getmaxx(stdscr);
    int win_w = (term_w > 71) ? MAX_HELP_LINE_WIDTH + 4 : term_w - 3;

    int line = select_topic(path, win_w - 4);
    
    if (line < 0) {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Topics file could not be loaded!"));
        return;
    }
    else if (line > 0) {
        char *help_message = _("Showing topics file. Press Q or ESC to return.");

        wattron(bar_win, A_BOLD);
        mvwprintw(bar_win, 1, msg_start_x, "%s%*s", help_message, espaco_remanescente - 1 - get_visual_width(help_message), "");

        wattroff(bar_win, A_BOLD);
        touchwin(shadow_bar);
        wnoutrefresh(shadow_bar);
        touchwin(bar_win);
        wnoutrefresh(bar_win);
        doupdate();

        show_text_file(filename, _("Technical Topics"), line);        
    }
}
    

void set_options() {
    OptionsEdition ed = select_options();

    if (!ed.changed) {
        snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Settings unchanged!"));
        return;
    }

    DARK_MODE = ed.options.dark_mode;
    ANT_PROM = ed.options.ant_prom;
    STAR_PROM = ed.options.star_prom;
    ZOD_PD_WITH_LAT = ed.options.zod_pd_with_lat;
    METODO_CALCULO_ATIVO = ed.options.pd_arc_calc;
    
    THEME = ed.options.theme;

    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;
    
    db = open_database();
    if (db) {
        const char *sql_select_themes = "SELECT color1, color2 FROM themes WHERE id = ? ORDER BY id;";
        rc = sqlite3_prepare_v2(db, sql_select_themes, -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            
            sqlite3_bind_int(stmt, 1, THEME);

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int color1 = sqlite3_column_int(stmt, 0);
                int color2 = sqlite3_column_int(stmt, 1);

                COLOR_BACK_1 = color1;
                COLOR_BACK_2 = color2;
            }            
            sqlite3_finalize(stmt);
        }
        close_database(db);
    }

    
    if (DARK_MODE) {
        FLAGS |= 0; //A_DIM | A_REVERSE;
    }
    else {
        FLAGS = 0;
    }

    HOUSE_SYSTEM = ed.options.house_system;
    //GENDER = ed.options.gender;
    TIME_KEY = ed.options.time_key;
    snprintf(LANGUAGE, 10, "%s", ed.options.language);

    update_interface_language();

    if (! update_triplicity_rulers(ed.options.triplicity_system)) {
        fprintf(stderr, "Failed updating triplicity rulers!");
        return;
    }
    else {
        if (! update_settings(ed.options)) {
            fprintf(stderr, "Failed updating settings!");
            show_alert_popup("Failed updating settings!", "");
            return;
        }
    }

    snprintf(MESSAGE, sizeof(MESSAGE), "%s", _("Settings updated!"));
}


// void load_env_configuration() {
//     const char *home_dir = getenv("HOME");
        
//     snprintf(CONFIG_PATH, 256, "%s/%s/%s", home_dir, ".config", APPLICATION_NAME);

//     char env_path[512];
//     snprintf(env_path, sizeof(env_path), "%s/%s", CONFIG_PATH, ".env");

//     load_env_file(env_path);

//     DB_PATH = getenv("DB_PATH");
//     ZD_DATABASE_TIMEZONE_PATH = getenv("ZD_DATABASE_TIMEZONE_PATH");
//     ZD_DATABASE_COUNTRY_PATH = getenv("ZD_DATABASE_COUNTRY_PATH");
    
//     const char *reindex_var = getenv("REINDEX_DB");
//     REINDEX_DB = (reindex_var[0] == '1');    
// }

// void load_env_configuration() {
//     const char *home_dir = getenv("HOME");
//     if (!home_dir) home_dir = ".";

//     snprintf(CONFIG_PATH, 256, "%s/%s/%s", home_dir, ".config", APPLICATION_NAME);

//     // 1. Cria ~/.config/MorceNOX-Astro, export/, out_v1/, ephe/ e copia .env e helps de APP_DATADIR
//     ensure_user_environment(CONFIG_PATH);

//     char env_path[512];
//     snprintf(env_path, sizeof(env_path), "%s/%s", CONFIG_PATH, ".env");

//     load_env_file(env_path);

//     DB_PATH = getenv("DB_PATH");
//     ZD_DATABASE_TIMEZONE_PATH = getenv("ZD_DATABASE_TIMEZONE_PATH");
//     ZD_DATABASE_COUNTRY_PATH = getenv("ZD_DATABASE_COUNTRY_PATH");

//     // 2. Cria e estrutura o astro.db a partir de APP_DATADIR/astro.db.sql se ainda não existir
//     if (DB_PATH && DB_PATH[0] != '\0') {
//         ensure_database_initialized(DB_PATH);
//         run_database_migrations(DB_PATH);
//     }
    
//     const char *reindex_var = getenv("REINDEX_DB");
//     REINDEX_DB = (reindex_var != NULL && reindex_var[0] == '1');
// }

// Esta função é chamada no início de main(), logo após setlocale
void load_env_configuration() {
    const char *home_dir = getenv("HOME");
#ifdef _WIN32
    if (!home_dir || home_dir[0] == '\0') {
        home_dir = getenv("USERPROFILE");
    }
#endif
    if (!home_dir || home_dir[0] == '\0') {
        home_dir = ".";
    }

    snprintf(CONFIG_PATH, 256, "%s/%s/%s", home_dir, ".config", APPLICATION_NAME);

    // 1. Cria ~/.config/MorceNOX-Astro, export/, out_v1/, ephe/ e copia .env e helps de APP_DATADIR
    ensure_user_environment(CONFIG_PATH);

    char env_path[512];
    snprintf(env_path, sizeof(env_path), "%s/%s", CONFIG_PATH, ".env");

    load_env_file(env_path);

    DB_PATH = getenv("DB_PATH");
    ZD_DATABASE_TIMEZONE_PATH = getenv("ZD_DATABASE_TIMEZONE_PATH");
    ZD_DATABASE_COUNTRY_PATH = getenv("ZD_DATABASE_COUNTRY_PATH");

    // 2. Cria e estrutura o astro.db a partir de APP_DATADIR/astro.db.sql se ainda não existir
    if (DB_PATH && DB_PATH[0] != '\0') {
        ensure_database_initialized(DB_PATH);
        run_database_migrations(DB_PATH);
    }
    
    const char *reindex_var = getenv("REINDEX_DB");
    REINDEX_DB = (reindex_var != NULL && reindex_var[0] == '1');
}



int main() {

#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    setlocale(LC_ALL, "");

    load_env_configuration();
    load_default_values();

    update_interface_language();

    //int EXIT_CODE = n_choices - 1;

    int highlight = 0;
    int delay = 1;
    
    initscr();
    
    curs_set(0);
    noecho();
    cbreak();
    set_escdelay(25);

    mousemask(BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED, NULL);
    mouseinterval(100);

    //desativar_arrasto_mouse();

    start_color();
    use_default_colors();
    
    while(1) {

        init_pair(1, COLOR_GREEN, COLOR_BLUE);
        init_pair(2, COLOR_BLACK, 230);
        init_pair(3, COLOR_RED, 230);
        init_pair(4, 232, 232);
        init_pair(5, COLOR_CYAN, COLOR_BLUE);
        init_pair(6, 190, COLOR_BLACK);
        init_pair(7, 220, COLOR_BLUE);
        init_pair(8, COLOR_MAGENTA, COLOR_BLUE);
        init_pair(9, COLOR_BLUE, COLOR_BLUE);
        init_pair(10, 232, 37); // verde água // 37
        init_pair(11, COLOR_CYAN, 23);
        init_pair(12, 230, 23);
        //init_pair(13, COLOR_GREEN, COLOR_BLUE);
        init_pair(14, COLOR_RED, COLOR_BLUE);
        init_pair(15, COLOR_BLUE, 208); // orange
        init_pair(16, COLOR_BLUE, 137);
        init_pair(17, COLOR_BLUE, 29);
            
        if (DARK_MODE) {
            init_pair(13, COLOR_WHITE, COLOR_BLACK);
            init_pair(21, COLOR_BLUE, COLOR_YELLOW);
            init_pair(22, 230, COLOR_BLACK);
            init_pair(23, COLOR_RED, 230);
            init_pair(24, 232, 232); // pure black
            init_pair(25, COLOR_BLACK, COLOR_YELLOW);
            init_pair(26, 242, COLOR_BLACK);
            init_pair(27, COLOR_RED, COLOR_BLACK);
            init_pair(28, COLOR_MAGENTA, 249);
            init_pair(29, COLOR_BLACK, COLOR_BLACK);
            init_pair(30, COLOR_MAGENTA, COLOR_CYAN);
            init_pair(36, COLOR_RED, COLOR_WHITE);
            init_pair(57, 242, COLOR_BLACK);
            init_pair(58, COLOR_WHITE, COLOR_BLACK);
            init_pair(59, 242, COLOR_BLACK);
        }
        else {
            init_pair(13, COLOR_BLACK, COLOR_WHITE);
            init_pair(21, COLOR_BLUE, COLOR_YELLOW);
            init_pair(22, COLOR_BLACK, 230);
            init_pair(23, COLOR_RED, 230);
            init_pair(24, 232, 232); // pure black
            init_pair(25, COLOR_YELLOW, COLOR_BLACK);
            init_pair(26, COLOR_BLACK, 73);
            init_pair(27, COLOR_RED, 73);
            init_pair(28, COLOR_MAGENTA, 230);
            init_pair(29, 230, 230);
            init_pair(30, COLOR_MAGENTA, COLOR_CYAN);
            init_pair(36, 160, COLOR_WHITE); // red
            init_pair(57, 242, 230); // para meia sombra nos botões das caixinhas
            init_pair(58, 242, 230); 
            init_pair(59, 242, COLOR_CYAN); 

        }
        init_pair(31, COLOR_BLUE, COLOR_YELLOW);
        init_pair(32, COLOR_BLUE, 52);
        init_pair(33, COLOR_BLUE, 17);
    

        MenuOption options[] = { 
            {_("Quick Chart"), _("View the chart for the current moment in the default city."), call_chart_now},
            {_("New Chart"), _("Set the data to load a new chart."), set_data},
            {_("Load Chart"), _("Load a previously saved chart."), load_chart},
            {_("Save the Chart"), _("Save the current chart."), save_chart},
            {_("Delete Chart"), _("Delete a previously saved chart."), del_chart},
            {_("Display Chart"), _("Display the current chart."), call_chart},
            {_("Change the Default Location"), _("Select a new city as default for the Quick Chart."), set_default_city},
            {_("Settings"), _("Modify the default settings."), set_options},
            {_("Help"), _("See the help window for this application."), show_help_screen},
            {_("Technical Topics"), _("Some technical topics used in this program."), show_topics},
            {_("Exit"), _("Exit the program."), action_exit}
        };
        int n_choices = ARRAY_SIZE(options);
        int choice = 0;

        choice = menu(options, n_choices, &highlight, &delay);
        
        // If the user pressed ESC (choice == n_choices), break the loop
        if (choice >= n_choices) break;
        if (options[choice].command != NULL) options[choice].command();

    }

    delwin(bar_win);
    delwin(shadow_bar);

    endwin();
    terminate_database();

    return 1;
}

