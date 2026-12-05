#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <limits>
#include <random>
#include <exception>
#include <cstdlib>
using namespace std;

// ------------------------------------------------------------------
// Utilidades de entrada
// ------------------------------------------------------------------
// Lee un entero entre min y max. Si el usuario escribe letras, cin entra en
// estado de error y todas las lecturas siguientes fallan (por eso antes el
// programa quedaba en un ciclo infinito). Aqui se limpia el error y se
// descarta la linea completa antes de volver a preguntar.
int leerEntero(const string& mensaje, int minimo, int maximo) {
    int valor;
    while (true) {
        cout << mensaje;
        if (cin >> valor && valor >= minimo && valor <= maximo) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return valor;
        }
        if (cin.eof()) {          // se cerro la entrada (Ctrl+Z / Ctrl+D): no hay nada mas que leer
            cout << "\nEntrada terminada." << endl;
            exit(0);
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Valor invalido. Debe ser un numero entre " << minimo << " y " << maximo << "." << endl;
    }
}

// Lee una linea completa (permite espacios) y no acepta texto vacio.
string leerTexto(const string& mensaje) {
    string texto;
    while (true) {
        cout << mensaje;
        if (!getline(cin, texto)) {
            cout << "\nEntrada terminada." << endl;
            exit(0);
        }
        if (!texto.empty()) return texto;
        cout << "No puede estar vacio." << endl;
    }
}

// Generador aleatorio compartido (se crea una sola vez).
mt19937& generador() {
    static mt19937 gen(random_device{}());
    return gen;
}

// ------------------------------------------------------------------
// Historial
// ------------------------------------------------------------------
class Historial {
private:
    vector<string> acciones; // vector en vez de arreglo fijo: no se pierden acciones despues de 100

public:
    void agregarAccion(const string& accion) { acciones.push_back(accion); }

    bool vacio() const { return acciones.empty(); }

    void mostrarHistorial(const string& titulo) const {
        cout << "\n----------- " << titulo << " -------------\n";
        if (acciones.empty()) {
            cout << "(sin acciones registradas)" << endl;
            return;
        }
        for (size_t i = 0; i < acciones.size(); ++i) {
            cout << i + 1 << ". " << acciones[i] << endl;
        }
    }
};

// ------------------------------------------------------------------
// Excepcion personalizada
// ------------------------------------------------------------------
// Antes habia dos clases identicas (Epersonalizado y Epersonalizado2) y
// what() imprimia en pantalla. what() solo debe devolver el mensaje: quien
// atrapa la excepcion decide si lo muestra y como.
class Epersonalizado : public exception {
private:
    string msg;
    int gravedad;
    string causa;

public:
    Epersonalizado(string mensaje, int nivelGravedad, string cau)
        : msg(std::move(mensaje)), gravedad(nivelGravedad), causa(std::move(cau)) {}

    const char* what() const noexcept override { return msg.c_str(); }
    int getGravedad() const { return gravedad; }
    const string& getCausa() const { return causa; }
};

void mostrarError(const Epersonalizado& e) {
    cout << e.what() << endl;
    cout << "Nivel de gravedad: " << e.getGravedad() << endl;
    cout << "Causa: " << e.getCausa() << endl;
}

void animacionEvolucion() {
    cout << " (o_o)\n";
    cout << " /|\\\n";
    cout << " / \\\n";
    cout << " * *\n";
    cout << " * *\n";
    cout << " * *\n";
    cout << " (O_O)\n";
    cout << " /|\\\n";
    cout << " / \\\n";
}

// ------------------------------------------------------------------
// Pokemon (clase abstracta)
// ------------------------------------------------------------------
class Pokemon {
protected:
    // El orden de declaracion es el orden real de inicializacion en C++,
    // por eso la lista del constructor sigue este mismo orden (-Wreorder).
    string nombre, color;
    int nivelVida, vidaMaxima;
    int potenciaAtaque;
    int contadorCurar = 0;

public:
    static const int MAX_CURACIONES = 3;

    Pokemon(string nom, string col, int vida, int ataque)
        : nombre(std::move(nom)), color(std::move(col)), nivelVida(vida), vidaMaxima(vida), potenciaAtaque(ataque) {}
    virtual ~Pokemon() = default;

    // Golpe Karate: dano fijo.
    int ataque1() const { return static_cast<int>(0.12 * potenciaAtaque); }

