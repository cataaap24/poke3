#include <iostream>
#include "vector"
#include <exception>
using namespace std;

class Historial {
private:
    string acciones[100]; // Arreglo para almacenar hasta 100 acciones
    int contador; // Controla el número de acciones registradas

public:
    Historial() : contador(0) {} // Inicializamos el contador a 0

    void agregarAccion(const string& accion) {
        if (contador < 100) {
            acciones[contador] = accion;
            contador++; // Incrementamos el contador para la siguiente acción
        }
    }

    void mostrarHistorial() const {
        cout << "\n-----------Historial de Acciones:-------------\n";
        for (int i = 0; i < contador; ++i) {
            cout <<i+1 <<". "<< acciones[i] << endl;
        }
    }
};

// Clase de excepción personalizada
class Epersonalizado : public exception {
private:
    const char* msg;
    const char* causa;
    const int num;

public:
    Epersonalizado(const char* mensaje, int number, const char* cau) : msg(mensaje), num(number), causa(cau) {}

    const char* what() const noexcept override {
        cerr << "Nivel de gravedad: " << num << endl;
        cerr << "Causa: " << causa << endl;
        return msg;
    }
};
class Epersonalizado2 : public exception {
private:
    const char* msg;
    const char* causa;
    const int num;

public:
    Epersonalizado2(const char* mensaje, int number, const char* cau) : msg(mensaje), num(number), causa(cau) {}

    const char* what() const noexcept override {
        cerr << "Nivel de gravedad: " << num << endl;
        cerr << "Causa: " << causa << endl;
        return msg;
    }
};

