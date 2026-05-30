// Test: declaración y llamada de funciones sin parámetros
int n;

func leerN() {
    read(n);
    return n;
}

func calcular() {
    int resultado;
    resultado = n * n + n;
    return resultado;
}

func main() {
    int val;
    leerN();
    val = calcular();
    print(val);
}
