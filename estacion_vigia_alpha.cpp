
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* estructura para eventos de alerta */
typedef struct nodo_evento {
    int id;
    char tipo_sensor[20];
    float valor;
    struct nodo_evento *sig;
} nodo_evento;

/* estructura para comandos de cola y pila */
typedef struct nodo_cmd {
    int id;
    char descripcion[30];
    struct nodo_cmd *sig;
} nodo_cmd;

/*estructura para calibracion */
typedef struct {
    int codigo;
    float factor;
} calibracion;

/* variables globales */
float *buf_lecturas = NULL;
int cant_lecturas = 0;
int cap_lecturas = 5;

nodo_evento *cabeza_eventos = NULL;
nodo_cmd *frente_cola = NULL;
nodo_cmd *final_cola = NULL;
nodo_cmd *tope_pila = NULL;

/* prototipos */
int leer_entero(void);
float leer_valor_positivo(void);
void limpiar_buffer(void);

void capturar_lectura(void);
void mostrar_lecturas_y_estadisticas(void);
void agregar_evento(char *sensor, float valor);
void mostrar_eventos(void);
void buscar_evento_por_sensor(void);
void eliminar_evento(void);
void encolar_comando(void);
void ejecutar_comando(void);
void deshacer_comando(void);
int contar_eventos_recursivo(nodo_evento *actual);
void ordenar_lecturas_burbuja(void);
void busqueda_binaria_calibracion(void);
void generar_reporte_final(void);
void liberar_memoria_total(void);

int main(void) {
    int opcion = -1;
    int op_ev, op_cmd, op_ord;

    /* reservar memoria inicial */
    buf_lecturas = (float *)malloc(cap_lecturas * sizeof(float));

    if (buf_lecturas == NULL) {
        printf("Error al reservar memoria.\n");
        return 1;
    }

    printf("Estacion Vigia iniciada.\n");

    while (opcion != 0) {
        printf("\n=== Estacion Vigia Alpha ===\n");
        printf("1. Capturar lectura\n");
        printf("2. Lecturas y estadisticas\n");
        printf("3. Eventos de alerta\n");
        printf("4. Comandos de actuador\n");
        printf("5. Deshacer ultimo comando\n");
        printf("6. Ordenamiento y busqueda\n");
        printf("7. Reporte final\n");
        printf("0. Salir\n");
        printf("Opcion: ");

        opcion = leer_entero();

        switch (opcion) {
            case 1:
                capturar_lectura();
                break;

            case 2:
                mostrar_lecturas_y_estadisticas();
                break;

            case 3:
                printf("\n1. Mostrar 2. Buscar 3. Eliminar\n");
                printf("Opcion: ");
                op_ev = leer_entero();

                if (op_ev == 1)
                    mostrar_eventos();
                else if (op_ev == 2)
                    buscar_evento_por_sensor();
                else if (op_ev == 3)
                    eliminar_evento();
                else
                    printf("Opcion no valida.\n");
                break;

            case 4:
                printf("\n1. Encolar 2. Ejecutar\n");
                printf("Opcion: ");
                op_cmd = leer_entero();

                if (op_cmd == 1)
                    encolar_comando();
                else if (op_cmd == 2)
                    ejecutar_comando();
                else
                    printf("Opcion no valida.\n");
                break;

            case 5:
                deshacer_comando();
                break;

            case 6:
                printf("\n1. Ordenar lecturas 2. Buscar calibracion\n");
                printf("Opcion: ");
                op_ord = leer_entero();

                if (op_ord == 1)
                    ordenar_lecturas_burbuja();
                else if (op_ord == 2)
                    busqueda_binaria_calibracion();
                else
                    printf("Opcion no valida.\n");
                break;

            case 7:
                generar_reporte_final();
                break;

            case 0:
                liberar_memoria_total();
                printf("Sistema finalizado.\n");
                break;

            default:
                printf("Opcion no valida.\n");
        }
    }

    return 0;
}

/* limpiar datos sobrantes del teclado */
void limpiar_buffer(void) {
    int c;

    while ((c = getchar()) != '\n' && c != EOF);
}

/* leer numeros enteros */
int leer_entero(void) {
    int val;
    int resultado;

    while (1) {
        resultado = scanf("%d", &val);

        if (resultado == 1) {
            limpiar_buffer();
            return val;
        }

        if (resultado == EOF) {
            return 0;
        }

        limpiar_buffer();
        printf("Dato invalido. Intente de nuevo: ");
    }
}

/* funcion para evitar numeros negativos */
float leer_valor_positivo(void) {
    float valor;
    int resultado;

    while (1) {
        resultado = scanf("%f", &valor);

        if (resultado == 1) {
            limpiar_buffer();

            if (valor < 0) {
                printf("\nERROR: No se permiten numeros negativos.\n");
                printf("Ingrese un numero positivo o cero: ");
            }
            else {
                return valor;
            }
        }
        else {
            if (resultado == EOF) {
                return 0;
            }

            limpiar_buffer();
            printf("\nERROR: Debes ingresar un numero valido.\n");
            printf("Intenta nuevamente: ");
        }
    }
}

