#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Numero maximo de intervalos
#define MAX_N 960


//==================================================
// FUNCION 1: CALCULAR LA DIFUSION DE LA SENAL
//==================================================

void avanzar(double u[], double nuevo_u[], int N,
             double lambda, int aislado) {

    // Calculamos los nuevos valores interiores
    for (int i = 1; i < N; i++) {

        nuevo_u[i] = u[i] + lambda *
        (u[i+1] - 2*u[i] + u[i-1]);
    }

    // Calculamos los extremos del canal
    if (aislado) {

        // Extremo izquierdo
        nuevo_u[0] = u[0] + 2*lambda*(u[1] - u[0]);

        // Extremo derecho
        nuevo_u[N] = u[N] + 2*lambda*(u[N-1] - u[N]);

    } else {

        // Extremos absorbentes
        nuevo_u[0] = 0;
        nuevo_u[N] = 0;
    }

    // Copiamos todos los nuevos valores
    // al vector original
    for (int i = 0; i <= N; i++) {

        u[i] = nuevo_u[i];
    }
}


//==================================================
// FUNCION 2: CALCULAR LA MASA
//==================================================

double masa(double u[], int N, double dx) {

    // Los extremos tienen la mitad de peso
    double suma = (u[0] + u[N]) / 2;

    // Sumamos los puntos interiores
    for (int i = 1; i < N; i++) {

        suma = suma + u[i];
    }

    // Aplicamos la regla del trapecio
    return dx * suma;
}


//==================================================
// FUNCION 3: REALIZAR LA SIMULACION
//==================================================

