#include "raylib.h"
#include <math.h>
#include <stdio.h>

#define TAM 30
#define COLS 30
#define FILAS 20
#define HUD 56
#define ANCHO (COLS * TAM)
#define ALTO (FILAS * TAM + HUD)
#define MAX_PART 160
#define MAX_GOTAS 90
#define MAX_EST 6
#define MAX_POL 4
#define POL_EXTRA 0       /* patrullas extra: nivel 1 -> 1 + POL_EXTRA */
#define MAX_CIVIL 8
#define CARRIL 15         /* distancia del carril al centro de la calle */
#define HELI_RADIO 48     /* radio del foco del helicoptero */
#define MAX_PODER 2
#define MAX_MEJORA 3      /* nivel maximo de cada mejora del coche */
#define TIEMPO_INVISIBLE 5
#define MULTA_PUNTOS 60
#define MULTA_BATERIA 15
#define MAX_REC 8
#define ENTREGAS_MUNDO 4
#define META_ENTREGAS 12
#define ARCHIVO "puntajes.txt"
#define VEL_MAX 230
#define VEL_POL 110
#define VEL_PERSECUCION 200
#define VISION_POL 200
#define RAD 7
#define OFF_MAX 16

enum Estado
{
    MENU,
    JUGANDO,
    PAUSA,
    FIN,
    NOMBRE,
    TABLA,
    MEJORA
};
enum Tipo
{
    NORMAL,
    TURBO,
    OSCURO,
    DESVIO
};
enum Fase
{
    RECOGER,
    ENTREGAR
};
enum TipoPolicia
{
    POL_PATRULLA,
    POL_MOTO,
    POL_BLOQUEO,
    POL_INTERCEPTOR
};
enum Mejora
{
    MEJ_MOTOR,
    MEJ_EFICIENCIA,
    MEJ_AGARRE,
    MEJ_BLINDAJE,
    NUM_MEJ
};

struct Coche
{
    float x;
    float y;
    float ang;
    float vel;
    float golpe;
};

struct Estacion
{
    float x;
    float y;
    float espera;
};

struct Policia
{
    float x;
    float y;
    int dx;
    int dy;
    float tx;       /* cruce al que se dirige */
    float ty;
    float ax;       /* cruce del que viene */
    float ay;
    float off;      /* desplazamiento lateral que quiere tener en la calle */
    float tOff;     /* tiempo para cambiar de desplazamiento */
    float velMul;   /* variacion aleatoria de velocidad */
    float ang;      /* angulo con el que se dibuja */
    float giro;     /* enfriamiento de la media vuelta */
    float pausa;    /* multando (se muestra MULTA) */
    float espera;   /* duda un instante en un cruce */
    float congelado; /* paralizada por el pulso */
    float cambio;   /* bloqueo: tiempo para moverse a otro cruce */
    int persiguiendo;
    int tipo;       /* POL_PATRULLA, POL_MOTO, POL_BLOQUEO, POL_INTERCEPTOR */
};

struct Particula
{
    float x;
    float y;
    float vx;
    float vy;
    float vida;
    float total;
    float tam;
    Color color;
    int activo;
};

/* Elemento del clima: gota de lluvia, mancha de niebla o ceniza */
struct Gota
{
    float x;
    float y;
    float vel;
    float tam;
};

struct Registro
{
    char nombre[11];
    float tiempo;
    int puntos;
};

struct Sonidos
{
    Sound recoger;
    Sound entregar;
    Sound combo;
    Sound multa;
    Sound choque;
    Sound estacion;
    Sound sirena;
    Sound mundo;
    Sound victoria;
    Sound derrota;
    Sound pausa;
    Sound musica;
};

struct Poder
{
    float x;
    float y;
    float vida;
    int tipo;
    int activo;
};

struct Civil
{
    float x;
    float y;
    int dx;
    int dy;
    float tx;
    float ty;
    float ax;
    float ay;
    float ang;
    float vel;
    float espera;
    int color;
};

struct Helicoptero
{
    float x;
    float y;
    float ang;
    float tx;
    float ty;
    float vel;
    float giro;
    float foco;
    float enfriamiento;
    float congelado;
    int activo;
};

struct Juego
{
    char mapa[FILAS][COLS];
    struct Coche coche;
    struct Estacion est[MAX_EST];
    struct Policia pol[MAX_POL];
    struct Poder poder[MAX_PODER];
    struct Civil civil[MAX_CIVIL];
    struct Helicoptero heli;
    struct Particula part[MAX_PART];
    struct Gota gotas[MAX_GOTAS];
    struct Registro rec[MAX_REC];
    struct Sonidos son;
    char nombre[11];
    float bateria;
    float recX;
    float recY;
    float entX;
    float entY;
    float tiempoPedido;
    float tiempoBarr;
    float tiempo;
    float msgTiempo;
    float msgMundo;
    float aviso;
    float multa;
    float multaMsg;
    float nitro;
    float escudo;
    float tiempoPoder;
    float invisible;
    float alerta;
    float tiempoAlerta;
    float temblor;
    float msgPoder;
    const char *textoPoder;
    const char *textoPol;
    Color colorPoder;
    Color colorPol;
    int msgPuntos;
    int puntos;
    int mejor;
    int entregas;
    int multas;
    int combo;
    int msgMult;
    int mudo;
    int nivel;
    int mundo;
    int fase;
    int tipo;
    int estado;
    int mejora[NUM_MEJ];
    int numPol;
    int numCivil;
    int numRec;
    int posNuevo;
    int letras;
};

float Distancia(float x1, float y1, float x2, float y2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;

    return sqrtf(dx * dx + dy * dy);
}

Vector2 Local(float x, float y, float ang, float lx, float ly)
{
    Vector2 p;

    p.x = x + cosf(ang) * lx - sinf(ang) * ly;
    p.y = y + sinf(ang) * lx + cosf(ang) * ly;

    return p;
}

Color ColorTipo(int tipo)
{
    Color c;

    if (tipo == NORMAL)
        c = (Color){235, 235, 255, 255};
    else if (tipo == TURBO)
        c = (Color){40, 230, 255, 255};
    else if (tipo == OSCURO)
        c = (Color){190, 100, 255, 255};
    else
        c = (Color){255, 150, 40, 255};

    return c;
}

Color ColorBloque(int b, int mundo)
{
    Color c;

    if (mundo == 0)
    {
        if (b == 0)
            c = (Color){255, 60, 200, 255};
        else if (b == 1)
            c = (Color){40, 220, 255, 255};
        else if (b == 2)
            c = (Color){170, 90, 255, 255};
        else
            c = (Color){255, 150, 50, 255};
    }
    else if (mundo == 1)
    {
        if (b == 0)
            c = (Color){60, 255, 140, 255};
        else if (b == 1)
            c = (Color){190, 255, 60, 255};
        else if (b == 2)
            c = (Color){40, 220, 170, 255};
        else
            c = (Color){255, 230, 80, 255};
    }
    else
    {
        if (b == 0)
            c = (Color){255, 70, 70, 255};
        else if (b == 1)
            c = (Color){255, 150, 50, 255};
        else if (b == 2)
            c = (Color){255, 60, 150, 255};
        else
            c = (Color){255, 220, 90, 255};
    }

    return c;
}

const char *NombreMundo(int mundo)
{
    const char *n;

    if (mundo == 0)
        n = "CIUDAD NEON";
    else if (mundo == 1)
        n = "JARDIN DIGITAL";
    else
        n = "ATARDECER ROJO";

    return n;
}

void PaletaMundo(int mundo, Color *calle1, Color *calle2, Color *techo, Color *raya)
{
    if (mundo == 0)
    {
        *calle1 = (Color){30, 32, 48, 255};
        *calle2 = (Color){26, 28, 42, 255};
        *techo = (Color){20, 18, 36, 255};
        *raya = (Color){255, 220, 120, 255};
    }
    else if (mundo == 1)
    {
        *calle1 = (Color){28, 42, 36, 255};
        *calle2 = (Color){24, 38, 32, 255};
        *techo = (Color){14, 28, 24, 255};
        *raya = (Color){200, 255, 160, 255};
    }
    else
    {
        *calle1 = (Color){46, 30, 34, 255};
        *calle2 = (Color){40, 26, 30, 255};
        *techo = (Color){34, 16, 24, 255};
        *raya = (Color){255, 170, 120, 255};
    }
}

const char *NombreTipo(int tipo)
{
    const char *n;

    if (tipo == NORMAL)
        n = "NORMAL";
    else if (tipo == TURBO)
        n = "TURBO";
    else if (tipo == OSCURO)
        n = "OSCURO";
    else
        n = "DESVIO";

    return n;
}

const char *DescTipo(int tipo)
{
    const char *d;

    if (tipo == NORMAL)
        d = "Paquete normal: sin efecto";
    else if (tipo == TURBO)
        d = "TURBO: tu vehiculo va mas rapido";
    else if (tipo == OSCURO)
        d = "OSCURO: casi no ves la ciudad";
    else
        d = "DESVIO: hay calles bloqueadas";

    return d;
}

/* Convierte segundos a texto mm:ss.d */
const char *TextoTiempo(float t)
{
    int min = (int)(t / 60);
    float seg = t - min * 60;

    return TextFormat("%02d:%04.1f", min, seg);
}

/* ------------------------------ SONIDOS ------------------------------ */

/* Crea un sonido sin archivos: la frecuencia va de f1 a f2 y el volumen baja.
   forma: 0 = seno, 1 = cuadrada, 2 = ruido */
Sound CrearSonido(float f1, float f2, float dur, float vol, int forma)
{
    Wave w;
    Sound s;
    short *datos;
    int total = (int)(44100 * dur);
    int i;
    float t;
    float frec;
    float fase = 0;
    float v;

    datos = (short *)MemAlloc(total * sizeof(short));

    for (i = 0; i < total; i++)
    {
        t = (float)i / total;
        frec = f1 + (f2 - f1) * t;
        fase += 2 * PI * frec / 44100;

        if (forma == 0)
            v = sinf(fase);
        else if (forma == 1)
        {
            if (sinf(fase) > 0)
                v = 1;
            else
                v = -1;
        }
        else
            v = GetRandomValue(-100, 100) / 100.0;

        datos[i] = (short)(v * (1 - t) * vol * 30000);
    }

    w.frameCount = total;
    w.sampleRate = 44100;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = datos;

    s = LoadSoundFromWave(w);
    UnloadWave(w);

    return s;
}

/* Musica de fondo: 8 notas graves que se repiten */
Sound CrearMusica(void)
{
    Wave w;
    Sound s;
    short *datos;
    float notas[8] = {110, 164.81, 130.81, 196, 110, 164.81, 146.83, 130.81};
    int porNota = 15435;
    int total = porNota * 8;
    int n;
    int i;
    float t;
    float fase = 0;
    float v;

    datos = (short *)MemAlloc(total * sizeof(short));

    for (n = 0; n < 8; n++)
    {
        for (i = 0; i < porNota; i++)
        {
            t = (float)i / porNota;
            fase += 2 * PI * notas[n] / 44100;
            v = (sinf(fase) + 0.4 * sinf(fase * 2)) / 1.4;
            datos[n * porNota + i] = (short)(v * (1 - t) * 0.15 * 30000);
        }
    }

    w.frameCount = total;
    w.sampleRate = 44100;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = datos;

    s = LoadSoundFromWave(w);
    UnloadWave(w);

    return s;
}

void CargarSonidos(struct Sonidos *s)
{
    s->recoger = CrearSonido(400, 900, 0.12, 0.4, 1);
    s->entregar = CrearSonido(500, 1000, 0.25, 0.4, 1);
    s->combo = CrearSonido(700, 1400, 0.3, 0.4, 1);
    s->multa = CrearSonido(450, 100, 0.35, 0.4, 1);
    s->choque = CrearSonido(0, 0, 0.15, 0.4, 2);
    s->estacion = CrearSonido(600, 1200, 0.2, 0.5, 0);
    s->sirena = CrearSonido(700, 1000, 0.5, 0.2, 1);
    s->mundo = CrearSonido(300, 900, 0.6, 0.5, 0);
    s->victoria = CrearSonido(400, 1300, 1.0, 0.4, 1);
    s->derrota = CrearSonido(500, 80, 1.0, 0.4, 1);
    s->pausa = CrearSonido(500, 300, 0.1, 0.4, 0);
    s->musica = CrearMusica();
}

void DescargarSonidos(struct Sonidos *s)
{
    UnloadSound(s->recoger);
    UnloadSound(s->entregar);
    UnloadSound(s->combo);
    UnloadSound(s->multa);
    UnloadSound(s->choque);
    UnloadSound(s->estacion);
    UnloadSound(s->sirena);
    UnloadSound(s->mundo);
    UnloadSound(s->victoria);
    UnloadSound(s->derrota);
    UnloadSound(s->pausa);
    UnloadSound(s->musica);
}

void SilenciarFondo(struct Sonidos *s)
{
    StopSound(s->musica);
    StopSound(s->sirena);
}

/* Multiplicador de puntos segun las entregas seguidas sin multa:
   0-1 -> x1, 2-3 -> x2, 4-5 -> x3, 6 o mas -> x4 */
int Multiplicador(struct Juego *j)
{
    int m = 1 + j->combo / 2;

    if (m > 4)
        m = 4;

    return m;
}

/* ---------------------- MEJORAS DEL COCHE ---------------------- */

float FactorMotor(struct Juego *j)
{
    return 1 + 0.08 * j->mejora[MEJ_MOTOR];
}

float FactorEficiencia(struct Juego *j)
{
    return 1 - 0.12 * j->mejora[MEJ_EFICIENCIA];
}

float FactorAgarre(struct Juego *j)
{
    return 1 + 0.12 * j->mejora[MEJ_AGARRE];
}

float FactorBlindaje(struct Juego *j)
{
    return 1 - 0.25 * j->mejora[MEJ_BLINDAJE];
}

const char *NombreMejora(int i)
{
    const char *n;

    if (i == MEJ_MOTOR)
        n = "MOTOR";
    else if (i == MEJ_EFICIENCIA)
        n = "EFICIENCIA";
    else if (i == MEJ_AGARRE)
        n = "AGARRE";
    else
        n = "BLINDAJE";

    return n;
}

const char *DescMejora(int i)
{
    const char *d;

    if (i == MEJ_MOTOR)
        d = "Mas velocidad maxima y mejor aceleracion";
    else if (i == MEJ_EFICIENCIA)
        d = "La bateria se gasta menos al conducir";
    else if (i == MEJ_AGARRE)
        d = "El coche gira mas rapido y responde mejor";
    else
        d = "Choques y multas te quitan menos bateria";

    return d;
}

const char *AvisoMejora(int i)
{
    const char *d;

    if (i == MEJ_MOTOR)
        d = "MOTOR mejorado: vas mas rapido";
    else if (i == MEJ_EFICIENCIA)
        d = "EFICIENCIA mejorada: gastas menos bateria";
    else if (i == MEJ_AGARRE)
        d = "AGARRE mejorado: giras mejor";
    else
        d = "BLINDAJE mejorado: los golpes duelen menos";

    return d;
}

Color ColorMejora(int i)
{
    Color c;

    if (i == MEJ_MOTOR)
        c = (Color){255, 150, 50, 255};
    else if (i == MEJ_EFICIENCIA)
        c = (Color){60, 255, 140, 255};
    else if (i == MEJ_AGARRE)
        c = (Color){40, 230, 255, 255};
    else
        c = (Color){80, 160, 255, 255};

    return c;
}

