/*
HANDS ON 1 - Compiladores
Axel Flores Montes de Oca - 223992531
2026-B
*/

// Importación de dependencias
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Estados que usará el ADF
enum Estado {
    Q0,
    // Estados cuando la instrucción sea MOV
    QM, QMO, QMOV, QMOV_ESP, QMOV_A, QMOV_B, QMOV_REG,
    QMOV_PRECOMA, QMOV_COMA, QMOV_NUM,
    // Estados cuando la instrucción sea ADD
    QA, QAD, QADD, QADD_ESP, QADD_A, QADD_AL,
    QADD_PRECOMA, QADD_COMA, QADD_B, QADD_BL,
    // Estados cuando la instrucción sea STO
    QS, QST, QSTO, QSTO_ESP, QSTO_NUM,
    // Estados cuando la instruccipon sea END
    QE, QEN, QEND,
    // Estado de error
    QERR
};

// Validación de aceptación para cada uno de los escenarios de instrucciones
bool esFinal(Estado e) {
    return e == QMOV_NUM || e == QADD_BL || e == QSTO_NUM || e == QEND;
}

// Validaciones para espacios y dígitos
bool esEspacio(char c) { return c == ' ' || c == '\t'; }
bool esDigito(char c)  { return c >= '0' && c <= '9'; }

// Función que implementa la tabla de transiciones del AFD para cada escenario
Estado transicion(Estado e, char c) {
    switch (e) {
        // Lectura del primer caracter que determina el camino a seguir
        case Q0:
            if (c == 'M') return QM;
            if (c == 'A') return QA;
            if (c == 'S') return QS;
            if (c == 'E') return QE;
            return QERR;

        // Transiciones para la instrucción MOV
        case QM:   return c == 'O' ? QMO  : QERR;
        case QMO:  return c == 'V' ? QMOV : QERR;
        case QMOV: return esEspacio(c) ? QMOV_ESP : QERR;
        case QMOV_ESP:
            if (esEspacio(c)) return QMOV_ESP;
            if (c == 'A') return QMOV_A;
            if (c == 'B') return QMOV_B;
            return QERR;
        case QMOV_A:
        case QMOV_B:
            return c == 'L' ? QMOV_REG : QERR;
        case QMOV_REG:
            if (c == ',') return QMOV_COMA;
            if (esEspacio(c)) return QMOV_PRECOMA;
            return QERR;
        case QMOV_PRECOMA:
            if (esEspacio(c)) return QMOV_PRECOMA;
            if (c == ',') return QMOV_COMA;
            return QERR;
        case QMOV_COMA:
            if (esEspacio(c)) return QMOV_COMA;
            if (esDigito(c)) return QMOV_NUM;
            return QERR;
        case QMOV_NUM:
            return esDigito(c) ? QMOV_NUM : QERR;

        // Transiciones para la instrucción ADD
        case QA:   return c == 'D' ? QAD  : QERR;
        case QAD:  return c == 'D' ? QADD : QERR;
        case QADD: return esEspacio(c) ? QADD_ESP : QERR;
        case QADD_ESP:
            if (esEspacio(c)) return QADD_ESP;
            if (c == 'A') return QADD_A;
            return QERR;                       // AL debe ir primero
        case QADD_A:
            return c == 'L' ? QADD_AL : QERR;
        case QADD_AL:
            if (c == ',') return QADD_COMA;
            if (esEspacio(c)) return QADD_PRECOMA;
            return QERR;
        case QADD_PRECOMA:
            if (esEspacio(c)) return QADD_PRECOMA;
            if (c == ',') return QADD_COMA;
            return QERR;
        case QADD_COMA:
            if (esEspacio(c)) return QADD_COMA;
            if (c == 'B') return QADD_B;
            return QERR;                       // BL debe ir después
        case QADD_B:
            return c == 'L' ? QADD_BL : QERR;
        case QADD_BL:
            return QERR;                       // sin operandos adicionales

        // Transiciones para la instrucción STO
        case QS:   return c == 'T' ? QST  : QERR;
        case QST:  return c == 'O' ? QSTO : QERR;
        case QSTO: return esEspacio(c) ? QSTO_ESP : QERR;
        case QSTO_ESP:
            if (esEspacio(c)) return QSTO_ESP;
            if (esDigito(c)) return QSTO_NUM;
            return QERR;
        case QSTO_NUM:
            return esDigito(c) ? QSTO_NUM : QERR;

        // Transiciones para la instrucción END
        case QE:   return c == 'N' ? QEN  : QERR;
        case QEN:  return c == 'D' ? QEND : QERR;
        case QEND: return QERR;                // sin operandos adicionales

        case QERR:
        default:
            return QERR;
    }
}


