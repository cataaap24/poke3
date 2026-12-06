#include "Serializacion.h"
#include "Excepciones.h"

namespace poke::json {

namespace {

Categoria categoriaDesdeClave(const std::string& c) {
    if (c == "fisico" || c == "physical") return Categoria::Fisico;
    if (c == "especial" || c == "special") return Categoria::Especial;
    throw ErrorDatosInvalidos("Categoría de movimiento desconocida: '" + c + "'");
}

DatosMovimiento movimientoDesdeJson(const Json& j) {
    DatosMovimiento m;
    m.id = j.value("id", 0);
    m.nombre = campo<std::string>(j, "nombre");
    m.tipo = tipoDesdeClave(campo<std::string>(j, "tipo"));
    m.categoria = categoriaDesdeClave(campo<std::string>(j, "categoria"));
    m.poder = campo<int>(j, "poder");
    m.precision = j.value("precision", 0);
    m.pp = campo<int>(j, "pp");
    m.prioridad = j.value("prioridad", 0);
    m.nivelCritico = j.value("nivelCritico", 0);
    m.efecto = estadoDesdeClave(j.value("efecto", std::string("none")));
    m.probEfecto = j.value("probEfecto", 0);
    m.drenaje = j.value("drenaje", 0);
    return m;
}

const char* claveCategoria(Categoria c) { return c == Categoria::Fisico ? "fisico" : "especial"; }

Json movimientoAJson(const DatosMovimiento& d) {
    return {{"id", d.id}, {"nombre", d.nombre}, {"tipo", claveDeTipo(d.tipo)}, {"categoria", claveCategoria(d.categoria)},
            {"poder", d.poder}, {"precision", d.precision}, {"pp", d.pp}, {"prioridad", d.prioridad},
            {"nivelCritico", d.nivelCritico}, {"efecto", claveDeEstado(d.efecto)}, {"probEfecto", d.probEfecto},
            {"drenaje", d.drenaje}};
}

// Datos de especie completos (lo necesario para reconstruir el Pokemon).
Json datosPokemonAJson(const DatosPokemon& d) {
    Json tipos = Json::array();
    for (Tipo t : d.tipos) tipos.push_back(claveDeTipo(t));
    Json movs = Json::array();
    for (const auto& m : d.movimientos) movs.push_back(movimientoAJson(m));
    return {{"id", d.id}, {"nombre", d.nombre}, {"tipos", tipos},
            {"stats", {{"ps", d.base.ps}, {"ataque", d.base.ataque}, {"defensa", d.base.defensa},
                       {"ataqueEsp", d.base.ataqueEsp}, {"defensaEsp", d.base.defensaEsp},
                       {"velocidad", d.base.velocidad}}},
            {"movimientos", movs}, {"expBase", d.expBase}, {"nivelEvolucion", d.nivelEvolucion},
            {"idEvolucion", d.idEvolucion}, {"variocolor", d.variocolor}};
}

} // namespace

DatosPokemon pokemonDesdeJson(const Json& j) {
    DatosPokemon d;
    d.id = campo<int>(j, "id");
    d.nombre = campo<std::string>(j, "nombre");
    for (const auto& t : campo<std::vector<std::string>>(j, "tipos")) d.tipos.push_back(tipoDesdeClave(t));
    const Json& s = j.contains("stats") ? j.at("stats") : Json::object();
    d.base.ps = campo<int>(s, "ps");
    d.base.ataque = campo<int>(s, "ataque");
    d.base.defensa = campo<int>(s, "defensa");
    d.base.ataqueEsp = campo<int>(s, "ataqueEsp");
    d.base.defensaEsp = campo<int>(s, "defensaEsp");
    d.base.velocidad = campo<int>(s, "velocidad");
    if (!j.contains("movimientos") || !j.at("movimientos").is_array()) {
        throw ErrorDatosInvalidos("Falta la lista de movimientos de " + d.nombre);
    }
    for (const auto& m : j.at("movimientos")) d.movimientos.push_back(movimientoDesdeJson(m));
    d.expBase = j.value("expBase", 100);
    d.nivelEvolucion = j.value("nivelEvolucion", 0);
    d.idEvolucion = j.value("idEvolucion", 0);
    d.variocolor = j.value("variocolor", false);
    return d;
}

std::vector<DatosMovimiento> movimientosDesdeJson(const Json& lista) {
    if (!lista.is_array()) throw ErrorDatosInvalidos("La lista de movimientos no es válida");
    std::vector<DatosMovimiento> movs;
    for (const auto& m : lista) movs.push_back(movimientoDesdeJson(m));
    return movs;
}

Equipo equipoDesdeJson(const Json& lista) {
    if (!lista.is_array() || lista.empty()) throw ErrorDatosInvalidos("El equipo debe tener al menos un Pokémon");
    if (lista.size() > Equipo::MAX_POKEMON) {
        throw ErrorDatosInvalidos("El equipo no puede tener más de " + std::to_string(Equipo::MAX_POKEMON) + " Pokémon");
    }
    Equipo eq;
    for (const auto& p : lista) eq.agregar(std::make_unique<Pokemon>(pokemonDesdeJson(p)));
    return eq;
}

std::unique_ptr<Accion> accionDesdeJson(const Json& j) {
    const std::string tipo = campo<std::string>(j, "tipo");
    if (tipo == "atacar") return std::make_unique<AccionAtacar>(campo<int>(j, "movimiento"));
    if (tipo == "cambiar") return std::make_unique<AccionCambiar>(campo<int>(j, "pokemon"));
    if (tipo == "objeto") {
        return std::make_unique<AccionUsarObjeto>(campo<std::string>(j, "objeto"), campo<int>(j, "pokemon"));
    }
    throw ErrorDatosInvalidos("Tipo de acción desconocido: '" + tipo + "'");
}

Json aJson(const Evento& e) {
    Json j = {{"tipo", claveDeEvento(e.tipo)}, {"texto", e.texto}, {"lado", e.lado}};
    if (e.indice >= 0) j["indice"] = e.indice;
    if (e.tipo == TipoEvento::Danio || e.tipo == TipoEvento::Curacion || e.tipo == TipoEvento::Cambio ||
        (e.tipo == TipoEvento::Estado && e.vidaMax > 0)) {
        j["vida"] = e.vida;
        j["vidaMax"] = e.vidaMax;
    }
    if (e.tipo == TipoEvento::Danio) {
        j["efectividad"] = e.efectividad;
        j["critico"] = e.critico;
    }
    if (!e.detalle.empty()) j["detalle"] = e.detalle;
    if (!e.tipoMovimiento.empty()) j["tipoMovimiento"] = e.tipoMovimiento;
    if (e.tipo == TipoEvento::Experiencia || e.tipo == TipoEvento::Nivel) {
        j["cantidad"] = e.cantidad;
        j["nivel"] = e.nivel;
        j["progreso"] = e.progreso;
    }
    if (e.tipo == TipoEvento::Nivel) {
        j["vida"] = e.vida;
        j["vidaMax"] = e.vidaMax;
    }
    return j;
}

Json aJson(const std::vector<Evento>& eventos) {
    Json lista = Json::array();
    for (const auto& e : eventos) lista.push_back(aJson(e));
    return lista;
}

Json aJson(const Pokemon& p) {
    Json tipos = Json::array();
    for (Tipo t : p.tipos()) tipos.push_back(claveDeTipo(t));
    Json movs = Json::array();
    for (const auto& m : p.movimientos()) {
        const auto& d = m.datos();
        movs.push_back({{"nombre", d.nombre}, {"tipo", claveDeTipo(d.tipo)}, {"categoria", claveCategoria(d.categoria)},
                        {"poder", d.poder}, {"precision", d.precision}, {"prioridad", d.prioridad},
                        {"pp", m.ppActual()}, {"ppMax", m.ppMaximo()}});
    }
    const Estadisticas& s = p.stats();
    return {{"id", p.id()},
            {"nombre", p.nombre()},
            {"nivel", p.nivel()},
            {"experiencia", p.experiencia()},
            {"progreso", p.progresoNivel()},
            {"nivelEvolucion", p.nivelEvolucion()},
            {"idEvolucion", p.idEvolucion()},
            {"puedeEvolucionar", p.puedeEvolucionar()},
            {"variocolor", p.variocolor()},
            {"tipos", tipos},
            {"vida", p.vida()},
            {"vidaMax", p.vidaMaxima()},
            {"estado", claveDeEstado(p.tipoEstado())},
            {"stats", {{"ps", s.ps}, {"ataque", s.ataque}, {"defensa", s.defensa}, {"ataqueEsp", s.ataqueEsp},
                       {"defensaEsp", s.defensaEsp}, {"velocidad", s.velocidad}}},
            {"movimientos", movs}};
}

Json estadoBatalla(const Batalla& b, const std::string& id) {
    Json jugadores = Json::array();
    for (int lado = 0; lado < 2; ++lado) {
        const Entrenador& ent = b.entrenador(lado);
        Json equipo = Json::array();
        for (int i = 0; i < ent.equipo().tamano(); ++i) equipo.push_back(aJson(ent.equipo().en(i)));
        Json mochila = Json::array();
        for (const auto& r : ent.mochila().ranuras()) {
            mochila.push_back({{"clave", r.objeto->clave()}, {"nombre", r.objeto->nombre()},
                               {"descripcion", r.objeto->descripcion()}, {"cantidad", r.cantidad}});
        }
        Json jj = {{"nombre", ent.nombre()},
                   {"cpu", ent.esCPU()},
                   {"activo", ent.equipo().indiceActivo()},
                   {"necesitaAccion", b.necesitaAccion(lado)},
                   {"necesitaReemplazo", b.necesitaReemplazo(lado)},
                   {"equipo", equipo},
                   {"mochila", mochila}};
        // dynamic_cast: pregunta en tiempo de ejecucion si este Entrenador
        // es en realidad un EntrenadorCPU, para mostrar su dificultad.
        if (const auto* cpu = dynamic_cast<const EntrenadorCPU*>(&ent)) {
            jj["dificultad"] = claveDeDificultad(cpu->estrategia().dificultad());
        }
        jugadores.push_back(jj);
    }
    return {{"id", id},
            {"modo", claveDeModo(b.modo())},
            {"turno", b.turno()},
            {"fase", claveDeFase(b.fase())},
            {"ganador", b.ganador()},
            {"jugadores", jugadores}};
}

// ---------------------------------------------------------------------------
// Aventura
// ---------------------------------------------------------------------------
Json estadoAventura(const Aventura& a) {
    Json etapas = Json::array();
    for (const auto& e : Aventura::etapas()) {
        etapas.push_back({{"lider", e.lider}, {"titulo", e.titulo}, {"tipo", claveDeTipo(e.tipo)},
                          {"nivel", e.nivel}, {"tamano", e.tamanoEquipo},
                          {"dificultad", claveDeDificultad(e.dificultad)}});
    }
    const auto& p = a.progreso();
    Json j = {{"jugador", a.jugador()},
              {"etapa", p.etapa},
              {"victorias", p.victorias},
              {"derrotas", p.derrotas},
              {"recompensaPendiente", p.recompensaPendiente},
              {"completada", a.completada()},
              {"enCombate", a.enCombate()},
              {"etapas", etapas}};
    if (!a.enCombate()) {
        Json equipo = Json::array();
        for (int i = 0; i < a.equipo().tamano(); ++i) equipo.push_back(aJson(a.equipo().en(i)));
        j["equipo"] = equipo;
        j["evolucionesPendientes"] = a.evolucionesPendientes();
        j["nivelRecompensa"] = a.nivelRecompensa();
    }
    return j;
}

Json resultadoCombate(const ResultadoCombate& r) {
    Json entrenamientos = Json::array();
    for (const auto& e : r.entrenamientos) {
        entrenamientos.push_back({{"indice", e.indice}, {"experiencia", e.experiencia},
                                  {"nivelAntes", e.nivelAntes}, {"nivelDespues", e.nivelDespues}});
    }
    return {{"victoria", r.victoria},
            {"completada", r.aventuraCompletada},
            {"recompensa", r.recompensaDisponible},
            {"evoluciones", r.evolucionesPendientes},
            {"entrenamientos", entrenamientos}};
}

Json guardarAventura(const Aventura& a) {
    Json equipo = Json::array();
    for (int i = 0; i < a.equipo().tamano(); ++i) {
        const Pokemon& p = a.equipo().en(i);
        equipo.push_back({{"datos", datosPokemonAJson(p.datos())}, {"nivel", p.nivel()}, {"experiencia", p.experiencia()}});
    }
    const auto& pr = a.progreso();
    return {{"jugador", a.jugador()},
            {"version", 1},
            {"progreso", {{"etapa", pr.etapa}, {"victorias", pr.victorias}, {"derrotas", pr.derrotas},
                          {"recompensaPendiente", pr.recompensaPendiente}}},
            {"equipo", equipo}};
}

std::unique_ptr<Aventura> cargarAventura(const Json& j) {
    Equipo equipo;
    for (const auto& m : j.at("equipo")) {
        equipo.agregar(std::make_unique<Pokemon>(pokemonDesdeJson(m.at("datos")), campo<int>(m, "nivel"),
                                                 campo<int>(m, "experiencia")));
    }
    const Json& p = j.at("progreso");
    Aventura::Progreso progreso;
    progreso.etapa = campo<int>(p, "etapa");
    progreso.victorias = campo<int>(p, "victorias");
    progreso.derrotas = campo<int>(p, "derrotas");
    progreso.recompensaPendiente = campo<bool>(p, "recompensaPendiente");
    return std::make_unique<Aventura>(campo<std::string>(j, "jugador"), std::move(equipo), progreso);
}

} // namespace poke::json