int EsEdificio(struct Juego *j, int f, int c)
{
    int es = 0;

    if (f >= 0 && f < FILAS && c >= 0 && c < COLS)
    {
        if (j->mapa[f][c] == '#')
            es = 1;
    }

    return es;
}

int Bloqueado(struct Juego *j, int f, int c)
{
    int b = 0;

    if (f < 0 || f >= FILAS || c < 0 || c >= COLS)
        b = 1;
    else if (j->mapa[f][c] != '.')
        b = 1;

    return b;
}

int Choca(struct Juego *j, float x, float y)
{
    int choca = 0;
    int f1 = (int)floorf((y - RAD) / TAM);
    int f2 = (int)floorf((y + RAD) / TAM);
    int c1 = (int)floorf((x - RAD) / TAM);
    int c2 = (int)floorf((x + RAD) / TAM);

    if (Bloqueado(j, f1, c1) || Bloqueado(j, f1, c2) ||
        Bloqueado(j, f2, c1) || Bloqueado(j, f2, c2))
        choca = 1;

    return choca;
}

void Emitir(struct Juego *j, float x, float y, float vx, float vy, float vida, float tam, Color color)
{
    int i = 0;

    while (i < MAX_PART && j->part[i].activo == 1)
        i++;

    if (i < MAX_PART)
    {
        j->part[i].x = x;
        j->part[i].y = y;
        j->part[i].vx = vx;
        j->part[i].vy = vy;
        j->part[i].vida = vida;
        j->part[i].total = vida;
        j->part[i].tam = tam;
        j->part[i].color = color;
        j->part[i].activo = 1;
    }
}

void Rafaga(struct Juego *j, float x, float y, Color color, int cantidad)
{
    int k;
    float ang;
    float vel;

    for (k = 0; k < cantidad; k++)
    {
        ang = GetRandomValue(0, 359) * DEG2RAD;
        vel = GetRandomValue(40, 180);
        Emitir(j, x, y, cosf(ang) * vel, sinf(ang) * vel, 0.8, 4, color);
    }
}

/* Mundo 1: manzanas completas.
   Mundo 2: un callejon vertical en medio de cada manzana.
   Mundo 3: callejon vertical y horizontal (cada manzana queda en 4 edificios). */
void CrearMapa(struct Juego *j)
{
    int f;
    int c;

    for (f = 0; f < FILAS; f++)
    {
        for (c = 0; c < COLS; c++)
        {
            if (c % 7 < 2 || f % 6 < 2)
                j->mapa[f][c] = '.';
            else if (j->mundo >= 1 && c % 7 == 4)
                j->mapa[f][c] = '.';
            else if (j->mundo == 2 && f % 6 == 3)
                j->mapa[f][c] = '.';
            else
                j->mapa[f][c] = '#';
        }
    }
}

void PuntoLejano(struct Juego *j, float minimo, float *px, float *py)
{
    int intentos = 0;
    int ok = 0;
    int f;
    int c;
    float x;
    float y;

    while (ok == 0 && intentos < 300)
    {
        f = GetRandomValue(0, FILAS - 1);
        c = GetRandomValue(0, COLS - 1);
        x = c * TAM + TAM / 2;
        y = f * TAM + TAM / 2;

        if (j->mapa[f][c] == '.' && Distancia(x, y, j->coche.x, j->coche.y) > minimo)
        {
            *px = x;
            *py = y;
            ok = 1;
        }

        intentos++;
    }
}

void CrearPedido(struct Juego *j)
{
    PuntoLejano(j, 140, &j->recX, &j->recY);

    j->tipo = GetRandomValue(0, 3);
    if (j->entregas == 0)
        j->tipo = NORMAL;

    j->fase = RECOGER;
}

int ZonaLibre(struct Juego *j, int f, int c)
{
    float x = c * TAM + TAM / 2;
    float y = f * TAM + TAM / 2;
    int libre = 0;
    int sinPolicia = 1;
    int i;

    for (i = 0; i < j->numPol; i++)
    {
        if (Distancia(x, y, j->pol[i].x, j->pol[i].y) < 60)
            sinPolicia = 0;
    }

    for (i = 0; i < j->numCivil; i++)
    {
        if (Distancia(x, y, j->civil[i].x, j->civil[i].y) < 60)
            sinPolicia = 0;
    }

    if (sinPolicia == 1 &&
        Distancia(x, y, j->coche.x, j->coche.y) > 110 &&
        Distancia(x, y, j->entX, j->entY) > 70)
        libre = 1;

    return libre;
}

void PonerBarreras(struct Juego *j)
{
    int puestas = 0;
    int intentos = 0;
    int valido;
    int f;
    int c;
    int f2;
    int c2;

    while (puestas < 4 && intentos < 300)
    {
        intentos++;
        valido = 0;

        if (GetRandomValue(0, 1) == 1)
        {
            c = GetRandomValue(0, 4) * 7;
            f = GetRandomValue(0, FILAS - 1);
            c2 = c + 1;
            f2 = f;
            if (f % 6 >= 2)
                valido = 1;
        }
        else
        {
            f = GetRandomValue(0, 3) * 6;
            c = GetRandomValue(0, COLS - 1);
            f2 = f + 1;
            c2 = c;
            if (c % 7 >= 2)
                valido = 1;
        }

        if (valido == 1 && j->mapa[f][c] == '.' && j->mapa[f2][c2] == '.' &&
            ZonaLibre(j, f, c) == 1 && ZonaLibre(j, f2, c2) == 1)
        {
            j->mapa[f][c] = 'X';
            j->mapa[f2][c2] = 'X';
            puestas++;
        }
    }
}

void QuitarBarreras(struct Juego *j)
{
    int f;
    int c;

    for (f = 0; f < FILAS; f++)
    {
        for (c = 0; c < COLS; c++)
        {
            if (j->mapa[f][c] == 'X')
                j->mapa[f][c] = '.';
        }
    }
}

/* ---------------------------- POLICIA ---------------------------- */

/* La policia circula por el centro de las calles (y de los callejones) y
   decide hacia donde seguir en cada cruce.  Mientras avanza se mueve de lado
   a lado para cubrir todo el ancho de la calle.  Todo se decide al azar
   (direccion, velocidad, vaiven, dudas y medias vueltas), asi que no hay un
   patron que se pueda memorizar. */

/* Tipos de policia:
   PATRULLA    la de siempre.
   MOTO        muy rapida, pero ve menos y se pasa de largo cuando la rebasas.
   BLOQUEO     no se mueve: se queda atravesada en un cruce y cada cierto
               tiempo salta a otro.  Hay que rodearla.
   INTERCEPTOR te ve de lejos y en vez de seguirte va a cortarte el paso. */

Color ColorPolicia(int tipo)
{
    Color c;

    if (tipo == POL_MOTO)
        c = (Color){255, 180, 40, 255};
    else if (tipo == POL_BLOQUEO)
        c = (Color){255, 70, 90, 255};
    else if (tipo == POL_INTERCEPTOR)
        c = (Color){170, 110, 255, 255};
    else
        c = (Color){60, 120, 255, 255};

    return c;
}

const char *NombrePolicia(int tipo)
{
    const char *n;

    if (tipo == POL_MOTO)
        n = "MOTO";
    else if (tipo == POL_BLOQUEO)
        n = "BLOQUEO";
    else if (tipo == POL_INTERCEPTOR)
        n = "INTERCEPTOR";
    else
        n = "PATRULLA";

    return n;
}

const char *DescPolicia(int tipo)
{
    const char *d;

    if (tipo == POL_MOTO)
        d = "MOTO: muy rapida, pero ve poco";
    else if (tipo == POL_BLOQUEO)
        d = "BLOQUEO: no se mueve, rodeala";
    else if (tipo == POL_INTERCEPTOR)
        d = "INTERCEPTOR: te corta el paso";
    else
        d = "PATRULLA";

    return d;
}

float VelTipo(int tipo)
{
    float v = 1;

    if (tipo == POL_MOTO)
        v = 1.35;

    return v;
}

float VisionTipo(int tipo)
{
    float v = 1;

    if (tipo == POL_MOTO)
        v = 0.8;
    else if (tipo == POL_INTERCEPTOR)
        v = 1.3;

    return v;
}

/* Distancia a la que una policia te multa */
float RadioMulta(int tipo)
{
    float r = 22;

    if (tipo == POL_MOTO)
        r = 17;
    else if (tipo == POL_BLOQUEO)
        r = 28;

    return r;
}

/* Guarda en v[] el centro de cada calle vertical (vertical = 1) u horizontal
   (vertical = 0) y devuelve cuantas hay. */
int CentrosCarril(struct Juego *j, int vertical, float v[])
{
    int n = 0;
    int k;

    if (vertical == 1)
    {
        for (k = 0; k < 5; k++)
        {
            v[n] = k * 7 * TAM + TAM;
            n++;
        }

        if (j->mundo >= 1)
        {
            for (k = 0; k < 4; k++)
            {
                v[n] = (k * 7 + 4) * TAM + TAM / 2;
                n++;
            }
        }
    }
    else
    {
        for (k = 0; k < 4; k++)
        {
            v[n] = k * 6 * TAM + TAM;
            n++;
        }

        if (j->mundo == 2)
        {
            for (k = 0; k < 3; k++)
            {
                v[n] = (k * 6 + 3) * TAM + TAM / 2;
                n++;
            }
        }
    }

    return n;
}

/* Siguiente centro de calle a partir de "desde" en el sentido dado (1 o -1).
   Devuelve -1 si no hay ninguno. */
float SiguienteCentro(float v[], int n, float desde, int sentido)
{
    int i;
    float d;
    float mejor = -1;
    float dMejor = 100000;

    for (i = 0; i < n; i++)
    {
        d = (v[i] - desde) * sentido;
        if (d > 5 && d < dMejor)
        {
            dMejor = d;
            mejor = v[i];
        }
    }

    return mejor;
}

/* Comprueba que el tramo entre dos cruces no tenga edificios ni barreras */
int TramoLibre(struct Juego *j, float x1, float y1, float x2, float y2)
{
    int pasos = (int)(Distancia(x1, y1, x2, y2) / 8) + 1;
    int i;
    int libre = 1;
    float x;
    float y;

    for (i = 0; i <= pasos; i++)
    {
        x = x1 + (x2 - x1) * i / pasos;
        y = y1 + (y2 - y1) * i / pasos;
        if (Choca(j, x, y) == 1)
            libre = 0;
    }

    return libre;
}

/* Da la vuelta en medio del tramo: regresa al cruce del que venia */
void MediaVuelta(struct Policia *p)
{
    float t;

    t = p->tx;
    p->tx = p->ax;
    p->ax = t;

    t = p->ty;
    p->ty = p->ay;
    p->ay = t;

    p->dx = -p->dx;
    p->dy = -p->dy;
}

/* Se llama al llegar a un cruce (p->tx, p->ty).
   Patrullando: casi siempre elige al azar, a veces se acerca al jugador y rara
   vez da la vuelta.
   Persiguiendo: casi siempre va hacia donde estara el jugador (no hacia donde
   esta ahora), pero a veces prueba otro camino para cortarle el paso. */
void ElegirDireccion(struct Juego *j, struct Policia *p)
{
    int dirX[4] = {1, 0, -1, 0};
    int dirY[4] = {0, 1, 0, -1};
    float xs[12];
    float ys[12];
    int cx = CentrosCarril(j, 1, xs);
    int cy = CentrosCarril(j, 0, ys);
    int dir[4];
    int rev[4];
    float objX[4];
    float objY[4];
    float peso[4];
    int n = 0;
    int i;
    int k;
    int mejor = -1;
    int mejorSR = -1;
    int elegida = -1;
    float ox;
    float oy;
    float metaX = j->coche.x;
    float metaY = j->coche.y;
    float d;
    float dMejor = 100000;
    float dMejorSR = 100000;
    float total = 0;
    float tirada;
    float acum = 0;
    float nodoX = p->tx;
    float nodoY = p->ty;
    float adelanto = 0.6;
    int ruido = 60;
    int certeza = 75;
    int acerca = 25;

    /* El interceptor calcula mas lejos hacia donde vas, casi no se equivoca
       y patrullando tambien tiende a acercarse a ti */
    if (p->tipo == POL_INTERCEPTOR)
    {
        adelanto = 1.3;
        ruido = 20;
        certeza = 92;
        acerca = 45;
    }

    for (i = 0; i < 4; i++)
    {
        if (dirX[i] != 0)
        {
            ox = SiguienteCentro(xs, cx, nodoX, dirX[i]);
            oy = nodoY;
        }
        else
        {
            ox = nodoX;
            oy = SiguienteCentro(ys, cy, nodoY, dirY[i]);
        }

        if (ox >= 0 && oy >= 0 && TramoLibre(j, nodoX, nodoY, ox, oy) == 1)
        {
            dir[n] = i;
            objX[n] = ox;
            objY[n] = oy;
            rev[n] = 0;

            if ((p->dx != 0 || p->dy != 0) && dirX[i] == -p->dx && dirY[i] == -p->dy)
                rev[n] = 1;

            n++;
        }
    }

    if (n == 0)
    {
        /* Todo cerrado: espera un momento y vuelve a intentarlo */
        p->dx = 0;
        p->dy = 0;
        p->espera = 0.4;
        return;
    }

    /* Hacia donde quiere ir */
    if (p->persiguiendo == 1)
    {
        metaX += cosf(j->coche.ang) * j->coche.vel * adelanto + GetRandomValue(-ruido, ruido);
        metaY += sinf(j->coche.ang) * j->coche.vel * adelanto + GetRandomValue(-ruido, ruido);
    }

    for (k = 0; k < n; k++)
    {
        d = Distancia(objX[k], objY[k], metaX, metaY);

        if (d < dMejor)
        {
            dMejor = d;
            mejor = k;
        }
        if (rev[k] == 0 && d < dMejorSR)
        {
            dMejorSR = d;
            mejorSR = k;
        }

        peso[k] = 3;
        if (rev[k] == 1)
            peso[k] = 0.4;
        else if (dirX[dir[k]] == p->dx && dirY[dir[k]] == p->dy)
            peso[k] = 4;
        total += peso[k];
    }

    /* Eleccion al azar con pesos */
    tirada = GetRandomValue(0, 1000) / 1000.0 * total;
    for (k = 0; k < n; k++)
    {
        acum += peso[k];
        if (elegida == -1 && tirada <= acum)
            elegida = k;
    }
    if (elegida == -1)
        elegida = n - 1;

    if (p->persiguiendo == 1)
    {
        if (GetRandomValue(0, 99) < certeza)
            elegida = mejor;
    }
    else
    {
        if (GetRandomValue(0, 99) < acerca && mejorSR != -1)
            elegida = mejorSR;
    }

    p->ax = nodoX;
    p->ay = nodoY;
    p->tx = objX[elegida];
    p->ty = objY[elegida];
    p->dx = dirX[dir[elegida]];
    p->dy = dirY[dir[elegida]];

    /* Cada tramo lo recorre a una velocidad distinta */
    if (p->persiguiendo == 1)
        p->velMul = GetRandomValue(92, 118) / 100.0;
    else
    {
        p->velMul = GetRandomValue(75, 135) / 100.0;
        if (GetRandomValue(0, 99) < 10)
            p->velMul = 1.5;
    }

    /* A veces duda un instante antes de seguir */
    if (p->persiguiendo == 0 && GetRandomValue(0, 99) < 12)
        p->espera = GetRandomValue(2, 6) / 10.0;
}

