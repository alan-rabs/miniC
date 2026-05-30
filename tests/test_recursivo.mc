// Prueba de recursividad: factorial con variable global n
// Uso: ./minic -run tests/test_recursivo.mc  (input: 5 → output: 120)
int n;

func factorial() {
    int resultado;
    if (n == 0) {
        resultado = 1;
    } else {
        int prev;
        n = n - 1;
        prev = factorial();
        n = n + 1;
        resultado = n * prev;
    }
    return resultado;
}

func main() {
    read(n);
    int r;
    r = factorial();
    print(r);
}