    // Mordisco: un poco mas debil pero con 25% de probabilidad de critico (dano doble).
    // Antes era identico a ataque1, asi que no habia razon para escoger uno u otro.
    int ataque2(bool& critico) const {
        uniform_int_distribution<int> dado(1, 4);
        critico = (dado(generador()) == 1);
        int danio = static_cast<int>(0.10 * potenciaAtaque);
        return critico ? danio * 2 : danio;
    }

    virtual int usarAtaqueEspecial() = 0;
    virtual void detallesEspecificos() const = 0;

    string getNombre() const { return nombre; }
    string getColor() const { return color; }
    int getPotenciaAtaque() const { return potenciaAtaque; }
    int getNivelVida() const { return nivelVida; }
    int getVidaMaxima() const { return vidaMaxima; }
    int getContadorCurar() const { return contadorCurar; }
    bool estaDerrotado() const { return nivelVida <= 0; }

    void setNombre(string _nombre) { nombre = std::move(_nombre); }
    void setColor(string _color) { color = std::move(_color); }

    // La vida nunca queda negativa: asi los mensajes no muestran "Vida: -12".
    void recibirDanio(int danio) {
        nivelVida -= danio;
        if (nivelVida < 0) nivelVida = 0;
    }

    void saludar() const {
        cout << "Hola, mi nombre es " << nombre << " y es un placer luchar en esta batalla. " << endl;
    }

    // Antes habia sanar() y sanar2() con dos contadores distintos. Como cada
    // objeto Pokemon ya tiene su propio contador, basta con uno solo.
    // Ademas el tope ahora es la vida maxima del Pokemon y no 100 fijo.
    bool sanar() {
        if (contadorCurar >= MAX_CURACIONES) {
            cout << "Ya has utilizado todas tus curaciones disponibles" << endl;
            return false;
        }
        nivelVida += 20;
        if (nivelVida > vidaMaxima) nivelVida = vidaMaxima;
        contadorCurar++;
        cout << "Tu Pokemon se ha sanado, ahora su nivel de vida es de " << nivelVida << endl;
        cout << "Tienes " << MAX_CURACIONES - contadorCurar << " oportunidad(es) disponible(s) para curarte" << endl;
        return true;
    }

    // Evolucionar ahora si mejora al Pokemon (+20% ataque, +15 vida maxima)
    // y permite nombres con espacios.
    void evolucionar() {
        cout << "Tu Pokemon " << nombre << " esta evolucionando..." << endl;
        setNombre(leerTexto("Ingresa el nuevo nombre: "));
        setColor(leerTexto("Ingresa el nuevo color: "));
        potenciaAtaque = static_cast<int>(potenciaAtaque * 1.2);
        vidaMaxima += 15;
        nivelVida += 15;
        animacionEvolucion();
        cout << "Tu Pokemon ha evolucionado! Ataque: " << potenciaAtaque << ", Vida maxima: " << vidaMaxima << endl;
    }

    // Al terminar una batalla el Pokemon vuelve a estar listo para la siguiente.
    void restablecer() {
        nivelVida = vidaMaxima;
        contadorCurar = 0;
    }

    void mostrar() const {
        cout << "Nombre: " << nombre << ", Color: " << color << ", Potencia de ataque: "
             << potenciaAtaque << ", Vida: " << nivelVida << "/" << vidaMaxima;
    }
};

class PokemonAgua : public Pokemon {
private:
    int tiempoBajoAgua;

public:
    PokemonAgua(string nom, string col, int vida, int ataque, int tiempoAgua)
        : Pokemon(std::move(nom), std::move(col), vida, ataque), tiempoBajoAgua(tiempoAgua) {}

    int usarAtaqueEspecial() override {
        cout << nombre << " ataca con agua!" << endl;
        return static_cast<int>(0.20 * potenciaAtaque);
    }

    void detallesEspecificos() const override {
        mostrar();
        cout << ", Tipo: Agua, Tiempo bajo agua: " << tiempoBajoAgua << endl;
    }
};

class PokemonFuego : public Pokemon {
private:
    int temperaturaMaxima;

public:
    PokemonFuego(string nom, string col, int vida, int ataque, int tempMax)
        : Pokemon(std::move(nom), std::move(col), vida, ataque), temperaturaMaxima(tempMax) {}

    int usarAtaqueEspecial() override {
        cout << nombre << " ataca con fuego!" << endl;
        return static_cast<int>(0.21 * potenciaAtaque);
    }