void evolucion() {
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
class Pokemon {
protected:
    string nombre, color;
    int nivelVida, vidaMaxima;
    int contadorRondas = 0, contadorCurar = 0, contadorCurar2 = 0;
    int potenciaAtaque;

public:
     Pokemon(string nom, string col, int vida, int ataque):nombre(nom), color(col), nivelVida(vida), vidaMaxima(vida), potenciaAtaque(ataque) {}

    Pokemon(string nom, string col, int ataque, int vida, int rondas, int curar, int curar2): nombre(nom), color(col),
    potenciaAtaque(ataque), nivelVida(vida), vidaMaxima(vida),contadorRondas(rondas), contadorCurar(curar), contadorCurar2(curar2) {}//se iguala vidaMaxima a lo que tiene vida
    virtual ~Pokemon() = default;
    string getNombre() const { return nombre; }
    string getColor() const { return color; }
    int ataque1() const {
        return 0.12 * potenciaAtaque;
    }
    int ataque2() const {
        return 0.12 * potenciaAtaque;
    }
    virtual int usarAtaqueEspecial()=0;
    virtual void detallesEspecificos() const = 0;
    void setcontadorsanar1(int contador){contadorCurar = contador;}
    void setcontadorsanar2(int contador2){contadorCurar2=contador2;}
    void setcontadorrondas(int contadorr){contadorRondas=contadorr;}
    int getPotenciaAtaque() const { return potenciaAtaque; }
    void setNombre(string _nombre) { nombre = _nombre; }
    void setColor(string _color) { color = _color; }
    void setPotenciaAtaque(int ataque) { potenciaAtaque = ataque; }
    void setNivelVida(int vida) { nivelVida = vida; }//setters
    int getNivelVida() const { return nivelVida; }
    void saludar();
    void sanar();
    void sanar2();
    void evolucionar();
    bool aumentarRondas();
    int getContadorCurar() const { return contadorCurar; }
    int getContadorCurar2() const { return contadorCurar2;}//getters
    void mostrar()const {
        cout<< "Nombre: " << nombre << ", Color: " << color <<" Potencia de ataque: "
               << potenciaAtaque << ", Nivel de vida: " << nivelVida;
    }
    void restablecerVida() {
        nivelVida=vidaMaxima;//cuando acaba l ronda, se reinicia la vida (ya que como alguno érdio, la vida es menor a 0)
    }
};
void Pokemon::saludar() {
    cout << "Hola, mi nombre es " << nombre << " y es un placer luchar en esta batalla. " << endl;
}

void Pokemon::sanar() {
    if (contadorCurar < 3) {
        nivelVida += 20;
        if (nivelVida > 100) {
            nivelVida = 100;
        }
        cout << "Tu Pokemon se ha sanado, ahora su nivel de vida es de " << nivelVida;
        contadorCurar++;
        cout << endl;
        cout << "Tienes " << 3 - contadorCurar << " oportunidad(es) disponible(s) para curarte" << endl;
    } else {
        cout << "Ya has utilizado todas tus curaciones disponibles" << endl;
    }
}
void Pokemon::sanar2() {
    if (contadorCurar2 < 3) {
        nivelVida += 20;
        if (nivelVida > 100) {
            nivelVida = 100;
        }
        cout << "Tu Pokemon se ha sanado, ahora su nivel de vida es de " << nivelVida;
        contadorCurar2++;
        cout << endl;
        cout << "Tienes " << 3 - contadorCurar2 << " oportunidad(es) disponible(s) para curarte" << endl;
    } else {
        cout << "Ya has utilizado todas tus curaciones disponibles" << endl;
    }
}

void Pokemon::evolucionar() {
    string nunombre, nucolor;
    cout << "Tu Pokemon esta evolucionando...\n Ingresa el nuevo nombre: ";
    cin >> nunombre;
    setNombre(nunombre);
    cin.ignore();
    cout << "Ingresa el nuevo color: ";
    cin >> nucolor;
    setColor(nucolor);
    evolucion();
    cout << "Tu Pokemon ha evolucionado" << endl;
}

bool Pokemon::aumentarRondas() {
    contadorRondas++;
    cout << endl;
    cout << " La ronda ha finalizado" << endl;
    cout << "\t .........................." << endl;
    cout << endl;
    if (contadorRondas == 4) {
        contadorRondas = 0;
        return true;
    }//cada 4 rondas de una batalla, el poke evoluciona
    return false;
}
class PokemonAgua : public Pokemon {
private:
    int tiempoBajoAgua;

public:
    PokemonAgua(string nom,string col, int vida, int ataque, int tiempoAgua): Pokemon(nom, col, vida, ataque), tiempoBajoAgua(tiempoAgua) {}

    int usarAtaqueEspecial() override {

            cout<<nombre<<" ataca con agua!"<<endl;
            return 0.2 * potenciaAtaque;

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
    PokemonFuego(string nom, string col, int vida, int ataque, int tempMax): Pokemon(nom, col, vida, ataque), temperaturaMaxima(tempMax) {}

    int usarAtaqueEspecial() override {

            cout<<nombre<<" ataca con fuego!"<<endl;
            return 0.21 * potenciaAtaque;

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
    PokemonTierra(string nom, string col, int vida, int ataque, int res): Pokemon(nom, col, vida, ataque), resistenciaViento(res) {}

    int usarAtaqueEspecial() override {

            cout<<nombre<<" ataca con tierra!"<<endl;
            return 0.22 * potenciaAtaque;

        }

    void detallesEspecificos() const override {
        mostrar();
        cout << ", Tipo: Tierra, Resistencia al viento: " << resistenciaViento << endl;
    }
};

class Entrenador {
private:
    string nombre;
    vector<Pokemon*> equipo;
    Historial historial;

public:
    Entrenador(string nom) : nombre(nom) {}
    Entrenador() : nombre("Ash") {}
    string getNombre() const { return nombre; }
    void agregarPokemon() {
        try {
            if (equipo.size() < 3) {
                string nombre, tipo, color;
                int vida, ataque;
                int especifico;
                cout << "Ingresa el nombre del Pokemon: ";
                getline(cin, nombre);
                cout << "Ingresa el color de tu Pokemon: ";
                getline(cin, color);
                cout << "Ingresa la potencia de ataque (200-300): ";
                cin >> ataque;
                cin.ignore();
                while (ataque < 200 || ataque > 300) {
                    cout << "Potencia de ataque fuera de rango. Introduce un valor entre 200 y 300: ";
                    cin >> ataque;
                    cin.ignore();
                }
                cout << "Ingresa el nivel de vida (70-100): ";
                cin >> vida;
                cin.ignore();
                while (vida < 70 || vida > 100) {
                    cout << "Nivel de vida fuera de rango. Introduce un valor entre 70 y 100: ";
                    cin >> vida;
                    cin.ignore();
                }
                cout << "Selecciona el tipo del Pokemon:\n1. Fuego\n2. Agua\n3. Tierra\nOpcion: ";
                int tipoOpc;
                cin >> tipoOpc;
                cin.ignore();
                Pokemon* p = nullptr; //se crea puntero para acceder al polimorfismo y herenicia, se iguala a nullptr porque debe apuntar a algo(vacio)
                switch (tipoOpc) {
                    case 1:
                        cout<<"Ingresa la temperatura maxima (200-300): ";
                    cin>>especifico;
                    while (especifico < 200 || especifico > 300) {
                        cout << "Temperatura maxima fuera de rango. Introduce un valor entre 200 y 300: ";
                        cin >> especifico;
                    }
                    p = new PokemonFuego(nombre, color, vida, ataque, especifico);
                    break;
                    case 2:
                        cout<<"Ingresa el tiempo bajo el agua (200-300): ";
                    cin>>especifico;
                    while (especifico < 200 || especifico > 300) {
                        cout << "Tiempo bajo el agua fuera de rango. Introduce un valor entre 200 y 300: ";
                        cin >> especifico;
                    }
                    p = new PokemonAgua(nombre,color, vida, ataque, especifico);
                    break;
                    case 3:
                        cout<<"Ingresa la resistencia al viento (200-300): ";
                    cin>>especifico;
                    while (especifico < 200 || especifico > 300) {
                        cout << "Temperatura maxima fuera de rango. Introduce un valor entre 200 y 300: ";
                        cin >> especifico;
                    }
                    p = new PokemonTierra(nombre, color, vida ,ataque, especifico);
                    break;
                    default:
                        cout << "Opcion no valida. Asignando tipo Fuego." << endl;
                    p = new PokemonFuego(nombre,color, vida, ataque, 200);
                    break;
                }
                equipo.push_back(p);
                historial.agregarAccion("Pokemon " + p->getNombre() + " agregado al equipo.");
                cout << p->getNombre() << " ha sido agregado a tu equipo." << endl;
            } else {
                throw Epersonalizado("Error: no se pueden agregar mas de 3 pokemones", 1, "El equipo ya esta lleno.");
            }
        } catch (Epersonalizado& e) {
            cout << e.what() << endl << "Por favor, selecciona otra opcion." << endl;
        }
    }
    void setNombre(string _nombre) { nombre = _nombre; }
    void mostrarEquipo() const {
        cout << nombre << " tiene los siguientes Pokemon: "<<endl;
        int index = 1; // contador para enumerar posicion
        for (const auto& p : equipo) {//caracteristica c++ para recorrer todo el vector, const indica que p (nombre para acceder a cada elemrnto) no cambiara, auto& deduc el tipo de elemento y lo pasa por referencia, :equipo es lo que se esta iterando
            cout << index << ". ";
            p->detallesEspecificos();
            index++;
            cout<<endl;
        }
    }
    int getNumPoke() {
        return equipo.size();
    }
    Pokemon* elegirPokemon() {
        mostrarEquipo();
        int indice;
        cout << "Elige tu Pokemon para la batalla : ";
        cin >> indice;
        cin.ignore();

        // valores de 1 hasta equipo.size()
        while (!(indice >= 1 && indice <= equipo.size())) {
            cout << "Has digitado un valor invalido. Ingresa un numero entre 1 y la cantidad de Pokemon que tienes (" << equipo.size() << "): ";
            cin >> indice;
            cin.ignore();
        }

        indice -= 1; // ajuste del indice a base 0 para acceder al vector
        equipo[indice]->saludar();
        return equipo[indice];
    }

    void historialBatallas() const {
        historial.mostrarHistorial();
    }

    friend class Batalla;//para otrgarle acceso completo a la clase batalla y pueda interactuar directamente con metodos y atributos

    ~Entrenador() {
        for (Pokemon* p : equipo) {
            delete p;
        }
    }//destructor que libera la memoria de cada pokemon almacenado en equipo
};
class Batalla {
private:
    Historial historial;
    Entrenador* entrenador1;
    Entrenador* entrenador2;
int contadorEspecial= 0, contadorEspecial2=0;
public:
    Batalla(Entrenador* e1, Entrenador* e2) : entrenador1(e1), entrenador2(e2) {}//constructor d batalla que inicializa los punters con los entrenadores pasados por parametro
    void turno(Pokemon* tu, Pokemon* rival);
    void turnoRival(Pokemon* tu, Pokemon* rival);
    bool derrotado(Pokemon* poke);
    void iniciar();
    void verHistorial() {
        historial.mostrarHistorial();
    }

};

void Batalla::turno(Pokemon* tu, Pokemon* rival) {
    int opc;
    bool turn = false;
    while (!turn) {
        cout << "\n\t ------ TURNO JUGADOR #1 ------" << endl;
        cout << tu->getNombre() << " --> Vida: " << tu->getNivelVida() << endl;
        cout << rival->getNombre() << " --> Vida: " << rival->getNivelVida() << endl;

        cout << "\t ------ ATAQUES ------" << endl;
        cout << "1. Golpe Karate" << endl;
        cout << "2. Mordisco" << endl;
        cout << "3. Ataque especial (solo una vez): aumenta la potencia de ataque" << endl;
        cout << "Selecciona tu ataque: ";
        cin >> opc;

        switch (opc) {
            case 1: {
                rival->setNivelVida(rival->getNivelVida() - tu->ataque1());
                turn = true;
                cout << tu->getNombre() << " ha realizado el golpe Karate." << endl;
                historial.agregarAccion(tu->getNombre() + " ha realizado el golpe Karate contra " + rival->getNombre() + ".");
                break;
            }
            case 2: {
                rival->setNivelVida(rival->getNivelVida() - tu->ataque2());
                turn = true;
                cout << tu->getNombre() << " ha realizado el ataque Mordisco." << endl;
                historial.agregarAccion(tu->getNombre() + " ha realizado el ataque Mordisco contra " + rival->getNombre() + ".");
                break;
            }
            case 3: {

                if (contadorEspecial > 0) {
                    cout << "Ya realizaste el ataque especial, elige otro tipo de ataque" << endl;
                    while (opc == 3) {
                        cout << "\t ------ ATAQUES ------" << endl;
                        cout << "1. Golpe Karate" << endl;
                        cout << "2. Mordisco" << endl;
                        cout << "Selecciona tu ataque: ";
                        cin >> opc;
                        if (opc == 1) {
                            int vida = (rival->getNivelVida() - (tu->ataque1()));
                            (rival->setNivelVida(vida));
                            turn = true;
                            cout << endl;
                            cout << tu->getNombre() << " ha realizado el golpe Karate " << endl;
                            historial.agregarAccion(tu->getNombre() + " ha realizado el golpe Karate contra " + rival->getNombre() + ".");
                        } else if (opc == 2) {
                            int vida = rival->getNivelVida() - tu->ataque2();
                            rival->setNivelVida(vida);
                            turn = true;
                            cout << endl;
                            cout << (tu->getNombre()) << " ha realizado el ataque mordisco" << endl;
                            historial.agregarAccion(tu->getNombre() + " ha realizado el golpe mordisco contra " + (rival->getNombre() + "."));
                        } else {
                            cout << "escoja otra vez" << endl;
                        }
                    }
                } else {
                    int vida = rival->getNivelVida() - tu->usarAtaqueEspecial();
                    rival->setNivelVida(vida);
                    turn = true;
                    cout << endl;
                    //cout << (tu->usarAtaqueEspecial() )<< endl;
                    historial.agregarAccion(tu->getNombre() + " ha realizado el ataque especial contra "+ rival->getNombre() + ".");
                    contadorEspecial = 1; //Indica que ya se uso el ataque especial
                }

                break;
            }
            default:
                cout << "Opcion no valida." << endl;
                break;
        }
    }
}

void Batalla::turnoRival(Pokemon* tu, Pokemon* rival) {
    int opc;
    bool turn = false;
    while (!turn) {
        cout << "\n\t ------ TURNO JUGADOR #2 ------" << endl;
        cout << tu->getNombre() << " --> Vida: " << tu->getNivelVida() << endl;
        cout << rival->getNombre() << " --> Vida: " << rival->getNivelVida() << endl;

        cout << "\t ------ ATAQUES ------" << endl;
        cout << "1. Golpe Karate" << endl;
        cout << "2. Mordisco" << endl;
        cout << "3. Ataque especial (solo una vez): aumenta la potencia de ataque" << endl;
        cout << "Selecciona tu ataque: ";
        cin >> opc;

        switch (opc) {
            case 1: {
                tu->setNivelVida(rival->getNivelVida() - rival->ataque1());
                turn = true;
                cout << rival->getNombre() << " ha realizado el golpe Karate." << endl;
                historial.agregarAccion(rival->getNombre() + " ha realizado el golpe Karate contra " + tu->getNombre() + ".");
                break;
            }
            case 2: {
                tu->setNivelVida(tu->getNivelVida() - rival->ataque2());
                turn = true;
                cout << rival->getNombre() << " ha realizado el ataque Mordisco." << endl;
                historial.agregarAccion(rival->getNombre() + " ha realizado el ataque Mordisco contra " + tu->getNombre() + ".");
                break;
            }
            case 3: {
                if (contadorEspecial2 > 0) {
                    cout << "Ya utilizaste el ataque especial una vez, elige otro ataque." << endl;
                    cout << "\t ------ ATAQUES ------" << endl;
                    cout << "1. Golpe Karate" << endl;
                    cout << "2. Mordisco" << endl;
                    cout << "Selecciona tu ataque: ";
                    cin >> opc;

                    if (opc == 1) {
                        tu->setNivelVida(tu->getNivelVida() - rival->ataque1());
                        cout << "El rival " << rival->getNombre() << " ha realizado el golpe Karate." << endl;
                        historial.agregarAccion("El rival " + rival->getNombre() + " ha realizado el golpe Karate contra " + tu->getNombre() + ".");
                    } else if (opc == 2) {
                        tu->setNivelVida(tu->getNivelVida() - rival->ataque2());
                        cout << "El rival " << rival->getNombre() << " ha realizado el ataque Mordisco." << endl;
                        historial.agregarAccion("El rival " + rival->getNombre() + " ha realizado el ataque Mordisco contra " + tu->getNombre() + ".");
                    } else {
                        cout << "Opcion no valida" << endl;
                    }
                } else {
                    tu->setNivelVida(tu->getNivelVida() - rival->usarAtaqueEspecial());
                    cout << rival->getNombre() << " ha realizado el ataque especial contra " << tu->getNombre() << "." << endl;
                    historial.agregarAccion(rival->getNombre() + " ha realizado el ataque especial contra " + tu->getNombre() + ".");
                    contadorEspecial2 = 1; // Indica que ya se usó el ataque especial
                }
                turn = true;
                break;
            }
            default:
                cout << "Opcion no valida" << endl;
            break;
        }
    }
}
bool Batalla::derrotado(Pokemon* poke) {
    if (poke->getNivelVida() <= 0) {
        cout << poke->getNombre() << " ha sido derrotado!" << endl;
        historial.agregarAccion(poke->getNombre() + " ha sido derrotado.");
        contadorEspecial=0;
        contadorEspecial2=0;
        return true;
    }
    return false;
}
void Batalla::iniciar() {
    Pokemon* poke1 = entrenador1->elegirPokemon();
    Pokemon* poke2 = entrenador2->elegirPokemon();
    int opc;
    bool fin = false;

    do {
        // Turno del jugador
        turno(poke1, poke2);
        if (derrotado(poke2)) {
            cout << poke2->getNombre() << " ha sido derrotado. " << poke1->getNombre() << " ha ganado la batalla." << endl;
            historial.agregarAccion("El jugador " + entrenador1->getNombre() + " ha ganado."+"\n-----------Historial de Acciones:-------------\n");
            fin = true;
        }
        // Curacion del Pokemon del jugador
        if (poke2->getNivelVida() <= 45 && poke2->getContadorCurar2() < 3 && poke2->getNivelVida() > 0) {
            //si la vida del poke del jugador es infierior a 45 y lo ha hecho menos de tres veces, se le pregunta si lo quiere sanar
            cout << "AVISO PARA "<<entrenador2->getNombre()<<":  La vida de tu Pokemon " << poke2->getNombre() << " es inferior a 45, deseas curarlo? (3 oportunidades)" << endl;
            cout << "1. Si\n2. No" << endl;
            cin >> opc;
            cin.ignore();
            switch (opc) {
                case 1: {
                    poke2->sanar2();
                    historial.agregarAccion(poke2->getNombre() + " ha sido sanado.");
                    break;
                }
                case 2: {
                    cout << "Decidiste no sanar a tu Pokemon" << endl;
                    historial.agregarAccion("El jugador decidio no sanar a " + poke2->getNombre()+".");
                    break;
                }
                default: {
                    cout << "No has digitado una opcion valida" << endl;
                    break;
                }
            }
        }
        // Verificar si el Pokemon rival fue derrotado
        if(!fin){
            // Turno del rival
            turnoRival(poke1, poke2);
            if (derrotado(poke1)) {//si luego del del rival turno, tu poke fue derrotado, se acaba el ciclo
                cout << poke1->getNombre() << " ha sido derrotado. " << poke2->getNombre() << " ha ganado la batalla." << endl;
                historial.agregarAccion("El jugador " + entrenador2->getNombre() + " ha ganado."+"\n-----------Historial de Acciones:-------------\n");
                fin = true;
            }
            // Curacion del Pokemon rival
            if (poke1->getNivelVida() <= 45 && poke1->getContadorCurar() < 3 && poke1->getNivelVida() > 0) {
                //si la vida del poke del rival es infierior a 45 y lo ha hecho menos de tres veces, se le pregunta si lo quiere sanar
                cout << "AVISO PARA "<<entrenador1->getNombre()<<": La vida de tu Pokemon " << poke1->getNombre() << " es inferior a 45, deseas curarlo? (3 oportunidades)" << endl;
                cout << "1. Si\n2. No" << endl;
                cin >> opc;
                cin.ignore();
                switch (opc) {
                    case 1: {
                        poke1->sanar();
                        historial.agregarAccion(poke1->getNombre() + " ha sido sanado.");
                        break;
                    }
                    case 2: {
                        cout << "Decidiste no sanar a tu Pokemon" << endl;
                        historial.agregarAccion("El jugador decidio no sanar a " + poke1->getNombre()+".");
                        break;
                    }
                    default: {
                        cout << "No has digitado una opcion valida" << endl;
                        break;
                    }
                }
            }
        }

            // Evolucion si la batalla sigue
            if(poke1->aumentarRondas()&& !fin) {
                cout<<"JUGADOR "<<entrenador1->getNombre()<<endl;;
                poke1->evolucionar();
                historial.agregarAccion("El pokemon de "+ entrenador1->getNombre() + " ha evolucionado.");
                cout<<"JUGADOR "<<entrenador2->getNombre()<<endl;;
                poke2->evolucionar();
                historial.agregarAccion("El pokemon de "+ entrenador2->getNombre() + " ha evolucionado.");
            }//si no hay derrotado en medio de los turnos, se completa una ronda
    } while (!fin);
    // Restablecer vidas al finalizar la batalla
    poke1->setcontadorsanar1(0);
    poke2->setcontadorsanar2(0);
    poke1->restablecerVida();
    poke2->restablecerVida();
    poke1->setcontadorrondas(0);

}

int main() {
    string nomJugador1, nomJugador2;
    Entrenador entrenador1, entrenador2;
    Batalla batalla(&entrenador1, &entrenador2);//pasa las direcciones de los objetos, ya que batalla tiene apuntador
    int opc;

    cout << endl;
    cout << endl;
    cout << "\t ---------------------------------------------" << endl;
    cout << "\t ------Bienvenido/a al juego Pokemon----------" << endl;
    cout << "\t ---------------------------------------------" << endl;
    cout << endl;

    cout << "Ingresa tu nombre (Jugador #1): ";
    cin >> nomJugador1;
    cin.ignore();
    entrenador1.setNombre(nomJugador1);
        cout << "Ingresa tu nombre (Jugador #2): ";
        cin >> nomJugador2;
        cin.ignore();
        entrenador2.setNombre(nomJugador2);
    do {
        cout << endl;
        cout << endl;
        cout << "\t-------MENU-------" << endl;
        cout << "1. Agregar Pokemon al Jugador 1 (" <<entrenador1.getNombre()<<")"<<endl;
        cout << "2. Agregar Pokemon al Jugador 2 (" <<entrenador2.getNombre()<<")"<<endl;
        cout << "3. Mostrar equipo Jugador 1 (" <<entrenador1.getNombre()<<")"<<endl;
        cout << "4. Mostrar equipo Jugador 2 (" <<entrenador2.getNombre()<<")"<<endl;
        cout << "5. Iniciar batalla" << endl;
        cout << "6. Ver historial" << endl;
        cout << "7. Salir" << endl;
        cout << "Selecciona una opcion: ";
        cin >> opc;
        cin.ignore();
        switch (opc) {
            case 1:
                entrenador1.agregarPokemon();
                break;
            case 2:
                 entrenador2.agregarPokemon();
            break;
            case 3:
                if (entrenador1.getNumPoke() == 0) {
                    cout << "No tienes ningun Pokemon en tu equipo." << endl;
                } else {
                     entrenador1.mostrarEquipo();
                }
                break;
            case 4:
                if (entrenador2.getNumPoke() == 0) {
                    cout << "No tienes ningun Pokemon en tu equipo." << endl;
                } else {
                    entrenador2.mostrarEquipo();
                }
            break;
            case 5: {
                try {
                    if (entrenador1.getNumPoke() == 0||entrenador2.getNumPoke()==0) {
                        throw Epersonalizado2("Error: no se puede iniciar la batalla", 1, "Uno o ambos jugadores no ha agregado ningun pokemon.");
            }else{
                        batalla.iniciar();
            }
                    } catch (Epersonalizado2& e) {
                        cout << e.what() << endl << "Por favor, agrega pokemones a tu equpo." << endl;
                    }
                break;
            }
            case 6: {
                //Historial historial;
                batalla.verHistorial();
                break;
            }
            case 7:
                cout << "Vuelvan a jugar pronto!" << endl;

                break;
            default:
                cout << "Opcion no valida." << endl;
        }
    } while (opc != 7);

    return 0;
}