/* ----------------------------------------------------------------------------------- */
/*  Sección con los mensajes de error específicos según el estado donde falló el AFD   */
/* ----------------------------------------------------------------------------------- */

// Función auxiliar que agrega comillas simples a una cadena
string comilla(char c) { return "'" + string(1, c) + "'"; }

// Función que determina la letra que el AFD esperaba en los estados que forman un mnemónico
char letraEsperada(Estado e) {
    switch (e) {
        case QM:  return 'O';  case QMO: return 'V';
        case QA:  return 'D';  case QAD: return 'D';
        case QS:  return 'T';  case QST: return 'O';
        case QE:  return 'N';  case QEN: return 'D';
        default:  return '?';
    }
}

// Función que especifica, dependiendo de la entrada, el menmónico al que pertenecen los caracteres
string mnemonicoDe(Estado e) {
    switch (e) {
        case QM: case QMO: return "MOV";
        case QA: case QAD: return "ADD";
        case QS: case QST: return "STO";
        default:           return "END";
    }
}

// Función que determina el estado donde el AFD detectó el error y el carácter que lo provocó
string mensajeError(Estado e, char c) {
    bool minus = (c >= 'a' && c <= 'z');
    string aviso = minus ? " Los mnemónicos y registros deben escribirse en mayúscula." : "";

    switch (e) {
        // Errores generales
        case Q0:
            if (esEspacio(c))
                return "la instrucción no debe iniciar con espacios.";
            return "no se reconoce el mnemónico (debe ser MOV, ADD, STO o END)." + aviso;

        case QM: case QMO: case QA: case QAD:
        case QS: case QST: case QE: case QEN:
            return "mnemónico incorrecto: se esperaba la letra " +
                   comilla(letraEsperada(e)) + " de " + mnemonicoDe(e) +
                   " pero se encontró " + comilla(c) + "." + aviso;

        case QMOV: case QADD: case QSTO:
            return "falta al menos un espacio entre el mnemónico y los operandos.";

        // Errores específicos al validar la instrucción MOV
        case QMOV_ESP:
            if (esDigito(c) || c == '-')
                return "MOV requiere primero el registro destino AL o BL; la dirección debe ir después de la coma.";
            return "no se reconoce el nombre del registro (debe ser AL o BL)." + aviso;
        case QMOV_A: case QMOV_B:
            return "no se reconoce el nombre del registro (debe ser AL o BL)." + aviso;

        // Errores específicos al validar la instrucción ADD
        case QADD_ESP:
            if (c == 'B')
                return "orden de registros incorrecto: ADD requiere AL primero y BL después.";
            return "no se reconocen el nombre del/los registro(s) (ADD requiere AL, BL)." + aviso;
        case QADD_A:
            return "no se reconocen el nombre del/los registro(s) (ADD requiere AL, BL)." + aviso;
        case QADD_COMA:
            if (c == 'A')
                return "se esperaba BL como segundo registro de ADD, pero se encontró AL.";
            return "no se reconocen el nombre del/los registro(s) (el segundo registro debe ser BL)." + aviso;
        case QADD_B:
            return "no se reconocen el nombre del/los registro(s) (el segundo registro debe ser BL)." + aviso;

        // Errores causando por una coma faltante
        case QMOV_REG: case QMOV_PRECOMA:
            return "falta la coma entre el registro y la dirección.";
        case QADD_AL: case QADD_PRECOMA:
            return "falta la coma entre los registros.";

        // Errores causados al validar la dirección en la instrucción
        case QMOV_COMA: case QSTO_ESP:
            if (c == '-')
                return "la dirección no puede ser negativa.";
            if (e == QMOV_COMA && (c == 'A' || c == 'B'))
                return "se esperaba una dirección numérica después del registro destino; se encontró un registro.";
            return "la dirección debe ser un número decimal no negativo (solo dígitos 0-9).";
        case QMOV_NUM: case QSTO_NUM:
            if (esEspacio(c))
                return "hay operandos adicionales después de la dirección.";
            return "la dirección contiene el carácter no válido " + comilla(c) +
                   " (solo se permiten dígitos decimales).";

        // Errores cuando hay carecteres adicionales al final de la instrucción
        case QADD_BL: case QEND:
            return "no se permiten operandos ni caracteres adicionales después de la instrucción.";

        default:
            return "carácter inesperado " + comilla(c) + ".";
    }
}

