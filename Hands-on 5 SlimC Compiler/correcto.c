#include <stdio.h>
#define LIMITE 10

const int BASE = 5;
int calcular(int a, int b) {
    int suma = a + b;
    return suma;
}

// Método para calcular el promedio de dos números enteros
double promedio(int a, int b) {
    return calcular(a, b) / 2.0;
}
int main() {
    int x = 4;
    int total = calcular(x, BASE);
    double media = promedio(x, BASE);
    /*
    Ciclo condicional
    */
    if (total > LIMITE) {
        printf("total alto = %d\n", total);
    } else {
        printf("total = %d, media = %.1f\n", total, media);
    }

    while (x < BASE) {
        x = x + 1;
    }

    return 0;
}