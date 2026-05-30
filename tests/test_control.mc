// Test: estructuras de control while, if-else, for
func main() {
    int i;
    int suma;
    suma = 0;
    i = 1;
    while (i <= 10) {
        suma = suma + i;
        i = i + 1;
    }
    if (suma == 55) {
        print(1);
    } else {
        print(0);
    }
    for (i = 0; i < 3; i = i + 1) {
        print(i);
    }
    do {
        i = i - 1;
    } while (i > 0);
    print(i);
}