/* Elige un cruce lejos del jugador.  Devuelve 0 si no encontro ninguno. */
int CruceLejano(struct Juego *j, float *x, float *y)
{
    float xs[12];
    float ys[12];
    int cx = CentrosCarril(j, 1, xs);
    int cy = CentrosCarril(j, 0, ys);
    int intentos = 0;
    int ok = 0;
    float px;
    float py;

    *x = xs[cx - 1];
    *y = ys[cy - 1];

    while (ok == 0 && intentos < 100)
    {
        px = xs[GetRandomValue(0, cx - 1)];
        py = ys[GetRandomValue(0, cy - 1)];

        if (Distancia(px, py, j->coche.x, j->coche.y) > 300 && Choca(j, px, py) == 0)
        {
            *x = px;
            *y = py;
            ok = 1;
        }

        intentos++;
    }

    return ok;
}

/* La primera es siempre una patrulla; las demas salen al azar entre los
   tipos que todavia no hay en la calle */
int TipoPoliciaNuevo(struct Juego *j, int i)
{
    int tipo = POL_PATRULLA;
    int k;
    int usado;
    int intentos = 0;

    if (i > 0)
    {
        do
        {
            tipo = GetRandomValue(POL_MOTO, POL_INTERCEPTOR);
            usado = 0;

            for (k = 0; k < i; k++)
            {
                if (j->pol[k].tipo == tipo)
                    usado = 1;
            }

            intentos++;
        } while (usado == 1 && intentos < 20);
    }

    return tipo;
}

void CrearPolicia(struct Juego *j, int i)
{
    float x;
    float y;

    /* Aparece en un cruce lejos del jugador */
    CruceLejano(j, &x, &y);

    j->pol[i].tipo = TipoPoliciaNuevo(j, i);
    j->pol[i].cambio = GetRandomValue(150, 250) / 10.0;
    j->pol[i].x = x;
    j->pol[i].y = y;
    j->pol[i].tx = x;
    j->pol[i].ty = y;
    j->pol[i].ax = x;
    j->pol[i].ay = y;
    j->pol[i].dx = 0;
    j->pol[i].dy = 0;
    j->pol[i].off = 0;
    j->pol[i].tOff = 0.5;
    j->pol[i].velMul = 1;
    j->pol[i].ang = 0;
    if (j->pol[i].tipo == POL_BLOQUEO)
        j->pol[i].ang = PI / 2 * GetRandomValue(0, 1);
    j->pol[i].giro = 0;
    j->pol[i].pausa = 0;
    j->pol[i].espera = 0;
    j->pol[i].congelado = 0;
    j->pol[i].persiguiendo = 0;
}

int HayPersecucion(struct Juego *j)
{
    int i;
    int hay = 0;

    for (i = 0; i < j->numPol; i++)
    {
        if (j->pol[i].persiguiendo == 1)
            hay = 1;
    }

    return hay;
}

/* El bloqueo no patrulla: se queda quieta atravesada en el cruce y cada cierto
   tiempo desaparece y reaparece en otro cruce lejos de ti */
void ActualizarBloqueo(struct Juego *j, struct Policia *p, float dt)
{
    float x;
    float y;

    p->persiguiendo = 0;

    if (p->pausa > 0)
        p->pausa -= dt;

    p->cambio -= dt;
    if (p->cambio <= 0)
    {
        if (CruceLejano(j, &x, &y) == 1)
        {
            Rafaga(j, p->x, p->y, ColorPolicia(POL_BLOQUEO), 10);
            p->x = x;
            p->y = y;
            p->tx = x;
            p->ty = y;
            p->ang = PI / 2 * GetRandomValue(0, 1);
            p->cambio = GetRandomValue(150, 250) / 10.0;
            Rafaga(j, p->x, p->y, ColorPolicia(POL_BLOQUEO), 10);
        }
        else
            p->cambio = 1;
    }
}

void ActualizarPolicia(struct Juego *j, struct Policia *p, float dt)
{
    int llego;
    int chanceVuelta = 1500;
    int antes;
    float d;
    float radio;
    float vel;
    float vlat;
    float paso;
    float falta;
    float deseado;
    float dif;
    float lat;
    float vx;
    float vy;
    float dot;
    float nx;
    float ny;

    if (p->tipo == POL_BLOQUEO)
    {
        ActualizarBloqueo(j, p, dt);
        return;
    }

    d = Distancia(p->x, p->y, j->coche.x, j->coche.y);
    antes = p->persiguiendo;

    /* Con paquete te ve desde lejos; sin paquete solo si te acercas mucho.
       Durante una alerta todas las patrullas te persiguen.  Invisible no te
       ve ninguna. */
    radio = VISION_POL * VisionTipo(p->tipo);
    if (j->fase == RECOGER)
        radio *= 0.55;

    if (j->invisible > 0)
        p->persiguiendo = 0;
    else if (j->alerta > 0 || d < radio)
        p->persiguiendo = 1;
    else if (d > radio * 1.5)
        p->persiguiendo = 0;

    if (antes == 0 && p->persiguiendo == 1)
        p->velMul = GetRandomValue(95, 115) / 100.0;

    if (p->giro > 0)
        p->giro -= dt;
    p->tOff -= dt;

    if (p->pausa > 0)
        p->pausa -= dt;
    else if (p->espera > 0)
        p->espera -= dt;
    else
    {
        if (p->persiguiendo == 1)
        {
            vel = VEL_PERSECUCION * p->velMul;
            vlat = 130;
        }
        else
        {
            vel = VEL_POL * p->velMul;
            vlat = 70;
        }
        vel *= VelTipo(p->tipo);
        vlat *= VelTipo(p->tipo);
        paso = vel * dt;

        /* La moto casi nunca da la vuelta: se pasa de largo */
        if (p->tipo == POL_MOTO)
            chanceVuelta = 400;

        /* Si el jugador quedo atras, a veces da la media vuelta al instante */
        if (p->persiguiendo == 1 && p->giro <= 0 && d < VISION_POL && (p->dx != 0 || p->dy != 0))
        {
            dot = p->dx * (j->coche.x - p->x) + p->dy * (j->coche.y - p->y);
            if (dot < -25 && GetRandomValue(0, 1000) < chanceVuelta * dt)
            {
                MediaVuelta(p);
                p->giro = 1;
            }
        }

        if (p->dx == 0 && p->dy == 0)
            llego = 1;
        else
        {
            falta = (p->tx - p->x) * p->dx + (p->ty - p->y) * p->dy;
            if (falta <= paso)
                llego = 1;
            else
                llego = 0;
        }

        if (llego == 1)
        {
            if (p->dx != 0)
                p->x = p->tx;
            if (p->dy != 0)
                p->y = p->ty;

            ElegirDireccion(j, p);
        }
        else
        {
            /* Avanza por su carril */
            nx = p->x + p->dx * paso;
            ny = p->y + p->dy * paso;

            if (Choca(j, nx, ny) == 0)
            {
                p->x = nx;
                p->y = ny;
            }
            else
            {
                /* Algo le cierra el paso: regresa */
                MediaVuelta(p);
                p->espera = 0.15;
            }

            /* Elige a que lado de la calle quiere ir */
            if (p->persiguiendo == 1)
            {
                if (p->dx != 0)
                    p->off = j->coche.y - p->ty;
                else
                    p->off = j->coche.x - p->tx;

                if (p->off > OFF_MAX)
                    p->off = OFF_MAX;
                if (p->off < -OFF_MAX)
                    p->off = -OFF_MAX;
            }
            else if (p->tOff <= 0)
            {
                p->off = GetRandomValue(-OFF_MAX, OFF_MAX);
                p->tOff = GetRandomValue(4, 14) / 10.0;
            }

            /* Se desplaza de lado a lado dentro de la calle */
            if (p->dx != 0)
                dif = p->ty + p->off - p->y;
            else
                dif = p->tx + p->off - p->x;

            lat = vlat * dt;
            if (fabsf(dif) < lat)
                lat = dif;
            else if (dif < 0)
                lat = -lat;

            if (p->dx != 0 && Choca(j, p->x, p->y + lat) == 0)
                p->y += lat;
            else if (p->dy != 0 && Choca(j, p->x + lat, p->y) == 0)
                p->x += lat;
            else
                lat = 0;

            /* Gira suavemente hacia donde se mueve */
            vx = p->dx * vel;
            vy = p->dy * vel;
            if (p->dx != 0)
                vy = lat / dt;
            else
                vx = lat / dt;

            deseado = atan2f(vy, vx);
            dif = deseado - p->ang;
            while (dif > PI)
                dif -= 2 * PI;
            while (dif < -PI)
                dif += 2 * PI;

            if (12 * dt > 1)
                p->ang += dif;
            else
                p->ang += dif * 12 * dt;
        }
    }
}

void ActualizarPolicias(struct Juego *j, float dt)
{
    int i;

    for (i = 0; i < j->numPol; i++)
    {
        if (j->pol[i].congelado > 0)
        {
            /* El pulso la deja quieta y sin multar */
            j->pol[i].congelado -= dt;
            j->pol[i].persiguiendo = 0;
        }
        else
            ActualizarPolicia(j, &j->pol[i], dt);
    }
}

/* Mensaje corto que aparece en pantalla (poderes, alertas) */
void AvisoPoder(struct Juego *j, const char *texto, Color color)
{
    j->textoPoder = texto;
    j->textoPol = "";
    j->colorPoder = color;
    j->msgPoder = 2.5;
}

void ComprobarMulta(struct Juego *j, float dt)
{
    int i;

    if (j->multa > 0)
        j->multa -= dt;

    for (i = 0; i < j->numPol; i++)
    {
        if (j->multa <= 0 && j->invisible <= 0 && j->pol[i].congelado <= 0 &&
            Distancia(j->pol[i].x, j->pol[i].y, j->coche.x, j->coche.y) < RadioMulta(j->pol[i].tipo))
        {
            if (j->escudo > 0)
            {
                /* El escudo se rompe pero te salva de la multa */
                j->escudo = 0;
                j->multa = 1.5;
                j->pol[i].congelado = 1.5;
                j->temblor = 0.25;
                PlaySound(j->son.choque);
                AvisoPoder(j, "ESCUDO ROTO!  Te salvaste de la multa", (Color){80, 160, 255, 255});
                Rafaga(j, j->coche.x, j->coche.y, (Color){80, 160, 255, 255}, 24);
            }
            else
            {
                j->multa = 2.5;
                j->multaMsg = 2;
                j->multas++;
                j->combo = 0;
                j->temblor = 0.45;
                PlaySound(j->son.multa);
                j->bateria -= MULTA_BATERIA * FactorBlindaje(j);
                j->puntos -= MULTA_PUNTOS;
                if (j->puntos < 0)
                    j->puntos = 0;

                j->coche.vel *= 0.2;
                j->pol[i].pausa = 2;

                Rafaga(j, j->coche.x, j->coche.y, (Color){255, 50, 70, 255}, 12);
                Rafaga(j, j->coche.x, j->coche.y, (Color){60, 120, 255, 255}, 12);
            }
        }
    }
}

/* ------------------------------ CLIMA ------------------------------ */

/* Mundo 1: lluvia.  Mundo 2: niebla.  Mundo 3: ceniza y brasas. */
void IniciarClima(struct Juego *j)
{
    int i;

    for (i = 0; i < MAX_GOTAS; i++)
    {
        j->gotas[i].x = GetRandomValue(0, ANCHO);
        j->gotas[i].y = GetRandomValue(0, FILAS * TAM);

        if (j->mundo == 0)
        {
            j->gotas[i].vel = GetRandomValue(450, 750);
            j->gotas[i].tam = 0;
        }
        else if (j->mundo == 1)
        {
            j->gotas[i].vel = GetRandomValue(8, 30);
            j->gotas[i].tam = GetRandomValue(50, 110);
        }
        else
        {
            j->gotas[i].vel = GetRandomValue(30, 80);
            j->gotas[i].tam = GetRandomValue(1, 3);
        }
    }
}

void ActualizarClima(struct Juego *j, float dt)
{
    int i;

    for (i = 0; i < MAX_GOTAS; i++)
    {
        if (j->mundo == 0)
        {
            j->gotas[i].y += j->gotas[i].vel * dt;
            j->gotas[i].x -= j->gotas[i].vel * 0.15 * dt;

            if (j->gotas[i].y > FILAS * TAM)
            {
                j->gotas[i].y = -10;
                j->gotas[i].x = GetRandomValue(0, ANCHO);
            }
            if (j->gotas[i].x < 0)
                j->gotas[i].x += ANCHO;
        }
        else if (j->mundo == 1)
        {
            j->gotas[i].x += j->gotas[i].vel * dt;

            if (j->gotas[i].x - j->gotas[i].tam > ANCHO)
                j->gotas[i].x = -j->gotas[i].tam;
        }
        else
        {
            j->gotas[i].y += j->gotas[i].vel * dt;
            j->gotas[i].x += j->gotas[i].vel * 0.5 * dt;

            if (j->gotas[i].y > FILAS * TAM)
            {
                j->gotas[i].y = -5;
                j->gotas[i].x = GetRandomValue(0, ANCHO);
            }
            if (j->gotas[i].x > ANCHO)
                j->gotas[i].x -= ANCHO;
        }
    }
}

void DibujarClima(struct Juego *j)
{
    int i;
    Color lluvia = {150, 180, 255, 255};
    Color niebla = {170, 225, 195, 255};
    Color ceniza = {190, 185, 180, 255};
    Color brasa = {255, 140, 60, 255};

    for (i = 0; i < MAX_GOTAS; i++)
    {
        if (j->mundo == 0)
            DrawLine((int)j->gotas[i].x, (int)j->gotas[i].y,
                     (int)j->gotas[i].x - 2, (int)j->gotas[i].y + 10, Fade(lluvia, 0.35));
        else if (j->mundo == 1)
            DrawEllipse((int)j->gotas[i].x, (int)j->gotas[i].y,
                        j->gotas[i].tam, j->gotas[i].tam * 0.4, Fade(niebla, 0.04));
        else if (i % 3 == 0)
        {
            DrawCircle((int)j->gotas[i].x, (int)j->gotas[i].y, j->gotas[i].tam * 3, Fade(brasa, 0.12));
            DrawCircle((int)j->gotas[i].x, (int)j->gotas[i].y, j->gotas[i].tam, Fade(brasa, 0.9));
        }
        else
            DrawCircle((int)j->gotas[i].x, (int)j->gotas[i].y, j->gotas[i].tam, Fade(ceniza, 0.6));
    }
}

/* -------------------------- TABLA DE TIEMPOS -------------------------- */

void CargarRecords(struct Juego *j)
{
    FILE *f = fopen(ARCHIVO, "r");
    int n = 0;
    int a;
    int b;
    struct Registro aux;

    if (f != NULL)
    {
        while (n < MAX_REC &&
               fscanf(f, "%s %f %d", j->rec[n].nombre, &j->rec[n].tiempo, &j->rec[n].puntos) == 3)
            n++;

        fclose(f);
    }

    j->numRec = n;

    /* Ordena de mayor a menor puntaje (empate: menor tiempo) */
    for (a = 0; a < n - 1; a++)
    {
        for (b = 0; b < n - 1 - a; b++)
        {
            if (j->rec[b].puntos < j->rec[b + 1].puntos ||
                (j->rec[b].puntos == j->rec[b + 1].puntos &&
                 j->rec[b].tiempo > j->rec[b + 1].tiempo))
            {
                aux = j->rec[b];
                j->rec[b] = j->rec[b + 1];
                j->rec[b + 1] = aux;
            }
        }
    }
}