void simular(const char *nombre, double L,
             double alfa, double dx,
             double lambda, int aislado,
             double final) {

    // Calculamos el numero de intervalos
    int N = (int)round(L / dx);

    // Comprobamos que el numero sea valido
    if (N < 2 || N > MAX_N) {

        exit(EXIT_FAILURE);
    }

    // Calculamos el paso temporal
    double dt = lambda * dx * dx / alfa;

    // Calculamos el numero de pasos temporales
    int pasos = (int)round(final / dt);

    // Creamos los dos vectores
    double u[MAX_N + 1];
    double nuevo_u[MAX_N + 1];


    //==============================================
    // CONDICION INICIAL
    //==============================================

    for (int i = 0; i <= N; i++) {

        // Calculamos la posicion de cada nodo
        double x = i * dx;

        // Colocamos la senal en el centro
        if (fabs(x - L/2) <= 1) {

            u[i] = 100;

        } else {

            u[i] = 0;
        }
    }


    //==============================================
    // CREACION DE ARCHIVOS CSV
    //==============================================

    char ruta[80];

    // Archivo para la evolucion temporal
    snprintf(ruta, sizeof ruta,
             "%s_tiempo.csv", nombre);

    FILE *datos = fopen(ruta, "w");

    // Archivo para los perfiles espaciales
    snprintf(ruta, sizeof ruta,
             "%s_perfiles.csv", nombre);

    FILE *perfiles = fopen(ruta, "w");

    // Comprobamos que los archivos se han creado
    if (!datos || !perfiles) {

        perror("Error al crear los CSV");
        exit(EXIT_FAILURE);
    }

    // Escribimos los nombres de las columnas
    fprintf(datos,
            "t,masa,centro,tercio,extremo,max_abs,error_relativo\n");

    fprintf(perfiles, "t,i,x,u\n");


    //==============================================
    // CALCULOS INICIALES
    //==============================================

    // Calculamos la masa inicial
    double inicial = masa(u, N, dx);

    // Calculamos el valor medio
    double media = inicial / L;

    // Todavia no hemos alcanzado el equilibrio
    double tiempo = -1;

    // Variacion maxima de la masa
    double cambio = 0;

    // Mostramos los datos iniciales
    printf("%s: N=%d dt=%g M0=%g\n",
           nombre, N, dt, inicial);


    //==============================================
    // BUCLE PRINCIPAL DE LA SIMULACION
    //==============================================

    for (int k = 0; k <= pasos; k++) {

        // Calculamos el tiempo actual
        double t = k * dt;

        // Inicializamos los valores maximos
        double maximo = 0;
        double error = 0;

        // Recorremos todos los nodos
        for (int i = 0; i <= N; i++) {

            // Comprobamos si la simulacion
            // se vuelve inestable
            if (!isfinite(u[i]) || fabs(u[i]) > 1e6) {

                printf("Parada en t=%g, nodo %d, valor=%g\n",
                       t, i, u[i]);

                fclose(datos);
                fclose(perfiles);

                return;
            }

            // Buscamos la amplitud maxima absoluta
            if (fabs(u[i]) > maximo) {

                maximo = fabs(u[i]);
            }

            // Calculamos la diferencia relativa
            // respecto al valor medio
            double diferencia = fabs(u[i] - media) / media;

            // Guardamos la diferencia mas grande
            if (diferencia > error) {

                error = diferencia;
            }
        }


        //==========================================
        // TIEMPO DE HOMOGENEIZACION
        //==========================================

        if (aislado && tiempo < 0 && error <= 0.05) {

            tiempo = t;
        }


        //==========================================
        // CONSERVACION DE LA MASA
        //==========================================

        // Calculamos la masa actual
        double M = masa(u, N, dx);

        // Buscamos la mayor variacion de la masa
        if (fabs(M - inicial) > cambio) {

            cambio = fabs(M - inicial);
        }


        //==========================================
        // GUARDAMOS LA EVOLUCION TEMPORAL
        //==========================================

        fprintf(datos,
                "%.9g,%.17g,%.12g,%.12g,%.12g,%.12g,%.12g\n",
                t, M, u[N/2], u[N/3], u[0],
                maximo, error);


        //==========================================
        // GUARDAMOS LOS PERFILES ESPACIALES
        //==========================================

        if (k == 0 ||
            k == 1 ||
            k == pasos ||
            k == round(1/dt) ||
            k == round(10/dt) ||
            k == round(100/dt) ||
            k == round(500/dt) ||
            k == round(1400/dt) ||
            k == round(2000/dt)) {

            for (int i = 0; i <= N; i++) {

                fprintf(perfiles,
                        "%.9g,%d,%g,%.15g\n",
                        t, i, i*dx, u[i]);
            }
        }


        //==========================================
        // COMPROBACION DE LOS CALCULOS DEL CUADERNO
        //==========================================

        if (N == 240 && k == 1 &&
            lambda == 0.4 && alfa == 1 && aislado) {

            for (int i = 116; i <= 124; i++) {

                printf("u[%d] = %g\n", i, u[i]);
            }
        }


        //==========================================
        // AVANZAMOS AL SIGUIENTE INSTANTE
        //==========================================

        if (k < pasos) {

            avanzar(u, nuevo_u, N, lambda, aislado);
        }
    }


    //==============================================
    // RESULTADOS FINALES
    //==============================================

    printf("M final=%.10g, cambio maximo=%.5g\n",
           masa(u, N, dx), cambio);

    if (tiempo >= 0) {

        printf("Tiempo al 5 por ciento = %g\n", tiempo);
    }

    // Cerramos los archivos
    fclose(datos);
    fclose(perfiles);
}


//==================================================
// FUNCION PRINCIPAL
//==================================================

int main(void) {

    // Orden de los parametros:
    // nombre, L, alfa, dx, lambda, aislado, tiempo final

    // Experimento de referencia
    simular("base", 120, 1, 0.5, 0.4, 1, 10000);

    // Experimento de inestabilidad
    simular("inestable", 120, 1, 0.5, 0.6, 1, 9.9);

    // Experimentos de convergencia
    simular("media", 120, 1, 0.25, 0.4, 1, 100);

    simular("fina", 120, 1, 0.125, 0.4, 1, 100);

    // Experimento con extremos absorbentes
    simular("absorbente", 120, 1, 0.5, 0.4, 0, 10000);

    // Experimento duplicando alfa
    simular("doble_alfa", 120, 2, 0.5, 0.4, 1, 800);

    // Experimento duplicando la longitud
    simular("doble_L", 240, 1, 0.5, 0.4, 1, 5500);

    return 0;
}