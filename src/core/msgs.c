/*
 * Termprism — Terminal Shader Engine
 * Copyright (C) 2026  inrryoff
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "termprism.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <locale.h>

#ifdef _WIN32
#include <windows.h>
#endif

/*
 * Static ring buffer for ANSI stripping (max 8191 bytes per stripped string;
 * longer strings are safely truncated at the buffer boundary).
 */
#define STRIP_BUF_SIZE 8192
static char g_strip_buf[2][STRIP_BUF_SIZE];
static int g_strip_idx = 0;

static const char* strip_ansi(const char *src) {
    if (!src) return "";
    char *dest = g_strip_buf[g_strip_idx];
    g_strip_idx = (g_strip_idx + 1) % 2;
    char *d = dest;
    const char *s = src;
    while (*s && (size_t)(d - dest) < STRIP_BUF_SIZE - 1) {
        if (*s == '\033' && *(s + 1) == '[') {
            s += 2;
            while (*s && !((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z'))) s++;
            if (*s) s++;
        } else {
            *d++ = *s++;
        }
    }
    *d = '\0';
    return dest;
}

const char* MSG_F(enum Mensagem id, bool disable_ansi) {
    const char *msg = get_msg(id);
    if (disable_ansi) {
        return strip_ansi(msg);
    }
    return msg;
}

#define LANG_COUNT 2
static int idioma_atual = 1; /* 0 = pt, 1 = en */
static const char *lang_prefixes[LANG_COUNT] = { "pt", "en" };

typedef struct {
    const char *pt;
    const char *en;
} MsgEntry;

static const MsgEntry mensagens[MSG_TOTAL] = {
    [MSG_ERRO_ABRIR] = {
        MSG_ERRO "Erro ao abrir arquivo\n" RESET,
        MSG_ERRO "Error opening file\n" RESET
    },
    [MSG_HELP_HEADER] = {
        LOGO_TERMPRISM DIM ITALIC " - Shader Engine de Terminal" RESET "\n",
        LOGO_TERMPRISM DIM ITALIC " - Terminal Shader Engine" RESET "\n"
    },
    [MSG_HELP_TEXT] = {
        "Uso: " BG_FOSCO " cat arquivo | tprism [opcoes] " RESET " ou " BG_FOSCO " tprism arquivo [opcoes] " RESET "\n\n"
        "  -m [0-15]          Define o estilo da animação\n"
        "  -e, --effect [nome] Efeito de revelação " MSG_CMD_DIM "(waves, beams, rain, decrypt, matrix, wipe, scattered, burn, expand, middleout, sweep, print, rings, vhstape)" RESET "\n"
        "  -R, --random-effect Seleciona aleatoriamente um efeito de revelação\n"
        "  -wr, --always-reveal Executa a animação de revelação em loop contínuo\n"
        "  -s [valor]         Velocidade da transição (0.001-10.0) " MSG_CMD_DIM "(Padrão: 2.0)" RESET "\n"
        "  -f [valor]         Frequência da onda (0.001-10.0) " MSG_CMD_DIM "(Padrão: 3.0)" RESET "\n"
        "  -d [valor]         Duração em segundos " MSG_CMD_DIM "(0 = Infinito)" RESET "\n"
        "  -max-lines, -mxl [val]   Limite máximo de linhas " MSG_CMD_DIM "(Padrão: 10.000)" RESET "\n"
        "  -A [graus]         Rotaciona o ângulo do gradiente " MSG_CMD_DIM "(0-360)" RESET "\n"
        "  -p, -P [valor]     Define uma seed fixa " MSG_CMD_DIM "(Determinística)" RESET "\n"
        "  -S                 Renderiza um quadro estático " MSG_CMD_DIM "(Sem animação)" RESET "\n"
        "  -c [largura]       Força uma largura estática para o gradiente\n"
        "  -o [0-1]           Ajusta a opacidade horizontal/suavidade\n"
        "  -O [0-1]           Ativa a Opacidade Vertical (fading topo/base)\n"
        "  -F [valor]         Trava a taxa de quadros " MSG_CMD_DIM "(ex: 60, 90)" RESET "\n"
        "  -j [threads]       Força número de threads (1-64, ignora limite curto)\n"
        "  -L                 Processamento linha por linha " MSG_CMD_DIM "(Stream)" RESET "\n"
        "  --fo [0-1]         Ativa o Modo Fosco (Reduz vivacidade)\n"
        "  --preset, -pre [nome]    Carrega paletas " MSG_CMD_DIM "(cyberpunk, retro, matrix...)" RESET "\n"
        "  --color1, -c1 [hex]     Define a cor inicial do gradiente (ex: #FF0000)\n"
        "  --color2, -c2 [hex]     Define a cor final do gradiente (ex: #FFA500)\n"
        "  --quantized, -q [1-5]  Quantização de cores " MSG_CMD_DIM "(1=suave..5=agressivo; sem flag=24-bit original)" RESET "\n"
        "  -2, --256          Força saída na paleta de 256 cores\n"
        "  -b, --basic        Força saída na paleta ANSI básica de 16 cores\n"
        "  --no-ansi          Desativa o uso de cores ANSI na saída\n"
        "  --spin             Gera códigos ANSI puros " MSG_CMD_DIM "(Para scripts)" RESET "\n"
        "  --lang [id]        Define o idioma " MSG_CMD_DIM "(pt, en)" RESET "\n"
        "  -v, --version      Mostra a versão do Termprism\n"
        "  -h, --help         Exibe este painel de ajuda\n",

        "Usage: " BG_FOSCO " cat file | tprism [options] " RESET " or " BG_FOSCO " tprism file [options] " RESET "\n\n"
        "  -m [0-15]          Defines the animation style\n"
        "  -e, --effect [name] Character reveal effect " MSG_CMD_DIM "(waves, beams, rain, decrypt, matrix, wipe, scattered, burn, expand, middleout, sweep, print, rings, vhstape)" RESET "\n"
        "  -R, --random-effect Randomly selects a reveal effect\n"
        "  -wr, --always-reveal Loops the reveal animation continuously\n"
        "  -s [val]           Transition speed (0.001-10.0) " MSG_CMD_DIM "(Default: 2.0)" RESET "\n"
        "  -f [val]           Wave frequency (0.001-10.0) " MSG_CMD_DIM "(Default: 3.0)" RESET "\n"
        "  -d [val]           Duration in seconds " MSG_CMD_DIM "(0 = Infinite)" RESET "\n"
        "  -max-lines, -mxl [val]   Maximum lines limit " MSG_CMD_DIM "(Default: 10,000)" RESET "\n"
        "  -A [deg]           Rotates the gradient angle " MSG_CMD_DIM "(0-360)" RESET "\n"
        "  -p, -P [val]       Sets a fixed seed " MSG_CMD_DIM "(Deterministic)" RESET "\n"
        "  -S                 Renders a static frame " MSG_CMD_DIM "(No animation)" RESET "\n"
        "  -c [width]         Forces a static gradient width\n"
        "  -o [0-1]           Adjusts horizontal opacity/smoothness\n"
        "  -O [0-1]           Enables Vertical Opacity (fading top/base)\n"
        "  -F [val]           Locks the framerate " MSG_CMD_DIM "(e.g., 60, 90)" RESET "\n"
        "  -j [threads]       Forces worker threads (1-64, bypasses short-text lock)\n"
        "  -L                 Line-by-line processing " MSG_CMD_DIM "(Stream)" RESET "\n"
        "  --fo [0-1]         Enables Matte Mode (Reduces vibrancy)\n"
        "  --preset, -pre [name]    Loads palettes " MSG_CMD_DIM "(cyberpunk, retro, matrix...)" RESET "\n"
        "  --color1, -c1 [hex]     Sets the starting color (e.g., #FF0000)\n"
        "  --color2, -c2 [hex]     Sets the ending color (e.g., #FFA500)\n"
        "  --quantized, -q [1-5]  Color quantization " MSG_CMD_DIM "(1=mild..5=aggressive; omitted=24-bit original)" RESET "\n"
        "  -2, --256          Forces 256-color palette output\n"
        "  -b, --basic        Forces basic 16-color ANSI output\n"
        "  --no-ansi          Disables ANSI colors in output\n"
        "  --spin             Generates pure ANSI codes " MSG_CMD_DIM "(For scripts)" RESET "\n"
        "  --lang [id]        Overrides interface language " MSG_CMD_DIM "(pt, en)" RESET "\n"
        "  -v, --version      Shows Termprism version\n"
        "  -h, --help         Displays this help panel\n"
    },
    [MSG_ERR_MISSING_VALUE] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " A opção '%s' requer um valor após ela.\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " The '%s' option requires a value after it.\n"
    },
    [MSG_ERR_INVALID_NUMBER] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " A opção '%s' requer um valor numérico válido. Recebido: '%s'\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " The '%s' option requires a valid numeric value. Received: '%s'\n"
    },
    [MSG_ERR_INVALID_INTEGER] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " O modo de animação (-m) deve ser um número inteiro.\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " The animation mode (-m) must be an integer.\n"
    },
    [MSG_ERR_MODE_LIMIT] = {
        MSG_INFO "[ ℹ️ INFO 416 ]" RESET " O modo de animação (-m) deve estar entre 0 e 15.\n",
        MSG_INFO "[ ℹ️ INFO 416 ]" RESET " The animation mode (-m) must be between 0 and 15.\n"
    },
    [MSG_ERR_INVALID_OPTION] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " Opção inválida ou argumento solto '%s'\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " Invalid option or loose argument '%s'\n"
    },
    [MSG_ERR_NO_DATA] = {
        "\n" MSG_ERRO "[ ❌ ERRO 404 ]" RESET " Nenhum dado foi passado para o binário!\n",
        "\n" MSG_ERRO "[ ❌ ERROR 404 ]" RESET " No data was passed to the binary!\n"
    },
    [MSG_ERR_FILE_TOO_LARGE] = {
        "\n" MSG_ERRO "[ ❌ ERRO 413 ]" RESET " Arquivo muito grande. Use -L para o modo stream.\n",
        "\n" MSG_ERRO "[ ❌ ERROR 413 ]" RESET " File too large. Use -L for stream mode.\n"
    },
    [MSG_ERR_MUST_BE_INTEGER] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " A opção '%s' requer um número inteiro.\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " The '%s' option requires an integer.\n"
    },
    [MSG_ERR_MUST_BE_POSITIVE] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " A opção '%s' requer um valor positivo.\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " The '%s' option requires a positive value.\n"
    },
    [MSG_ERR_DURATION_NEGATIVE] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " A duração não pode ser negativa.\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " Duration cannot be negative.\n"
    },
    [MSG_ERR_MEMORY_ALLOC] = {
        MSG_ERRO "[ ❌ ERRO 206 ]" RESET " Não foi possível alocar memória.\n",
        MSG_ERRO "[ ❌ ERROR 206 ]" RESET " Could not allocate memory.\n"
    },
    [MSG_ERR_BUFFER_TRUNCATED] = {
        MSG_AVISO "[ ⚠️ AVISO 206 ]" RESET " Buffer truncado para 32MB. Renderização pode falhar.\n",
        MSG_AVISO "[ ⚠️ WARN 206 ]" RESET " Buffer truncated to 32MB. Rendering may corrupt.\n"
    },
    [MSG_ERR_GRADIENT_PAIR] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " As opções '--color1' (-c1) e '--color2' (-c2) devem ser usadas juntas.\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " Options '--color1' (-c1) and '--color2' (-c2) must be used together.\n"
    },
    [MSG_ERR_INVALID_EFFECT] = {
        MSG_ERRO "[ ❌ ERRO 400 ]" RESET " Efeito '%s' inválido. Use: none, waves, beams, rain, decrypt, matrix, wipe, scattered, burn, expand, middleout, sweep, print, rings, vhstape\n",
        MSG_ERRO "[ ❌ ERROR 400 ]" RESET " Invalid effect '%s'. Use: none, waves, beams, rain, decrypt, matrix, wipe, scattered, burn, expand, middleout, sweep, print, rings, vhstape\n"
    }
};