/* capturar una nueva lectura */
void capturar_lectura(void) {
    char sensor[20];
    float valor;
    float *temp;

    printf("\nTipo de sensor (temperatura, presion, nivel): ");

    if (scanf("%19s", sensor) != 1) {
        limpiar_buffer();
        printf("Error al leer el sensor.\n");
        return;
    }

    limpiar_buffer();

    printf("Valor registrado: ");
    valor = leer_valor_positivo();

    /* aumentar espacio cuando se llena el arreglo */
    if (cant_lecturas >= cap_lecturas) {
        temp = (float *)realloc(
            buf_lecturas,
            cap_lecturas * 2 * sizeof(float)
        );

        if (temp == NULL) {
            printf("No se pudo aumentar la memoria.\n");
            return;
        }

        buf_lecturas = temp;
        cap_lecturas *= 2;
    }

    buf_lecturas[cant_lecturas] = valor;
    cant_lecturas++;

    printf("Lectura guardada correctamente.\n");

    /* revisar si se supera algun limite */
    if ((strcmp(sensor, "temperatura") == 0 && valor > 40.0) ||
        (strcmp(sensor, "presion") == 0 && valor > 100.0) ||
        valor > 80.0) {

        printf("Alerta: Limite superado para %s.\n", sensor);
        agregar_evento(sensor, valor);
    }
}

/* mostrar lecturas y estadisticas */
void mostrar_lecturas_y_estadisticas(void) {
    int i;
    float suma = 0;
    float max, min;

    if (cant_lecturas == 0) {
        printf("No hay lecturas.\n");
        return;
    }

    max = buf_lecturas[0];
    min = buf_lecturas[0];

    printf("\n--- Lecturas ---\n");

    for (i = 0; i < cant_lecturas; i++) {
        printf("Lectura %d: %.2f\n", i + 1, buf_lecturas[i]);

        suma += buf_lecturas[i];

        if (buf_lecturas[i] > max)
            max = buf_lecturas[i];

        if (buf_lecturas[i] < min)
            min = buf_lecturas[i];
    }

    printf("\nPromedio: %.2f\n", suma / cant_lecturas);
    printf("Maximo: %.2f\n", max);
    printf("Minimo: %.2f\n", min);
}

/* agregar un evento a la lista */
void agregar_evento(char *sensor, float valor) {
    static int id_contador = 1;

    nodo_evento *p;
    nodo_evento *nuevo;

    nuevo = (nodo_evento *)malloc(sizeof(nodo_evento));

    if (nuevo == NULL) {
        printf("No se pudo guardar el evento.\n");
        return;
    }

    nuevo->id = id_contador++;
    strncpy(nuevo->tipo_sensor, sensor, 19);
    nuevo->tipo_sensor[19] = '\0';
    nuevo->valor = valor;
    nuevo->sig = NULL;

    if (cabeza_eventos == NULL) {
        cabeza_eventos = nuevo;
    }
    else {
        p = cabeza_eventos;

        while (p->sig != NULL) {
            p = p->sig;
        }

        p->sig = nuevo;
    }
}

/* mostrar todos los eventos */
void mostrar_eventos(void) {
    nodo_evento *p;

    if (cabeza_eventos == NULL) {
        printf("No hay eventos.\n");
        return;
    }

    for (p = cabeza_eventos; p != NULL; p = p->sig) {
        printf("ID: %d | Sensor: %s | Valor: %.2f\n",
               p->id, p->tipo_sensor, p->valor);
    }
}