void GuardarRecords(struct Juego *j)
{
    FILE *f = fopen(ARCHIVO, "w");
    int i;

    if (f != NULL)
    {
        for (i = 0; i < j->numRec; i++)
            fprintf(f, "%s %.1f %d\n", j->rec[i].nombre, j->rec[i].tiempo, j->rec[i].puntos);

        fclose(f);
    }
}

/* Devuelve 1 si el registro r va antes que la partida actual
   (mas puntos, y si empatan, menos tiempo) */
int VaAntes(struct Juego *j, struct Registro r)
{
    int antes = 0;

    if (r.puntos > j->puntos)
        antes = 1;
    else if (r.puntos == j->puntos && r.tiempo <= j->tiempo)
        antes = 1;

    return antes;
}

/* 1 si la partida actual queda en el primer lugar de la tabla */
int RompeRecord(struct Juego *j)
{
    int rompe = 1;

    if (j->numRec > 0 && VaAntes(j, j->rec[0]) == 1)
        rompe = 0;

    return rompe;
}

/* Mete la partida en su lugar (mayor puntaje arriba) */
void InsertarRecord(struct Juego *j)
{
    int pos = 0;
    int i;
    int k = 0;

    while (pos < j->numRec && VaAntes(j, j->rec[pos]) == 1)
        pos++;

    if (pos < MAX_REC)
    {
        if (j->numRec < MAX_REC)
            j->numRec++;

        for (i = j->numRec - 1; i > pos; i--)
            j->rec[i] = j->rec[i - 1];

        while (j->nombre[k] != '\0')
        {
            j->rec[pos].nombre[k] = j->nombre[k];
            k++;
        }
        j->rec[pos].nombre[k] = '\0';
        j->rec[pos].tiempo = j->tiempo;
        j->rec[pos].puntos = j->puntos;

        j->posNuevo = pos;
    }
    else
        j->posNuevo = -2;
}

void IniciarNombre(struct Juego *j)
{
    int c;

    j->letras = 0;
    j->nombre[0] = '\0';

    /* Vacia las teclas que se hayan quedado pendientes */
    c = GetCharPressed();
    while (c > 0)
        c = GetCharPressed();
}

void ActualizarNombre(struct Juego *j)
{
    int c = GetCharPressed();

    while (c > 0)
    {
        if (c >= 'a' && c <= 'z')
            c = c - 32;

        if (c > 32 && c < 127 && j->letras < 10)
        {
            j->nombre[j->letras] = (char)c;
            j->letras++;
            j->nombre[j->letras] = '\0';
        }

        c = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && j->letras > 0)
    {
        j->letras--;
        j->nombre[j->letras] = '\0';
    }

    if (IsKeyPressed(KEY_ENTER) && j->letras > 0)
    {
        InsertarRecord(j);
        GuardarRecords(j);
        j->estado = TABLA;
    }
}

/* ------------------------------------------------------------------ */

/* ---------------------------- CIVILES ---------------------------- */

/* Autos normales que circulan por las calles principales, siempre por el
   carril derecho.  No multan, pero si chocas con uno pierdes bateria. */

Color ColorCivil(int i)
{
    Color c;

    if (i == 0)
        c = (Color){170, 120, 80, 255};
    else if (i == 1)
        c = (Color){100, 150, 110, 255};
    else if (i == 2)
        c = (Color){190, 170, 90, 255};
    else
        c = (Color){130, 115, 170, 255};

    return c;
}

/* Se llama al llegar a un cruce: elige al azar hacia donde seguir */
void ElegirDireccionCivil(struct Juego *j, struct Civil *c)
{
    int dirX[4] = {1, 0, -1, 0};
    int dirY[4] = {0, 1, 0, -1};
    float xs[5];
    float ys[4];
    int dir[4];
    int rev[4];
    float objX[4];
    float objY[4];
    float peso[4];
    int n = 0;
    int i;
    int k;
    int elegida = -1;
    float ox;
    float oy;
    float total = 0;
    float tirada;
    float acum = 0;
    float nodoX = c->tx;
    float nodoY = c->ty;

    for (i = 0; i < 5; i++)
        xs[i] = i * 7 * TAM + TAM;
    for (i = 0; i < 4; i++)
        ys[i] = i * 6 * TAM + TAM;

    for (i = 0; i < 4; i++)
    {
        if (dirX[i] != 0)
        {
            ox = SiguienteCentro(xs, 5, nodoX, dirX[i]);
            oy = nodoY;
        }
        else
        {
            ox = nodoX;
            oy = SiguienteCentro(ys, 4, nodoY, dirY[i]);
        }

        if (ox >= 0 && oy >= 0 && TramoLibre(j, nodoX, nodoY, ox, oy) == 1)
        {
            dir[n] = i;
            objX[n] = ox;
            objY[n] = oy;
            rev[n] = 0;

            if ((c->dx != 0 || c->dy != 0) && dirX[i] == -c->dx && dirY[i] == -c->dy)
                rev[n] = 1;

            n++;
        }
    }

    if (n == 0)
    {
        /* Calle cerrada: espera y vuelve a intentarlo */
        c->dx = 0;
        c->dy = 0;
        c->espera = 0.4;
        return;
    }

    for (k = 0; k < n; k++)
    {
        peso[k] = 3;
        if (rev[k] == 1)
            peso[k] = 0.3;
        else if (dirX[dir[k]] == c->dx && dirY[dir[k]] == c->dy)
            peso[k] = 4;
        total += peso[k];
    }

    tirada = GetRandomValue(0, 1000) / 1000.0 * total;
    for (k = 0; k < n; k++)
    {
        acum += peso[k];
        if (elegida == -1 && tirada <= acum)
            elegida = k;
    }
    if (elegida == -1)
        elegida = n - 1;

    c->ax = nodoX;
    c->ay = nodoY;
    c->tx = objX[elegida];
    c->ty = objY[elegida];
    c->dx = dirX[dir[elegida]];
    c->dy = dirY[dir[elegida]];
    c->ang = atan2f((float)c->dy, (float)c->dx);
}

void CrearCivil(struct Juego *j, int i)
{
    int intentos = 0;
    int ok = 0;
    float x = TAM;
    float y = TAM;
    float px;
    float py;

    /* Aparece en un cruce lejos del jugador */
    while (ok == 0 && intentos < 100)
    {
        px = GetRandomValue(0, 4) * 7 * TAM + TAM;
        py = GetRandomValue(0, 3) * 6 * TAM + TAM;

        if (Distancia(px, py, j->coche.x, j->coche.y) > 200 && Choca(j, px, py) == 0)
        {
            x = px;
            y = py;
            ok = 1;
        }

        intentos++;
    }

    j->civil[i].x = x;
    j->civil[i].y = y;
    j->civil[i].tx = x;
    j->civil[i].ty = y;
    j->civil[i].ax = x;
    j->civil[i].ay = y;
    j->civil[i].dx = 0;
    j->civil[i].dy = 0;
    j->civil[i].ang = 0;
    j->civil[i].vel = GetRandomValue(55, 90);
    j->civil[i].espera = 0;
    j->civil[i].color = GetRandomValue(0, 3);
}

void ActualizarCivil(struct Juego *j, struct Civil *c, float dt)
{
    int llego;
    float paso = c->vel * dt;
    float falta;
    float meta;
    float dif;
    float lat;
    float t;
    float nx;
    float ny;

    if (c->espera > 0)
    {
        c->espera -= dt;
        return;
    }

    if (c->dx == 0 && c->dy == 0)
        llego = 1;
    else
    {
        falta = (c->tx - c->x) * c->dx + (c->ty - c->y) * c->dy;
        if (falta <= paso)
            llego = 1;
        else
            llego = 0;
    }

    if (llego == 1)
    {
        if (c->dx != 0)
            c->x = c->tx;
        if (c->dy != 0)
            c->y = c->ty;

        ElegirDireccionCivil(j, c);
    }
    else
    {
        nx = c->x + c->dx * paso;
        ny = c->y + c->dy * paso;

        if (Choca(j, nx, ny) == 0)
        {
            c->x = nx;
            c->y = ny;
        }
        else
        {
            /* Aparecio una barrera: regresa al cruce del que venia */
            t = c->tx;
            c->tx = c->ax;
            c->ax = t;
            t = c->ty;
            c->ty = c->ay;
            c->ay = t;
            c->dx = -c->dx;
            c->dy = -c->dy;
            c->ang = atan2f((float)c->dy, (float)c->dx);

            if (Choca(j, c->x, c->y) == 1)
            {
                c->x = c->tx;
                c->y = c->ty;
            }
        }

        /* Se acomoda en su carril (el de la derecha) */
        if (c->dx != 0)
        {
            meta = c->ty + CARRIL * c->dx;
            dif = meta - c->y;
        }
        else
        {
            meta = c->tx - CARRIL * c->dy;
            dif = meta - c->x;
        }

        lat = 70 * dt;
        if (fabsf(dif) < lat)
            lat = dif;
        else if (dif < 0)
            lat = -lat;

        if (c->dx != 0)
            c->y += lat;
        else
            c->x += lat;
    }
}

void ActualizarCiviles(struct Juego *j, float dt)
{
    int i;
    float d;
    float ex;
    float ey;

    for (i = 0; i < j->numCivil; i++)
    {
        ActualizarCivil(j, &j->civil[i], dt);

        d = Distancia(j->civil[i].x, j->civil[i].y, j->coche.x, j->coche.y);
        if (d < 17 && j->coche.golpe <= 0)
        {
            /* Choque con un civil: te frena y te quita bateria */
            j->coche.golpe = 0.5;
            j->coche.vel *= 0.35;
            j->bateria -= 4;
            if (j->temblor < 0.2)
                j->temblor = 0.2;
            j->civil[i].espera = 1.2;
            PlaySound(j->son.choque);
            Rafaga(j, j->coche.x, j->coche.y, ColorCivil(j->civil[i].color), 8);

            if (d > 0.1)
            {
                ex = j->coche.x + (j->coche.x - j->civil[i].x) / d * 6;
                ey = j->coche.y + (j->coche.y - j->civil[i].y) / d * 6;
                if (Choca(j, ex, ey) == 0)
                {
                    j->coche.x = ex;
                    j->coche.y = ey;
                }
            }
        }
    }
}

void DibujarCiviles(struct Juego *j)
{
    int i;
    float x;
    float y;
    float a;
    float deg;
    Vector2 p;
    Rectangle r;
    Color cabina = {30, 36, 64, 255};

    for (i = 0; i < j->numCivil; i++)
    {
        x = j->civil[i].x;
        y = j->civil[i].y;
        a = j->civil[i].ang;
        deg = a * RAD2DEG;

        r.x = x + 2;
        r.y = y + 3;
        r.width = 24;
        r.height = 13;
        DrawRectanglePro(r, (Vector2){12, 6.5}, deg, Fade(BLACK, 0.45));

        r.x = x;
        r.y = y;
        DrawRectanglePro(r, (Vector2){12, 6.5}, deg, ColorCivil(j->civil[i].color));

        p = Local(x, y, a, -2, 0);
        r.x = p.x;
        r.y = p.y;
        r.width = 11;
        r.height = 9;
        DrawRectanglePro(r, (Vector2){5.5, 4.5}, deg, cabina);

        p = Local(x, y, a, 11, -4);
        DrawCircle((int)p.x, (int)p.y, 2, (Color){255, 240, 170, 255});
        p = Local(x, y, a, 11, 4);
        DrawCircle((int)p.x, (int)p.y, 2, (Color){255, 240, 170, 255});
        p = Local(x, y, a, -11, -4);
        DrawCircle((int)p.x, (int)p.y, 2, (Color){200, 50, 60, 255});
        p = Local(x, y, a, -11, 4);
        DrawCircle((int)p.x, (int)p.y, 2, (Color){200, 50, 60, 255});
    }
}

/* -------------------------- HELICOPTERO -------------------------- */

/* Vuela libre por encima de los edificios.  Si su foco te ilumina mas de un
   segundo te marca: todas las patrullas te persiguen unos segundos.  Unas
   veces va hacia donde estaras y otras vuela sin rumbo, asi que no se puede
   predecir.  El pulso lo deja sin foco. */

void CrearHeli(struct Juego *j)
{
    int intentos = 0;
    int ok = 0;
    float x = 450;
    float y = 300;
    float px;
    float py;

    while (ok == 0 && intentos < 100)
    {
        px = GetRandomValue(30, ANCHO - 30);
        py = GetRandomValue(30, FILAS * TAM - 30);

        if (Distancia(px, py, j->coche.x, j->coche.y) > 300)
        {
            x = px;
            y = py;
            ok = 1;
        }

        intentos++;
    }

    j->heli.x = x;
    j->heli.y = y;
    j->heli.ang = 0;
    j->heli.tx = x;
    j->heli.ty = y;
    j->heli.vel = 90;
    j->heli.giro = 0;
    j->heli.foco = 0;
    j->heli.enfriamiento = 3;
    j->heli.congelado = 0;
    j->heli.activo = 1;
}

void ActualizarHeli(struct Juego *j, float dt)
{
    struct Helicoptero *h = &j->heli;
    float deseado;
    float dif;
    float giroMax;
    float d;

    if (h->activo == 0)
        return;

    if (h->enfriamiento > 0)
        h->enfriamiento -= dt;

    if (h->congelado > 0)
    {
        h->congelado -= dt;
        h->foco = 0;
        return;
    }

    /* Cada cierto tiempo cambia de objetivo: o te sigue o vuela sin rumbo */
    h->giro -= dt;
    if (h->giro <= 0)
    {
        if (GetRandomValue(0, 99) < 55)
        {
            h->tx = j->coche.x + cosf(j->coche.ang) * j->coche.vel * 0.8 + GetRandomValue(-50, 50);
            h->ty = j->coche.y + sinf(j->coche.ang) * j->coche.vel * 0.8 + GetRandomValue(-50, 50);
        }
        else
        {
            h->tx = GetRandomValue(30, ANCHO - 30);
            h->ty = GetRandomValue(30, FILAS * TAM - 30);
        }

        h->vel = GetRandomValue(70, 115);
        h->giro = GetRandomValue(10, 25) / 10.0;
    }

    /* Gira poco a poco, asi que vuela en curvas */
    deseado = atan2f(h->ty - h->y, h->tx - h->x);
    dif = deseado - h->ang;
    while (dif > PI)
        dif -= 2 * PI;
    while (dif < -PI)
        dif += 2 * PI;

    giroMax = 2.2 * dt;
    if (dif > giroMax)
        dif = giroMax;
    if (dif < -giroMax)
        dif = -giroMax;
    h->ang += dif;

    h->x += cosf(h->ang) * h->vel * dt;
    h->y += sinf(h->ang) * h->vel * dt;

    if (h->x < 20 || h->x > ANCHO - 20 || h->y < 20 || h->y > FILAS * TAM - 20)
    {
        if (h->x < 20)
            h->x = 20;
        if (h->x > ANCHO - 20)
            h->x = ANCHO - 20;
        if (h->y < 20)
            h->y = 20;
        if (h->y > FILAS * TAM - 20)
            h->y = FILAS * TAM - 20;
        h->giro = 0;
    }

    /* Foco */
    d = Distancia(h->x, h->y, j->coche.x, j->coche.y);
    if (d < HELI_RADIO && h->enfriamiento <= 0 && j->invisible <= 0)
    {
        h->foco += dt;

        if (h->foco >= 1.2)
        {
            if (j->alerta < 4)
                j->alerta = 4;
            h->foco = 0;
            h->enfriamiento = 8;
            AvisoPoder(j, "HELICOPTERO!  Te marcaron: las patrullas van por ti", (Color){255, 60, 80, 255});
        }
    }
    else if (h->foco > 0)
    {
        h->foco -= dt * 1.5;
        if (h->foco < 0)
            h->foco = 0;
    }
}

