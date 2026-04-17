#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "winsuport2.h"
#include "memoria.h"

#define MIN_FIL 10
#define MAX_FIL 50
#define MIN_COL 10
#define MAX_COL 80
#define BLKSIZE 3
#define BLKGAP 2
#define BLKCHAR 'B'
#define WLLCHAR '#'
#define FRNTCHAR 'A'
#define LONGMISS 65

char *descripcio[] = {
    "\n",
    "Aquest programa implementa una versio concurrent basica del joc Arkanoid.\n",
    "La paleta es controla des del proces pare i cada pilota s'executa com a\n",
    "proces independent.\n",
    "\n",
    "  Arguments del programa:\n",
    "\n",
    "       $ ./mur1 fitxer_config [retard]\n",
    "\n",
    "*"
};

int n_fil, n_col;
int m_por;
int retard;
char strin[LONGMISS];

int f_pal, c_pal;
int m_pal;
int dirPaleta = 0;

int f_pil, c_pil;
float pos_f, pos_c;
float vel_f, vel_c;

int id_mem;
void *p_mem;

int carrega_configuracio(FILE * fit)
{
    int ret = 0;

    fscanf(fit, "%d %d %d\n", &n_fil, &n_col, &m_por);
    fscanf(fit, "%d %d\n", &c_pal, &m_pal);
    fscanf(fit, "%f %f %f %f\n", &pos_f, &pos_c, &vel_f, &vel_c);

    if ((n_fil != 0) || (n_col != 0)) {
        if ((n_fil < MIN_FIL) || (n_fil > MAX_FIL) || (n_col < MIN_COL) || (n_col > MAX_COL))
            ret = 1;
        else if (m_por > n_col - 3)
            ret = 2;
        else if ((pos_f < 1) || (pos_f >= n_fil - 3) || (pos_c < 1) || (pos_c > n_col - 1))
            ret = 3;
    }
    if ((vel_f < -1.0) || (vel_f > 1.0) || (vel_c < -1.0) || (vel_c > 1.0))
        ret = 4;

    if (c_pal != 0 && m_pal != 0) {
        if ((m_pal < 1) || (m_pal > n_col - 3) || (c_pal < 1) || (c_pal + m_pal > n_col - 1))
            ret = 5;
    }

    if (ret != 0) {
        fprintf(stderr, "Error en fitxer de configuracio:\n");
        switch (ret) {
            case 1: fprintf(stderr, "\tdimensions del camp de joc incorrectes\n"); break;
            case 2: fprintf(stderr, "\tmida de la porteria incorrecta\n"); break;
            case 3: fprintf(stderr, "\tposicio de la pilota incorrecta\n"); break;
            case 4: fprintf(stderr, "\tvelocitat de la pilota incorrecta\n"); break;
            case 5: fprintf(stderr, "\tposicio o mida de la paleta incorrectes\n"); break;
        }
    }
    fclose(fit);
    return ret;
}

int inicialitza_joc(void)
{
    int i, mida_mem;
    int i_port, f_port;
    int c, nb, offset;

    mida_mem = win_ini(&n_fil, &n_col, '+', INVERS);
    if (mida_mem < 0) {
        fprintf(stderr, "Error en la creacio del taulell de joc.\n");
        return mida_mem;
    }

    id_mem = ini_mem(mida_mem);
    p_mem = map_mem(id_mem);
    win_set(p_mem, n_fil, n_col);

    if (m_por > n_col - 2) m_por = n_col - 2;
    if (m_por == 0) m_por = 3 * (n_col - 2) / 4;
    i_port = n_col / 2 - m_por / 2 - 1;
    f_port = i_port + m_por - 1;
    for (i = i_port; i <= f_port; i++) win_escricar(n_fil - 2, i, ' ', NO_INV);

    n_fil = n_fil - 1;
    f_pal = n_fil - 2;

    if (m_pal == 0) m_pal = m_por / 2;
    if (m_pal < 1) m_pal = 1;
    if (c_pal == 0) c_pal = (n_col - m_pal) / 2;

    for (i = 0; i < m_pal; i++) win_escricar(f_pal, c_pal + i, '0', INVERS);

    if (pos_f > n_fil - 1) pos_f = n_fil - 1;
    if (pos_c > n_col - 1) pos_c = n_col - 1;
    f_pil = pos_f;
    c_pil = pos_c;
    win_escricar(f_pil, c_pil, '1', INVERS);

    nb = n_col / (BLKSIZE + BLKGAP) - 1;
    offset = (n_col - nb * (BLKSIZE + BLKGAP) + BLKGAP) / 2;
    for (i = 0; i < nb; i++) {
        for (c = 0; c < BLKSIZE; c++) {
            win_escricar(3, offset + c, FRNTCHAR, INVERS);
            win_escricar(4, offset + c, BLKCHAR, NO_INV);
            win_escricar(5, offset + c, FRNTCHAR, INVERS);
        }
        offset += BLKSIZE + BLKGAP;
    }

    nb = n_col / (BLKSIZE + 2 * BLKGAP) - 2;
    offset = (n_col - nb * (BLKSIZE + 2 * BLKGAP) + BLKGAP) / 2;
    for (i = 0; i < nb; i++) {
        for (c = 0; c < BLKSIZE + BLKGAP; c++) {
            win_escricar(6, offset + c, WLLCHAR, NO_INV);
        }
        offset += BLKSIZE + 2 * BLKGAP;
    }

    sprintf(strin, "Tecles: '%c'-> Esquerra, '%c'-> Dreta, RETURN-> sortir", TEC_DRETA, TEC_ESQUER);
    win_escristr(strin);
    return 0;
}