/* buscar eventos por tipo de sensor */
void buscar_evento_por_sensor(void) {
    char busqueda[20];
    int encontrados = 0;
    nodo_evento *p;

    printf("Nombre del sensor: ");

    if (scanf("%19s", busqueda) != 1) {
        limpiar_buffer();
        printf("Dato incorrecto.\n");
        return;
    }

    limpiar_buffer();

    for (p = cabeza_eventos; p != NULL; p = p->sig) {
        if (strcmp(p->tipo_sensor, busqueda) == 0) {
            printf("ID: %d | Sensor: %s | Valor: %.2f\n",
                   p->id, p->tipo_sensor, p->valor);

            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("Sin coincidencias.\n");
    }
}

/* eliminar un evento por su ID */
void eliminar_evento(void) {
    int id_eliminar;
    nodo_evento *actual = cabeza_eventos;
    nodo_evento *anterior = NULL;

    printf("ID del evento: ");
    id_eliminar = leer_entero();

    while (id_eliminar <= 0) {
        printf("ERROR: El ID debe ser positivo. Intente de nuevo: ");
        id_eliminar = leer_entero();
    }

    while (actual != NULL && actual->id != id_eliminar) {
        anterior = actual;
        actual = actual->sig;
    }

    if (actual == NULL) {
        printf("Evento no encontrado.\n");
        return;
    }

    if (anterior == NULL) {
        cabeza_eventos = actual->sig;
    }
    else {
        anterior->sig = actual->sig;
    }

    free(actual);
    printf("Evento eliminado.\n");
}

/* agregar un comando a la cola */
void encolar_comando(void) {
    static int id_comando = 100;

    nodo_cmd *nuevo;

    nuevo = (nodo_cmd *)malloc(sizeof(nodo_cmd));

    if (nuevo == NULL) {
        printf("No hay memoria para el comando.\n");
        return;
    }

    nuevo->id = id_comando++;
    nuevo->sig = NULL;

    printf("Comando: ");

    if (scanf("%29s", nuevo->descripcion) != 1) {
        limpiar_buffer();
        free(nuevo);
        printf("Comando incorrecto.\n");
        return;
    }

    limpiar_buffer();

    if (final_cola == NULL) {
        frente_cola = nuevo;
        final_cola = nuevo;
    }
    else {
        final_cola->sig = nuevo;
        final_cola = nuevo;
    }

    printf("Comando encolado.\n");
}

/* ejecutar el primer comando de la cola */
void ejecutar_comando(void) {
    nodo_cmd *atender;

    if (frente_cola == NULL) {
        printf("Cola vacia.\n");
        return;
    }

    atender = frente_cola;
    frente_cola = frente_cola->sig;

    if (frente_cola == NULL) {
        final_cola = NULL;
    }

    printf("Ejecutando #%d: %s\n",
           atender->id, atender->descripcion);

    /* guardar el comando en la pila */
    atender->sig = tope_pila;
    tope_pila = atender;
}

/* deshacer el ultimo comando */
void deshacer_comando(void) {
    nodo_cmd *deshacer;

    if (tope_pila == NULL) {
        printf("Historial vacio.\n");
        return;
    }

    deshacer = tope_pila;
    tope_pila = tope_pila->sig;

    printf("Deshaciendo #%d: %s\n",
           deshacer->id, deshacer->descripcion);

    free(deshacer);
}

/* contar eventos usando recursividad */
int contar_eventos_recursivo(nodo_evento *actual) {
    if (actual == NULL) {
        return 0;
    }

    return 1 + contar_eventos_recursivo(actual->sig);
}

/* ordenar lecturas usando el metodo burbuja */
void ordenar_lecturas_burbuja(void) {
    int i, j;
    float temp;

    if (cant_lecturas == 0) {
        printf("No hay lecturas para ordenar.\n");
        return;
    }

    for (i = 0; i < cant_lecturas - 1; i++) {
        for (j = 0; j < cant_lecturas - i - 1; j++) {
            if (buf_lecturas[j] > buf_lecturas[j + 1]) {
                temp = buf_lecturas[j];
                buf_lecturas[j] = buf_lecturas[j + 1];
                buf_lecturas[j + 1] = temp;
            }
        }
    }

    printf("Lecturas ordenadas.\n");
}

/* buscar un codigo de calibracion */
void busqueda_binaria_calibracion(void) {
    calibracion tabla[] = {
        {101, 1.05},
        {102, 1.10},
        {103, 1.15},
        {104, 1.20},
        {105, 1.25}
    };

    int codigo;
    int izq = 0;
    int der = 4;
    int medio;

    printf("Codigo (101-105): ");
    codigo = leer_entero();

    while (codigo < 101 || codigo > 105) {
        printf("ERROR: Ingrese un codigo entre 101 y 105: ");
        codigo = leer_entero();
    }

    while (izq <= der) {
        medio = izq + (der - izq) / 2;

        if (tabla[medio].codigo == codigo) {
            printf("Factor: %.2f\n", tabla[medio].factor);
            return;
        }

        if (tabla[medio].codigo < codigo) {
            izq = medio + 1;
        }
        else {
            der = medio - 1;
        }
    }

    printf("Codigo no encontrado.\n");
}

/* generar reporte final */
void generar_reporte_final(void) {
    int comandos = 0;
    nodo_cmd *p;

    for (p = tope_pila; p != NULL; p = p->sig) {
        comandos++;
    }

    printf("\n=== Reporte ===\n");
    printf("Lecturas: %d/%d\n", cant_lecturas, cap_lecturas);
    printf("Alertas: %d\n",
           contar_eventos_recursivo(cabeza_eventos));
    printf("Comandos en historial: %d\n", comandos);
}

/* liberar toda la memoria utilizada */
void liberar_memoria_total(void) {
    nodo_evento *t_ev;
    nodo_cmd *t_cmd;

    if (buf_lecturas != NULL) {
        free(buf_lecturas);
        buf_lecturas = NULL;
    }

    while (cabeza_eventos != NULL) {
        t_ev = cabeza_eventos;
        cabeza_eventos = cabeza_eventos->sig;
        free(t_ev);
    }

    while (frente_cola != NULL) {
        t_cmd = frente_cola;
        frente_cola = frente_cola->sig;
        free(t_cmd);
    }

    while (tope_pila != NULL) {
        t_cmd = tope_pila;
        tope_pila = tope_pila->sig;
        free(t_cmd);
    }
}

