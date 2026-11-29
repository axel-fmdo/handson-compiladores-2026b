#include <stdio.h>
#define TOPE 20

const int FACTOR = 2;

int sumar(int a, int b) {
    return a + b;
}

double escalar(int entero, double decimal) {
    return entero * decimal;
}

int funcion_entera() {
    /* 
    Error semántico esperado: return double en función int 
    */
    return 2.5;
}

int main() {
    int x = 10;
    int y = 5;
    double peso = 1.75;

    // Error léxico esperado: '@' no es un token válido en lexer.l
    int z = x @ y;

    /* Error sintáctico esperado: falta el punto y coma al final de la sentencia */
    int w = x + y

    // Error semántico esperado: redeclaración de 'x' en el mismo ámbito
    int x = 20;

    /* 
    Error semántico esperado: variable no declarada en condición 'if' 
    
    */
    if (noDeclarada > TOPE) {
        printf("mayor\n");
    }

    /* Error semántico esperado: variable no declarada en condición 'while' */
    while (contador < TOPE) {
        x = x + 1;
    }

    // Error semántico esperado: variable no declarada en condición 'for'
    for (int i = 0; limiteFor < TOPE; i = i + 1) {
        printf("iteración\n");
    }

    /* Error semántico esperado: asignación incompatible double hacia int */
    x = 3.14;

    // Error semántico esperado: no se puede asignar a una constante
    FACTOR = 8;

    /* Error semántico esperado: llamada a función con cantidad incorrecta de argumentos */
    int mal_aridad = sumar(x);

    // Error semántico esperado: llamada a función con tipo incompatible (double en parámetro int) */
    double mal_tipo = escalar(peso, peso);

    // Error semántico esperado: llamada a función no declarada
    int no_existe = calcular_algo(x, y);

    return 0;
}