void DibujarHeli(struct Juego *j)
{
    struct Helicoptero *h = &j->heli;
    float t = (float)GetTime();
    float deg = h->ang * RAD2DEG;
    float f = h->foco / 1.2;
    float aspa = t * 25;
    int x = (int)h->x;
    int y = (int)h->y;
    Color luz;
    Color metal = {44, 48, 70, 255};
    Vector2 p;
    Vector2 q;
    Rectangle r;

    if (h->activo == 0)
        return;

    if (f > 1)
        f = 1;

    /* Foco: se pone rojo mientras te marca */
    luz = (Color){255, (unsigned char)(250 - 190 * f), (unsigned char)(220 - 160 * f), 255};

    BeginBlendMode(BLEND_ADDITIVE);
    if (h->enfriamiento > 0 || h->congelado > 0)
        DrawCircle(x, y, HELI_RADIO, Fade(luz, 0.05));
    else
    {
        DrawCircle(x, y, HELI_RADIO, Fade(luz, 0.13 + 0.12 * f));
        DrawCircle(x, y, HELI_RADIO * 0.6, Fade(luz, 0.10));
    }
    EndBlendMode();
    DrawCircleLines(x, y, HELI_RADIO, Fade(luz, 0.5));

    /* Cuerpo, cola y aspas */
    r.x = x + 4;
    r.y = y + 6;
    r.width = 20;
    r.height = 9;
    DrawRectanglePro(r, (Vector2){10, 4.5}, deg, Fade(BLACK, 0.35));

    p = Local(x, y, h->ang, -8, 0);
    q = Local(x, y, h->ang, -24, 0);
    DrawLineEx(p, q, 3, metal);
    DrawCircle((int)q.x, (int)q.y, 3, Fade(WHITE, 0.6));

    r.x = x;
    r.y = y;
    DrawRectanglePro(r, (Vector2){10, 4.5}, deg, metal);

    p = Local(x, y, h->ang, 7, 0);
    DrawCircle((int)p.x, (int)p.y, 3.5, (Color){90, 210, 255, 255});

    DrawLineEx((Vector2){x + cosf(aspa) * 24, y + sinf(aspa) * 24},
               (Vector2){x - cosf(aspa) * 24, y - sinf(aspa) * 24}, 2, Fade(WHITE, 0.7));
    DrawLineEx((Vector2){x + cosf(aspa + PI / 2) * 24, y + sinf(aspa + PI / 2) * 24},
               (Vector2){x - cosf(aspa + PI / 2) * 24, y - sinf(aspa + PI / 2) * 24}, 2, Fade(WHITE, 0.7));
    DrawCircle(x, y, 3, (Color){255, 50, 70, 255});

    if (h->congelado > 0)
        DrawCircleLines(x, y, 28, (Color){255, 90, 200, 255});

    /* Aviso sobre tu coche mientras te ilumina */
    if (f > 0)
    {
        DrawCircleLines((int)j->coche.x, (int)j->coche.y, 24, Fade(RED, 0.4 + 0.5 * f));
        DrawText("!", (int)j->coche.x - 3, (int)j->coche.y - 42, 24, RED);
    }
}

void IniciarJuego(struct Juego *j)
{
    int i;
    int filas[MAX_EST] = {0, 6, 6, 12, 12, 12};
    int cols[MAX_EST] = {14, 7, 21, 0, 14, 28};

    SilenciarFondo(&j->son);

    j->mundo = 0;
    j->msgMundo = 0;
    CrearMapa(j);

    j->puntos = 0;
    j->entregas = 0;
    j->multas = 0;
    j->combo = 0;
    j->msgMult = 1;
    j->nivel = 1;
    j->tiempo = 0;
    j->posNuevo = -1;
    j->bateria = 100;
    j->tiempoPedido = 0;
    j->tiempoBarr = 0;
    j->msgTiempo = 0;
    j->aviso = 0;
    j->multa = 0;
    j->multaMsg = 0;
    j->nitro = 0;
    j->escudo = 0;
    j->tiempoPoder = 3;
    j->invisible = 0;
    j->alerta = 0;
    j->tiempoAlerta = 25;
    j->temblor = 0;
    j->numCivil = 0;
    j->heli.activo = 0;
    j->msgPoder = 0;
    j->textoPoder = "";
    j->textoPol = "";
    j->colorPoder = WHITE;
    j->colorPol = WHITE;

    for (i = 0; i < NUM_MEJ; i++)
        j->mejora[i] = 0;

    j->entX = TAM;
    j->entY = TAM;

    j->coche.x = TAM;
    j->coche.y = TAM;
    j->coche.ang = 0;
    j->coche.vel = 0;
    j->coche.golpe = 0;

    for (i = 0; i < MAX_EST; i++)
    {
        j->est[i].x = (cols[i] + 1) * TAM;
        j->est[i].y = (filas[i] + 1) * TAM;
        j->est[i].espera = 0;
    }

    for (i = 0; i < MAX_PART; i++)
        j->part[i].activo = 0;

    for (i = 0; i < MAX_PODER; i++)
        j->poder[i].activo = 0;

    j->numPol = 1 + POL_EXTRA;
    for (i = 0; i < j->numPol; i++)
        CrearPolicia(j, i);

    IniciarClima(j);
    CrearPedido(j);
}

void RecogerPaquete(struct Juego *j)
{
    j->fase = ENTREGAR;
    j->tiempoPedido = 0;
    j->aviso = 3;

    PuntoLejano(j, 220, &j->entX, &j->entY);

    if (j->tipo == DESVIO)
    {
        PonerBarreras(j);
        j->tiempoBarr = 30;
    }

    PlaySound(j->son.recoger);
    Rafaga(j, j->recX, j->recY, ColorTipo(j->tipo), 24);
}

void Entregar(struct Juego *j)
{
    int nuevo;
    int nuevaPol = -1;
    int avisado = 0;
    int mult = Multiplicador(j);
    int propina = 100 - (int)(j->tiempoPedido * 5);

    if (propina < 0)
        propina = 0;

    j->msgPuntos = (100 + propina) * mult;
    j->msgMult = mult;
    j->msgTiempo = 2;
    j->puntos += j->msgPuntos;
    j->entregas++;
    j->combo++;

    j->nivel = j->entregas / ENTREGAS_MUNDO + 1;
    if (j->nivel > 3)
        j->nivel = 3;

    j->bateria += 12;
    if (j->bateria > 100)
        j->bateria = 100;

    if (j->tipo == DESVIO)
        QuitarBarreras(j);

    Rafaga(j, j->entX, j->entY, GOLD, 30);

    if (j->entregas >= META_ENTREGAS)
    {
        /* Termino el juego: pide el nombre para la tabla */
        if (j->puntos > j->mejor)
            j->mejor = j->puntos;

        SilenciarFondo(&j->son);
        PlaySound(j->son.victoria);
        IniciarNombre(j);
        j->estado = NOMBRE;
    }
    else
    {
        if (Multiplicador(j) > mult)
            PlaySound(j->son.combo);
        else
            PlaySound(j->son.entregar);

        /* Cada nivel es un mundo distinto */
        nuevo = j->nivel - 1;

        if (nuevo != j->mundo)
        {
            j->mundo = nuevo;
            j->msgMundo = 4;
            PlaySound(j->son.mundo);
            CrearMapa(j);
            IniciarClima(j);
        }

        /* Mas nivel, mas patrullas */
        while (j->numPol < MAX_POL && j->numPol < j->nivel + POL_EXTRA)
        {
            CrearPolicia(j, j->numPol);
            nuevaPol = j->pol[j->numPol].tipo;
            j->numPol++;
        }

        /* Nivel 2: aparecen civiles.  Nivel 3: ademas, el helicoptero. */
        if (j->nivel >= 2 && j->numCivil == 0)
        {
            AvisoPoder(j, "NIVEL 2: hay trafico en las calles, no choques!", (Color){255, 210, 60, 255});
            avisado = 1;
        }

        while (j->nivel >= 2 && j->numCivil < MAX_CIVIL && j->numCivil < 2 + 2 * j->nivel)
        {
            CrearCivil(j, j->numCivil);
            j->numCivil++;
        }

        if (j->nivel >= 3 && j->heli.activo == 0)
        {
            CrearHeli(j);
            AvisoPoder(j, "NIVEL 3: un helicoptero te busca desde el aire!", (Color){255, 60, 80, 255});
            avisado = 1;
        }

        /* Llego una policia nueva: dice de que tipo es */
        if (nuevaPol >= 0)
        {
            if (avisado == 0)
                AvisoPoder(j, "REFUERZOS!  Llega otra unidad de policia", (Color){255, 90, 110, 255});

            j->textoPol = DescPolicia(nuevaPol);
            j->colorPol = ColorPolicia(nuevaPol);
        }

        CrearPedido(j);

        /* Al cambiar de mundo eliges una mejora para el coche */
        if (j->entregas % ENTREGAS_MUNDO == 0)
        {
            SilenciarFondo(&j->son);
            j->estado = MEJORA;
        }
    }
}

void ActualizarCoche(struct Juego *j, float dt)
{
    float vmax = VEL_MAX;
    float acel = 300;
    float factor;
    float giro;
    float nx;
    float ny;
    float gasto;
    Vector2 p;
    Color estela = {255, 80, 200, 255};

    if (j->fase == ENTREGAR && j->tipo == TURBO)
    {
        vmax = 330;
        acel = 520;
        estela = (Color){40, 230, 255, 255};
    }

    if (j->nitro > 0)
    {
        vmax = 330;
        acel = 520;
        estela = (Color){255, 230, 60, 255};
    }

    vmax *= FactorMotor(j);
    acel *= FactorMotor(j);

    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))
    {
        if (j->coche.vel < vmax)
            j->coche.vel += acel * dt;
    }
    else if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))
        j->coche.vel -= acel * dt;
    else if (j->coche.vel > 0)
    {
        j->coche.vel -= 140 * dt;
        if (j->coche.vel < 0)
            j->coche.vel = 0;
    }
    else if (j->coche.vel < 0)
    {
        j->coche.vel += 140 * dt;
        if (j->coche.vel > 0)
            j->coche.vel = 0;
    }

    if (IsKeyDown(KEY_SPACE))
    {
        factor = 1 - 4 * dt;
        if (factor < 0)
            factor = 0;
        j->coche.vel *= factor;
    }

    if (j->coche.vel > vmax)
    {
        j->coche.vel -= 300 * dt;
        if (j->coche.vel < vmax)
            j->coche.vel = vmax;
    }
    if (j->coche.vel < -90)
        j->coche.vel = -90;

    factor = fabsf(j->coche.vel) / 120;
    if (factor > 1)
        factor = 1;
    giro = 3.4 * factor * FactorAgarre(j);
    if (j->coche.vel < 0)
        giro = -giro;

    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))
        j->coche.ang -= giro * dt;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D))
        j->coche.ang += giro * dt;

    nx = j->coche.x + cosf(j->coche.ang) * j->coche.vel * dt;
    ny = j->coche.y + sinf(j->coche.ang) * j->coche.vel * dt;

    if (Choca(j, nx, ny) == 0)
    {
        j->coche.x = nx;
        j->coche.y = ny;
    }
    else
    {
        if (Choca(j, nx, j->coche.y) == 0)
            j->coche.x = nx;
        else if (Choca(j, j->coche.x, ny) == 0)
            j->coche.y = ny;

        if (fabsf(j->coche.vel) > 90 && j->coche.golpe <= 0)
        {
            j->bateria -= 3 * FactorBlindaje(j);
            j->coche.golpe = 0.5;
            j->coche.vel *= 0.4;
            PlaySound(j->son.choque);
            if (j->temblor < 0.2)
                j->temblor = 0.2;
            Rafaga(j, j->coche.x, j->coche.y, (Color){255, 200, 80, 255}, 8);
        }
        else
            j->coche.vel *= 1 - 3 * dt;
    }

    gasto = (1.0 + 3.0 * fabsf(j->coche.vel) / VEL_MAX) * (1.0 + 0.1 * (j->nivel - 1)) * FactorEficiencia(j);
    j->bateria -= gasto * dt;

    if (fabsf(j->coche.vel) > 40)
    {
        p = Local(j->coche.x, j->coche.y, j->coche.ang, -12, 0);
        Emitir(j, p.x, p.y, GetRandomValue(-20, 20), GetRandomValue(-20, 20), 0.5, 4, estela);
    }

    if (j->coche.golpe > 0)
        j->coche.golpe -= dt;
}

/* ---------------------------- PODERES ---------------------------- */

/* 0 = NITRO, 1 = ESCUDO, 2 = PULSO, 3 = INVISIBLE */
Color ColorPoder(int tipo)
{
    Color c;

    if (tipo == 0)
        c = (Color){255, 230, 60, 255};
    else if (tipo == 1)
        c = (Color){80, 160, 255, 255};
    else if (tipo == 2)
        c = (Color){255, 90, 200, 255};
    else
        c = (Color){120, 255, 210, 255};

    return c;
}

const char *NombrePoder(int tipo)
{
    const char *t;

    if (tipo == 0)
        t = "NITRO";
    else if (tipo == 1)
        t = "ESCUDO";
    else if (tipo == 2)
        t = "PULSO";
    else
        t = "INVISIBLE";

    return t;
}

void CrearPoder(struct Juego *j)
{
    int i = 0;
    float x = -1;
    float y = -1;

    while (i < MAX_PODER && j->poder[i].activo == 1)
        i++;

    if (i < MAX_PODER)
    {
        PuntoLejano(j, 160, &x, &y);

        if (x >= 0)
        {
            j->poder[i].x = x;
            j->poder[i].y = y;
            j->poder[i].tipo = GetRandomValue(0, 3);
            j->poder[i].vida = 18;
            j->poder[i].activo = 1;
        }
    }
}

void TomarPoder(struct Juego *j, int tipo)
{
    int i;

    if (tipo == 0)
    {
        j->nitro = 6;
        AvisoPoder(j, "NITRO!  Mas velocidad por 6 segundos", ColorPoder(0));
    }
    else if (tipo == 1)
    {
        j->escudo = 15;
        AvisoPoder(j, "ESCUDO!  Te salva de la proxima multa", ColorPoder(1));
    }
    else if (tipo == 2)
    {
        for (i = 0; i < j->numPol; i++)
        {
            j->pol[i].congelado = 4;
            j->pol[i].persiguiendo = 0;
            Rafaga(j, j->pol[i].x, j->pol[i].y, ColorPoder(2), 14);
        }
        if (j->heli.activo == 1)
            j->heli.congelado = 4;
        AvisoPoder(j, "PULSO!  Policias congeladas 4 segundos", ColorPoder(2));
    }
    else
    {
        /* Pierden tu rastro: ninguna te ve ni te multa mientras dure */
        j->invisible = TIEMPO_INVISIBLE;
        j->alerta = 0;
        for (i = 0; i < j->numPol; i++)
            j->pol[i].persiguiendo = 0;
        AvisoPoder(j, "INVISIBLE!  La policia no te ve por 5 segundos", ColorPoder(3));
    }

    PlaySound(j->son.combo);
    Rafaga(j, j->coche.x, j->coche.y, ColorPoder(tipo), 24);
}