    void detallesEspecificos() const override {
        mostrar();
        cout << ", Tipo: Fuego, Temperatura maxima: " << temperaturaMaxima << endl;
    }
};

class PokemonTierra : public Pokemon {
private:
    int resistenciaViento;

public:
    PokemonTierra(string nom, string col, int vida, int ataque, int res)
        : Pokemon(std::move(nom), std::move(col), vida, ataque), resistenciaViento(res) {}

    int usarAtaqueEspecial() override {
        cout << nombre << " ataca con tierra!" << endl;
        return static_cast<int>(0.22 * potenciaAtaque);
    }

    void detallesEspecificos() const override {
        mostrar();
        cout << ", Tipo: Tierra, Resistencia al viento: " << resistenciaViento << endl;
    }
};

// ------------------------------------------------------------------
// Entrenador
// ------------------------------------------------------------------
class Entrenador {
private:
    string nombre;
    // unique_ptr: el Entrenador es dueno de sus Pokemon y los libera solo.
    // Con punteros crudos, copiar un Entrenador hacia que dos objetos
    // borraran los mismos Pokemon (doble delete).
    vector<unique_ptr<Pokemon>> equipo;
    Historial historial;

public:
    static const int MAX_EQUIPO = 3;

    explicit Entrenador(string nom = "Ash") : nombre(std::move(nom)) {}
    Entrenador(const Entrenador&) = delete;            // no tiene sentido copiar un entrenador
    Entrenador& operator=(const Entrenador&) = delete;

    string getNombre() const { return nombre; }
    void setNombre(string _nombre) { nombre = std::move(_nombre); }
    int getNumPoke() const { return static_cast<int>(equipo.size()); }

    void agregarPokemon() {
        if (getNumPoke() >= MAX_EQUIPO) {
            throw Epersonalizado("Error: no se pueden agregar mas de 3 pokemones", 1, "El equipo ya esta lleno.");
        }
        string nom = leerTexto("Ingresa el nombre del Pokemon: ");
        string color = leerTexto("Ingresa el color de tu Pokemon: ");
        int ataque = leerEntero("Ingresa la potencia de ataque (200-300): ", 200, 300);
        int vida = leerEntero("Ingresa el nivel de vida (70-100): ", 70, 100);
        int tipo = leerEntero("Selecciona el tipo del Pokemon:\n1. Fuego\n2. Agua\n3. Tierra\nOpcion: ", 1, 3);

        unique_ptr<Pokemon> p;
        switch (tipo) {
            case 1: {
                int temp = leerEntero("Ingresa la temperatura maxima (200-300): ", 200, 300);
                p = make_unique<PokemonFuego>(nom, color, vida, ataque, temp);
                break;
            }
            case 2: {
                int tiempo = leerEntero("Ingresa el tiempo bajo el agua (200-300): ", 200, 300);
                p = make_unique<PokemonAgua>(nom, color, vida, ataque, tiempo);
                break;
            }
            default: {
                int res = leerEntero("Ingresa la resistencia al viento (200-300): ", 200, 300);
                p = make_unique<PokemonTierra>(nom, color, vida, ataque, res);
                break;
            }
        }
        historial.agregarAccion("Pokemon " + p->getNombre() + " agregado al equipo.");
        cout << p->getNombre() << " ha sido agregado a tu equipo." << endl;
        equipo.push_back(std::move(p));
    }

    void mostrarEquipo() const {
        cout << nombre << " tiene los siguientes Pokemon: " << endl;
        int index = 1;
        for (const auto& p : equipo) {
            cout << index++ << ". ";
            p->detallesEspecificos();
        }
    }

    Pokemon* elegirPokemon() {
        mostrarEquipo();
        int indice = leerEntero(nombre + ", elige tu Pokemon para la batalla: ", 1, getNumPoke());
        Pokemon* elegido = equipo[indice - 1].get(); // get(): puntero sin ceder la propiedad
        elegido->saludar();
        return elegido;
    }

    void mostrarHistorial() const { historial.mostrarHistorial("Historial de " + nombre); }

    // Batalla es amiga: puede escribir directamente en el historial privado
    // del entrenador para dejar constancia de victorias y derrotas.
    friend class Batalla;
};

// ------------------------------------------------------------------
// Batalla
// ------------------------------------------------------------------
class Batalla {
private:
    Historial historial;
    Entrenador* entrenador1;
    Entrenador* entrenador2;
    static const int RONDAS_PARA_EVOLUCIONAR = 4;