// Función que establece el mensaje cuando la entrada termina en un estado que no es de aceptación
string mensajeIncompleto(Estado e) {
    switch (e) {
        case QM: case QMO: case QA: case QAD:
        case QS: case QST: case QE: case QEN:
            return "mnemónico incompleto: falta la letra " + comilla(letraEsperada(e)) +
                   " de " + mnemonicoDe(e) + ".";
        case QMOV: case QADD: case QSTO:
            return "faltan los operandos de la instrucción.";
        case QMOV_ESP: case QADD_ESP:
            return "falta el registro.";
        case QMOV_A: case QMOV_B: case QADD_A:
            return "el nombre del registro está incompleto (debe ser AL o BL).";
        case QADD_B:
            return "el nombre del registro está incompleto (debe ser BL).";
        case QMOV_REG: case QMOV_PRECOMA:
            return "falta la coma y la dirección.";
        case QADD_AL: case QADD_PRECOMA:
            return "falta la coma y el segundo registro (BL).";
        case QMOV_COMA: case QSTO_ESP:
            return "falta la dirección de memoria.";
        case QADD_COMA:
            return "falta el segundo registro (BL).";
        default:
            return "la instrucción está incompleta.";
    }
}

/* --------------------------------------- */
/*  Estructuras de datos usadas en el AFD  */
/* --------------------------------------- */
struct Token {
    string tipo;
    string lexema;
};

struct Instruccion {
    string operacion;
    vector<string> registros;
    bool tieneDireccion = false;
    string direccion;          // dígitos sin ceros a la izquierda
};

// Función auxiliar que elimina 0´s adicionales al inicio de la dirección
string normalizarNumero(const string& s) {
    size_t i = 0;
    while (i + 1 < s.size() && s[i] == '0') i++;
    return s.substr(i);
}

// Estructura de datos que albergará los elementos detectados durante el análisis
struct Resultado {
    bool valida = false;
    string error;
    vector<Token> tokens;
    string mnemonico;
    vector<string> registros;
    string numero;
};

/* ------------------------------------------------------------------------------------------------------ */
/*  PASOS 1 y 2: Validación de la instrucción mediante un AFD e identificación del mnemónico y operandos  */
/* ------------------------------------------------------------------------------------------------------ */

