func calcular() {
    int suma;
    int i;
    suma = 0;
    for (i = 1; i <= 10; i = i + 1) {
        suma = suma + i;
    }
    return suma;
}

func main() {
    int resultado;
    resultado = calcular();
    if (resultado == 55) {
        print(1);
    } else {
        print(0);
    }
}