    // Un solo metodo para los dos jugadores. Antes habia turno() y turnoRival()
    // copiados; la copia tenia dos errores: en Golpe Karate restaba el dano a
    // la vida del rival y se la asignaba a tu Pokemon, y si el jugador 2
    // escogia mal despues de gastar el especial perdia el turno.
    void turno(Entrenador* jugador, Pokemon* atacante, Pokemon* defensor, bool& especialUsado);
    void ofrecerCuracion(Entrenador* jugador, Pokemon* poke);
    void registrarResultado(Entrenador* ganador, Entrenador* perdedor, Pokemon* pokeGanador);

public:
    Batalla(Entrenador* e1, Entrenador* e2) : entrenador1(e1), entrenador2(e2) {}
    void iniciar();
    void verHistorial() const { historial.mostrarHistorial("Historial de batallas"); }
};

void Batalla::turno(Entrenador* jugador, Pokemon* atacante, Pokemon* defensor, bool& especialUsado) {
    cout << "\n\t ------ TURNO DE " << jugador->getNombre() << " ------" << endl;
    cout << atacante->getNombre() << " --> Vida: " << atacante->getNivelVida() << "/" << atacante->getVidaMaxima() << endl;
    cout << defensor->getNombre() << " --> Vida: " << defensor->getNivelVida() << "/" << defensor->getVidaMaxima() << endl;
    cout << "\t ------ ATAQUES ------" << endl;
    cout << "1. Golpe Karate (dano fijo)" << endl;
    cout << "2. Mordisco (un poco mas debil, 25% de critico)" << endl;
    if (!especialUsado) {
        cout << "3. Ataque especial de su tipo (solo una vez por batalla, el mas fuerte)" << endl;
    }
    int opc = leerEntero("Selecciona tu ataque: ", 1, especialUsado ? 2 : 3);

    int danio = 0;
    string nombreAtaque;
    if (opc == 1) {
        danio = atacante->ataque1();
        nombreAtaque = "el golpe Karate";
    } else if (opc == 2) {
        bool critico = false;
        danio = atacante->ataque2(critico);
        nombreAtaque = critico ? "un Mordisco critico" : "el ataque Mordisco";
    } else {
        danio = atacante->usarAtaqueEspecial();
        nombreAtaque = "el ataque especial";
        especialUsado = true;
    }

    defensor->recibirDanio(danio);
    cout << atacante->getNombre() << " ha realizado " << nombreAtaque << " (" << danio << " de dano)." << endl;
    historial.agregarAccion(atacante->getNombre() + " ha realizado " + nombreAtaque + " contra " +
                            defensor->getNombre() + " (" + to_string(danio) + " de dano).");
}

void Batalla::ofrecerCuracion(Entrenador* jugador, Pokemon* poke) {
    if (poke->estaDerrotado() || poke->getNivelVida() > 45 || poke->getContadorCurar() >= Pokemon::MAX_CURACIONES) {
        return;
    }
    cout << "AVISO PARA " << jugador->getNombre() << ": la vida de tu Pokemon " << poke->getNombre()
         << " es inferior a 45, deseas curarlo? (" << Pokemon::MAX_CURACIONES - poke->getContadorCurar()
         << " oportunidades)" << endl;
    int opc = leerEntero("1. Si\n2. No\nOpcion: ", 1, 2);
    if (opc == 1 && poke->sanar()) {
        historial.agregarAccion(poke->getNombre() + " ha sido sanado.");
    } else if (opc == 2) {
        cout << "Decidiste no sanar a tu Pokemon" << endl;
        historial.agregarAccion(jugador->getNombre() + " decidio no sanar a " + poke->getNombre() + ".");
    }
}

void Batalla::registrarResultado(Entrenador* ganador, Entrenador* perdedor, Pokemon* pokeGanador) {
    cout << pokeGanador->getNombre() << " ha ganado la batalla para " << ganador->getNombre() << "!" << endl;
    historial.agregarAccion("El jugador " + ganador->getNombre() + " ha ganado la batalla.");
    // Acceso directo al historial privado gracias a "friend class Batalla".
    ganador->historial.agregarAccion("Gano una batalla contra " + perdedor->getNombre() + ".");
    perdedor->historial.agregarAccion("Perdio una batalla contra " + ganador->getNombre() + ".");
}