// Función que ejecuta el anális del AFD para ver la validez y retorna el objeto con los elementos analizados
Resultado ejecutarAFD(const string& entrada) {
    Resultado resultado;
    Estado estadoActual = Q0;
    string numero;

    // Se valida que la cadena ingresada no esté vacía
    if (entrada.empty()) {
        resultado.error = "la entrada está vacía.";
        return resultado;
    }

    // Ciclo for que recorre caracter por caracter la entrada del usuario
    for (size_t indice = 0; indice < entrada.size(); indice++) {
        char caracterActual = entrada[indice];
        Estado estadoAnterior = estadoActual;
        estadoActual = transicion(estadoActual, caracterActual);

        // Validación en caso de que se encuentre en el Estado de Error
        if (estadoActual == QERR) {
            resultado.error = mensajeError(estadoAnterior, caracterActual);
            return resultado;
        }

        // Reconocimiento de tokens al alcanzar ciertos estados
        switch (estadoActual) {
            // Reconocimiento del mnemónico
            case QMOV: resultado.mnemonico = "MOV"; resultado.tokens.push_back({"MOV", "MOV"}); break;
            case QADD: resultado.mnemonico = "ADD"; resultado.tokens.push_back({"ADD", "ADD"}); break;
            case QSTO: resultado.mnemonico = "STO"; resultado.tokens.push_back({"STO", "STO"}); break;
            case QEND: resultado.mnemonico = "END"; resultado.tokens.push_back({"END", "END"}); break;

            // Reconocimiento de registros
            case QMOV_REG: {
                string registro = (estadoAnterior == QMOV_A) ? "AL" : "BL";
                resultado.registros.push_back(registro);
                resultado.tokens.push_back({"REGISTRO", registro});
                break;
            }
            case QADD_AL:
                if (estadoAnterior == QADD_A) {
                    resultado.registros.push_back("AL");
                    resultado.tokens.push_back({"REGISTRO", "AL"});
                }
                break;
            case QADD_BL:
                if (estadoAnterior == QADD_B) {
                    resultado.registros.push_back("BL");
                    resultado.tokens.push_back({"REGISTRO", "BL"});
                }
                break;
            
            // Reconocimiento de la coma en las instrucciones
            case QMOV_COMA:
            case QADD_COMA:
                if (estadoAnterior != QMOV_COMA && estadoAnterior != QADD_COMA)
                    resultado.tokens.push_back({"COMA", ","});
                break;
            
            // Reconocimiento de números
            case QMOV_NUM:
            case QSTO_NUM:
                if (estadoAnterior != QMOV_NUM && estadoAnterior != QSTO_NUM)
                    numero = string(1, caracterActual);
                else
                    numero += caracterActual;
                break;

            default: break;
        }
    }

    if (!esFinal(estadoActual)) {
        resultado.error = mensajeIncompleto(estadoActual);
        return resultado;
    }

    if (!numero.empty()) {
        resultado.numero = numero;
        resultado.tokens.push_back({"NUMERO", numero});
    }

    resultado.valida = true;
    return resultado;
}

/* --------------------------------------------- */
/*  PASO 3: Construcción del objeto instrucción  */
/* --------------------------------------------- */

// Función que agrega los elementos del resultado del análisis del AFD a la estructura del objeto
Instruccion construirInstruccion(const Resultado& r) {
    Instruccion ins;
    ins.operacion = r.mnemonico;
    ins.registros = r.registros;
    if (!r.numero.empty()) {
        ins.tieneDireccion = true;
        ins.direccion = normalizarNumero(r.numero);
    }
    return ins;
}

// Función auxiliar que imprime el objeto instrucción en consola
void imprimirObjeto(const Instruccion& ins) {
    cout << "{\n";
    cout << "       \"operacion\": \"" << ins.operacion << "\",\n";
    cout << "       \"registros\": [";
    for (size_t i = 0; i < ins.registros.size(); i++) {
        if (i > 0) cout << ", ";
        cout << "\"" << ins.registros[i] << "\"";
    }
    cout << "],\n";
    cout << "       \"direccion\": "
         << (ins.tieneDireccion ? ins.direccion : "null") << "\n";
    cout << "}\n";
}

// Función auxiliar que imprime en consola los elementos detectados
void imprimirComponentes(const Instruccion& ins) {
    cout << "Mnemónico: " << ins.operacion << "\n";
    if (ins.operacion == "MOV") {
        cout << "Registro destino: " << ins.registros[0] << "\n";
        cout << "Dirección de memoria: " << ins.direccion << "\n";
        cout << "Direccionamiento: directo\n";
    } else if (ins.operacion == "ADD") {
        cout << "Registro destino: " << ins.registros[0] << "\n";
        cout << "Registro fuente: " << ins.registros[1] << "\n";
        cout << "Direccionamiento: por registro\n";
    } else if (ins.operacion == "STO") {
        cout << "Dirección de memoria: " << ins.direccion << "\n";
        cout << "Direccionamiento: directo\n";
    } else {  // END
        cout << "Direccionamiento: implícito\n";
    }
}


/* ------------------------------------------------------------------------------------- */
/*  PASO 4: Uso de una Máquina de Moore para establecer las microoperaciones a realizar  */
/* ------------------------------------------------------------------------------------- */