int mou_paleta(void)
{
    int tecla, result = 0;

    tecla = win_gettec();
    if (tecla != 0) {
        if ((tecla == TEC_DRETA) && ((c_pal + m_pal) < n_col - 1)) {
            win_escricar(f_pal, c_pal, ' ', NO_INV);
            c_pal++;
            win_escricar(f_pal, c_pal + m_pal - 1, '0', INVERS);
        }
        if ((tecla == TEC_ESQUER) && (c_pal > 1)) {
            win_escricar(f_pal, c_pal + m_pal - 1, ' ', NO_INV);
            c_pal--;
            win_escricar(f_pal, c_pal, '0', INVERS);
        }
        if (tecla == TEC_RETURN) result = 1;
        dirPaleta = tecla;
    }
    return result;
}

static int queden_blocs(void)
{
    int f, c;
    char q;
    for (f = 1; f < n_fil - 1; f++) {
        for (c = 1; c < n_col - 1; c++) {
            q = win_quincar(f, c);
            if (q == BLKCHAR || q == FRNTCHAR) return 1;
        }
    }
    return 0;
}

static int queden_pilotes(void)
{
    int f, c;
    char q;
    for (f = 1; f < n_fil - 1; f++) {
        for (c = 1; c < n_col - 1; c++) {
            q = win_quincar(f, c);
            if ((q >= '1' && q <= '9') || (q >= 'a' && q <= 'z') || (q >= 'A' && q <= 'Z')) return 1;
        }
    }
    return 0;
}

static void actualitza_temps(int *ms_acum, int *segons, int *minuts)
{
    *ms_acum += retard;
    while (*ms_acum >= 1000) {
        *ms_acum -= 1000;
        (*segons)++;
        if (*segons >= 60) {
            *segons = 0;
            (*minuts)++;
        }
    }
}

static void llança_pilota(float pf, float pc, float vf, float vc, char marca)
{
    pid_t pid;
    char a_id_mem[32], a_n_fil[32], a_n_col[32], a_pos_f[32], a_pos_c[32];
    char a_vel_f[32], a_vel_c[32], a_retard[32], a_marca[4];

    sprintf(a_id_mem, "%d", id_mem);
    sprintf(a_n_fil, "%d", n_fil);
    sprintf(a_n_col, "%d", n_col);
    sprintf(a_pos_f, "%f", pf);
    sprintf(a_pos_c, "%f", pc);
    sprintf(a_vel_f, "%f", vf);
    sprintf(a_vel_c, "%f", vc);
    sprintf(a_retard, "%d", retard);
    a_marca[0] = marca;
    a_marca[1] = '\0';

    pid = fork();
    if (pid == 0) {
        execlp("./pilota1", "pilota1", a_id_mem, a_n_fil, a_n_col,
               a_pos_f, a_pos_c, a_vel_f, a_vel_c, a_retard, a_marca, (char *)NULL);
        perror("execlp pilota1");
        exit(1);
    }
}

int main(int n_args, char *ll_args[])
{
    int i, fi1 = 0, fi2 = 0;
    int ms_acum = 0, segons = 0, minuts = 0;
    FILE *fit_conf;
    char miss[LONGMISS];

    if ((n_args != 2) && (n_args != 3)) {
        i = 0;
        do fprintf(stderr, "%s", descripcio[i++]); while (descripcio[i][0] != '*');
        exit(1);
    }

    fit_conf = fopen(ll_args[1], "rt");
    if (!fit_conf) {
        fprintf(stderr, "Error: no s'ha pogut obrir el fitxer '%s'\n", ll_args[1]);
        exit(2);
    }

    if (carrega_configuracio(fit_conf) != 0) exit(3);

    if (n_args == 3) {
        retard = atoi(ll_args[2]);
        if (retard < 10) retard = 10;
        if (retard > 1000) retard = 1000;
    } else retard = 100;

    printf("Joc del Mur (fase 1): prem RETURN per continuar:\n");
    getchar();

    if (inicialitza_joc() != 0) exit(4);

    llança_pilota(pos_f, pos_c, vel_f, vel_c, '1');

    do {
        fi1 = mou_paleta();
        actualitza_temps(&ms_acum, &segons, &minuts);
        snprintf(miss, sizeof(miss), "Temps: %02d:%02d", minuts, segons);
        win_escristr(miss);
        win_update();
        win_retard(retard);

        while (waitpid(-1, NULL, WNOHANG) > 0) {}

        if (!queden_blocs() || !queden_pilotes()) fi2 = 1;
    } while (!fi1 && !fi2);

    win_fi();
    printf("Temps total de joc: %02d:%02d\n", minuts, segons);
    if (!queden_blocs() && queden_pilotes()) printf("YOU WIN !\n");
    else if (!queden_pilotes()) printf("GAME OVER\n");
    else printf("Partida interrompuda per l'usuari.\n");

    while (waitpid(-1, NULL, WNOHANG) > 0) {}
    elim_mem(id_mem);
    return 0;
}