const char* get_msg(enum Mensagem id) {
    if (id < 0 || id >= MSG_TOTAL) return "";
    return (idioma_atual == 0) ? mensagens[id].pt : mensagens[id].en;
}

#ifdef _WIN32
static const char* msgs_detect_windows_locale(void) {
    LANGID langId = GetUserDefaultUILanguage();
    (void)langId;
    wchar_t wlocaleName[LOCALE_NAME_MAX_LENGTH];
    if (GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SNAME, wlocaleName, LOCALE_NAME_MAX_LENGTH) == 0) return "en";
    static char localeName[LOCALE_NAME_MAX_LENGTH];
    size_t convertedChars = 0;
    wcstombs_s(&convertedChars, localeName, LOCALE_NAME_MAX_LENGTH, wlocaleName, _TRUNCATE);
    if (strlen(localeName) >= 2) localeName[2] = '\0';
    return localeName;
}
#endif

void msgs_set_language(const char *lang_code) {
    if (!lang_code || strlen(lang_code) < 2) {
        idioma_atual = 1;
        return;
    }

    char prefix[3];
    prefix[0] = (char)tolower((unsigned char)lang_code[0]);
    prefix[1] = (char)tolower((unsigned char)lang_code[1]);
    prefix[2] = '\0';

    for (int i = 0; i < LANG_COUNT; i++) {
        if (strncmp(prefix, lang_prefixes[i], 2) == 0) {
            idioma_atual = i;
            return;
        }
    }

    idioma_atual = 1;
}

void msgs_init(void) {
    const char *lang = NULL;
#ifdef _WIN32
    lang = msgs_detect_windows_locale();
#else
    lang = getenv("LC_ALL");
    if (!lang || !*lang) lang = getenv("LC_MESSAGES");
    if (!lang || !*lang) lang = getenv("LANG");
    if (!lang || !*lang) {
        const char *loc = setlocale(LC_ALL, "");
        if (loc) lang = loc;
    }
#endif

    msgs_set_language(lang);
}
