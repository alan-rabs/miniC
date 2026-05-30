// Test: expresiones booleanas y operadores lógicos
func main() {
    bool a;
    bool b;
    bool c;
    a = true;
    b = false;
    c = a && !b;
    if (c || a) {
        print(1);
    } else {
        print(0);
    }
    if (!(a == b)) {
        print(2);
    }
}