void ActualizarPoderes(struct Juego *j, float dt)
{
    int i;

    if (j->nitro > 0)
        j->nitro -= dt;
    if (j->escudo > 0)
        j->escudo -= dt;
    if (j->invisible > 0)
        j->invisible -= dt;

    j->tiempoPoder -= dt;
    if (j->tiempoPoder <= 0)
    {
        CrearPoder(j);
        j->tiempoPoder = GetRandomValue(60, 100) / 10.0;
    }

    for (i = 0; i < MAX_PODER; i++)
    {
        if (j->poder[i].activo == 1)
        {
            j->poder[i].vida -= dt;

            if (j->poder[i].vida <= 0)
                j->poder[i].activo = 0;
            else if (Distancia(j->poder[i].x, j->poder[i].y, j->coche.x, j->coche.y) < 22)
            {
                TomarPoder(j, j->poder[i].tipo);
                j->poder[i].activo = 0;
            }
        }
    }
}

void DibujarPoderes(struct Juego *j)
{
    int i;
    int x;
    int y;
    float t = (float)GetTime();
    Color col;

    for (i = 0; i < MAX_PODER; i++)
    {
        /* Parpadea cuando le queda poco tiempo */
        if (j->poder[i].activo == 1 && (j->poder[i].vida > 4 || ((int)(t * 8)) % 2 == 0))
        {
            x = (int)j->poder[i].x;
            y = (int)j->poder[i].y;
            col = ColorPoder(j->poder[i].tipo);

            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircle(x, y, 22 + 3 * sinf(t * 5), Fade(col, 0.15));
            DrawCircle(x, y, 13, Fade(col, 0.25));
            EndBlendMode();

            DrawCircleLines(x, y, 14, col);

            if (j->poder[i].tipo == 0)
            {
                DrawLineEx((Vector2){x - 7, y - 6}, (Vector2){x - 2, y}, 2, col);
                DrawLineEx((Vector2){x - 2, y}, (Vector2){x - 7, y + 6}, 2, col);
                DrawLineEx((Vector2){x + 1, y - 6}, (Vector2){x + 6, y}, 2, col);
                DrawLineEx((Vector2){x + 6, y}, (Vector2){x + 1, y + 6}, 2, col);
            }
            else if (j->poder[i].tipo == 1)
                DrawPolyLines((Vector2){x, y}, 6, 8, 0, col);
            else if (j->poder[i].tipo == 2)
            {
                DrawCircleLines(x, y, 3, col);
                DrawCircleLines(x, y, 7 + 2 * sinf(t * 6), col);
            }
            else
            {
                /* Fantasma */
                DrawCircleLines(x, y - 2, 5, col);
                DrawLineEx((Vector2){x - 5, y - 2}, (Vector2){x - 5, y + 6}, 2, col);
                DrawLineEx((Vector2){x + 5, y - 2}, (Vector2){x + 5, y + 6}, 2, col);
                DrawLineEx((Vector2){x - 5, y + 6}, (Vector2){x - 2, y + 3}, 2, col);
                DrawLineEx((Vector2){x - 2, y + 3}, (Vector2){x + 1, y + 6}, 2, col);
                DrawLineEx((Vector2){x + 1, y + 6}, (Vector2){x + 5, y + 3}, 2, col);
                DrawCircle(x - 2, y - 3, 1, col);
                DrawCircle(x + 2, y - 3, 1, col);
            }

            DrawText(NombrePoder(j->poder[i].tipo), x - MeasureText(NombrePoder(j->poder[i].tipo), 10) / 2, y + 19, 10, col);
        }
    }
}

void ActualizarEstaciones(struct Juego *j, float dt)
{
    int i;

    for (i = 0; i < MAX_EST; i++)
    {
        if (j->est[i].espera > 0)
            j->est[i].espera -= dt;
        else if (Distancia(j->est[i].x, j->est[i].y, j->coche.x, j->coche.y) < 30)
        {
            j->bateria += 40;
            if (j->bateria > 100)
                j->bateria = 100;
            j->est[i].espera = 20;
            PlaySound(j->son.estacion);
            Rafaga(j, j->est[i].x, j->est[i].y, (Color){60, 255, 140, 255}, 24);
        }
    }
}

void ActualizarPedido(struct Juego *j, float dt)
{
    if (j->fase == RECOGER)
    {
        if (Distancia(j->coche.x, j->coche.y, j->recX, j->recY) < 24)
            RecogerPaquete(j);
    }
    else
    {
        j->tiempoPedido += dt;

        if (j->tipo == DESVIO && j->tiempoBarr > 0)
        {
            j->tiempoBarr -= dt;
            if (j->tiempoBarr <= 0)
                QuitarBarreras(j);
        }

        if (Distancia(j->coche.x, j->coche.y, j->entX, j->entY) < 26)
            Entregar(j);
    }
}

void ActualizarParticulas(struct Juego *j, float dt)
{
    int i;

    for (i = 0; i < MAX_PART; i++)
    {
        if (j->part[i].activo == 1)
        {
            j->part[i].vida -= dt;
            j->part[i].x += j->part[i].vx * dt;
            j->part[i].y += j->part[i].vy * dt;

            if (j->part[i].vida <= 0)
                j->part[i].activo = 0;
        }
    }
}

void ComprobarFin(struct Juego *j)
{
    if (j->bateria <= 0)
    {
        j->bateria = 0;
        if (j->puntos > j->mejor)
            j->mejor = j->puntos;
        SilenciarFondo(&j->son);
        PlaySound(j->son.derrota);
        j->estado = FIN;
    }
}

void Actualizar(struct Juego *j, float dt)
{
    /* El cronometro solo corre mientras se juega */
    j->tiempo += dt;

    ActualizarCoche(j, dt);
    ActualizarEstaciones(j, dt);
    ActualizarPoderes(j, dt);
    ActualizarPedido(j, dt);
    ActualizarPolicias(j, dt);
    ActualizarCiviles(j, dt);
    ActualizarHeli(j, dt);
    ComprobarMulta(j, dt);

    if (j->estado == JUGANDO)
    {
        if (IsSoundPlaying(j->son.musica) == 0)
            PlaySound(j->son.musica);

        if (HayPersecucion(j) == 1 && IsSoundPlaying(j->son.sirena) == 0)
            PlaySound(j->son.sirena);
    }

    /* Alerta: de vez en cuando todas las patrullas te buscan unos segundos */
    if (j->alerta > 0)
        j->alerta -= dt;
    else if (j->invisible <= 0)
    {
        j->tiempoAlerta -= dt;
        if (j->tiempoAlerta <= 0)
        {
            j->alerta = 4;
            j->tiempoAlerta = GetRandomValue(35, 55);
            AvisoPoder(j, "ALERTA!  Todas las patrullas te buscan", (Color){255, 60, 80, 255});
        }
    }

    if (j->msgPoder > 0)
        j->msgPoder -= dt;
    if (j->temblor > 0)
        j->temblor -= dt;

    if (j->msgTiempo > 0)
        j->msgTiempo -= dt;
    if (j->msgMundo > 0)
        j->msgMundo -= dt;
    if (j->multaMsg > 0)
        j->multaMsg -= dt;
    if (j->aviso > 0)
        j->aviso -= dt;

    if (j->estado == JUGANDO)
        ComprobarFin(j);
}

void DibujarCiudad(struct Juego *j)
{
    int f;
    int c;
    int x;
    int y;
    int b;
    int h;
    float t = (float)GetTime();
    Color calle1;
    Color calle2;
    Color techo;
    Color raya;
    Color neon;
    int k;

    PaletaMundo(j->mundo, &calle1, &calle2, &techo, &raya);

    for (f = 0; f < FILAS; f++)
    {
        for (c = 0; c < COLS; c++)
        {
            x = c * TAM;
            y = f * TAM;

            if (j->mapa[f][c] == '#')
            {
                b = (c / 7 + f / 6) % 4;
                neon = ColorBloque(b, j->mundo);
                h = (f * 31 + c * 17) % 11;

                DrawRectangle(x, y, TAM, TAM, techo);
                DrawRectangle(x, y, TAM, TAM, Fade(neon, 0.07));
                DrawRectangle(x + 3, y + 3, TAM - 6, TAM - 6, Fade(neon, 0.05));

                if (h < 2)
                {
                    DrawRectangle(x + 6, y + 8, 12, 9, (Color){48, 50, 76, 255});
                    DrawRectangle(x + 8, y + 10, 8, 5, (Color){30, 32, 52, 255});
                }
                else if (h == 2)
                {
                    DrawCircle(x + 15, y + 15, 8, (Color){44, 46, 70, 255});
                    DrawCircleLines(x + 15, y + 15, 8, Fade(neon, 0.6));
                }
                else if (h == 3)
                {
                    if (sinf(t * 3 + f + c) > 0)
                        DrawCircle(x + 15, y + 15, 3, RED);
                }
                else if (h == 4)
                {
                    DrawRectangle(x + 5, y + 9, 20, 12, Fade(neon, 0.25));
                    DrawRectangleLines(x + 5, y + 9, 20, 12, neon);
                }
            }
            else
            {
                if ((f + c) % 2 == 0)
                    DrawRectangle(x, y, TAM, TAM, calle1);
                else
                    DrawRectangle(x, y, TAM, TAM, calle2);

                if (c % 7 == 0 && f % 6 >= 2)
                    DrawRectangle(x + TAM - 1, y + 6, 2, 18, Fade(raya, 0.35));
                if (f % 6 == 0 && c % 7 >= 2)
                    DrawRectangle(x + 6, y + TAM - 1, 18, 2, Fade(raya, 0.35));

                if ((f * 13 + c * 7) % 11 == 0)
                    DrawEllipse(x + 15, y + 15, 9, 4, (Color){70, 90, 170, 40});

                if (j->mapa[f][c] == 'X')
                {
                    for (k = 0; k < TAM; k += 10)
                    {
                        DrawRectangle(x + k, y + 5, 5, TAM - 10, ORANGE);
                        DrawRectangle(x + k + 5, y + 5, 5, TAM - 10, WHITE);
                    }
                    DrawRectangleLines(x, y + 5, TAM, TAM - 10, BLACK);
                    DrawCircle(x + 15, y + 15, 12, Fade(ORANGE, 0.15 + 0.1 * sinf(t * 8)));
                }
            }
        }
    }

    BeginBlendMode(BLEND_ADDITIVE);
    for (f = 0; f < FILAS; f++)
    {
        for (c = 0; c < COLS; c++)
        {
            if (j->mapa[f][c] == '#')
            {
                x = c * TAM;
                y = f * TAM;
                neon = ColorBloque((c / 7 + f / 6) % 4, j->mundo);

                if (EsEdificio(j, f - 1, c) == 0)
                {
                    DrawRectangle(x, y - 6, TAM, 12, Fade(neon, 0.10));
                    DrawRectangle(x, y, TAM, 2, Fade(neon, 0.9));
                }
                if (EsEdificio(j, f + 1, c) == 0)
                {
                    DrawRectangle(x, y + TAM - 6, TAM, 12, Fade(neon, 0.10));
                    DrawRectangle(x, y + TAM - 2, TAM, 2, Fade(neon, 0.9));
                }
                if (EsEdificio(j, f, c - 1) == 0)
                {
                    DrawRectangle(x - 6, y, 12, TAM, Fade(neon, 0.10));
                    DrawRectangle(x, y, 2, TAM, Fade(neon, 0.9));
                }
                if (EsEdificio(j, f, c + 1) == 0)
                {
                    DrawRectangle(x + TAM - 6, y, 12, TAM, Fade(neon, 0.10));
                    DrawRectangle(x + TAM - 2, y, 2, TAM, Fade(neon, 0.9));
                }
            }
        }
    }
    EndBlendMode();
}

void DibujarEstaciones(struct Juego *j)
{
    int i;
    int x;
    int y;
    float t = (float)GetTime();
    Color col;

    for (i = 0; i < MAX_EST; i++)
    {
        x = (int)j->est[i].x;
        y = (int)j->est[i].y;

        if (j->est[i].espera <= 0)
        {
            col = (Color){60, 255, 140, 255};

            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircle(x, y, 24 + 3 * sinf(t * 4), Fade(col, 0.15));
            DrawCircle(x, y, 15, Fade(col, 0.25));
            EndBlendMode();
        }
        else
            col = (Color){90, 95, 120, 255};

        DrawCircleLines(x, y, 14, col);
        DrawLineEx((Vector2){x + 3, y - 9}, (Vector2){x - 3, y + 1}, 3, col);
        DrawLineEx((Vector2){x - 3, y + 1}, (Vector2){x + 3, y + 1}, 3, col);
        DrawLineEx((Vector2){x + 3, y + 1}, (Vector2){x - 3, y + 10}, 3, col);

        if (j->est[i].espera > 0)
            DrawText(TextFormat("%d", (int)j->est[i].espera + 1), x - 6, y + 18, 14, col);
    }
}

void DibujarOscuridad(struct Juego *j)
{
    Vector2 c = {j->coche.x, j->coche.y};
    Color negro = {4, 4, 14, 255};

    DrawRing(c, 45, 80, 0, 360, 48, Fade(negro, 0.30));
    DrawRing(c, 80, 115, 0, 360, 48, Fade(negro, 0.65));
    DrawRing(c, 115, 150, 0, 360, 48, Fade(negro, 0.88));
    DrawRing(c, 150, 1300, 0, 360, 48, Fade(negro, 0.97));
}

void DibujarMarcador(float x, float y, Color col, const char *texto, int paquete)
{
    float t = (float)GetTime();
    float pulso = fmodf(t * 1.2, 1.0);
    int ly = (int)y - 34;

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircle((int)x, (int)y, 24, Fade(col, 0.15));
    DrawCircle((int)x, (int)y, 13, Fade(col, 0.35));
    EndBlendMode();

    DrawCircleLines((int)x, (int)y, 10 + pulso * 22, Fade(col, 1 - pulso));
    DrawCircleLines((int)x, (int)y, 12, col);

    if (paquete == 1)
    {
        DrawRectangle((int)x - 6, (int)y - 6, 12, 12, col);
        DrawRectangleLines((int)x - 6, (int)y - 6, 12, 12, BLACK);
        DrawLine((int)x - 6, (int)y, (int)x + 6, (int)y, BLACK);
    }
    else
    {
        DrawCircle((int)x, (int)y, 6, col);
        DrawCircle((int)x, (int)y, 3, WHITE);
    }

    if (y < 45)
        ly = (int)y + 24;

    DrawText(texto, (int)x - MeasureText(texto, 12) / 2, ly, 12, col);
}

void DibujarMarcadores(struct Juego *j)
{
    if (j->fase == RECOGER)
        DibujarMarcador(j->recX, j->recY, ColorTipo(j->tipo),
                        TextFormat("PAQUETE %s", NombreTipo(j->tipo)), 1);
    else
        DibujarMarcador(j->entX, j->entY, GOLD, "ENTREGA", 0);
}