void Batalla::iniciar() {
    Pokemon* poke1 = entrenador1->elegirPokemon();
    Pokemon* poke2 = entrenador2->elegirPokemon();
    historial.agregarAccion("Nueva batalla: " + poke1->getNombre() + " vs " + poke2->getNombre() + ".");

    // El ataque especial y las rondas son de cada batalla, por eso viven aqui
    // y no como atributos que habia que acordarse de reiniciar.
    bool especial1 = false, especial2 = false;
    int rondas = 0;

    while (true) {
        turno(entrenador1, poke1, poke2, especial1);
        if (poke2->estaDerrotado()) {
            cout << poke2->getNombre() << " ha sido derrotado!" << endl;
            registrarResultado(entrenador1, entrenador2, poke1);
            break;
        }
        ofrecerCuracion(entrenador2, poke2);

        turno(entrenador2, poke2, poke1, especial2);
        if (poke1->estaDerrotado()) {
            cout << poke1->getNombre() << " ha sido derrotado!" << endl;
            registrarResultado(entrenador2, entrenador1, poke2);
            break;
        }
        ofrecerCuracion(entrenador1, poke1);

        // La ronda solo termina si nadie fue derrotado. El contador es de la
        // batalla, asi los dos Pokemon evolucionan al mismo tiempo.
        rondas++;
        cout << "\n La ronda " << rondas << " ha finalizado\n\t ..........................\n" << endl;
        if (rondas % RONDAS_PARA_EVOLUCIONAR == 0) {
            cout << "JUGADOR " << entrenador1->getNombre() << endl;
            poke1->evolucionar();
            historial.agregarAccion("El pokemon de " + entrenador1->getNombre() + " ha evolucionado a " + poke1->getNombre() + ".");
            cout << "JUGADOR " << entrenador2->getNombre() << endl;
            poke2->evolucionar();
            historial.agregarAccion("El pokemon de " + entrenador2->getNombre() + " ha evolucionado a " + poke2->getNombre() + ".");
        }
    }

    poke1->restablecer();
    poke2->restablecer();
}

int main() {
    Entrenador entrenador1, entrenador2;
    Batalla batalla(&entrenador1, &entrenador2);

    cout << "\n\n\t ---------------------------------------------" << endl;
    cout << "\t ------Bienvenido/a al juego Pokemon----------" << endl;
    cout << "\t ---------------------------------------------\n" << endl;

    entrenador1.setNombre(leerTexto("Ingresa tu nombre (Jugador #1): "));
    entrenador2.setNombre(leerTexto("Ingresa tu nombre (Jugador #2): "));

    int opc;
    do {
        cout << "\n\n\t-------MENU-------" << endl;
        cout << "1. Agregar Pokemon al Jugador 1 (" << entrenador1.getNombre() << ")" << endl;
        cout << "2. Agregar Pokemon al Jugador 2 (" << entrenador2.getNombre() << ")" << endl;
        cout << "3. Mostrar equipo Jugador 1 (" << entrenador1.getNombre() << ")" << endl;
        cout << "4. Mostrar equipo Jugador 2 (" << entrenador2.getNombre() << ")" << endl;
        cout << "5. Iniciar batalla" << endl;
        cout << "6. Ver historial" << endl;
        cout << "7. Salir" << endl;
        opc = leerEntero("Selecciona una opcion: ", 1, 7);

        try {
            switch (opc) {
                case 1: entrenador1.agregarPokemon(); break;
                case 2: entrenador2.agregarPokemon(); break;
                case 3:
                case 4: {
                    Entrenador& e = (opc == 3) ? entrenador1 : entrenador2;
                    if (e.getNumPoke() == 0) cout << e.getNombre() << " no tiene ningun Pokemon en su equipo." << endl;
                    else e.mostrarEquipo();
                    break;
                }
                case 5:
                    if (entrenador1.getNumPoke() == 0 || entrenador2.getNumPoke() == 0) {
                        throw Epersonalizado("Error: no se puede iniciar la batalla", 1,
                                             "Uno o ambos jugadores no ha agregado ningun pokemon.");
                    }
                    batalla.iniciar();
                    break;
                case 6:
                    batalla.verHistorial();
                    entrenador1.mostrarHistorial();
                    entrenador2.mostrarHistorial();
                    break;
                case 7:
                    cout << "Vuelvan a jugar pronto!" << endl;
                    break;
            }
        } catch (const Epersonalizado& e) {
            mostrarError(e);
            cout << "Por favor, selecciona otra opcion." << endl;
        }
    } while (opc != 7);

    return 0;
}
