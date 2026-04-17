#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "winsuport2.h"
#include "memoria.h"

#define BLKCHAR 'B'
#define FRNTCHAR 'A'
#define WLLCHAR '#'

int n_fil, n_col;
int retard;
int id_mem;
void *p_mem;

int f_pil, c_pil;
float pos_f, pos_c;
float vel_f, vel_c;
char car_pil;

static char seguent_marca(char actual)
{
    if (actual >= '1' && actual < '9') return actual + 1;
    if (actual == '9') return 'a';
    if (actual >= 'a' && actual < 'z') return actual + 1;
    if (actual >= 'A' && actual < 'Z') return actual + 1;
    return 'z';
}

static float control_impacte2(int c_pil, int c_pal, int m_pal, float velc0)
{
    int distApal = c_pil - c_pal;
    float vel_c;

    if (distApal >= 2 * m_pal / 3) vel_c = 0.5;
    else if (distApal <= m_pal / 3) vel_c = -0.5;
    else if (distApal == m_pal / 2) vel_c = 0.0;
    else vel_c = velc0;
    return vel_c;
}

static char comprovar_bloc(int f, int c)
{
    int col;
    char quin = win_quincar(f, c);

    if (quin == BLKCHAR || quin == FRNTCHAR) {
        col = c;
        while (win_quincar(f, col) != ' ') {
            win_escricar(f, col, ' ', NO_INV);
            col++;
        }
        col = c - 1;
        while (win_quincar(f, col) != ' ') {
            win_escricar(f, col, ' ', NO_INV);
            col--;
        }
    }
    return quin;
}

static void crea_nova_pilota(float pf, float pc, float vf, float vc, char marca)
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

static int mou_pilota(void)
{
    int f_h, c_h;
    char rh = ' ', rv = ' ', rd = ' ';
    char bloc;
    int fora = 0;
    int c_pal_local, m_pal_local;

    f_h = pos_f + vel_f;
    c_h = pos_c + vel_c;

    if ((f_h != f_pil) || (c_h != c_pil)) {
        if (f_h != f_pil) {
            rv = win_quincar(f_h, c_pil);
            if (rv != ' ') {
                bloc = comprovar_bloc(f_h, c_pil);
                if (rv == '0') {
                    c_pal_local = c_pil;
                    while (c_pal_local > 0 && win_quincar(f_h, c_pal_local - 1) == '0') c_pal_local--;
                    m_pal_local = 0;
                    while (win_quincar(f_h, c_pal_local + m_pal_local) == '0') m_pal_local++;
                    vel_c = control_impacte2(c_pil, c_pal_local, m_pal_local, vel_c);
                }
                vel_f = -vel_f;
                f_h = pos_f + vel_f;
                if (bloc == BLKCHAR) {
                    crea_nova_pilota((float)(int)f_h, (float)c_pil, -vel_f, -vel_c, seguent_marca(car_pil));
                }
            }
        }

        if (c_h != c_pil) {
            rh = win_quincar(f_pil, c_h);
            if (rh != ' ') {
                bloc = comprovar_bloc(f_pil, c_h);
                vel_c = -vel_c;
                c_h = pos_c + vel_c;
                if (bloc == BLKCHAR) {
                    crea_nova_pilota((float)f_pil, (float)(int)c_h, -vel_f, -vel_c, seguent_marca(car_pil));
                }
            }
        }

        if ((f_h != f_pil) && (c_h != c_pil)) {
            rd = win_quincar(f_h, c_h);
            if (rd != ' ') {
                bloc = comprovar_bloc(f_h, c_h);
                vel_f = -vel_f;
                vel_c = -vel_c;
                f_h = pos_f + vel_f;
                c_h = pos_c + vel_c;
                if (bloc == BLKCHAR) {
                    crea_nova_pilota((float)(int)f_h, (float)(int)c_h, -vel_f, -vel_c, seguent_marca(car_pil));
                }
            }
        }

        if (win_quincar(f_h, c_h) == ' ') {
            win_escricar(f_pil, c_pil, ' ', NO_INV);
            pos_f += vel_f;
            pos_c += vel_c;
            f_pil = f_h;
            c_pil = c_h;
            if (f_pil != n_fil - 1) win_escricar(f_pil, c_pil, car_pil, INVERS);
            else fora = 1;
        }
    } else {
        pos_f += vel_f;
        pos_c += vel_c;
    }

    if (fora) win_escricar(f_pil, c_pil, ' ', NO_INV);
    return fora;
}

int main(int argc, char *argv[])
{
    if (argc != 10) {
        fprintf(stderr, "Us: pilota1 id_mem n_fil n_col pos_f pos_c vel_f vel_c retard marca\n");
        exit(1);
    }

    id_mem = atoi(argv[1]);
    n_fil = atoi(argv[2]);
    n_col = atoi(argv[3]);
    pos_f = atof(argv[4]);
    pos_c = atof(argv[5]);
    vel_f = atof(argv[6]);
    vel_c = atof(argv[7]);
    retard = atoi(argv[8]);
    car_pil = argv[9][0];

    p_mem = map_mem(id_mem);
    win_set(p_mem, n_fil, n_col);

    f_pil = (int)pos_f;
    c_pil = (int)pos_c;

    while (1) {
        if (mou_pilota()) break;
        win_retard(retard);
    }

    return 0;
}