void DibujarParticulas(struct Juego *j)
{
    int i;
    float a;

    BeginBlendMode(BLEND_ADDITIVE);
    for (i = 0; i < MAX_PART; i++)
    {
        if (j->part[i].activo == 1)
        {
            a = j->part[i].vida / j->part[i].total;
            DrawCircle((int)j->part[i].x, (int)j->part[i].y,
                       j->part[i].tam * a + 0.5, Fade(j->part[i].color, a));
        }
    }
    EndBlendMode();
}

void DibujarPolicia(struct Policia *p)
{
    float t = (float)GetTime();
    float ang = p->ang;
    float deg = ang * RAD2DEG;
    float velSirena = 6;
    float largo = 26;
    float ancho = 14;
    float alcance = 70;
    float brillo = 22;
    float lado;
    int fase;
    Vector2 v;
    Rectangle r;
    Color cuerpo = {235, 238, 250, 255};
    Color azulOsc = {28, 48, 130, 255};
    Color rojo = {255, 50, 70, 255};
    Color azul = {60, 120, 255, 255};
    Color luz = {255, 245, 210, 255};
    Color acento = ColorPolicia(p->tipo);
    Color izq;
    Color der;

    if (p->tipo == POL_MOTO)
    {
        largo = 18;
        ancho = 8;
        alcance = 55;
        brillo = 14;
    }
    else if (p->tipo == POL_BLOQUEO)
    {
        largo = 30;
        ancho = 16;
        azulOsc = (Color){120, 20, 30, 255};
    }
    else if (p->tipo == POL_INTERCEPTOR)
    {
        cuerpo = (Color){50, 52, 72, 255};
        azulOsc = (Color){90, 40, 140, 255};
        alcance = 100;
    }

    lado = ancho * 0.29;

    if (p->persiguiendo == 1)
        velSirena = 16;

    fase = sinf(t * velSirena) > 0;
    if (fase == 1)
    {
        izq = rojo;
        der = azul;
    }
    else
    {
        izq = azul;
        der = rojo;
    }

    BeginBlendMode(BLEND_ADDITIVE);
    if (p->tipo != POL_BLOQUEO)
        DrawCircleSector((Vector2){p->x, p->y}, alcance, deg - 14, deg + 14, 20, Fade(luz, 0.08));
    v = Local(p->x, p->y, ang, -2, -lado);
    DrawCircle((int)v.x, (int)v.y, brillo, Fade(izq, 0.14));
    v = Local(p->x, p->y, ang, -2, lado);
    DrawCircle((int)v.x, (int)v.y, brillo, Fade(der, 0.14));
    EndBlendMode();

    /* El bloqueo marca la zona en la que multa */
    if (p->tipo == POL_BLOQUEO && p->congelado <= 0)
        DrawCircleLines((int)p->x, (int)p->y, RadioMulta(POL_BLOQUEO), Fade(acento, 0.3 + 0.25 * sinf(t * 4)));

    r.x = p->x + 2;
    r.y = p->y + 3;
    r.width = largo;
    r.height = ancho;
    DrawRectanglePro(r, (Vector2){largo / 2, ancho / 2}, deg, Fade(BLACK, 0.45));

    r.x = p->x;
    r.y = p->y;
    DrawRectanglePro(r, (Vector2){largo / 2, ancho / 2}, deg, cuerpo);

    if (p->tipo != POL_PATRULLA)
    {
        r.height = 2;
        DrawRectanglePro(r, (Vector2){largo / 2, 1}, deg, acento);
    }

    v = Local(p->x, p->y, ang, -2, 0);
    r.x = v.x;
    r.y = v.y;
    r.width = largo * 0.46;
    r.height = ancho;
    DrawRectanglePro(r, (Vector2){largo * 0.23, ancho / 2}, deg, azulOsc);

    v = Local(p->x, p->y, ang, -2, -lado);
    DrawCircle((int)v.x, (int)v.y, 3, izq);
    v = Local(p->x, p->y, ang, -2, lado);
    DrawCircle((int)v.x, (int)v.y, 3, der);

    v = Local(p->x, p->y, ang, largo / 2 - 1, -lado);
    DrawCircle((int)v.x, (int)v.y, 2.5, YELLOW);
    v = Local(p->x, p->y, ang, largo / 2 - 1, lado);
    DrawCircle((int)v.x, (int)v.y, 2.5, YELLOW);

    if (p->congelado > 0)
    {
        DrawCircle((int)p->x, (int)p->y, 20, Fade((Color){255, 90, 200, 255}, 0.3));
        DrawCircleLines((int)p->x, (int)p->y, 20, (Color){255, 90, 200, 255});
    }

    if (p->persiguiendo == 1 && sinf(t * 16) > 0)
        DrawText("!", (int)p->x - 3, (int)p->y - 34, 24, RED);

    if (p->pausa > 0)
        DrawText("MULTA", (int)p->x - MeasureText("MULTA", 12) / 2, (int)p->y - 26, 12, WHITE);

    /* Etiqueta con el tipo de policia */
    if (p->tipo != POL_PATRULLA)
        DrawText(NombrePolicia(p->tipo), (int)p->x - MeasureText(NombrePolicia(p->tipo), 10) / 2, (int)p->y + 14, 10, acento);
}

void DibujarPolicias(struct Juego *j)
{
    int i;

    for (i = 0; i < j->numPol; i++)
        DibujarPolicia(&j->pol[i]);
}

/* Coche invisible: solo se ve un contorno tenue.  En el ultimo segundo y medio
   parpadea para avisar que se acaba. */
void DibujarFantasma(struct Juego *j)
{
    float t = (float)GetTime();
    float x = j->coche.x;
    float y = j->coche.y;
    float a = j->coche.ang;
    float deg = a * RAD2DEG;
    float onda = 0.5 + 0.5 * sinf(t * 9);
    Vector2 p;
    Rectangle r;
    Color fantasma = ColorPoder(3);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircle((int)x, (int)y, 22, Fade(fantasma, 0.06 + 0.06 * onda));
    EndBlendMode();

    r.x = x;
    r.y = y;
    r.width = 26;
    r.height = 14;
    DrawRectanglePro(r, (Vector2){13, 7}, deg, Fade(fantasma, 0.18 + 0.12 * onda));

    p = Local(x, y, a, -2, 0);
    r.x = p.x;
    r.y = p.y;
    r.width = 11;
    r.height = 10;
    DrawRectanglePro(r, (Vector2){5.5, 5}, deg, Fade(fantasma, 0.25));

    p = Local(x, y, a, 12, -4);
    DrawCircle((int)p.x, (int)p.y, 2, Fade(fantasma, 0.5));
    p = Local(x, y, a, 12, 4);
    DrawCircle((int)p.x, (int)p.y, 2, Fade(fantasma, 0.5));

    DrawCircleLines((int)x, (int)y, 17 + 2 * onda, Fade(fantasma, 0.45));

    if (j->escudo > 0)
    {
        DrawCircle((int)x, (int)y, 22, Fade((Color){80, 160, 255, 255}, 0.12));
        DrawCircleLines((int)x, (int)y, 22, Fade((Color){80, 160, 255, 255}, 0.6));
    }
}

void DibujarCoche(struct Juego *j)
{
    float x = j->coche.x;
    float y = j->coche.y;
    float a = j->coche.ang;
    float deg = a * RAD2DEG;
    Vector2 centro = {x, y};
    Vector2 p;
    Rectangle r;
    Color luz = {255, 245, 210, 255};
    Color acento = {40, 230, 255, 255};
    Color cuerpo = {225, 230, 250, 255};
    Color cabina = {30, 36, 64, 255};
    Color rojo = {255, 50, 70, 255};

    if (j->invisible > 0 && (j->invisible > 1.5 || ((int)(GetTime() * 10)) % 2 == 0))
    {
        DibujarFantasma(j);
        return;
    }

    if (j->fase == ENTREGAR)
        acento = ColorTipo(j->tipo);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleSector(centro, 120, deg - 20, deg + 20, 24, Fade(luz, 0.07));
    DrawCircleSector(centro, 80, deg - 15, deg + 15, 24, Fade(luz, 0.09));
    DrawCircleSector(centro, 45, deg - 11, deg + 11, 24, Fade(luz, 0.12));
    DrawCircle((int)x, (int)y, 26, Fade(acento, 0.12));
    DrawCircle((int)x, (int)y, 16, Fade(acento, 0.12));
    EndBlendMode();

    r.x = x + 2;
    r.y = y + 3;
    r.width = 26;
    r.height = 14;
    DrawRectanglePro(r, (Vector2){13, 7}, deg, Fade(BLACK, 0.45));

    r.x = x;
    r.y = y;
    DrawRectanglePro(r, (Vector2){13, 7}, deg, cuerpo);

    r.width = 26;
    r.height = 2;
    DrawRectanglePro(r, (Vector2){13, 1}, deg, acento);

    p = Local(x, y, a, -2, 0);
    r.x = p.x;
    r.y = p.y;
    r.width = 11;
    r.height = 10;
    DrawRectanglePro(r, (Vector2){5.5, 5}, deg, cabina);

    if (j->fase == ENTREGAR)
    {
        p = Local(x, y, a, -3, 0);
        r.x = p.x;
        r.y = p.y;
        r.width = 7;
        r.height = 7;
        DrawRectanglePro(r, (Vector2){3.5, 3.5}, deg, acento);
    }

    p = Local(x, y, a, 12, -4);
    DrawCircle((int)p.x, (int)p.y, 2.5, YELLOW);
    p = Local(x, y, a, 12, 4);
    DrawCircle((int)p.x, (int)p.y, 2.5, YELLOW);

    BeginBlendMode(BLEND_ADDITIVE);
    p = Local(x, y, a, -12, -4);
    DrawCircle((int)p.x, (int)p.y, 5, Fade(rojo, 0.5));
    DrawCircle((int)p.x, (int)p.y, 2, rojo);
    p = Local(x, y, a, -12, 4);
    DrawCircle((int)p.x, (int)p.y, 5, Fade(rojo, 0.5));
    DrawCircle((int)p.x, (int)p.y, 2, rojo);
    EndBlendMode();

    if (j->escudo > 0 && (j->escudo > 3 || ((int)(GetTime() * 8)) % 2 == 0))
    {
        DrawCircle((int)x, (int)y, 22, Fade((Color){80, 160, 255, 255}, 0.18));
        DrawCircleLines((int)x, (int)y, 22, (Color){80, 160, 255, 255});
    }
}

void DibujarFlecha(struct Juego *j)
{
    float tx;
    float ty;
    float ang;
    float d;
    Vector2 p;
    Color col;

    if (j->fase == RECOGER)
    {
        tx = j->recX;
        ty = j->recY;
        col = ColorTipo(j->tipo);
    }
    else
    {
        tx = j->entX;
        ty = j->entY;
        col = GOLD;
    }

    d = Distancia(j->coche.x, j->coche.y, tx, ty);

    if (d > 60)
    {
        ang = atan2f(ty - j->coche.y, tx - j->coche.x);
        p.x = j->coche.x + cosf(ang) * 40;
        p.y = j->coche.y + sinf(ang) * 40;
        DrawPoly(p, 3, 7, ang * RAD2DEG, Fade(col, 0.9));
    }
}

void DibujarMundo(struct Juego *j)
{
    DibujarCiudad(j);
    DibujarEstaciones(j);
    DibujarPoderes(j);
    DibujarClima(j);

    /* La policia se dibuja antes de la oscuridad: con el paquete OSCURO
       tampoco la ves hasta que esta cerca. */
    DibujarCiviles(j);
    DibujarPolicias(j);

    if (j->fase == ENTREGAR && j->tipo == OSCURO)
        DibujarOscuridad(j);

    DibujarMarcadores(j);
    DibujarParticulas(j);
    DibujarCoche(j);
    DibujarHeli(j);

    if (j->estado == JUGANDO)
        DibujarFlecha(j);
}

void TextoCentrado(const char *texto, int y, int tam, Color color)
{
    DrawText(texto, (ANCHO - MeasureText(texto, tam)) / 2, y, tam, color);
}

void TituloNeon(const char *texto, int y, int tam)
{
    int x = (ANCHO - MeasureText(texto, tam)) / 2;
    Color cian = {40, 230, 255, 255};
    Color rosa = {255, 60, 200, 255};

    DrawText(texto, x - 3, y, tam, rosa);
    DrawText(texto, x + 3, y, tam, cian);
    DrawText(texto, x, y, tam, WHITE);
}

void DibujarBateria(struct Juego *j, int x, int y, int w)
{
    Color col;
    int ancho = (int)(w * j->bateria / 100);

    if (j->bateria > 50)
        col = (Color){60, 255, 140, 255};
    else if (j->bateria > 25)
        col = (Color){255, 210, 60, 255};
    else
        col = (Color){255, 60, 80, 255};

    DrawRectangle(x, y, w, 18, (Color){40, 44, 60, 255});
    DrawRectangle(x, y, ancho, 18, col);
    DrawRectangleLines(x, y, w, 18, GRAY);
    DrawRectangle(x + w, y + 5, 4, 8, GRAY);
    DrawText(TextFormat("%d%%", (int)j->bateria), x + w / 2 - 14, y + 2, 14, WHITE);

    if (j->bateria < 25 && ((int)(GetTime() * 4)) % 2 == 0)
        DrawRectangleLines(x - 2, y - 2, w + 4, 22, RED);
}

