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

#ifndef _WIN32
#define _POSIX_C_SOURCE 200112L
#include <unistd.h>
#else
#include <direct.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include "environment.h"

#ifndef APP_CONFIG_DIR
#define APP_CONFIG_DIR "/tmp/fallback_path" // Fallback for local testing
#endif

// Wrapper portável para definir variável de ambiente
static int set_env_var(const char *key, const char *value) {
#ifdef _WIN32
    return _putenv_s(key, value);
#else
    return setenv(key, value, 1);
#endif
}

// Wrapper portável para ler variável de ambiente (com fallback de HOME no Windows)
static const char* get_env_var_compat(const char *var_name) {
    const char *val = getenv(var_name);
#ifdef _WIN32
    if (!val && strcmp(var_name, "HOME") == 0) {
        val = getenv("USERPROFILE");
    }
#endif
    return val;
}

/**
* Checks if a directory exists. 
* Returns 1 if it exists, 0 if it doesn't, -1 on error.
*/
int directory_exists(const char *path) {
    struct stat info;
    if (stat(path, &info) != 0) {
        if (errno == ENOENT) return 0; // Path does not exist
        return -1; // A real error occurred (e.g., permission denied)
    }
    return S_ISDIR(info.st_mode);
}

// Function to expand environment variables in a string
char* expand_env_vars(const char* input) {
    if (!input) return NULL;
    
    // Buffer generoso (evita estouro se $HOME for muito longo em caminhos curtos como "$HOME/.env")
    size_t cap = strlen(input) * 4 + 1024;
    char* expanded = malloc(cap);
    if (!expanded) return NULL;
    
    char* result = expanded;
    const char* src = input;
    
    while (*src) {
        if (*src == '$') {
            src++; // Skip the dollar sign
            
            // Handle special case: $$ becomes $
            if (*src == '$') {
                *result++ = '$';
                src++;
                continue;
            }
            
            // Find the end of variable name (alphanumeric + underscore)
            const char* var_start = src;
            while (*src && (isalnum((unsigned char)*src) || *src == '_')) {
                src++;
            }
            
            if (src > var_start) {
                size_t var_len = (size_t)(src - var_start);
                char* var_name = malloc(var_len + 1);
                if (var_name) {
                    memcpy(var_name, var_start, var_len);
                    var_name[var_len] = '\0';
                    
                    const char* var_value = get_env_var_compat(var_name);
                    if (var_value) {
                        size_t val_len = strlen(var_value);
                        memcpy(result, var_value, val_len);
                        result += val_len;
                    } else {
                        memcpy(result, var_start, var_len);
                        result += var_len;
                    }
                    
                    free(var_name);
                }
            } else {
                *result++ = '$';
            }
        } else {
            *result++ = *src++;
        }
    }
    
    *result = '\0';
    return expanded;
}

// Function to read environment variables from .env file
int load_env_file(char *env_path) {
    FILE *file = fopen(env_path, "r");
    if (!file) {
        fprintf(stderr, "Warning: Could not open .env file at %s\n", env_path);
        return 0;
    }
    
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;
        
        if (line[0] == '#' || line[0] == '\0') {
            continue;
        }
        
        char *eq = strchr(line, '=');
        if (eq) {
            *eq = '\0';
            char *key = line;
            char *value = eq + 1;
            
            if (*value == '"' || *value == '\'') {
                char quote = *value;
                value++;
                char *end = strrchr(value, quote);
                if (end) *end = '\0';
            }
            
            char *expanded_value = expand_env_vars(value);
            if (expanded_value) {
                set_env_var(key, expanded_value);
                free(expanded_value);
            } else {
                set_env_var(key, value);
            }
        }
    }
    
    fclose(file);
    return 1;
}

float get_env_float(const char *key, float default_value) {
    const char *value = getenv(key);
    if (value) {
        return (float)atof(value);
    }
    return default_value;
}

int get_env_int(const char *key, int default_value) {
    const char *value = getenv(key);
    if (value) {
        return atoi(value);
    }
    return default_value;
}