// Estados que usará la máquina de More
enum EstadoMoore {
    M_RECIBIR,
    M_MA1, M_MA2, M_MA3,      // MOV AL, d
    M_MB1, M_MB2, M_MB3,      // MOV BL, d
    M_A1,                     // ADD AL, BL
    M_S1, M_S2, M_S3,         // STO d
    M_H1,                     // END
    M_FIN
};

// Función que establece la microoperación a poner en pantalla en función del estado
string salidaMoore(EstadoMoore e, const Instruccion& ins) {
    switch (e) {
        case M_MA1: case M_MB1: case M_S1: return "MAR <- " + ins.direccion;
        case M_MA2: case M_MB2:            return "MBR <- M[MAR]";
        case M_MA3:                        return "AL <- MBR";
        case M_MB3:                        return "BL <- MBR";
        case M_A1:                         return "ACC <- AL + BL";
        case M_S2:                         return "MBR <- ACC";
        case M_S3:                         return "M[MAR] <- MBR";
        case M_H1:                         return "HALT <- 1";
        default:                           return "";   // Recibir y Fin: sin salida
    }
}

// Función que establece la transición de estados
EstadoMoore siguientePasoMoore(EstadoMoore e, const Instruccion& ins) {
    switch (e) {
        case M_RECIBIR:
            if (ins.operacion == "MOV")
                return (ins.registros[0] == "AL") ? M_MA1 : M_MB1;
            if (ins.operacion == "ADD") return M_A1;
            if (ins.operacion == "STO") return M_S1;
            return M_H1;                                  // END
        case M_MA1: return M_MA2;
        case M_MA2: return M_MA3;
        case M_MB1: return M_MB2;
        case M_MB2: return M_MB3;
        case M_S1:  return M_S2;
        case M_S2:  return M_S3;
        default:    return M_FIN;   // MA3, MB3, A1, S3, H1 -> Fin
    }
}

// Función que recorre la ruta desde "Recibir" hasta "Fin" y devuelve las microoperaciones
vector<string> ejecutarMoore(const Instruccion& instruccion) {
    vector<string> microoperaciones;
    EstadoMoore estadoActual = M_RECIBIR;
    while (true) {
        string salida = salidaMoore(estadoActual, instruccion);
        if (!salida.empty()) microoperaciones.push_back(salida);
        if (estadoActual == M_FIN) break;
        estadoActual = siguientePasoMoore(estadoActual, instruccion);
    }
    return microoperaciones;
}

/* ---------------------- */
/*  Programa principal    */
/* ---------------------- */
int main() {
    cout << "ENTRADA: ";
    string entrada;
    getline(cin, entrada);
    while (!entrada.empty() && (entrada.back() == '\r' || entrada.back() == '\n'))
        entrada.pop_back();

    cout << "\nVALIDACIÓN MEDIANTE AFD:\n";

    Resultado resultado = ejecutarAFD(entrada);

    if (!resultado.valida) {
        cout << "Instrucción inválida: " << resultado.error << "\n";
        cout << "\nNo se construye el objeto instrucción.\n";
        cout << "No se generan microoperaciones.\n";
        return 1;   // se detiene el procesamiento si hay algún error
    }
    cout << "Instrucción validada\n";

    cout << "\nTOKENS RECONOCIDOS:\n";
    for (const Token& token : resultado.tokens)
        cout << token.tipo << "(\"" << token.lexema << "\")\n";

    Instruccion instruccion = construirInstruccion(resultado);

    cout << "\nCOMPONENTES IDENTIFICADOS:\n";
    imprimirComponentes(instruccion);

    cout << "\nOBJETO INSTRUCCIÓN:\n";
    imprimirObjeto(instruccion);

    cout << "\nMICROOPERACIONES DE LA INSTRUCCIÓN:\n";
    vector<string> microoperaciones = ejecutarMoore(instruccion);
    for (size_t indice = 0; indice < microoperaciones.size(); indice++)
        cout << (indice + 1) << ".- " << microoperaciones[indice] << "\n";
    
    cout << "\nGeneración terminada.\n";
    
    return 0;
}