void DibujarHud(struct Juego *j)
{
    Color fondoHud = {18, 20, 32, 255};
    Color cian = {40, 230, 255, 255};
    Color gris = {130, 135, 160, 255};
    float alfa;

    DrawRectangle(0, 0, ANCHO, HUD, fondoHud);
    DrawRectangle(0, HUD - 2, ANCHO, 2, cian);

    DrawText("PUNTOS", 15, 8, 12, gris);
    DrawText(TextFormat("%d", j->puntos), 15, 24, 26, GOLD);

    DrawText("ENTREGAS", 125, 8, 12, gris);
    DrawText(TextFormat("%d/%d", j->entregas, META_ENTREGAS), 125, 24, 26, WHITE);

    DrawText("NIVEL", 235, 8, 12, gris);
    DrawText(TextFormat("%d", j->nivel), 235, 24, 26, WHITE);

    DrawText("TIEMPO", 310, 8, 12, gris);
    DrawText(TextoTiempo(j->tiempo), 310, 24, 26, cian);

    DrawText("BATERIA", 450, 8, 12, gris);
    DibujarBateria(j, 450, 28, 200);

    DrawText("OBJETIVO", 700, 8, 12, gris);
    if (j->fase == RECOGER)
        DrawText(TextFormat("Recoger: %s", NombreTipo(j->tipo)), 700, 26, 20, ColorTipo(j->tipo));
    else
        DrawText("Entregar!", 700, 26, 20, GOLD);

    if (j->estado == JUGANDO)
    {
        /* Borde rojo parpadeante mientras te persigue la policia */
        if (HayPersecucion(j) == 1 && ((int)(GetTime() * 6)) % 2 == 0)
            DrawRectangleLinesEx((Rectangle){0, HUD, ANCHO, ALTO - HUD}, 4, Fade(RED, 0.7));

        if (Multiplicador(j) > 1)
            DrawText(TextFormat("COMBO x%d", Multiplicador(j)), 12, HUD + 8, 22, ORANGE);

        if (j->aviso > 0)
        {
            DrawRectangle(0, ALTO - 50, ANCHO, 36, Fade(BLACK, 0.65));
            TextoCentrado(DescTipo(j->tipo), ALTO - 43, 22, ColorTipo(j->tipo));
        }

        if (j->msgTiempo > 0)
        {
            alfa = j->msgTiempo;
            if (alfa > 1)
                alfa = 1;
            if (j->msgMult > 1)
                TextoCentrado(TextFormat("+%d  (x%d)", j->msgPuntos, j->msgMult), HUD + 14, 34, Fade(GOLD, alfa));
            else
                TextoCentrado(TextFormat("+%d", j->msgPuntos), HUD + 14, 34, Fade(GOLD, alfa));
        }

        if (j->multaMsg > 0)
        {
            alfa = j->multaMsg;
            if (alfa > 1)
                alfa = 1;
            TextoCentrado(TextFormat("MULTA!  -%d puntos   -%d bateria", MULTA_PUNTOS, (int)(MULTA_BATERIA * FactorBlindaje(j) + 0.5)), HUD + 56, 26, Fade(RED, alfa));
        }

        if (j->msgPoder > 0)
        {
            alfa = j->msgPoder;
            if (alfa > 1)
                alfa = 1;
            TextoCentrado(j->textoPoder, HUD + 150, 24, Fade(j->colorPoder, alfa));
            if (j->textoPol[0] != 0)
                TextoCentrado(j->textoPol, HUD + 182, 20, Fade(j->colorPol, alfa));
        }

        /* Poderes activos */
        if (j->nitro > 0)
            DrawText(TextFormat("NITRO %.1f", j->nitro), ANCHO - 150, HUD + 8, 20, ColorPoder(0));
        if (j->escudo > 0)
            DrawText(TextFormat("ESCUDO %d", (int)j->escudo + 1), ANCHO - 150, HUD + 32, 20, ColorPoder(1));
        if (j->invisible > 0)
            DrawText(TextFormat("INVISIBLE %.1f", j->invisible), ANCHO - 170, HUD + 56, 20, ColorPoder(3));

        /* Mejoras del coche */
        if (j->mejora[MEJ_MOTOR] + j->mejora[MEJ_EFICIENCIA] + j->mejora[MEJ_AGARRE] + j->mejora[MEJ_BLINDAJE] > 0)
            DrawText(TextFormat("MEJORAS  MOT %d  EFI %d  AGA %d  BLI %d", j->mejora[MEJ_MOTOR], j->mejora[MEJ_EFICIENCIA],
                                j->mejora[MEJ_AGARRE], j->mejora[MEJ_BLINDAJE]),
                     12, ALTO - 24, 12, Fade(WHITE, 0.6));

        if (j->msgMundo > 0)
        {
            alfa = j->msgMundo;
            if (alfa > 1)
                alfa = 1;
            TextoCentrado(TextFormat("MUNDO %d: %s", j->mundo + 1, NombreMundo(j->mundo)),
                          HUD + 100, 30, Fade(WHITE, alfa));
        }
    }
}

void DibujarMenu(struct Juego *j)
{
    Color cian = {40, 230, 255, 255};
    int i;
    int y;

    DrawRectangle(0, 0, ANCHO, ALTO, Fade(BLACK, 0.72));

    TituloNeon("EL ULTIMO REPARTIDOR", 60, 50);
    TextoCentrado("La ciudad se queda sin energia. Entrega todo antes de que se acabe tu bateria.", 130, 18, LIGHTGRAY);
    TextoCentrado(TextFormat("Meta: entrega %d pedidos con el mayor puntaje posible", META_ENTREGAS), 156, 18, GOLD);

    TextoCentrado("TIPOS DE PAQUETE", 190, 20, cian);

    for (i = 0; i < 4; i++)
    {
        y = 228 + i * 36;
        DrawRectangle(230, y, 18, 18, ColorTipo(i));
        DrawText(DescTipo(i), 262, y, 20, WHITE);
    }

    TextoCentrado("Flechas o WASD: conducir    ESPACIO: freno    P: pausa    M: silenciar", 375, 20, WHITE);
    TextoCentrado("Pasa por las estaciones verdes para recargar bateria", 402, 18, (Color){60, 255, 140, 255});
    TextoCentrado("Evita a la policia: si te alcanza te multa (puntos y bateria)", 425, 18, (Color){255, 90, 110, 255});
    TextoCentrado("Entregas seguidas sin multa suben tu combo (mas puntos)", 448, 18, ORANGE);
    TextoCentrado("Poderes: NITRO (amarillo)  ESCUDO (azul)  PULSO (rosa)  INVISIBLE (verde)", 471, 18, ColorPoder(0));
    TextoCentrado("Policias: PATRULLA, MOTO (rapida), BLOQUEO (fija), INTERCEPTOR (te corta el paso)", 494, 18, ColorPolicia(POL_MOTO));
    TextoCentrado("Cada vez que cambias de mundo eliges una mejora para tu coche", 517, 18, ColorMejora(MEJ_BLINDAJE));

    if (((int)(GetTime() * 2)) % 2 == 0)
        TextoCentrado("Presiona ENTER para empezar", 548, 28, YELLOW);

    TextoCentrado("T: ver tabla de puntajes", 586, 18, LIGHTGRAY);
    TextoCentrado(TextFormat("Mejor puntuacion: %d", j->mejor), 612, 20, GRAY);
}

void ActualizarMejora(struct Juego *j)
{
    int i;
    int elegida = -1;
    int teclas[NUM_MEJ] = {KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR};

    for (i = 0; i < NUM_MEJ; i++)
    {
        if (IsKeyPressed(teclas[i]) && j->mejora[i] < MAX_MEJORA)
            elegida = i;
    }

    if (elegida >= 0)
    {
        j->mejora[elegida]++;
        PlaySound(j->son.combo);
        Rafaga(j, j->coche.x, j->coche.y, ColorMejora(elegida), 30);
        AvisoPoder(j, AvisoMejora(elegida), ColorMejora(elegida));
        j->estado = JUGANDO;
    }
}

void DibujarMejora(struct Juego *j)
{
    int i;
    int k;
    int y;
    Color col;
    Color cian = {40, 230, 255, 255};

    DrawRectangle(0, 0, ANCHO, ALTO, Fade(BLACK, 0.8));

    TituloNeon("MEJORA TU COCHE", 50, 46);
    TextoCentrado(TextFormat("Mundo %d: %s", j->mundo + 1, NombreMundo(j->mundo)), 118, 22, cian);
    TextoCentrado("Elige una mejora con las teclas 1 a 4", 150, 20, LIGHTGRAY);

    for (i = 0; i < NUM_MEJ; i++)
    {
        y = 200 + i * 90;
        col = ColorMejora(i);

        DrawRectangle(120, y, 660, 74, Fade(col, 0.12));
        DrawRectangleLines(120, y, 660, 74, Fade(col, 0.8));
        DrawRectangle(120, y, 66, 74, Fade(col, 0.35));
        DrawText(TextFormat("%d", i + 1), 146, y + 18, 40, WHITE);

        DrawText(NombreMejora(i), 205, y + 10, 26, col);
        DrawText(DescMejora(i), 205, y + 44, 18, LIGHTGRAY);

        for (k = 0; k < MAX_MEJORA; k++)
        {
            if (k < j->mejora[i])
                DrawCircle(700 + k * 24, y + 37, 8, col);
            else
                DrawCircleLines(700 + k * 24, y + 37, 8, Fade(col, 0.7));
        }

        if (j->mejora[i] >= MAX_MEJORA)
            DrawText("MAX", 705, y + 54, 14, col);
    }
}

void DibujarPausa(struct Juego *j)
{
    DrawRectangle(0, 0, ANCHO, ALTO, Fade(BLACK, 0.7));

    TextoCentrado("PAUSA", 200, 60, WHITE);
    TextoCentrado("P o ESC: continuar", 290, 24, YELLOW);
    TextoCentrado("ENTER: reiniciar partida", 330, 24, LIGHTGRAY);

    if (j->mudo == 1)
        TextoCentrado("M: activar sonido", 370, 24, LIGHTGRAY);
    else
        TextoCentrado("M: silenciar", 370, 24, LIGHTGRAY);
}

void DibujarFin(struct Juego *j)
{
    DrawRectangle(0, 0, ANCHO, ALTO, Fade(BLACK, 0.75));

    TextoCentrado("SIN BATERIA", 90, 60, RED);
    TextoCentrado("La ciudad se quedo a oscuras", 160, 22, LIGHTGRAY);

    TextoCentrado(TextFormat("Mundo alcanzado: %d - %s", j->mundo + 1, NombreMundo(j->mundo)), 220, 24, WHITE);
    TextoCentrado(TextFormat("Entregas: %d de %d", j->entregas, META_ENTREGAS), 260, 24, WHITE);
    TextoCentrado(TextFormat("Tiempo: %s", TextoTiempo(j->tiempo)), 300, 24, WHITE);
    TextoCentrado(TextFormat("Multas: %d", j->multas), 340, 24, WHITE);
    TextoCentrado(TextFormat("Puntos: %d", j->puntos), 380, 24, GOLD);
    TextoCentrado(TextFormat("Mejor puntuacion: %d", j->mejor), 420, 24, WHITE);

    TextoCentrado("ENTER para jugar de nuevo", 490, 24, LIGHTGRAY);
    TextoCentrado("T: ver tabla de puntajes", 530, 18, GRAY);
}

void DibujarVictoria(struct Juego *j)
{
    Color cian = {40, 230, 255, 255};
    int cursor = ((int)(GetTime() * 2)) % 2;

    DrawRectangle(0, 0, ANCHO, ALTO, Fade(BLACK, 0.8));

    TextoCentrado("ENTREGASTE TODO!", 60, 50, GOLD);
    TextoCentrado(TextFormat("Completaste las %d entregas", META_ENTREGAS), 125, 22, LIGHTGRAY);

    TextoCentrado(TextFormat("Tiempo: %s", TextoTiempo(j->tiempo)), 185, 36, cian);
    TextoCentrado(TextFormat("Puntos: %d", j->puntos), 240, 26, GOLD);
    TextoCentrado(TextFormat("Multas: %d", j->multas), 280, 26, WHITE);

    if (RompeRecord(j) == 1 && ((int)(GetTime() * 3)) % 2 == 0)
        TextoCentrado("NUEVO RECORD!", 315, 34, GOLD);

    TextoCentrado("ESCRIBE TU NOMBRE", 365, 22, LIGHTGRAY);
    DrawRectangleLines(ANCHO / 2 - 150, 395, 300, 50, cian);

    if (cursor == 1)
        TextoCentrado(TextFormat("%s_", j->nombre), 403, 34, WHITE);
    else
        TextoCentrado(TextFormat("%s", j->nombre), 403, 34, WHITE);

    if (j->letras > 0)
        TextoCentrado("ENTER para registrar", 480, 22, YELLOW);
    else
        TextoCentrado("Escribe al menos una letra", 480, 22, GRAY);
}

void DibujarTabla(struct Juego *j)
{
    Color gris = {130, 135, 160, 255};
    Color col;
    int i;
    int y;

    DrawRectangle(0, 0, ANCHO, ALTO, Fade(BLACK, 0.85));

    TituloNeon("MEJORES PUNTAJES", 50, 44);

    DrawText("#", 230, 130, 18, gris);
    DrawText("NOMBRE", 290, 130, 18, gris);
    DrawText("PUNTOS", 500, 130, 18, gris);
    DrawText("TIEMPO", 680, 130, 18, gris);

    if (j->numRec == 0)
        TextoCentrado("Todavia no hay registros", 250, 24, GRAY);

    for (i = 0; i < j->numRec; i++)
    {
        y = 165 + i * 42;

        if (i == j->posNuevo)
            col = GOLD;
        else
            col = WHITE;

        DrawText(TextFormat("%d", i + 1), 230, y, 26, col);
        DrawText(j->rec[i].nombre, 290, y, 26, col);
        DrawText(TextFormat("%d", j->rec[i].puntos), 500, y, 26, col);
        DrawText(TextoTiempo(j->rec[i].tiempo), 680, y, 26, col);
    }

    if (j->posNuevo == 0)
    {
        if (((int)(GetTime() * 3)) % 2 == 0)
            TextoCentrado("NUEVO RECORD!", 515, 34, GOLD);
    }
    else if (j->posNuevo > 0)
        TextoCentrado("Nuevo registro!", 520, 22, GOLD);
    else if (j->posNuevo == -2)
        TextoCentrado("No entraste a la tabla, intenta conseguir mas puntos", 520, 22, LIGHTGRAY);

    TextoCentrado("ENTER para jugar de nuevo", 570, 24, YELLOW);
}

int main(void)
{
    struct Juego juego;
    Camera2D cam = {0};
    float dt;
    Color fondo = {8, 8, 18, 255};

    InitWindow(ANCHO, ALTO, "El Ultimo Repartidor");
    InitAudioDevice();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    cam.offset.y = HUD;
    cam.zoom = 1;

    juego.mejor = 0;
    juego.mudo = 0;
    CargarSonidos(&juego.son);
    CargarRecords(&juego);
    IniciarJuego(&juego);
    juego.estado = MENU;

    while (!WindowShouldClose())
    {
        dt = GetFrameTime();
        if (dt > 0.05)
            dt = 0.05;

        if (IsKeyPressed(KEY_M) && juego.estado != NOMBRE)
        {
            juego.mudo = 1 - juego.mudo;
            SetMasterVolume(1 - juego.mudo);
        }

        if (juego.estado != PAUSA)
        {
            ActualizarClima(&juego, dt);
            ActualizarParticulas(&juego, dt);
        }

        if (juego.estado == JUGANDO)
        {
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE))
            {
                SilenciarFondo(&juego.son);
                PlaySound(juego.son.pausa);
                juego.estado = PAUSA;
            }
            else
                Actualizar(&juego, dt);
        }
        else if (juego.estado == PAUSA)
        {
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE))
            {
                PlaySound(juego.son.pausa);
                juego.estado = JUGANDO;
            }
            else if (IsKeyPressed(KEY_ENTER))
            {
                IniciarJuego(&juego);
                juego.estado = JUGANDO;
            }
        }
        else if (juego.estado == MEJORA)
            ActualizarMejora(&juego);
        else if (juego.estado == NOMBRE)
            ActualizarNombre(&juego);
        else if (IsKeyPressed(KEY_ENTER))
        {
            IniciarJuego(&juego);
            juego.estado = JUGANDO;
        }
        else if (IsKeyPressed(KEY_T) && (juego.estado == MENU || juego.estado == FIN))
            juego.estado = TABLA;

        BeginDrawing();
        ClearBackground(fondo);

        cam.offset.x = 0;
        cam.offset.y = HUD;
        if (juego.estado == JUGANDO && juego.temblor > 0)
        {
            cam.offset.x = GetRandomValue(-100, 100) / 100.0 * juego.temblor * 12;
            cam.offset.y = HUD + GetRandomValue(-100, 100) / 100.0 * juego.temblor * 12;
        }

        BeginMode2D(cam);
        DibujarMundo(&juego);
        EndMode2D();

        DibujarHud(&juego);

        if (juego.estado == MENU)
            DibujarMenu(&juego);
        else if (juego.estado == PAUSA)
            DibujarPausa(&juego);
        else if (juego.estado == MEJORA)
            DibujarMejora(&juego);
        else if (juego.estado == FIN)
            DibujarFin(&juego);
        else if (juego.estado == NOMBRE)
            DibujarVictoria(&juego);
        else if (juego.estado == TABLA)
            DibujarTabla(&juego);

        EndDrawing();
    }

    DescargarSonidos(&juego.son);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}